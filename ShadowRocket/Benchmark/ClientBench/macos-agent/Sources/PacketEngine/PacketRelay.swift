import Foundation

// MARK: - PacketRelay: minimal userspace NAT/terminator for a packet-tunnel
// provider. IP packets from packetFlow (or the relaytest harness) arrive via
// handlePacket(); transport payloads are carried on real POSIX sockets to the
// configured endpoint map. Reply packets are delivered through `emit`.
//
// Honesty: this engine terminates TCP/UDP *in the provider process* — the same
// architectural class as the real Shadowrocket provider (which also terminates
// flows in-process on packetFlow), but it is a benchmark fixture, not a clone.

public struct EndpointKey: Hashable {
    let ip: UInt32        // virtual destination ip (client-facing)
    let port: UInt16
}

public struct FlowKey: Hashable {
    let srcIP: UInt32; let srcPort: UInt16
    let dstIP: UInt32; let dstPort: UInt16
    public var description: String {
        "\(v4s(srcIP)):\(srcPort)->\(v4s(dstIP)):\(dstPort)"
    }
}

public struct RelayStats: Codable {
    public var packets_in: UInt64 = 0
    public var packets_out: UInt64 = 0
    public var bytes_in: UInt64 = 0       // ip bytes from tunnel
    public var bytes_out: UInt64 = 0      // ip bytes to tunnel
    public var tcp_flows: UInt32 = 0
    public var udp_flows: UInt32 = 0
    public var tcp_syn: UInt32 = 0
    public var tcp_rst_sent: UInt32 = 0
    public var udp_dgrams: UInt32 = 0
    public var icmp_echo: UInt32 = 0
    public var started_at: String = ""
    public var pid: Int32 = 0
    public var uptime_ms: Double = 0
    public var comm_ifname: String = ""     // kernel utun iface (native_utun only)
}

final class TCPSession {
    enum State { case synReceived, established, finWait, closing, closed }
    let key: FlowKey
    var state: State = .synReceived
    var sndIss: UInt32                  // our initial seq (server side)
    var sndNxt: UInt32
    var sndUna: UInt32                  // oldest unacked seq we sent
    var rcvNxt: UInt32                  // next client seq expected
    var peerWin: UInt32 = 65535
    var clientFin = false               // client sent FIN (and got acked)
    var socketEOF = false               // endpoint closed its write side
    var finSent = false
    var mss: Int = 1400
    var sock: Int32 = -1
    var readSrc: DispatchSourceRead?
    var sendQ = [Data]()                // payload chunks not yet sent as packets
    var inFlight = [(seq: UInt32, data: Data)]()  // sent, awaiting ack
    var lastActivity = Date()
    var rtoTimer: DispatchSourceTimer?
    var connectDone = false

    init(key: FlowKey, isn: UInt32) {
        self.key = key
        sndIss = isn; sndNxt = isn &+ 1; sndUna = isn &+ 1
        rcvNxt = 0
    }
}

final class UDPSession {
    let key: FlowKey
    var sock: Int32 = -1
    var readSrc: DispatchSourceRead?
    var lastActivity = Date()
    var peerPort: UInt16 = 0            // local source port seen by endpoint
    init(key: FlowKey) { self.key = key }
}

public final class PacketRelay {
    public var emit: (Data) -> Void = { _ in }
    public var stats = RelayStats()
    private let q = DispatchQueue(label: "bench.packetrelay")
    private var tcp = [FlowKey: TCPSession]()
    private var udp = [FlowKey: UDPSession]()
    private var tcpMap = [EndpointKey: (UInt32, UInt16)]()   // vIP:vPort -> real v4:port
    private var udpMap = [EndpointKey: (UInt32, UInt16)]()
    private let startTime = Date()
    private var janitor: DispatchSourceTimer?

    public init() {
        stats.started_at = isoNow()
        stats.pid = getpid()
    }

    public func configure(map: [String: [String: String]]) {
        q.sync {
            for (k, v) in map["tcp"] ?? [:] {
                if let (ip, port) = parseAddr(k), let (tip, tport) = parseAddr(v) {
                    tcpMap[EndpointKey(ip: ip, port: port)] = (tip, tport)
                }
            }
            for (k, v) in map["udp"] ?? [:] {
                if let (ip, port) = parseAddr(k), let (tip, tport) = parseAddr(v) {
                    udpMap[EndpointKey(ip: ip, port: port)] = (tip, tport)
                }
            }
        }
    }

    public func start() {
        let t = DispatchSource.makeTimerSource(queue: q)
        t.schedule(deadline: .now() + 2, repeating: 2.0)
        t.setEventHandler { [weak self] in self?.tick() }
        t.resume()
        janitor = t
    }

    public func stop() {
        q.sync {
            janitor?.cancel()
            for (_, f) in tcp { closeSocket(f) }
            for (_, f) in udp { closeUDPSocket(f) }
            tcp.removeAll(); udp.removeAll()
        }
    }

    public func handlePacketAsync(_ data: Data) {
        q.async { self.handlePacket(data) }
    }

    public func snapshot() -> RelayStats {
        q.sync {
            var s = stats
            s.uptime_ms = Date().timeIntervalSince(startTime) * 1000
            s.tcp_flows = UInt32(tcp.count); s.udp_flows = UInt32(udp.count)
            return s
        }
    }

    // ------------------------------------------------------------------
    private func handlePacket(_ data: Data) {
        stats.packets_in &+= 1
        stats.bytes_in &+= UInt64(data.count)
        guard let ip = IPv4Packet.parse(data) else { return }
        switch ip.proto {
        case IPProto.icmp.rawValue: handleICMP(ip)
        case IPProto.tcp.rawValue: handleTCP(ip)
        case IPProto.udp.rawValue: handleUDP(ip)
        default: break
        }
    }

    private func send(_ payload: Data, proto: IPProto, src: UInt32, dst: UInt32) {
        var ip = IPv4Packet(src: src, dst: dst, proto: proto.rawValue, payload: payload)
        ip.ttl = 64
        let d = ip.serialize()
        stats.packets_out &+= 1
        stats.bytes_out &+= UInt64(d.count)
        emit(d)
    }

    // ---------------- ICMP ----------------
    private func handleICMP(_ ip: IPv4Packet) {
        let d = ip.payload
        guard d.count >= 8, d[0] == 8 else { return }     // echo request only
        var reply = Data(d)
        reply[0] = 0                                       // echo reply
        reply[2] = 0; reply[3] = 0
        let c = headerChecksum(reply)
        reply[2] = UInt8(c >> 8); reply[3] = UInt8(c & 0xff)
        stats.icmp_echo &+= 1
        send(reply, proto: .icmp, src: ip.dst, dst: ip.src)
    }

    // ---------------- UDP ----------------
    private func handleUDP(_ ip: IPv4Packet) {
        guard let u = UDPDatagram.parse(ip.payload) else { return }
        stats.udp_dgrams &+= 1
        let key = FlowKey(srcIP: ip.src, srcPort: u.sport, dstIP: ip.dst, dstPort: u.dport)
        if let f = udp[key] {
            f.lastActivity = Date()
            sendUDPToEndpoint(f, payload: u.payload)
            return
        }
        guard let target = udpMap[EndpointKey(ip: ip.dst, port: u.dport)] else { return }
        let f = UDPSession(key: key)
        let s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)
        guard s >= 0 else { return }
        f.sock = s
        var one: Int32 = 1
        setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, socklen_t(MemoryLayout<Int32>.size))
        var la = sockaddr_in()
        la.sin_family = sa_family_t(AF_INET)
        la.sin_addr.s_addr = v4("127.0.0.1").bigEndian
        la.sin_port = 0
        _ = withUnsafePointer(to: &la) { lp in
            lp.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.bind(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        var bound = sockaddr_in(); var blen = socklen_t(MemoryLayout<sockaddr_in>.size)
        _ = withUnsafeMutablePointer(to: &bound) { bp in
            bp.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                getsockname(s, $0, &blen)
            }
        }
        f.peerPort = UInt16(bigEndian: bound.sin_port)
        connectUDP(f, to: target)
        let rs = DispatchSource.makeReadSource(fileDescriptor: s, queue: q)
        rs.setEventHandler { [weak self] in self?.udpReadable(f) }
        rs.resume()
        f.readSrc = rs
        udp[key] = f
        stats.udp_flows = UInt32(udp.count)
        sendUDPToEndpoint(f, payload: u.payload)
    }

    private func connectUDP(_ f: UDPSession, to target: (UInt32, UInt16)) {
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_addr.s_addr = target.0.bigEndian
        sa.sin_port = target.1.bigEndian
        _ = withUnsafePointer(to: &sa) { sp in
            sp.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.connect(f.sock, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
    }

    private func sendUDPToEndpoint(_ f: UDPSession, payload: Data) {
        payload.withUnsafeBytes { ptr in
            _ = Darwin.send(f.sock, ptr.baseAddress, payload.count, 0)
        }
    }

    private func udpReadable(_ f: UDPSession) {
        var buf = [UInt8](repeating: 0, count: 65535)
        let n = recv(f.sock, &buf, buf.count, 0)
        if n <= 0 {
            if n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK) {
                closeUDPSocket(f); udp.removeValue(forKey: f.key)
            }
            return
        }
        f.lastActivity = Date()
        var u = UDPDatagram(sport: f.key.dstPort, dport: f.key.srcPort,
                            payload: Data(buf[..<n]))
        let d = u.serialize()
        send(d, proto: .udp, src: f.key.dstIP, dst: f.key.srcIP)
    }

    private func closeUDPSocket(_ f: UDPSession) {
        f.readSrc?.cancel()
        if f.sock >= 0 { Darwin.close(f.sock); f.sock = -1 }
    }

    // ---------------- TCP ----------------
    private func handleTCP(_ ip: IPv4Packet) {
        guard let seg = TCPSegment.parse(ip.payload) else { return }
        let key = FlowKey(srcIP: ip.src, srcPort: seg.sport, dstIP: ip.dst, dstPort: seg.dport)
        if let f = tcp[key] { tcpExisting(f, seg: seg, ip: ip); return }
        // new flow: must be SYN (no ACK)
        guard (seg.flags & TCPSegment.SYN) != 0, (seg.flags & TCPSegment.ACK) == 0 else {
            // stray data for unknown flow -> RST so the client does not hang
            if (seg.flags & TCPSegment.RST) == 0 { sendTCPReset(key: key, seg: seg) }
            return
        }
        guard tcpMap[EndpointKey(ip: ip.dst, port: seg.dport)] != nil else {
            sendTCPReset(key: key, seg: seg)
            return
        }
        stats.tcp_syn &+= 1
        let f = TCPSession(key: key, isn: UInt32.random(in: 0x1000_0000...0xF000_0000))
        f.rcvNxt = seg.seq &+ 1
        f.mss = Int(seg.mssOption ?? 1400)
        f.peerWin = UInt32(seg.window)
        tcp[key] = f
        // connect real endpoint
        let target = tcpMap[EndpointKey(ip: ip.dst, port: seg.dport)]!
        if !openEndpoint(f, target: target) {
            sendTCPReset(key: key, seg: seg)
            tcp.removeValue(forKey: key)
            return
        }
        sendSynAck(f)
    }

    private func sendTCPReset(key: FlowKey, seg: TCPSegment) {
        var r = TCPSegment()
        r.sport = seg.dport; r.dport = seg.sport
        r.seq = seg.ack
        r.ack = seg.seq &+ UInt32(max(1, seg.payload.count)) &+ ((seg.flags & TCPSegment.SYN) != 0 ? 1 : 0) &+ ((seg.flags & TCPSegment.FIN) != 0 ? 1 : 0)
        r.flags = TCPSegment.RST | TCPSegment.ACK
        r.window = 0
        stats.tcp_rst_sent &+= 1
        send(r.serialize(srcIP: key.dstIP, dstIP: key.srcIP), proto: .tcp,
             src: key.dstIP, dst: key.srcIP)
    }

    private func sendSynAck(_ f: TCPSession) {
        var s = TCPSegment()
        s.sport = f.key.dstPort; s.dport = f.key.srcPort
        s.seq = f.sndIss; s.ack = f.rcvNxt
        s.flags = TCPSegment.SYN | TCPSegment.ACK
        s.window = 65535
        s.mssOption = 1400
        send(s.serialize(srcIP: f.key.dstIP, dstIP: f.key.srcIP), proto: .tcp,
             src: f.key.dstIP, dst: f.key.srcIP)
    }

    private func openEndpoint(_ f: TCPSession, target: (UInt32, UInt16)) -> Bool {
        let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
        guard s >= 0 else { return false }
        var one: Int32 = 1
        setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, socklen_t(MemoryLayout<Int32>.size))
        fcntl(s, F_SETFL, O_NONBLOCK)
        var sa = sockaddr_in()
        sa.sin_family = sa_family_t(AF_INET)
        sa.sin_addr.s_addr = target.0.bigEndian
        sa.sin_port = target.1.bigEndian
        let rc = withUnsafePointer(to: &sa) { sp in
            sp.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                Darwin.connect(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        f.sock = s
        if rc != 0 && errno != EINPROGRESS { Darwin.close(s); f.sock = -1; return false }
        let rs = DispatchSource.makeReadSource(fileDescriptor: s, queue: q)
        rs.setEventHandler { [weak self] in self?.socketReadable(f) }
        rs.resume()
        f.readSrc = rs
        f.connectDone = true
        return true
    }

    private func closeSocket(_ f: TCPSession) {
        f.readSrc?.cancel()
        f.rtoTimer?.cancel()
        if f.sock >= 0 { Darwin.close(f.sock); f.sock = -1 }
    }

    private func tcpExisting(_ f: TCPSession, seg: TCPSegment, ip: IPv4Packet) {
        f.lastActivity = Date()
        if (seg.flags & TCPSegment.RST) != 0 {
            closeSocket(f); tcp.removeValue(forKey: f.key); return
        }
        // peer window from any ACK segment
        if (seg.flags & TCPSegment.ACK) != 0 { f.peerWin = UInt32(seg.window) }

        switch f.state {
        case .synReceived:
            // expect ACK of our SYN-ACK (ack == sndNxt)
            if (seg.flags & TCPSegment.ACK) != 0, seg.ack == f.sndNxt {
                f.state = .established
            } else if (seg.flags & TCPSegment.SYN) != 0 {
                sendSynAck(f)          // SYN retransmit
                return
            }
        case .established, .finWait, .closing:
            break
        case .closed:
            return
        }

        // ACK processing: advance sndUna, release inflight
        if (seg.flags & TCPSegment.ACK) != 0, f.state == .established || f.state == .finWait || f.state == .closing {
            if seqAfter(seg.ack, f.sndUna) || seg.ack == f.sndUna {
                f.sndUna = seg.ack
                while let first = f.inFlight.first {
                    let end = first.seq &+ UInt32(first.data.count)
                    if !seqAfter(end, seg.ack) { f.inFlight.removeFirst() } else { break }
                }
                pump(f)
            }
        }

        // inbound payload
        if !seg.payload.isEmpty {
            if seg.seq == f.rcvNxt {
                f.rcvNxt = f.rcvNxt &+ UInt32(seg.payload.count)
                writeToEndpoint(f, data: seg.payload)
            }
            // else: out-of-order/dup — for the benchmark's ordered path just re-ACK
            sendAck(f)
        }

        // client FIN
        if (seg.flags & TCPSegment.FIN) != 0, f.state == .established {
            f.rcvNxt = f.rcvNxt &+ 1
            f.clientFin = true
            sendAck(f)
            if f.sock >= 0 { shutdown(f.sock, SHUT_WR) }
            maybeFinishClose(f)
        }

        // final ACK after our FIN
        if f.finSent, f.inFlight.isEmpty, seg.ack == f.sndNxt, f.state == .closing {
            closeSocket(f); f.state = .closed; tcp.removeValue(forKey: f.key)
        }
    }

    private func sendAck(_ f: TCPSession) {
        var s = TCPSegment()
        s.sport = f.key.dstPort; s.dport = f.key.srcPort
        s.seq = f.sndNxt; s.ack = f.rcvNxt
        s.flags = TCPSegment.ACK
        s.window = 65535
        send(s.serialize(srcIP: f.key.dstIP, dstIP: f.key.srcIP), proto: .tcp,
             src: f.key.dstIP, dst: f.key.srcIP)
    }

    private func writeToEndpoint(_ f: TCPSession, data: Data) {
        guard f.sock >= 0 else { return }
        data.withUnsafeBytes { ptr in
            _ = Darwin.send(f.sock, ptr.baseAddress, data.count, 0)
        }
    }

    private func socketReadable(_ f: TCPSession) {
        var buf = [UInt8](repeating: 0, count: 16384)
        let n = recv(f.sock, &buf, buf.count, 0)
        if n > 0 {
            f.lastActivity = Date()
            f.sendQ.append(Data(buf[..<n]))
            pump(f)
        } else if n == 0 {
            f.socketEOF = true
            pump(f)
        } else if errno != EAGAIN && errno != EWOULDBLOCK {
            sendTCPResetNow(f)
        }
    }

    /// Move queued socket data into TCP segments, paced by peer window.
    private func pump(_ f: TCPSession) {
        while f.state == .established || f.state == .finWait {
            let inFlightBytes = f.inFlight.reduce(0) { $0 + $1.data.count }
            let avail = Int(f.peerWin) - inFlightBytes
            guard avail > 0, !f.sendQ.isEmpty else { break }
            var chunk = f.sendQ.removeFirst()
            let n = min(chunk.count, f.mss, avail)
            let part = chunk.prefix(n)
            chunk = chunk.dropFirst(n)
            if !chunk.isEmpty { f.sendQ.insert(chunk, at: 0) }
            sendSegment(f, data: Data(part))
        }
        // FIN when: endpoint EOF && queue drained && nothing in flight && client still there
        if f.socketEOF, f.sendQ.isEmpty, f.inFlight.isEmpty, !f.finSent, f.state == .established {
            sendFin(f)
        }
        // retransmit timer
        if !f.inFlight.isEmpty, f.rtoTimer == nil {
            let t = DispatchSource.makeTimerSource(queue: q)
            t.schedule(deadline: .now() + 0.3)
            t.setEventHandler { [weak self, weak f] in
                guard let self = self, let f = f else { return }
                f.rtoTimer = nil
                if let first = f.inFlight.first { self.resend(f, first) }
            }
            t.resume()
            f.rtoTimer = t
        }
        maybeFinishClose(f)
    }

    private func sendSegment(_ f: TCPSession, data: Data) {
        var s = TCPSegment()
        s.sport = f.key.dstPort; s.dport = f.key.srcPort
        s.seq = f.sndNxt; s.ack = f.rcvNxt
        s.flags = TCPSegment.ACK | TCPSegment.PSH
        s.window = 65535
        s.payload = data
        f.inFlight.append((seq: f.sndNxt, data: data))
        f.sndNxt = f.sndNxt &+ UInt32(data.count)
        send(s.serialize(srcIP: f.key.dstIP, dstIP: f.key.srcIP), proto: .tcp,
             src: f.key.dstIP, dst: f.key.srcIP)
    }

    private func resend(_ f: TCPSession, _ ent: (seq: UInt32, data: Data)) {
        var s = TCPSegment()
        s.sport = f.key.dstPort; s.dport = f.key.srcPort
        s.seq = ent.seq; s.ack = f.rcvNxt
        s.flags = TCPSegment.ACK | TCPSegment.PSH
        s.window = 65535
        s.payload = ent.data
        send(s.serialize(srcIP: f.key.dstIP, dstIP: f.key.srcIP), proto: .tcp,
             src: f.key.dstIP, dst: f.key.srcIP)
        // re-arm
        if !f.inFlight.isEmpty {
            let t = DispatchSource.makeTimerSource(queue: q)
            t.schedule(deadline: .now() + 0.3)
            t.setEventHandler { [weak self, weak f] in
                guard let self = self, let f = f else { return }
                f.rtoTimer = nil
                if let first = f.inFlight.first { self.resend(f, first) }
            }
            t.resume()
            f.rtoTimer = t
        }
    }

    private func sendFin(_ f: TCPSession) {
        var s = TCPSegment()
        s.sport = f.key.dstPort; s.dport = f.key.srcPort
        s.seq = f.sndNxt; s.ack = f.rcvNxt
        s.flags = TCPSegment.FIN | TCPSegment.ACK
        s.window = 65535
        f.sndNxt = f.sndNxt &+ 1
        f.finSent = true
        f.state = .closing
        send(s.serialize(srcIP: f.key.dstIP, dstIP: f.key.srcIP), proto: .tcp,
             src: f.key.dstIP, dst: f.key.srcIP)
    }

    private func sendTCPResetNow(_ f: TCPSession) {
        var r = TCPSegment()
        r.sport = f.key.dstPort; r.dport = f.key.srcPort
        r.seq = f.sndNxt; r.ack = f.rcvNxt
        r.flags = TCPSegment.RST | TCPSegment.ACK
        stats.tcp_rst_sent &+= 1
        send(r.serialize(srcIP: f.key.dstIP, dstIP: f.key.srcIP), proto: .tcp,
             src: f.key.dstIP, dst: f.key.srcIP)
        closeSocket(f); tcp.removeValue(forKey: f.key)
    }

    private func maybeFinishClose(_ f: TCPSession) {
        if f.state == .closing, f.clientFin, f.finSent, f.inFlight.isEmpty {
            // our FIN acked (sndNxt beyond it) covered in tcpExisting final-ACK check
        }
    }

    private func tick() {
        // idle reaper
        let now = Date()
        for (k, f) in tcp where now.timeIntervalSince(f.lastActivity) > 60 {
            closeSocket(f); tcp.removeValue(forKey: k)
        }
        for (k, f) in udp where now.timeIntervalSince(f.lastActivity) > 60 {
            closeUDPSocket(f); udp.removeValue(forKey: k)
        }
    }
}

private func parseAddr(_ s: String) -> (UInt32, UInt16)? {
    let parts = s.split(separator: ":")
    guard parts.count == 2, let p = UInt16(parts[1]) else { return nil }
    return (v4(String(parts[0])), p)
}

private func seqAfter(_ a: UInt32, _ b: UInt32) -> Bool {
    // a is after b in modulo-32 arithmetic
    (a &- b) != 0 && (a &- b) < 0x8000_0000
}

func isoNow() -> String {
    let f = ISO8601DateFormatter()
    f.formatOptions = [.withInternetDateTime, .withFractionalSeconds]
    return f.string(from: Date())
}
