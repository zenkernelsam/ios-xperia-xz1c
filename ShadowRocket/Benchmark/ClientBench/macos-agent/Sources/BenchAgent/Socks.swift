import Foundation

// MARK: - Minimal SOCKS5 client (RFC 1928) for probing cores.
// Honest reporting: every failure maps to a real reply code / errno.

struct SocksResult {
    var ok = false
    var errorClass: String?          // connect_timeout, socks_reply_error, socks_command_unsupported, io_error...
    var replyCode: Int?              // RFC1928 reply field
    var method: Int?                 // negotiated auth method
    var connectMs: Double?
    var boundAddr: String?
}

final class SocksClient {
    let host: String; let port: UInt16
    let user: String?; let pass: String?
    var sock: Int32 = -1

    init(host: String = "127.0.0.1", port: UInt16, user: String? = nil, pass: String? = nil) {
        self.host = host; self.port = port; self.user = user; self.pass = pass
    }

    deinit { if sock >= 0 { Darwin.close(sock) } }

    func connect(timeout: Double = 10) -> SocksResult {
        var r = SocksResult()
        let t0 = Date()
        let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
        guard s >= 0 else { r.errorClass = "socket"; return r }
        sock = s
        var one: Int32 = 1
        setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, 4)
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
        if rc != 0 && errno != EINPROGRESS {
            r.errorClass = "connect_error"; return r
        }
        if rc != 0 {
            var p = pollfd(fd: s, events: Int16(POLLOUT), revents: 0)
            let pr = poll(&p, 1, Int32(timeout * 1000))
            if pr == 0 { r.errorClass = "connect_timeout"; return r }
            if pr < 0 { r.errorClass = "connect_error"; return r }
            var e: Int32 = 0; var el = socklen_t(4)
            getsockopt(s, SOL_SOCKET, SO_ERROR, &e, &el)
            if e != 0 { r.errorClass = "connect_refused"; return r }
        }
        r.connectMs = Date().timeIntervalSince(t0) * 1000
        _ = fcntl(s, F_SETFL, 0)
        var tv = timeval(tv_sec: Int(timeout), tv_usec: 0)
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))

        // greeting: no-auth offered; user/pass offered when creds given
        var methods: [UInt8] = [0]
        if user != nil { methods.append(2) }
        var greeting = Data([5, UInt8(methods.count)]) ; greeting.append(contentsOf: methods)
        guard sendAll(greeting) else { r.errorClass = "io_error"; return r }
        guard let sel = recvExact(2) else { r.errorClass = "greeting_failed"; return r }
        guard sel[0] == 5 else { r.errorClass = "bad_version"; return r }
        r.method = Int(sel[1])
        if sel[1] == 0xFF { r.errorClass = "no_acceptable_method"; return r }
        if sel[1] == 2 {
            var auth = Data([1, UInt8((user ?? "").count)])
            auth.append(contentsOf: (user ?? "").utf8)
            auth.append(UInt8((pass ?? "").count))
            auth.append(contentsOf: (pass ?? "").utf8)
            guard sendAll(auth), let ar = recvExact(2), ar[0] == 1, ar[1] == 0 else {
                r.errorClass = "auth_failed"; return r
            }
        }
        r.ok = true
        return r
    }

    /// CONNECT to a literal IPv4 host:port through the proxy.
    func requestConnect(dstHost: String, dstPort: UInt16) -> SocksResult {
        var r = SocksResult()
        var req = Data([5, 1, 0])       // ver, cmd=connect, rsv
        if let ip = parseIPv4(dstHost) {
            req.append(1); var b = ip     // already in_addr network order — raw bytes
            withUnsafeBytes(of: &b) { req.append(contentsOf: $0) }
        } else {
            req.append(3); req.append(UInt8(dstHost.utf8.count))
            req.append(contentsOf: dstHost.utf8)
        }
        req.append(UInt8(dstPort >> 8)); req.append(UInt8(dstPort & 0xff))
        guard sendAll(req) else { r.errorClass = "io_error"; return r }
        guard let head = recvExact(4) else { r.errorClass = "reply_timeout"; return r }
        guard head[0] == 5 else { r.errorClass = "bad_version"; return r }
        r.replyCode = Int(head[1])
        // consume bound addr
        let atyp = head[3]
        let alen: Int = atyp == 1 ? 4 : atyp == 4 ? 16 : 0
        if atyp == 3, let l = recvExact(1) { _ = recvExact(Int(l[0])) }
        else { _ = recvExact(alen) }
        _ = recvExact(2)
        if head[1] == 0 {
            r.ok = true
        } else {
            r.errorClass = head[1] == 7 ? "socks_command_not_supported" : "socks_reply_error"
        }
        return r
    }

    func udpAssociate() -> SocksResult {
        var r = SocksResult()
        let req = Data([5, 3, 0, 1, 0, 0, 0, 0, 0, 0])
        guard sendAll(req) else { r.errorClass = "io_error"; return r }
        guard let head = recvExact(4) else { r.errorClass = "reply_timeout"; return r }
        r.replyCode = Int(head[1])
        if head[1] == 7 { r.errorClass = "socks_command_not_supported"; return r }
        if head[1] != 0 { r.errorClass = "socks_reply_error"; return r }
        // bound addr
        let atyp = head[3]
        if atyp == 1, let a = recvExact(4), let p = recvExact(2) {
            r.boundAddr = "\(a[0]).\(a[1]).\(a[2]).\(a[3]):\(Int(p[0])<<8|Int(p[1]))"
            r.ok = true
        }
        return r
    }

    func sendAll(_ d: Data) -> Bool {
        d.withUnsafeBytes { ptr in
            var off = 0
            while off < d.count {
                let n = Darwin.send(sock, ptr.baseAddress! + off, d.count - off, 0)
                if n <= 0 { return false }
                off += n
            }
            return true
        }
    }

    func recvExact(_ n: Int, timeout: Double = 10) -> Data? {
        var out = Data()
        let deadline = Date().addingTimeInterval(timeout)
        while out.count < n {
            var buf = [UInt8](repeating: 0, count: n - out.count)
            let r = recv(sock, &buf, buf.count, 0)
            if r <= 0 {
                if errno == EINTR { continue }
                if Date() > deadline { return nil }
                if errno == EAGAIN || errno == EWOULDBLOCK { usleep(1000); continue }
                return nil
            }
            out.append(contentsOf: buf[..<r])
        }
        return out
    }

    func close() { if sock >= 0 { Darwin.close(sock); sock = -1 } }
}

private func parseIPv4(_ s: String) -> UInt32? {
    var a = in_addr()
    return inet_pton(AF_INET, s, &a) == 1 ? a.s_addr : nil
}
