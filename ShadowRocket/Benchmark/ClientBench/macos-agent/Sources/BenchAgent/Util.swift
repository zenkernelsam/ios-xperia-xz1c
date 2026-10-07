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
    do { try p.run() } catch { return (-1, "", "\(error)", false) }
    let deadline = Date().addingTimeInterval(timeout)
    var timedOut = false
    while p.isRunning {
        if Date() >= deadline { timedOut = true; p.terminate(); break }
        usleep(5_000)
    }
    p.waitUntilExit()
    let out = String(data: op.fileHandleForReading.readDataToEndOfFile(), encoding: .utf8) ?? ""
    let err = String(data: ep.fileHandleForReading.readDataToEndOfFile(), encoding: .utf8) ?? ""
    return (p.terminationStatus, out, err, timedOut)
}

func hostname() -> String { ProcessInfo.processInfo.hostName }

/// Walk up from cwd until a dir containing `Benchmark/Archive/ptcall/pttool`
/// (the repo marker) is found; falls back to cwd.
func findRepoRoot() -> String {
    var dir = FileManager.default.currentDirectoryPath
    for _ in 0..<8 {
        if FileManager.default.fileExists(
            atPath: dir + "/Benchmark/Archive/ptcall/pttool") { return dir }
        let parent = (dir as NSString).deletingLastPathComponent
        if parent == dir { break }
        dir = parent
    }
    return FileManager.default.currentDirectoryPath
}

/// TCP connect probe — returns the open fd on success, nil otherwise.
/// Caller closes the fd (or hands it to SocksClient).
func tryDial(_ host: String, _ port: UInt16, timeout: Double = 2) -> Int32? {
    let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
    guard s >= 0 else { return nil }
    var sa = sockaddr_in()
    sa.sin_family = sa_family_t(AF_INET)
    sa.sin_port = port.bigEndian
    var a = in_addr(); inet_pton(AF_INET, host, &a)
    sa.sin_addr = a
    let rc = withUnsafePointer(to: &sa) {
        $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
            Darwin.connect(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
        }
    }
    return rc == 0 ? s : nil
}

/// Connect to a loopback TCP endpoint, read until close, parse JSON.
func tcpJSON(_ host: String, _ port: UInt16, timeout: Double = 3) -> Any? {
    let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
    guard s >= 0 else { return nil }
    defer { close(s) }
    var sa = sockaddr_in()
    sa.sin_family = sa_family_t(AF_INET)
    sa.sin_port = port.bigEndian
    var a = in_addr(); inet_pton(AF_INET, host, &a)
    sa.sin_addr = a
    let rc = withUnsafePointer(to: &sa) {
        $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
            Darwin.connect(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
        }
    }
    guard rc == 0 else { return nil }
    var tv = timeval(tv_sec: Int(timeout), tv_usec: 0)
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
    var all = Data()
    var buf = [UInt8](repeating: 0, count: 8192)
    while true {
        let n = recv(s, &buf, buf.count, 0)
        if n <= 0 { break }
        all.append(contentsOf: buf[..<n])
    }
    return try? JSONSerialization.jsonObject(with: all)
}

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
