//! U6: the IPv4 and UDP headers, read and written by hand (§2.5 of the port spec).
//!
//! The engine's UDP path is a packet-level mapping, not a second socket API: its
//! session key is host, destination port and the client's source port - a NAT
//! mapping - and the reply is written back towards the client as a packet it builds
//! itself. So the two things this module has to get right are the same two the
//! session table sits on: reading a datagram off the wire, and writing one back with
//! headers a receiving stack will accept.
//!
//! What is deliberately refused rather than half-handled: a fragmented datagram. The
//! payload of one is spread across packets, reassembly is not implemented, and handing
//! up the first fragment would relay a truncated datagram as if it were whole. The
//! refusal is a variant of the error type, so a caller can say which it was.
//!
//! The checksums are pinned against values computed by Python in the tests: a wrong
//! one is invisible locally - the datagram still goes out - and every receiver on the
//! path silently drops it, which is the sort of failure that looks like a network
//! problem for a week.

use std::net::{Ipv4Addr, Ipv6Addr};

/// The protocol number for UDP.
pub const IPPROTO_UDP: u8 = 17;
/// The smallest IPv4 header there can be, in bytes.
const IPV4_MIN: usize = 20;
/// The fixed IPv6 header.
const IPV6_HDR: usize = 40;
/// The UDP header.
const UDP_HEADER: usize = 8;
/// The TTL a reply leaves with. The spec does not record one; 64 is the convention and
/// this is where to change it if a reason appears.
const REPLY_TTL: u8 = 64;
/// Dont-fragment. A reply is one packet; fragmentation is the sender's decision and a
/// datagram that would need it is too big for this path anyway.
const FLAG_DF: u16 = 0x4000;
/// More-fragments, and the fragment offset field, which together say "not whole".
const FLAG_MF: u16 = 0x2000;
const FRAG_OFFSET_MASK: u16 = 0x1FFF;

/// One datagram, borrowed from the packet that carried it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Datagram<'a> {
    pub src: Ipv4Addr,
    pub dst: Ipv4Addr,
    pub sport: u16,
    pub dport: u16,
    pub payload: &'a [u8],
}

/// Why a packet is not a datagram this path can carry.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Unusable {
    NotIpv4,
    /// The header length field says less than a header is.
    HeaderTooShort,
    /// The packet claims more bytes than it carries, or fewer than its headers need.
    Truncated,
    /// One piece of a datagram. Reassembly is not implemented, so this is refused
    /// rather than relayed as if the first piece were the whole thing.
    Fragmented,
    /// The transport is not UDP.
    NotUdp,
    /// The header does not checksum, so its addresses or ports cannot be trusted.
    BadHeaderChecksum,
}

/// One IPv6 datagram, borrowed from the packet that carried it.
///
/// The demux (`translateAndWritePackets:`) switches on `packet[6]` — the next-header
/// byte — with no extension-header walk, so a v6 datagram arrives at the UDP path only
/// when UDP follows the fixed header directly. A fragmented v6 datagram reaches the
/// default arm and is echoed, never parsed here.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Datagram6<'a> {
    pub src: Ipv6Addr,
    pub dst: Ipv6Addr,
    pub sport: u16,
    pub dport: u16,
    pub payload: &'a [u8],
}

impl Unusable {
    /// A phrase for a log line, so a refused packet is attributable.
    pub fn reason(self) -> &'static str {
        match self {
            Unusable::NotIpv4 => "not IPv4",
            Unusable::HeaderTooShort => "the header length field is below the minimum",
            Unusable::Truncated => "the packet is shorter than its own headers claim",
            Unusable::Fragmented => "fragmented, and reassembly is not implemented",
            Unusable::NotUdp => "not UDP",
            Unusable::BadHeaderChecksum => "the IPv4 header does not checksum",
        }
    }
}

/// Read one datagram.
pub fn parse(packet: &[u8]) -> Result<Datagram<'_>, Unusable> {
    if packet.len() < IPV4_MIN {
        return Err(Unusable::NotIpv4);
    }
    if packet[0] >> 4 != 4 {
        return Err(Unusable::NotIpv4);
    }
    let header_len = (packet[0] & 0x0f) as usize * 4;
    if header_len < IPV4_MIN {
        return Err(Unusable::HeaderTooShort);
    }
    if packet.len() < header_len {
        return Err(Unusable::Truncated);
    }
    if checksum(&packet[..header_len]) != 0 {
        return Err(Unusable::BadHeaderChecksum);
    }

    let total_len = be16(packet, 2) as usize;
    if total_len < header_len + UDP_HEADER || total_len > packet.len() {
        return Err(Unusable::Truncated);
    }
    let flags = be16(packet, 6);
    if flags & FLAG_MF != 0 || flags & FRAG_OFFSET_MASK != 0 {
        return Err(Unusable::Fragmented);
    }
    if packet[9] != IPPROTO_UDP {
        return Err(Unusable::NotUdp);
    }

    let mut src = [0u8; 4];
    let mut dst = [0u8; 4];
    src.copy_from_slice(&packet[12..16]);
    dst.copy_from_slice(&packet[16..20]);

    let sport = be16(packet, header_len);
    let dport = be16(packet, header_len + 2);
    let udp_len = be16(packet, header_len + 4) as usize;
    if udp_len < UDP_HEADER || header_len + udp_len > total_len {
        return Err(Unusable::Truncated);
    }
    let payload = &packet[header_len + UDP_HEADER..header_len + udp_len];
    Ok(Datagram {
        src: Ipv4Addr::from(src),
        dst: Ipv4Addr::from(dst),
        sport,
        dport,
        payload,
    })
}

/// Read one IPv6 datagram. `Unusable::NotUdp` covers every non-UDP next header,
/// including a fragment header — the demux never walks extension headers.
pub fn parse6(packet: &[u8]) -> Result<Datagram6<'_>, Unusable> {
    if packet.len() < IPV6_HDR {
        return Err(Unusable::NotIpv4);
    }
    if packet[0] >> 4 != 6 {
        return Err(Unusable::NotIpv4);
    }
    if packet[6] != IPPROTO_UDP {
        return Err(Unusable::NotUdp);
    }
    let payload_len = be16(packet, 4) as usize;
    if packet.len() < IPV6_HDR + UDP_HEADER || payload_len < UDP_HEADER {
        return Err(Unusable::Truncated);
    }
    if IPV6_HDR + payload_len > packet.len() {
        return Err(Unusable::Truncated);
    }
    let udp_len = be16(packet, IPV6_HDR + 4) as usize;
    if udp_len < UDP_HEADER || udp_len > payload_len {
        return Err(Unusable::Truncated);
    }
    let mut src = [0u8; 16];
    let mut dst = [0u8; 16];
    src.copy_from_slice(&packet[8..24]);
    dst.copy_from_slice(&packet[24..40]);
    Ok(Datagram6 {
        src: Ipv6Addr::from(src),
        dst: Ipv6Addr::from(dst),
        sport: be16(packet, IPV6_HDR),
        dport: be16(packet, IPV6_HDR + 2),
        payload: &packet[IPV6_HDR + UDP_HEADER..IPV6_HDR + udp_len],
    })
}

/// The IPv6 answer — `fakeStunPacket6:`'s 60-byte frame writes hop limit 64 and
/// checksums the payload with the v6 pseudo-header, where a zero sum is illegal.
pub fn reply6(src: Ipv6Addr, sport: u16, dst: Ipv6Addr, dport: u16, payload: &[u8]) -> Vec<u8> {
    let total = IPV6_HDR + UDP_HEADER + payload.len();
    let mut out = Vec::with_capacity(total);
    out.push(0x60); // version six, the traffic-class and flow bytes all zero
    out.extend_from_slice(&[0, 0, 0]);
    let udp_len = (UDP_HEADER + payload.len()) as u16;
    out.extend_from_slice(&udp_len.to_be_bytes());
    out.push(IPPROTO_UDP);
    out.push(REPLY_TTL); // hop limit, same 64 the IPv4 half leaves with
    out.extend_from_slice(&src.octets());
    out.extend_from_slice(&dst.octets());
    let udp_start = out.len();
    out.extend_from_slice(&sport.to_be_bytes());
    out.extend_from_slice(&dport.to_be_bytes());
    out.extend_from_slice(&udp_len.to_be_bytes());
    out.extend_from_slice(&[0, 0]);
    out.extend_from_slice(payload);
    let mut pseudo = Vec::with_capacity(36 + udp_len as usize);
    pseudo.extend_from_slice(&src.octets());
    pseudo.extend_from_slice(&dst.octets());
    pseudo.extend_from_slice(&(udp_len as u32).to_be_bytes());
    pseudo.extend_from_slice(&[0, 0, 0, IPPROTO_UDP]);
    pseudo.extend_from_slice(&out[udp_start..]);
    let sum = zero_means_all_ones(checksum(&pseudo));
    out[udp_start + 6..udp_start + 8].copy_from_slice(&sum.to_be_bytes());
    out
}

/// lwIP's mapped-form decode: an address whose first eight bytes are zero and whose
/// next word is either byte order of the `00 00 FF FF` marker carries an IPv4 tail.
/// `ffff::a.b.c.d` is accepted the same as `::ffff:a.b.c.d` — that is the binary's
/// `DWORD2 == 0xFFFF || DWORD2 == -65536` test, not a typo.
pub fn mapped_v6_tail(dst: &Ipv6Addr) -> Option<Ipv4Addr> {
    let octets = dst.octets();
    let marker = &octets[8..12];
    if octets[..8] == [0; 8] && (marker == [0, 0, 0xFF, 0xFF] || marker == [0xFF, 0xFF, 0, 0]) {
        Some(Ipv4Addr::new(
            octets[12], octets[13], octets[14], octets[15],
        ))
    } else {
        None
    }
}

/// `NSData udpHeaderLength` — the stored header's length by version nibble:
/// twenty-eight for IPv4 (the fixed twenty plus UDP's eight — an options
/// header is still read as twenty-eight, the binary never consults the IHL
/// for this), forty-eight for anything else, which its only callers only
/// ever feed IPv6.
pub fn udp_header_length(header: &[u8]) -> usize {
    if !header.is_empty() && header[0] & 0xF0 == 0x40 {
        28
    } else {
        48
    }
}

/// `+[DLWUdpSocket packetWithHeader:data:]` — a reply is the stored header
/// *patched*, not a fresh packet: the request's identification, flags, TTL
/// and (v6) flow label all survive into the answer; the addrs and ports
/// swap, the traffic-class byte clears (IPv4 only — the v6 flow label stays),
/// and the lengths and checksums are rebuilt. Nothing is built when the
/// header is empty or shorter than `udpHeaderLength`, or when the whole
/// packet would exceed `0xFFFE` bytes — the same `nil` the original returns.
pub fn reply_with_header(header: &[u8], payload: &[u8]) -> Option<Vec<u8>> {
    let hdr_len = udp_header_length(header);
    if header.is_empty() || hdr_len > header.len() || hdr_len + payload.len() > 0xFFFE {
        return None;
    }
    let total = hdr_len + payload.len();
    let mut out = Vec::with_capacity(total);
    out.extend_from_slice(&header[..hdr_len]);
    out.extend_from_slice(payload);
    if hdr_len == 48 {
        // IPv6: addrs are the sixteen bytes at 8 and 24; the dword mask keeps
        // the version nibble and the twenty-bit flow label and clears the
        // traffic class between them.
        for i in 0..16 {
            out.swap(8 + i, 24 + i);
        }
        out[0] &= 0xF0;
        out[1] &= 0x0F;
        let plen = (total - IPV6_HDR) as u16;
        out[4..6].copy_from_slice(&plen.to_be_bytes());
        out.swap(40, 42);
        out.swap(41, 43);
        out[44..46].copy_from_slice(&plen.to_be_bytes());
        out[46..48].copy_from_slice(&[0, 0]);
        let mut src = [0u8; 16];
        let mut dst = [0u8; 16];
        src.copy_from_slice(&out[8..24]);
        dst.copy_from_slice(&out[24..40]);
        let mut pseudo = Vec::with_capacity(36 + plen as usize);
        pseudo.extend_from_slice(&src);
        pseudo.extend_from_slice(&dst);
        pseudo.extend_from_slice(&(plen as u32).to_be_bytes());
        pseudo.extend_from_slice(&[0, 0, 0, IPPROTO_UDP]);
        pseudo.extend_from_slice(&out[IPV6_HDR..]);
        let sum = zero_means_all_ones(checksum(&pseudo));
        out[46..48].copy_from_slice(&sum.to_be_bytes());
    } else {
        // IPv4: swap the addresses, total length, TOS clears, ports swap,
        // UDP length, then both checksums — the header sum over `IHL*4`
        // bytes of the output buffer, reading into the payload the way the
        // original does when the IHL outlives the twenty-eight copied bytes.
        for i in 0..4 {
            out.swap(12 + i, 16 + i);
        }
        out[1] = 0;
        out[2..4].copy_from_slice(&(total as u16).to_be_bytes());
        out.swap(20, 22);
        out.swap(21, 23);
        out[24..26].copy_from_slice(&((UDP_HEADER + payload.len()) as u16).to_be_bytes());
        out[10..12].copy_from_slice(&[0, 0]);
        let ihl = (out[0] & 0x0F) as usize * 4;
        let sum = checksum(&out[..ihl.min(out.len())]);
        out[10..12].copy_from_slice(&sum.to_be_bytes());
        out[26..28].copy_from_slice(&[0, 0]);
        let mut src = [0u8; 4];
        let mut dst = [0u8; 4];
        src.copy_from_slice(&out[12..16]);
        dst.copy_from_slice(&out[16..20]);
        let sum = datagram_checksum(Ipv4Addr::from(src), Ipv4Addr::from(dst), &out[20..]);
        out[26..28].copy_from_slice(&sum.to_be_bytes());
    }
    Some(out)
}

/// Build the packet that carries a datagram back towards the client.
///
/// The addresses and ports are already swapped by the caller, because only the caller
/// knows whether the source was a fake address that has to be answered as itself.
pub fn reply(src: Ipv4Addr, sport: u16, dst: Ipv4Addr, dport: u16, payload: &[u8]) -> Vec<u8> {
    let total = IPV4_MIN + UDP_HEADER + payload.len();
    let mut out = Vec::with_capacity(total);
    out.push(0x45); // version four, header length five words, no options
    out.push(0);
    out.extend_from_slice(&(total as u16).to_be_bytes());
    out.extend_from_slice(&0u16.to_be_bytes()); // identification
    out.extend_from_slice(&FLAG_DF.to_be_bytes());
    out.push(REPLY_TTL);
    out.push(IPPROTO_UDP);
    out.extend_from_slice(&[0, 0]); // the header checksum goes here once it is known
    out.extend_from_slice(&src.octets());
    out.extend_from_slice(&dst.octets());
    let header_checksum = checksum(&out[..IPV4_MIN]);
    out[10..12].copy_from_slice(&header_checksum.to_be_bytes());

    let udp_start = out.len();
    out.extend_from_slice(&sport.to_be_bytes());
    out.extend_from_slice(&dport.to_be_bytes());
    out.extend_from_slice(&((UDP_HEADER + payload.len()) as u16).to_be_bytes());
    out.extend_from_slice(&[0, 0]); // and the UDP checksum here
    out.extend_from_slice(payload);
    let udp_checksum = datagram_checksum(src, dst, &out[udp_start..]);
    out[udp_start + 6..udp_start + 8].copy_from_slice(&udp_checksum.to_be_bytes());
    out
}

/// The UDP checksum, pseudo-header included. Over IPv4 a zero on the wire means "not
/// computed", so a sum that comes out zero is written as all ones - which is the same
/// value in one's complement and not the same value to a reader.
pub(crate) fn datagram_checksum(src: Ipv4Addr, dst: Ipv4Addr, udp: &[u8]) -> u16 {
    let mut pseudo = Vec::with_capacity(12 + udp.len());
    pseudo.extend_from_slice(&src.octets());
    pseudo.extend_from_slice(&dst.octets());
    pseudo.push(0);
    pseudo.push(IPPROTO_UDP);
    pseudo.extend_from_slice(&(udp.len() as u16).to_be_bytes());
    pseudo.extend_from_slice(udp);
    zero_means_all_ones(checksum(&pseudo))
}

/// One's complement checksum: the sixteen-bit sum of sixteen-bit words, folded, and
/// inverted. `pub(crate)` for the ICMP reject builder in `icmp.rs`.
pub(crate) fn checksum(data: &[u8]) -> u16 {
    let mut sum: u32 = 0;
    let mut chunks = data.chunks_exact(2);
    for pair in &mut chunks {
        sum += u16::from_be_bytes([pair[0], pair[1]]) as u32;
    }
    if let [odd] = chunks.remainder() {
        // A trailing byte is the high half of a final word, not the low one.
        sum += (*odd as u32) << 8;
    }
    while sum >> 16 != 0 {
        sum = (sum & 0xffff) + (sum >> 16);
    }
    !(sum as u16)
}

/// The IPv6 datagram checksum, pseudo-header included — the value
/// `fakeStunPacket6:`/`packetWithHeader:`'s v6 arm writes, where a zero sum is
/// illegal rather than "not computed".
pub(crate) fn datagram_checksum6(src: [u8; 16], dst: [u8; 16], udp: &[u8]) -> u16 {
    let mut pseudo = Vec::with_capacity(36 + udp.len());
    pseudo.extend_from_slice(&src);
    pseudo.extend_from_slice(&dst);
    pseudo.extend_from_slice(&(udp.len() as u32).to_be_bytes());
    pseudo.extend_from_slice(&[0, 0, 0, IPPROTO_UDP]);
    pseudo.extend_from_slice(udp);
    zero_means_all_ones(checksum(&pseudo))
}

fn zero_means_all_ones(value: u16) -> u16 {
    if value == 0 {
        0xFFFF
    } else {
        value
    }
}

fn be16(buf: &[u8], at: usize) -> u16 {
    u16::from_be_bytes([buf[at], buf[at + 1]])
}

#[cfg(test)]
mod tests {
    use super::*;

    const FAKE: Ipv4Addr = Ipv4Addr::new(198, 18, 0, 5);
    const CLIENT: Ipv4Addr = Ipv4Addr::new(192, 168, 1, 100);

    /// Set the header checksum, so a test that means to exercise a *later* check is not
    /// stopped by this one. The header length comes from the packet, not from the
    /// constant: a header with options is longer and has to be summed whole.
    fn fix_checksum(mut packet: Vec<u8>) -> Vec<u8> {
        let header_len = (packet[0] & 0x0f) as usize * 4;
        packet[10..12].copy_from_slice(&[0, 0]);
        let c = checksum(&packet[..header_len]);
        packet[10..12].copy_from_slice(&c.to_be_bytes());
        packet
    }

    /// The reply against bytes Python computed from the same fields, so both checksums
    /// are pinned by something other than the code that writes them. A wrong checksum
    /// leaves locally and is dropped by every receiver on the path, which is the kind
    /// of failure that reads as a network fault for a week.
    #[test]
    fn the_reply_packet_matches_the_independent_vector() {
        let packet = reply(FAKE, 53, CLIENT, 40000, &[0, 1, 2, 3]);
        assert_eq!(
            packet,
            vec![
                0x45, 0x00, 0x00, 0x20, // version, length 32
                0x00, 0x00, 0x40, 0x00, // id, dont-fragment
                0x40, 0x11, 0xb2, 0xa9, // ttl 64, UDP, header checksum
                198, 18, 0, 5, // the address the client asked for
                192, 168, 1, 100, // and the client
                0x00, 0x35, 0x9c, 0x40, // port 53 to port 40000
                0x00, 0x0c, 0xd9, 0x38, // length 12, checksum
                0, 1, 2, 3,
            ]
        );
        // And it parses back as the mirror image of the request.
        let parsed = parse(&packet).expect("parse the reply");
        assert_eq!(parsed.src, FAKE);
        assert_eq!(parsed.dst, CLIENT);
        assert_eq!(parsed.sport, 53);
        assert_eq!(parsed.dport, 40000);
        assert_eq!(parsed.payload, &[0, 1, 2, 3]);
    }

    /// No payload is still a datagram, and its checksum is computed rather than left
    /// at zero - which on the wire would mean "not computed" instead of "eight bytes
    /// of nothing".
    #[test]
    fn an_empty_payload_still_carries_a_checksum() {
        let packet = reply(FAKE, 53, CLIENT, 40000, &[]);
        assert_eq!(packet.len(), 28);
        let udp_checksum = be16(&packet, 26);
        assert_eq!(udp_checksum, 0xdb44, "the vector Python computed");
        assert_ne!(udp_checksum, 0, "zero would mean not computed");
        assert_eq!(parse(&packet).expect("parse").payload.len(), 0);
    }

    /// A request goes in and a datagram comes out, which is the direction the tunnel
    /// actually reads.
    #[test]
    fn a_datagram_is_read_off_the_wire() {
        let packet = reply(CLIENT, 40000, FAKE, 53, b"a dns query");
        let d = parse(&packet).expect("parse");
        assert_eq!(d.src, CLIENT);
        assert_eq!(d.dst, FAKE, "the fake address is the destination");
        assert_eq!(d.sport, 40000);
        assert_eq!(d.dport, 53);
        assert_eq!(d.payload, b"a dns query");
    }

    /// A header with options is longer, and the ports are not at a fixed offset: reading
    /// them at twenty would take two bytes of options as a port number.
    #[test]
    fn an_options_header_is_read_at_the_right_offset() {
        let mut packet = reply(
            Ipv4Addr::new(10, 0, 0, 1),
            1234,
            Ipv4Addr::new(10, 0, 0, 2),
            5678,
            b"x",
        );
        packet[0] = 0x46; // six words of header, so four bytes of options
        packet.splice(20..20, [0x01, 0x01, 0x00, 0x00]);
        let total = packet.len() as u16;
        packet[2..4].copy_from_slice(&total.to_be_bytes());
        let packet = fix_checksum(packet);

        let d = parse(&packet).expect("parse");
        assert_eq!(d.sport, 1234);
        assert_eq!(d.dport, 5678);
        assert_eq!(d.payload, b"x");
        assert_eq!(
            packet.len(),
            33,
            "twenty-four of header, eight of UDP, one byte"
        );
    }

    /// Every way a packet can be wrong is named, so a refusal says which - and a
    /// fragmented one is refused rather than relayed as if its first piece were whole.
    #[test]
    fn a_packet_this_path_cannot_carry_is_named() {
        let good = reply(CLIENT, 40000, FAKE, 53, b"payload");

        assert_eq!(parse(&[]).unwrap_err(), Unusable::NotIpv4);
        assert_eq!(parse(&[0u8; 12]).unwrap_err(), Unusable::NotIpv4);
        let mut v6 = good.clone();
        v6[0] = 0x65;
        assert_eq!(parse(&fix_checksum(v6)).unwrap_err(), Unusable::NotIpv4);

        let mut short_header = good.clone();
        short_header[0] = 0x44;
        assert_eq!(
            parse(&fix_checksum(short_header)).unwrap_err(),
            Unusable::HeaderTooShort
        );

        let mut too_long = good.clone();
        too_long[2..4].copy_from_slice(&9999u16.to_be_bytes());
        assert_eq!(
            parse(&fix_checksum(too_long)).unwrap_err(),
            Unusable::Truncated,
            "the packet claims more than it carries"
        );

        let mut udp_too_long = good.clone();
        udp_too_long[24..26].copy_from_slice(&9999u16.to_be_bytes());
        assert_eq!(parse(&udp_too_long).unwrap_err(), Unusable::Truncated);

        let mut tcp = good.clone();
        tcp[9] = 6;
        assert_eq!(parse(&fix_checksum(tcp)).unwrap_err(), Unusable::NotUdp);

        let mut more_fragments = good.clone();
        more_fragments[6..8].copy_from_slice(&(FLAG_MF | FLAG_DF).to_be_bytes());
        assert_eq!(
            parse(&fix_checksum(more_fragments)).unwrap_err(),
            Unusable::Fragmented
        );
        let mut offset = good.clone();
        offset[6..8].copy_from_slice(&(FLAG_DF | 8).to_be_bytes());
        assert_eq!(
            parse(&fix_checksum(offset)).unwrap_err(),
            Unusable::Fragmented
        );

        let mut corrupt = good.clone();
        corrupt[12] ^= 0xff; // a different source address, same checksum
        assert_eq!(parse(&corrupt).unwrap_err(), Unusable::BadHeaderChecksum);

        // Every variant has a phrase, or a log line would read as blank.
        for u in [
            Unusable::NotIpv4,
            Unusable::HeaderTooShort,
            Unusable::Truncated,
            Unusable::Fragmented,
            Unusable::NotUdp,
            Unusable::BadHeaderChecksum,
        ] {
            assert!(!u.reason().is_empty());
        }
    }

    /// A checksum that comes out zero is written as all ones: zero on the wire means
    /// "not computed", which is the same value in one's complement and not the same
    /// value to a reader.
    #[test]
    fn a_zero_checksum_is_written_as_all_ones() {
        assert_eq!(zero_means_all_ones(0), 0xFFFF);
        assert_eq!(zero_means_all_ones(1), 1);
        assert_ne!(zero_means_all_ones(0), 0);
    }

    /// The checksum property itself, both directions: the value on the wire is the sum
    /// over the datagram with the field cleared, and a receiver's sum over the same
    /// bytes with the field in place comes to zero. That second half is why a receiver
    /// can check it at all.
    #[test]
    fn a_computed_checksum_makes_the_sum_come_to_zero() {
        let packet = reply(FAKE, 53, CLIENT, 40000, b"body");
        assert_eq!(checksum(&packet[..20]), 0, "the IPv4 header checks out");

        let udp = &packet[20..];
        let written = be16(&packet, 26);
        let mut cleared = udp.to_vec();
        cleared[6..8].copy_from_slice(&[0, 0]);

        let mut pseudo = Vec::new();
        pseudo.extend_from_slice(&FAKE.octets());
        pseudo.extend_from_slice(&CLIENT.octets());
        pseudo.push(0);
        pseudo.push(IPPROTO_UDP);
        pseudo.extend_from_slice(&(udp.len() as u16).to_be_bytes());
        pseudo.extend_from_slice(&cleared);
        assert_eq!(
            checksum(&pseudo),
            written,
            "that sum is what went on the wire"
        );

        // The same bytes with the field back in place, which is what a receiver sums.
        const CHECKSUM_FIELD: usize = 12 + 6;
        pseudo[CHECKSUM_FIELD..CHECKSUM_FIELD + 2].copy_from_slice(&written.to_be_bytes());
        assert_eq!(checksum(&pseudo), 0, "and a receiver's sum comes to zero");
    }

    const FAKE6: Ipv6Addr = Ipv6Addr::new(0x2001, 0xdb8, 0, 0, 0, 0, 0, 0x53);
    const CLIENT6: Ipv6Addr = Ipv6Addr::new(0xfd00, 0, 0, 0, 0, 0, 0, 2);

    /// The v6 wire form: fixed forty-byte header, ports at the fixed offset, and a
    /// reply that parses back as the request's mirror image.
    #[test]
    fn a_v6_datagram_round_trips() {
        let packet = reply6(CLIENT6, 40000, FAKE6, 3478, b"a stun probe");
        assert_eq!(packet[0] >> 4, 6);
        assert_eq!(packet[6], IPPROTO_UDP, "next header, no ext walk");
        assert_eq!(packet[7], 64, "the hop limit a reply leaves with");
        let udp_len = packet.len() - IPV6_HDR;
        assert_eq!(be16(&packet, 4) as usize, udp_len, "the payload length");

        let d = parse6(&packet).expect("parse");
        assert_eq!(d.src, CLIENT6);
        assert_eq!(d.dst, FAKE6);
        assert_eq!(d.sport, 40000);
        assert_eq!(d.dport, 3478);
        assert_eq!(d.payload, b"a stun probe");
    }

    /// The v6 UDP checksum is mandatory — never elided the way v4's is — so a receiver's
    /// pseudo-header sum over what went out has to come to zero.
    #[test]
    fn a_v6_reply_checksum_sums_to_zero() {
        let packet = reply6(FAKE6, 3478, CLIENT6, 40000, b"payload");
        let udp = &packet[IPV6_HDR..];
        let written = be16(&packet, IPV6_HDR + 6);
        assert_ne!(written, 0, "a zero v6 checksum is illegal");

        let mut pseudo = Vec::new();
        pseudo.extend_from_slice(&FAKE6.octets());
        pseudo.extend_from_slice(&CLIENT6.octets());
        pseudo.extend_from_slice(&(udp.len() as u32).to_be_bytes());
        pseudo.extend_from_slice(&[0, 0, 0, IPPROTO_UDP]);
        pseudo.extend_from_slice(udp);
        assert_eq!(checksum(&pseudo), 0, "a receiver's sum comes to zero");
    }

    /// Every non-UDP next header is refused the same way — a fragment header among
    /// them, since the demux never walks extension headers.
    #[test]
    fn a_v6_packet_this_path_cannot_carry_is_named() {
        let good = reply6(CLIENT6, 40000, FAKE6, 53, b"payload");
        assert_eq!(parse6(&[]).unwrap_err(), Unusable::NotIpv4);
        assert_eq!(parse6(&[0u8; 12]).unwrap_err(), Unusable::NotIpv4);

        let mut v4 = good.clone();
        v4[0] = 0x45;
        assert_eq!(parse6(&v4).unwrap_err(), Unusable::NotIpv4);

        let mut tcp = good.clone();
        tcp[6] = 6;
        assert_eq!(parse6(&tcp).unwrap_err(), Unusable::NotUdp);
        let mut frag = good.clone();
        frag[6] = 44; // a fragment header is not walked
        assert_eq!(parse6(&frag).unwrap_err(), Unusable::NotUdp);

        let mut short = good.clone();
        short[4..6].copy_from_slice(&9999u16.to_be_bytes());
        assert_eq!(parse6(&short).unwrap_err(), Unusable::Truncated);
    }

    /// lwIP's marker decode accepts both u32 byte orders of `00 00 FF FF` — the
    /// `::ffff:` and `ffff::` forms alike — and nothing else.
    #[test]
    fn a_mapped_tail_decodes_both_marker_orders() {
        let mapped: Ipv6Addr = "::ffff:198.18.0.5".parse().expect("an address");
        assert_eq!(mapped_v6_tail(&mapped), Some(Ipv4Addr::new(198, 18, 0, 5)));
        let swapped = Ipv6Addr::new(0, 0, 0, 0, 0xffff, 0, 0xc612, 0x0005);
        assert_eq!(
            mapped_v6_tail(&swapped),
            Some(Ipv4Addr::new(198, 18, 0, 5)),
            "the other marker order the binary's DWORD2 test accepts"
        );
        assert_eq!(mapped_v6_tail(&FAKE6), None, "a real v6 has no tail");
    }

    /// `packetWithHeader:` — the reply is the stored header patched, so the
    /// request's identification, TTL and flags ride back out; only TOS clears.
    #[test]
    fn a_patched_reply_inherits_the_requests_ip_fields() {
        let mut request = reply(CLIENT, 40000, FAKE, 53, b"query");
        request[1] = 0xAB; // a request TOS the answer must not keep
        request[4..6].copy_from_slice(&0xBEEFu16.to_be_bytes()); // identification
        request[6..8].copy_from_slice(&0x8000u16.to_be_bytes()); // the reserved flag
        request[8] = 0xE1; // an odd TTL
        let request = fix_checksum(request);

        let answer = reply_with_header(&request[..28], b"answer").expect("a reply");
        assert_eq!(
            u16::from_be_bytes([answer[4], answer[5]]),
            0xBEEF,
            "the id rides back"
        );
        assert_eq!(
            u16::from_be_bytes([answer[6], answer[7]]) & 0xE000,
            0x8000,
            "flags too"
        );
        assert_eq!(answer[8], 0xE1, "and the TTL");
        assert_eq!(answer[1], 0, "but TOS is cleared");
        assert_eq!(checksum(&answer[..20]), 0, "the header sums");
        let d = parse(&answer).expect("the reply parses");
        assert_eq!(d.src, FAKE);
        assert_eq!(d.dst, CLIENT);
        assert_eq!((d.sport, d.dport), (53, 40000));
        assert_eq!(d.payload, b"answer");
    }

    /// The v6 arm keeps the flow label and hop limit and clears only the
    /// traffic class — `0xFFFF0FF0` on the first dword.
    #[test]
    fn a_patched_v6_reply_keeps_the_flow_label() {
        let mut request = reply6(CLIENT6, 40000, FAKE6, 3478, b"probe");
        request[1] = 0x0B; // traffic class high nibble; flow label below
        request[2..4].copy_from_slice(&[0xCD, 0xEF]); // a flow label
        request[7] = 0x39; // an odd hop limit
        let answer = reply_with_header(&request[..48], b"pong").expect("a reply");
        assert_eq!(answer[0] >> 4, 6);
        assert_eq!(
            [answer[1] & 0x0F, answer[2], answer[3]],
            [0x0B & 0x0F, 0xCD, 0xEF],
            "the flow label survives"
        );
        assert_eq!(answer[1] & 0xF0, 0, "the traffic class clears");
        assert_eq!(answer[7], 0x39, "the hop limit inherits");
        let d = parse6(&answer).expect("parses");
        assert_eq!(d.src, FAKE6);
        assert_eq!(d.dst, CLIENT6);
        assert_eq!(d.payload, b"pong");
    }

    /// The `nil` cases: no header, a truncated one, and a reply that would
    /// exceed `0xFFFE` bytes all answer nothing.
    #[test]
    fn a_patched_reply_refuses_the_same_shapes_the_original_does() {
        assert!(reply_with_header(&[], b"x").is_none(), "no header");
        let request = reply(CLIENT, 40000, FAKE, 53, b"q");
        assert!(
            reply_with_header(&request[..27], b"x").is_none(),
            "shorter than udpHeaderLength"
        );
        assert!(
            reply_with_header(&request[..28], &vec![0u8; 0xFFFE - 27]).is_none(),
            "the packet would exceed 0xFFFE"
        );
    }
}
