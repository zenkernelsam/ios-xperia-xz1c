import Foundation
import NetworkExtension

let providerBundleId = "com.bench.shadowagent.BenchTunnel"
var manager: NETunnelProviderManager?
var stage = 0

func statusName(_ s: NEVPNStatus) -> String {
    switch s {
    case .invalid: return "invalid"
    case .disconnected: return "disconnected"
    case .connecting: return "connecting"
    case .connected: return "connected"
    case .reasserting: return "reasserting"
    case .disconnecting: return "disconnecting"
    @unknown default: return "unknown"
    }
}

func log(_ m: String) { FileHandle.standardError.write((m + "\n").data(using: .utf8)!) }

// safety exit after 120s
DispatchQueue.global().async { Thread.sleep(forTimeInterval: 120); log("TIMEOUT_EXIT"); exit(3) }

// poll status on a timer, runloop-driven
var pollTimer: Timer?
func startPolling() {
    pollTimer = Timer.scheduledTimer(withTimeInterval: 0.25, repeats: true) { _ in
        guard let c = manager?.connection else { return }
        log("poll status=\(statusName(c.status))")
        if c.status == .connected {
            pollTimer?.invalidate()
            let session = c as! NETunnelProviderSession
            do {
                try session.sendProviderMessage(Data("ping".utf8)) { resp in
                    log("providerMessage resp: \(resp.flatMap { String(data: $0, encoding: .utf8) } ?? "nil")")
                    stopNow()
                }
            } catch {
                log("sendProviderMessage error: \(error)")
                stopNow()
            }
        } else if c.status == .disconnected || c.status == .invalid {
            // may have failed
        }
    }
}
func stopNow() {
    pollTimer?.invalidate()
    manager?.connection.stopVPNTunnel()
    log("stopVPNTunnel called")
    Timer.scheduledTimer(withTimeInterval: 1.0, repeats: false) { _ in
        log("final status: \(manager.map { statusName($0.connection.status) } ?? "nil")")
        exit(0)
    }
}

log("loadAllFromPreferences...")
NETunnelProviderManager.loadAllFromPreferences { mgrs, err in
    log("loadAll cb: managers=\(mgrs?.count ?? -1) err=\(String(describing: err))")
    let mgr = mgrs?.first(where: { $0.localizedDescription == "SpikeBench" }) ?? NETunnelProviderManager()
    manager = mgr
    mgr.localizedDescription = "SpikeBench"
    let proto = NETunnelProviderProtocol()
    proto.providerBundleIdentifier = providerBundleId
    proto.serverAddress = "192.0.2.1"
    proto.providerConfiguration = ["bench": NSNumber(value: true)]
    mgr.protocolConfiguration = proto
    mgr.isEnabled = true
    log("saveToPreferences...")
    mgr.saveToPreferences { e in
        log("saveToPreferences cb err=\(String(describing: e))")
        if e != nil { exit(2) }
        mgr.loadFromPreferences { e2 in
            log("loadFromPreferences cb err=\(String(describing: e2))")
            if e2 != nil { exit(2) }
            do {
                try mgr.connection.startVPNTunnel()
                log("startVPNTunnel: ok")
            } catch {
                log("startVPNTunnel error: \(error)")
                exit(2)
            }
        }
    }
}
startPolling()
RunLoop.main.run()
