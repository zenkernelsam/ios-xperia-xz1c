import Foundation

// MARK: - Minimal IPv4 packet codec shared by the BenchTunnel appex and the
// bench-agent `relaytest` harness. Only what the benchmark needs: IPv4,
// TCP, UDP, ICMP echo. No options parsed beyond TCP MSS.

public enum IPProto: UInt8 {
    case icmp = 1, tcp = 6, udp = 17
}

public struct IPv4Packet {
    public var src: UInt32
    public var dst: UInt32
    public var proto: UInt8
    public var payload: Data          // transport header+payload
    public var ident: UInt16 = 0
    public var ttl: UInt8 = 64
    public var dontFragment = true

    public init(src: UInt32, dst: UInt32, proto: UInt8, payload: Data) {
        self.src = src; self.dst = dst; self.proto = proto; self.payload = payload
    }

    public static func parse(_ d: Data) -> IPv4Packet? {
        guard d.count >= 20 else { return nil }
        let b = [UInt8](d)
        guard b[0] >> 4 == 4 else { return nil }
        let ihl = Int(b[0] & 0x0F) * 4
        guard ihl >= 20, d.count >= ihl else { return nil }
        let totalLen = Int(readU16(d, 2))
        guard totalLen >= ihl, d.count >= totalLen else { return nil }
        var p = IPv4Packet(src: readU32(d, 12), dst: readU32(d, 16),
                           proto: b[9], payload: d.subdata(in: ihl..<totalLen))
        p.ident = readU16(d, 4)
        p.ttl = b[8]
        p.dontFragment = (readU16(d, 6) & 0x4000) != 0
        return p
    }

    public func serialize() -> Data {
        var d = Data(capacity: 20 + payload.count)
        d.append(0x45)                                   // ver=4 ihl=5
        d.append(0)                                      // dscp/ecn
        appendU16(&d, UInt16(20 + payload.count))
        appendU16(&d, ident)
        appendU16(&d, dontFragment ? 0x4000 : 0)         // flags/frag
        d.append(ttl)
        d.append(proto)
        appendU16(&d, 0)                                 // checksum placeholder
        appendU32(&d, src)
        appendU32(&d, dst)
        let cksum = headerChecksum(d)
        d[10] = UInt8(cksum >> 8); d[11] = UInt8(cksum & 0xff)
        d.append(payload)
        return d
    }
}

public struct UDPDatagram {
    public var sport: UInt16; public var dport: UInt16; public var payload: Data

    public static func parse(_ d: Data) -> UDPDatagram? {
        guard d.count >= 8 else { return nil }
        let len = Int(readU16(d, 4))
        guard len >= 8, d.count >= len else { return nil }
        return UDPDatagram(sport: readU16(d, 0), dport: readU16(d, 2),
                           payload: d.subdata(in: 8..<len))
    }

    public func serialize() -> Data {
        var d = Data(capacity: 8 + payload.count)
        appendU16(&d, sport); appendU16(&d, dport)
        appendU16(&d, UInt16(8 + payload.count))
        appendU16(&d, 0)                                  // checksum optional v4
        d.append(payload)
        return d
    }
}

public struct TCPSegment {
    public var sport: UInt16 = 0; public var dport: UInt16 = 0
    public var seq: UInt32 = 0; public var ack: UInt32 = 0
    public var flags: UInt16 = 0                          // low 9 bits
    public var window: UInt16 = 0
    public var payload = Data()
    public var mssOption: UInt16?

    public static let FIN: UInt16 = 0x001, SYN: UInt16 = 0x002, RST: UInt16 = 0x004,
                PSH: UInt16 = 0x008, ACK: UInt16 = 0x010

    public static func parse(_ d: Data) -> TCPSegment? {
        guard d.count >= 20 else { return nil }
        let b = [UInt8](d)
        let off = Int(b[12] >> 4) * 4
        guard off >= 20, d.count >= off else { return nil }
        var s = TCPSegment()
        s.sport = readU16(d, 0); s.dport = readU16(d, 2)
        s.seq = readU32(d, 4); s.ack = readU32(d, 8)
        s.flags = readU16(d, 12) & 0x01FF
        s.window = readU16(d, 14)
        s.payload = d.subdata(in: off..<d.count)
        // options: only MSS matters
        var i = 20
        while i < off {
            let kind = b[i]
            if kind == 0 { break }
            if kind == 1 { i += 1; continue }
            guard i + 1 < off else { break }
            let l = Int(b[i + 1])
            guard l >= 2, i + l <= off else { break }
            if kind == 2, l == 4 { s.mssOption = readU16(d, i + 2) }
            i += l
        }
        return s
    }

    public func serialize(srcIP: UInt32, dstIP: UInt32) -> Data {
        var d = Data(capacity: 24 + payload.count)
        appendU16(&d, sport); appendU16(&d, dport)
        appendU32(&d, seq); appendU32(&d, ack)
        var optLen = 0
        if mssOption != nil { optLen = 4 }
        let dataOffset: UInt8 = UInt8((20 + optLen) / 4) << 4
        d.append(dataOffset)
        d.append(UInt8(flags & 0xff))
        appendU16(&d, window)
        appendU16(&d, 0)                                  // checksum placeholder
        appendU16(&d, 0)                                  // urg
        if let mss = mssOption {
            d.append(2); d.append(4); appendU16(&d, mss)
        }
        d.append(payload)
        // pseudo-header checksum
        var ph = Data(capacity: 12 + d.count)
        appendU32(&ph, srcIP); appendU32(&ph, dstIP)
        ph.append(0); ph.append(IPProto.tcp.rawValue); appendU16(&ph, UInt16(d.count))
        ph.append(d)
        let cksum = headerChecksum(ph)
        d[16] = UInt8(cksum >> 8); d[17] = UInt8(cksum & 0xff)
        return d
    }
}

// MARK: - checksum + scalar helpers (big-endian, RFC 1071)

@inline(__always) public func readU16(_ d: Data, _ o: Int) -> UInt16 {
    UInt16(d[o]) << 8 | UInt16(d[o + 1])
}
@inline(__always) public func readU32(_ d: Data, _ o: Int) -> UInt32 {
    UInt32(d[o]) << 24 | UInt32(d[o + 1]) << 16 | UInt32(d[o + 2]) << 8 | UInt32(d[o + 3])
}
@inline(__always) public func appendU16(_ d: inout Data, _ v: UInt16) {
    d.append(UInt8(v >> 8)); d.append(UInt8(v & 0xff))
}
@inline(__always) public func appendU32(_ d: inout Data, _ v: UInt32) {
    d.append(UInt8(v >> 24)); d.append(UInt8((v >> 16) & 0xff))
    d.append(UInt8((v >> 8) & 0xff)); d.append(UInt8(v & 0xff))
}

public func headerChecksum(_ d: Data) -> UInt16 {
    var sum: UInt32 = 0
    var i = 0
    while i + 1 < d.count {
        sum &+= UInt32(readU16(d, i))
        i += 2
    }
    if i < d.count { sum &+= UInt32(d[i]) << 8 }
    while sum >> 16 != 0 { sum = (sum & 0xffff) &+ (sum >> 16) }
    return ~UInt16(truncatingIfNeeded: sum)
}

public func v4(_ s: String) -> UInt32 {
    var a = in_addr()
    inet_pton(AF_INET, s, &a)
    return UInt32(bigEndian: a.s_addr)
}

public func v4s(_ v: UInt32) -> String {
    var a = in_addr(s_addr: v.bigEndian)
    var buf = [CChar](repeating: 0, count: Int(INET_ADDRSTRLEN))
    inet_ntop(AF_INET, &a, &buf, socklen_t(INET_ADDRSTRLEN))
    return String(cString: buf)
}
