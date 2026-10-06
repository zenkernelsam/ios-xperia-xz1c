import Foundation

// benchrelay — root userspace terminator for the native_utun measurement
// class. Owns a kernel utun channel (com.apple.net.utun_control, no NE),
// frames packets with the 4-byte AF header, and terminates TCP/UDP/ICMP
// into mapped loopback endpoints via PacketRelay — the same engine the
// BenchTunnel NE appex runs. Serves RelayStats JSON on 127.0.0.1:<statsPort>.
//
// argv: [--map <mapfile.json>] [--stats-port <port>]
// stdout (one line, agent reads it): UTUN_READY <ifname>

func loadMap(_ path: String) -> [String: [String: String]] {
    guard let d = FileManager.default.contents(atPath: path),
          let o = try? JSONSerialization.jsonObject(with: d) as? [String: [String: String]]
    else { return [:] }
    return o
}

var statsPort: UInt16 = 18090
var mapPath = ""
var it = CommandLine.arguments.dropFirst().makeIterator()
while let a = it.next() {
    switch a {
    case "--map": mapPath = it.next() ?? ""
    case "--stats-port": statsPort = UInt16(it.next() ?? "") ?? statsPort
    default: break
    }
}

var ifname = [CChar](repeating: 0, count: 64)
let utunFd = cb_utun_open(&ifname, 64)
guard utunFd >= 0 else {
    FileHandle.standardError.write(Data("utun_open failed rc=\(utunFd) (needs root)\n".utf8))
    exit(2)
}
let ifName = String(cString: ifname)

let relay = PacketRelay()
let map = loadMap(mapPath)
let mapEntries = (map["tcp"]?.count ?? 0) + (map["udp"]?.count ?? 0)
guard mapEntries > 0 else {
    FileHandle.standardError.write(
        Data("relay map empty or unreadable: \(mapPath)\n".utf8))
    exit(3)
}
relay.configure(map: map)
relay.emit = { pkt in
    var framed = Data(capacity: 4 + pkt.count)
    var af = UInt32(AF_INET).bigEndian       // utun header: htonl(AF_INET)
    withUnsafeBytes(of: &af) { framed.append(contentsOf: $0) }
    framed.append(pkt)
    framed.withUnsafeBytes { ptr in
        _ = Darwin.write(utunFd, ptr.baseAddress, framed.count)
    }
}
relay.start()

// ---- stats listener: one JSON per accepted conn -------------------------
let statsFd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
var one: Int32 = 1
setsockopt(statsFd, SOL_SOCKET, SO_REUSEADDR, &one, socklen_t(MemoryLayout<Int32>.size))
var sa = sockaddr_in()
sa.sin_family = sa_family_t(AF_INET)
sa.sin_port = statsPort.bigEndian
var loop = in_addr()
inet_pton(AF_INET, "127.0.0.1", &loop)
sa.sin_addr = loop
let bound = withUnsafePointer(to: &sa) {
    $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
        Darwin.bind(statsFd, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
    }
}
if bound == 0 { _ = listen(statsFd, 8) }

DispatchQueue.global().async {
    while true {
        let c = accept(statsFd, nil, nil)
        if c < 0 { usleep(50_000); continue }
        var s = relay.snapshot()
        s.comm_ifname = ifName
        if let d = try? JSONEncoder().encode(s) {
            d.withUnsafeBytes { ptr in
                _ = Darwin.send(c, ptr.baseAddress, d.count, 0)
            }
        }
        Darwin.close(c)
    }
}

// ---- packet pump ---------------------------------------------------------
print("UTUN_READY \(ifName)")
fflush(stdout)

// clean exit on TERM: closing utunFd removes the interface + its routes.
// Dispatch signal sources require the default disposition to be ignored.
signal(SIGTERM, SIG_IGN)
signal(SIGINT, SIG_IGN)
let sigSrc = DispatchSource.makeSignalSource(signal: SIGTERM, queue: .global())
sigSrc.setEventHandler {
    FileHandle.standardError.write(Data("SIGTERM -> shutdown\n".utf8))
    exit(0)
}
sigSrc.resume()
let intSrc = DispatchSource.makeSignalSource(signal: SIGINT, queue: .global())
intSrc.setEventHandler { exit(0) }
intSrc.resume()

DispatchQueue.global().async {
    var buf = [UInt8](repeating: 0, count: 2048)
    while true {
        let n = read(utunFd, &buf, buf.count)
        if n <= 4 { usleep(1_000); continue }
        // first 4 bytes: address family (network order) — verify IPv4
        let af = UInt32(buf[0]) << 24 | UInt32(buf[1]) << 16 |
                 UInt32(buf[2]) << 8 | UInt32(buf[3])
        guard af == UInt32(AF_INET) else { continue }
        relay.handlePacketAsync(Data(buf[4..<n]))
    }
}

dispatchMain()
