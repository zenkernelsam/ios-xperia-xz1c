import Foundation
import CryptoKit

// MARK: - time, hashing, redaction helpers

func utcNow() -> String {
    let f = ISO8601DateFormatter()
    f.formatOptions = [.withInternetDateTime, .withFractionalSeconds]
    return f.string(from: Date())
}

func sha256Hex(_ d: Data) -> String {
    SHA256.hash(data: d).map { String(format: "%02x", $0) }.joined()
}

func sha256Hex(_ s: String) -> String { sha256Hex(Data(s.utf8)) }

func sha256File(_ url: URL) -> String? {
    guard let d = try? Data(contentsOf: url) else { return nil }
    return sha256Hex(d)
}

/// Secrets/敏感值 redaction — same spirit as clientbench.secrets.Redactor.
final class Redactor {
    private var literals = Set<String>()
    func register(_ s: String) { if !s.isEmpty { literals.insert(s) } }
    func redact(_ text: String) -> String {
        var t = text
        for lit in literals where !lit.isEmpty {
            t = t.replacingOccurrences(of: lit, with: "***")
        }
        return t
    }
    func redactObj(_ any: Any) -> Any {
        switch any {
        case let s as String: return redact(s)
        case let a as [Any]: return a.map { redactObj($0) }
        case let d as [String: Any]:
            var out = [String: Any]()
            for (k, v) in d { out[k] = redactObj(v) }
            return out
        default: return any
        }
    }
}

// MARK: - JSON helpers

func jsonData(_ obj: Any) -> Data {
    if let d = try? JSONSerialization.data(withJSONObject: obj, options: [.sortedKeys]) {
        return d
    }
    return Data("{}".utf8)
}

func jsonString(_ obj: Any) -> String {
    String(data: jsonData(obj), encoding: .utf8) ?? "{}"
}

func readJSONFile(_ path: String) -> Any? {
    guard let d = FileManager.default.contents(atPath: path) else { return nil }
    return try? JSONSerialization.jsonObject(with: d)
}

func writeText(_ path: String, _ text: String) {
    FileManager.default.createFile(atPath: path, contents: Data(text.utf8))
}

func runCmd(_ argv: [String], timeout: Double = 10) -> (code: Int32, out: String, err: String, timedOut: Bool) {
    let p = Process()
    p.executableURL = URL(fileURLWithPath: argv[0])
    p.arguments = Array(argv.dropFirst())
    let op = Pipe(), ep = Pipe()
    p.standardOutput = op; p.standardError = ep
    let sem = DispatchSemaphore(value: 0)
    var timedOut = false
    DispatchQueue.global().async {
        Thread.sleep(forTimeInterval: timeout)
        if p.isRunning { timedOut = true; p.terminate() }
        sem.signal()
    }
    do { try p.run() } catch { return (-1, "", "\(error)", false) }
    p.waitUntilExit()
    _ = sem.wait(timeout: .now() + 2)
    let out = String(data: op.fileHandleForReading.readDataToEndOfFile(), encoding: .utf8) ?? ""
    let err = String(data: ep.fileHandleForReading.readDataToEndOfFile(), encoding: .utf8) ?? ""
    return (p.terminationStatus, out, err, timedOut)
}

func hostname() -> String { ProcessInfo.processInfo.hostName }

func machineInfo() -> [String: Any] {
    var mem: UInt64 = 0
    var sz = MemoryLayout<UInt64>.size
    sysctlbyname("hw.memsize", &mem, &sz, nil, 0)
    var ncpu: Int32 = 0
    sz = MemoryLayout<Int32>.size
    sysctlbyname("hw.ncpu", &ncpu, &sz, nil, 0)
    var brand = [CChar](repeating: 0, count: 128)
    var bsz = brand.count
    sysctlbyname("machdep.cpu.brand_string", &brand, &bsz, nil, 0)
    let osv = ProcessInfo.processInfo.operatingSystemVersion
    var la = [Double](repeating: 0, count: 3)
    getloadavg(&la, 3)
    return [
        "os": "macOS",
        "os_version": "\(osv.majorVersion).\(osv.minorVersion).\(osv.patchVersion)",
        "machine": "arm64",
        "cpu": String(cString: brand),
        "cpu_cores": ncpu,
        "ram_bytes": mem,
        "load_1m": la[0],
        "load_5m": la[1],
        "load_15m": la[2],
        "hostname": hostname(),
    ]
}

/// Record every shell command we run, with its true exit code — the artifact
/// keeps the command log so cells can cite real evidence.
final class CommandLog {
    struct Entry: Codable { var ts: String; var argv: [String]; var exit: Int32; var timed_out: Bool }
    private(set) var entries = [Entry]()
    func add(_ argv: [String], exit: Int32, timedOut: Bool) {
        entries.append(Entry(ts: utcNow(), argv: argv, exit: exit, timed_out: timedOut))
    }
}
