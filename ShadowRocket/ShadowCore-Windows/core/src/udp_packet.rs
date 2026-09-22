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

use std::net::Ipv4Addr;

/// The protocol number for UDP.
pub const IPPROTO_UDP: u8 = 17;
/// The smallest IPv4 header there can be, in bytes.
const IPV4_MIN: usize = 20;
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
fn datagram_checksum(src: Ipv4Addr, dst: Ipv4Addr, udp: &[u8]) -> u16 {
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
}
