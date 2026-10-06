import Foundation

// MARK: - Probes — the actual per-attempt traffic. Two transports:
//   .tunnel: plain POSIX sockets to virtual IPs routed via utun (native packet tunnel)
//   .socks:  SOCKS5 CONNECT through a running core process
// Same payload, same timing points, same counters either way.

enum ProbeTransport {
    case tunnel          // connect() to 203.0.113.x — kernel routes via utun
    case socks(port: UInt16)
}

struct ProbeResult {
    var ok = false
    var errorClass: String?
    var connectMs: Double?
    var ttfbMs: Double?
    var durationMs: Double?
    var bytes: UInt64 = 0
    var httpStatus: Int?
    var socksReply: Int?
    var socksMethod: Int?
    var routeInterface: String?        // set by caller for tunnel probes
}

private func tcpConnectFd(host: String, port: UInt16, timeout: Double) -> Int32? {
    let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
    guard s >= 0 else { return nil }
    var one: Int32 = 1
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, socklen_t(MemoryLayout<Int32>.size))
    fcntl(s, F_SETFL, O_NONBLOCK)
    var sa = sockaddr_in()
    sa.sin_family = sa_family_t(AF_INET)
    sa.sin_port = port.bigEndian
    sa.sin_addr.s_addr = v4(host).bigEndian
    let rc = withUnsafePointer(to: &sa) {
        $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
            Darwin.connect(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
        }
    }
    if rc != 0 {
        if errno != EINPROGRESS { close(s); return nil }
        var p = pollfd(fd: s, events: Int16(POLLOUT), revents: 0)
        if poll(&p, 1, Int32(timeout * 1000)) <= 0 { close(s); return nil }
        var e: Int32 = 0; var el = socklen_t(4)
        getsockopt(s, SOL_SOCKET, SO_ERROR, &e, &el)
        if e != 0 { close(s); return nil }
    }
    fcntl(s, F_SETFL, 0)
    var tv = timeval(tv_sec: Int(timeout), tv_usec: 0)
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
    return s
}

private func fdSend(_ fd: Int32, _ d: Data) -> Bool {
    d.withUnsafeBytes { ptr in
        var off = 0
        while off < d.count {
            let n = Darwin.send(fd, ptr.baseAddress! + off, d.count - off, 0)
            if n <= 0 { return false }
            off += n
        }
        return true
    }
}

private func fdRecv(_ fd: Int32, _ cap: Int) -> Data? {
    var buf = [UInt8](repeating: 0, count: cap)
    let n = recv(fd, &buf, buf.count, 0)
    return n > 0 ? Data(buf[..<n]) : nil
}

/// HTTP GET probe. Origin response must carry the expected body to pass.
func probeHTTP(transport: ProbeTransport, host: String, port: UInt16,
               path: String, cellToken: String, expectedBody: String?,
               timeout: Double = 15) -> ProbeResult {
    var r = ProbeResult()
    let t0 = Date()
    var fd: Int32 = -1
    var sc: SocksClient?                    // must outlive fd use
    defer {                                 // single owner: close sc's fd OR raw fd
        if let sc = sc { sc.close() } else if fd >= 0 { Darwin.close(fd) }
    }
    switch transport {
    case .tunnel:
        guard let f = tcpConnectFd(host: host, port: port, timeout: timeout) else {
            r.errorClass = "connect_failed"; return r
        }
        fd = f
    case .socks(let sport):
        let c = SocksClient(port: sport)
        let gr = c.connect(timeout: timeout)
        guard gr.ok else { r.errorClass = gr.errorClass ?? "socks_greeting"; return r }
        let cr = c.requestConnect(dstHost: host, dstPort: port)
        r.socksReply = cr.replyCode; r.socksMethod = gr.method
        guard cr.ok else { r.errorClass = cr.errorClass ?? "socks_connect"; return r }
        sc = c
        fd = c.sock
    }
    r.connectMs = Date().timeIntervalSince(t0) * 1000

    let req = "GET \(path) HTTP/1.1\r\nHost: \(host)\r\n" +
              "X-Bench-Cell: \(cellToken)\r\nConnection: close\r\n\r\n"
    guard fdSend(fd, Data(req.utf8)) else {
        r.errorClass = "send_failed"; return r
    }
    var body = Data(); var firstByte = false
    let deadline = Date().addingTimeInterval(timeout)
    while Date() < deadline {
        var p = pollfd(fd: fd, events: Int16(POLLIN), revents: 0)
        if poll(&p, 1, 500) <= 0 {
            if errno == EINTR { continue }
            if Date() > deadline { break }
            continue
        }
        guard let chunk = fdRecv(fd, 65536) else {
            if errno == EINTR { continue }
            break                       // EOF
        }
        if !firstByte { r.ttfbMs = Date().timeIntervalSince(t0) * 1000; firstByte = true }
        body.append(chunk)
    }
    r.durationMs = Date().timeIntervalSince(t0) * 1000
    r.bytes = UInt64(body.count)
    // minimal status-line parse
    if let lineEnd = body.firstIndex(of: 0x0A) {
        let line = String(decoding: body[..<lineEnd], as: UTF8.self)
        let parts = line.split(separator: " ")
        if parts.count >= 2, let st = Int(parts[1]) { r.httpStatus = st }
    }
    if r.httpStatus != 200 {
        r.errorClass = "http_status_\(r.httpStatus ?? -1)"; return r
    }
    if let exp = expectedBody, !body.contains(Data(exp.utf8)) {
        r.errorClass = "body_mismatch"; return r
    }
    r.ok = true
    return r
}

/// TCP echo probe: send N bytes, require byte-identical echo back.
func probeTCPEcho(transport: ProbeTransport, host: String, port: UInt16,
                  payload: Data, timeout: Double = 15) -> ProbeResult {
    var r = ProbeResult()
    let t0 = Date()
    var fd: Int32 = -1
    var sc: SocksClient?
    defer {
        if let sc = sc { sc.close() } else if fd >= 0 { Darwin.close(fd) }
    }
    switch transport {
    case .tunnel:
        guard let f = tcpConnectFd(host: host, port: port, timeout: timeout) else {
            r.errorClass = "connect_failed"; return r
        }
        fd = f
    case .socks(let sport):
        let c = SocksClient(port: sport)
        guard c.connect(timeout: timeout).ok else { r.errorClass = "socks_greeting"; return r }
        let cr = c.requestConnect(dstHost: host, dstPort: port)
        r.socksReply = cr.replyCode
        guard cr.ok else { r.errorClass = cr.errorClass ?? "socks_connect"; return r }
        sc = c
        fd = c.sock
    }
    r.connectMs = Date().timeIntervalSince(t0) * 1000
    guard fdSend(fd, payload) else { r.errorClass = "send_failed"; return r }
    var echoed = Data()
    let deadline = Date().addingTimeInterval(timeout)
    while echoed.count < payload.count && Date() < deadline {
        var p = pollfd(fd: fd, events: Int16(POLLIN), revents: 0)
        if poll(&p, 1, 500) <= 0 { continue }
        guard let c = fdRecv(fd, payload.count - echoed.count) else { break }
        if !echoed.isEmpty || !c.isEmpty {
            if r.ttfbMs == nil { r.ttfbMs = Date().timeIntervalSince(t0) * 1000 }
            echoed.append(c)
        }
    }
    r.durationMs = Date().timeIntervalSince(t0) * 1000
    r.bytes = UInt64(echoed.count)
    guard echoed == payload else {
        r.errorClass = "echo_mismatch(\(echoed.count)/\(payload.count))"; return r
    }
    r.ok = true
    return r
}

/// UDP echo probe. Tunnel path: plain UDP socket. SOCKS path: UDP ASSOCIATE —
/// marked unsupported cleanly when the core refuses cmd=3.
func probeUDPEcho(transport: ProbeTransport, host: String, port: UInt16,
                  payload: Data, timeout: Double = 10) -> ProbeResult {
    var r = ProbeResult()
    let t0 = Date()
    switch transport {
    case .tunnel:
        let s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)
        guard s >= 0 else { r.errorClass = "socket"; return r }
        defer { close(s) }
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_port = port.bigEndian
        sa.sin_addr.s_addr = v4(host).bigEndian
        let rc = withUnsafePointer(to: &sa) {
            $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.connect(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        guard rc == 0 else { r.errorClass = "connect_failed"; return r }
        payload.withUnsafeBytes { _ = Darwin.send(s, $0.baseAddress, payload.count, 0) }
        var buf = [UInt8](repeating: 0, count: 65535)
        var p = pollfd(fd: s, events: Int16(POLLIN), revents: 0)
        if poll(&p, 1, Int32(timeout * 1000)) <= 0 {
            r.errorClass = "echo_timeout"; return r
        }
        let n = recv(s, &buf, buf.count, 0)
        r.durationMs = Date().timeIntervalSince(t0) * 1000
        guard n > 0, Data(buf[..<n]) == payload else {
            r.errorClass = "echo_mismatch"; return r
        }
        r.bytes = UInt64(n); r.ok = true
        return r
    case .socks(let sport):
        // UDP ASSOCIATE via the control connection; send encapsulated datagram.
        // The association dies with the TCP connection — keep `sc` alive.
        let sc = SocksClient(port: sport)
        defer { sc.close() }
        guard sc.connect(timeout: timeout).ok else { r.errorClass = "socks_greeting"; return r }
        let ur = sc.udpAssociate()
        r.socksReply = ur.replyCode
        guard ur.ok, let bound = ur.boundAddr else {
            r.errorClass = ur.errorClass ?? "udp_associate_failed"; return r
        }
        let parts = bound.split(separator: ":")
        guard let bp = UInt16(parts.last ?? "") else {
            r.errorClass = "bad_bound_addr"; return r
        }
        let bhost = String(parts.dropLast().joined(separator: ":"))
        let us = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)
        guard us >= 0 else { r.errorClass = "socket"; return r }
        defer { close(us) }
        // RFC 1928 UDP request: RSV(2) FRAG ATYP DST.ADDR DST.PORT DATA
        var dg = Data([0, 0, 0, 1])
        var ip = v4(host).bigEndian
        withUnsafeBytes(of: &ip) { dg.append(contentsOf: $0) }
        dg.append(UInt8(port >> 8)); dg.append(UInt8(port & 0xff))
        dg.append(payload)
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_port = bp.bigEndian
        sa.sin_addr.s_addr = v4(bhost).bigEndian
        let sent = withUnsafePointer(to: &sa) { sp in
            sp.withMemoryRebound(to: sockaddr.self, capacity: 1) { sap in
                dg.withUnsafeBytes { ptr in
                    sendto(us, ptr.baseAddress, dg.count, 0, sap,
                           socklen_t(MemoryLayout<sockaddr_in>.size))
                }
            }
        }
        guard sent > 0 else { r.errorClass = "send_failed"; return r }
        var buf = [UInt8](repeating: 0, count: 65535)
        var p = pollfd(fd: us, events: Int16(POLLIN), revents: 0)
        if poll(&p, 1, Int32(timeout * 1000)) <= 0 {
            r.errorClass = "echo_timeout"; return r
        }
        let n = recv(us, &buf, buf.count, 0)
        r.durationMs = Date().timeIntervalSince(t0) * 1000
        // strip 10-byte socks udp header
        guard n > 10, Data(buf[10..<n]) == payload else {
            r.errorClass = "echo_mismatch"; return r
        }
        r.bytes = UInt64(n - 10); r.ok = true
        return r
    }
}
