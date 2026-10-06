import Foundation

// MARK: - BenchMocks — fixed endpoints for the benchmark, all on loopback:
//   HTTPOrigin  (GET/HEAD/any path; hit counter + per-request log)
//   TCPEcho     (echo server; connection + byte counters)
//   UDPEcho     (datagram echo; dgram counter)
// Counters are queryable in-process so cells can prove hits.

final class HTTPOrigin {
    let port: UInt16
    private var listenFd: Int32 = -1
    private var running = false
    private let q = DispatchQueue(label: "bench.httporigin")
    private let lock = NSLock()
    private(set) var hits = 0
    private(set) var hitLog = [[String: String]]()   // path, client token header
    private var bodies = [String: Data]()

    init(port: UInt16) { self.port = port }

    func setBody(_ path: String, _ body: String) {
        lock.lock(); bodies[path] = Data(body.utf8); lock.unlock()
    }

    func hitCount() -> Int { lock.lock(); defer { lock.unlock() }; return hits }
    func hitTokens() -> [String] {
        lock.lock(); defer { lock.unlock() }
        return hitLog.compactMap { $0["token"] }
    }

    func start() -> Bool {
        let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
        guard s >= 0 else { return false }
        var one: Int32 = 1
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, socklen_t(4))
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_port = port.bigEndian
        sa.sin_addr.s_addr = v4("127.0.0.1").bigEndian
        let r = withUnsafePointer(to: &sa) {
            $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.bind(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        guard r == 0, listen(s, 64) == 0 else { close(s); return false }
        listenFd = s
        running = true
        q.async { self.acceptLoop() }
        return true
    }

    func stop() {
        running = false
        if listenFd >= 0 { close(listenFd); listenFd = -1 }
    }

    private func acceptLoop() {
        while running {
            let c = accept(listenFd, nil, nil)
            if c < 0 { if running { usleep(10_000); continue } else { break } }
            DispatchQueue.global().async { self.serve(c) }
        }
    }

    private func serve(_ c: Int32) {
        defer { close(c) }
        var tv = timeval(tv_sec: 10, tv_usec: 0)
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
        var buf = [UInt8](repeating: 0, count: 32768)
        let n = recv(c, &buf, buf.count, 0)
        guard n > 0 else { return }
        let req = String(decoding: buf[..<n], as: UTF8.self)
        let head = req.components(separatedBy: "\r\n").first ?? ""
        let parts = head.split(separator: " ")
        guard parts.count >= 2 else { return }
        let method = String(parts[0]), path = String(parts[1])
        let token = req.components(separatedBy: "\r\n")
            .first { $0.lowercased().hasPrefix("x-bench-cell:") }
            .map { String($0.split(separator: ":").dropFirst().joined()) }
            .map { $0.trimmingCharacters(in: .whitespaces) } ?? ""
        lock.lock()
        hits += 1
        hitLog.append(["path": path, "method": method, "token": token])
        let body = bodies[path] ?? Data("ok".utf8)
        lock.unlock()
        if path == "/_hits" {
            let b = Data(jsonString(["hits": hitCount()] as [String: Any]).utf8)
            writeResponse(c, status: 200, body: b, head: method == "HEAD")
            return
        }
        writeResponse(c, status: 200, body: body, head: method == "HEAD")
    }

    private func writeResponse(_ c: Int32, status: Int, body: Data, head: Bool) {
        var resp = "HTTP/1.1 200 OK\r\nServer: bench-origin\r\nContent-Length: \(body.count)\r\nConnection: close\r\n\r\n"
        if !head { resp += String(decoding: body, as: UTF8.self) }
        resp.withCString { p in _ = Darwin.send(c, p, strlen(p), 0) }
    }
}

final class TCPEcho {
    let port: UInt16
    private var listenFd: Int32 = -1
    private var running = false
    private let q = DispatchQueue(label: "bench.tcpecho")
    private let lock = NSLock()
    private(set) var conns = 0
    private(set) var bytes = 0

    init(port: UInt16) { self.port = port }
    func counts() -> (Int, Int) { lock.lock(); defer { lock.unlock() }; return (conns, bytes) }

    func start() -> Bool {
        let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
        guard s >= 0 else { return false }
        var one: Int32 = 1
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, socklen_t(4))
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_port = port.bigEndian
        sa.sin_addr.s_addr = v4("127.0.0.1").bigEndian
        let r = withUnsafePointer(to: &sa) {
            $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.bind(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        guard r == 0, listen(s, 64) == 0 else { close(s); return false }
        listenFd = s; running = true
        q.async { self.acceptLoop() }
        return true
    }

    func stop() { running = false; if listenFd >= 0 { close(listenFd); listenFd = -1 } }

    private func acceptLoop() {
        while running {
            let c = accept(listenFd, nil, nil)
            if c < 0 { if running { usleep(10_000); continue } else { break } }
            DispatchQueue.global().async { self.serve(c) }
        }
    }

    private func serve(_ c: Int32) {
        defer { close(c) }
        lock.lock(); conns += 1; lock.unlock()
        var buf = [UInt8](repeating: 0, count: 16384)
        var tv = timeval(tv_sec: 30, tv_usec: 0)
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
        while true {
            let n = recv(c, &buf, buf.count, 0)
            if n <= 0 { break }
            var off = 0
            while off < n {
                let w = buf[off..<n].withUnsafeBytes {
                    Darwin.send(c, $0.baseAddress, $0.count, 0)
                }
                if w <= 0 { return }
                off += w
            }
            lock.lock(); bytes += n; lock.unlock()
        }
    }
}

final class UDPEcho {
    let port: UInt16
    private var fd: Int32 = -1
    private var running = false
    private var src: DispatchSourceRead?
    private let lock = NSLock()
    private(set) var dgrams = 0

    init(port: UInt16) { self.port = port }
    func count() -> Int { lock.lock(); defer { lock.unlock() }; return dgrams }

    func start() -> Bool {
        let s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)
        guard s >= 0 else { return false }
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_port = port.bigEndian
        sa.sin_addr.s_addr = v4("127.0.0.1").bigEndian
        let r = withUnsafePointer(to: &sa) {
            $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.bind(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        guard r == 0 else { close(s); return false }
        fd = s; running = true
        let d = DispatchSource.makeReadSource(fileDescriptor: s, queue: .global())
        d.setEventHandler { self.recvLoop() }
        d.resume()
        src = d
        return true
    }

    func stop() { running = false; src?.cancel(); if fd >= 0 { close(fd); fd = -1 } }

    private func recvLoop() {
        while running {
            var buf = [UInt8](repeating: 0, count: 65535)
            var from = sockaddr_in()
            var flen = socklen_t(MemoryLayout<sockaddr_in>.size)
            let n = withUnsafeMutablePointer(to: &from) {
                $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                    recvfrom(fd, &buf, buf.count, MSG_DONTWAIT, $0, &flen)
                }
            }
            if n > 0 {
                lock.lock(); dgrams += 1; lock.unlock()
                _ = withUnsafePointer(to: &from) {
                    $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                        sendto(fd, buf, n, 0, $0, flen)
                    }
                }
            } else {
                usleep(2_000)
            }
        }
    }
}
