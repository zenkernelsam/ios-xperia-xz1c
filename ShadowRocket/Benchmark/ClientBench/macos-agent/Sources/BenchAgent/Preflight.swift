import Foundation

// MARK: - Preflight — availability gates. Every check runs a real command or
// API call and records the real exit code. A native_packet_tunnel cell may
// only be emitted as pass/fail after ALL hard gates pass; otherwise the cell
// is unavailable with the gate result as evidence.

struct GateResult {
    var name: String
    var pass: Bool
    var required: Bool            // hard gate vs informational
    var detail: String
    var command: [String]?
    var exitCode: Int32?
}

final class Preflight {
    let log: CommandLog
    let appexPath: String         // path to BenchTunnel.appex (inside the app or standalone)
    let expectedBundleId: String

    init(log: CommandLog, appexPath: String, expectedBundleId: String) {
        self.log = log
        self.appexPath = appexPath
        self.expectedBundleId = expectedBundleId
    }

    private func cmd(_ argv: [String], timeout: Double = 15) ->
        (code: Int32, out: String, err: String, timedOut: Bool) {
        let r = runCmd(argv, timeout: timeout)
        log.add(argv, exit: r.code, timedOut: r.timedOut)
        return r
    }

    /// Run all gates. Returns ordered gate list; first failing required gate
    /// determines `primaryBlocker`.
    func run() -> (gates: [GateResult], blocker: GateResult?) {
        var gates = [GateResult]()

        // G1 platform — this binary only builds on macOS, but record anyway
        #if os(macOS)
        gates.append(GateResult(name: "platform_macos", pass: true, required: true,
                                detail: "macOS \(ProcessInfo.processInfo.operatingSystemVersionString)"))
        #else
        gates.append(GateResult(name: "platform_macos", pass: false, required: true,
                                detail: "not macOS"))
        #endif

        // G2 provider bundle exists
        var isDir: ObjCBool = false
        let exists = FileManager.default.fileExists(atPath: appexPath, isDirectory: &isDir)
        let execPath = appexPath + "/Contents/MacOS/BenchTunnel"
        let execExists = FileManager.default.fileExists(atPath: execPath)
        gates.append(GateResult(
            name: "provider_bundle_present", pass: exists && execExists, required: true,
            detail: exists ? (execExists ? "bundle+exec found" : "exec missing: \(execPath)")
                           : "appex missing: \(appexPath)"))

        // G3 provider binary is a macOS Mach-O (reject iOS platform binaries)
        if exists && execExists {
            let r = cmd(["/usr/bin/otool", "-l", execPath])
            let platformOK = r.out.contains("LC_BUILD_VERSION") &&
                (r.out.contains("platform 1") || r.out.contains("platform 6"))  // macOS or macCatalyst? 1=macOS
            let isIOS = r.out.contains("platform 2")
            gates.append(GateResult(
                name: "provider_platform_macos",
                pass: platformOK && !isIOS, required: true,
                detail: isIOS ? "binary platform=iOS — cannot run as macOS provider"
                              : (platformOK ? "platform=macOS" : "no LC_BUILD_VERSION (toolchain too old?)"),
                command: ["/usr/bin/otool", "-l", execPath], exitCode: r.code))
        } else {
            gates.append(GateResult(name: "provider_platform_macos", pass: false,
                                    required: true, detail: "skipped: bundle absent"))
        }

        // G4 code signature + entitlements embedded
        if execExists {
            let r = cmd(["/usr/bin/codesign", "-d", "--entitlements", ":-", execPath])
            let hasNE = r.out.contains("packet-tunnel-provider") ||
                        r.out.contains("networkextension")
            gates.append(GateResult(
                name: "provider_ne_entitlement", pass: r.code == 0 && hasNE,
                required: true,
                detail: r.code != 0 ? "codesign -d failed: \(r.err.trimmingCharacters(in: .whitespacesAndNewlines))"
                                    : (hasNE ? "packet-tunnel-provider entitlement present"
                                             : "signed but NE entitlement absent"),
                command: ["/usr/bin/codesign", "-d", "--entitlements", ":-", execPath],
                exitCode: r.code))

            let v = cmd(["/usr/bin/codesign", "-v", "--strict", execPath])
            gates.append(GateResult(
                name: "provider_signature_valid", pass: v.code == 0, required: true,
                detail: v.code == 0 ? "signature verifies"
                                    : v.err.trimmingCharacters(in: .whitespacesAndNewlines),
                command: ["/usr/bin/codesign", "-v", "--strict", execPath], exitCode: v.code))

            // G5 provisioning profile — restricted entitlements need one on macOS
            let prof = appexPath + "/Contents/embedded.provisionprofile"
            let hasProf = FileManager.default.fileExists(atPath: prof)
            var profDetail = hasProf ? "embedded.provisionprofile present"
                                     : "no embedded.provisionprofile — restricted NE entitlements require one on stock AMFI"
            if !hasProf {
                // check amfi_get_out_of_my_way boot-arg (developer override)
                let nv = cmd(["/usr/sbin/nvram", "-p"])
                let hasFlag = nv.out.contains("amfi_get_out_of_my_way=1")
                if hasFlag {
                    profDetail = "no profile but amfi_get_out_of_my_way=1 boot-arg set (dev override)"
                }
                gates.append(GateResult(
                    name: "provider_provisioning", pass: hasProf || hasFlag, required: true,
                    detail: profDetail,
                    command: ["/usr/sbin/nvram", "-p"], exitCode: nv.code))
            } else {
                gates.append(GateResult(name: "provider_provisioning", pass: true,
                                        required: true, detail: profDetail))
            }
        } else {
            for n in ["provider_ne_entitlement", "provider_signature_valid", "provider_provisioning"] {
                gates.append(GateResult(name: n, pass: false, required: true,
                                        detail: "skipped: bundle absent"))
            }
        }

        // G6 Info.plist declares NEPacketTunnelProvider with matching bundle id
        let infoPlist = appexPath + "/Contents/Info.plist"
        if let info = readPlist(infoPlist) {
            let pt = (info["NSExtension"] as? [String: Any])?["NSExtensionPointIdentifier"] as? String
            let bid = info["CFBundleIdentifier"] as? String
            gates.append(GateResult(
                name: "provider_extension_point",
                pass: pt == "com.apple.networkextension.packet-tunnel" && bid == expectedBundleId,
                required: true,
                detail: "point=\(pt ?? "nil") id=\(bid ?? "nil") expected=\(expectedBundleId)"))
        } else {
            gates.append(GateResult(name: "provider_extension_point", pass: false,
                                    required: true, detail: "cannot read \(infoPlist)"))
        }

        // G7 controller NE entitlement — saveToPreferences needs allow-vpn.
        // This is decided empirically at runtime by NEController.prepareManager;
        // here we only record whether *this* binary carries the entitlement.
        let selfPath = ProcessInfo.processInfo.arguments[0]
        let sr = cmd(["/usr/bin/codesign", "-d", "--entitlements", ":-", selfPath])
        let selfVPN = sr.out.contains("allow-vpn")
        gates.append(GateResult(
            name: "agent_vpn_entitlement", pass: sr.code == 0 && selfVPN,
            required: false,                     // save attempt is the real gate
            detail: selfVPN ? "allow-vpn entitlement embedded in agent"
                            : "agent lacks allow-vpn — saveToPreferences will be denied without a provisioning profile",
            command: ["/usr/bin/codesign", "-d", "--entitlements", ":-", selfPath],
            exitCode: sr.code))

        let blocker = gates.first { $0.required && !$0.pass }
        return (gates: gates, blocker: blocker)
    }

    private func readPlist(_ path: String) -> [String: Any]? {
        guard let d = FileManager.default.contents(atPath: path) else { return nil }
        return try? PropertyListSerialization.propertyList(from: d, format: nil) as? [String: Any]
    }
}
