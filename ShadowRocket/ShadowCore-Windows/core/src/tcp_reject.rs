//! `translateAndWritePackets:`'s dispatch-layer packet fate, before any
//! tunnel or the TCP stack sees the packet.
//!
//! Two arms live here:
//!
//! - `rejectTCPPacket4:`/`rejectTCPPacket6:` — a TCP segment to the
//!   black-hole address (`base + 4`, or its `::ffff:`-mapped form for
//!   IPv6) is refused where it is read: no pcb, no listener, no flow.
//!   The reply is a crafted RST — a bare RST (`seq` = the segment's
//!   acknowledgement number) when the incoming segment carried ACK,
//!   RST|ACK (`ack` = its sequence + payload + SYN + FIN consumed)
//!   otherwise.
//! - `writePackets:withProtocols:`'s default arm — a packet whose
//!   source equals its destination (IPv4 only), or one whose protocol
//!   no tunnel carries, is written back to the system unchanged. Here
//!   that is the claim layer's reply queue, which lands the packet back
//!   on the client stack as if the tunnel had delivered it.
//!
//! - `DLWLwipRouteManager`'s unrouted arm (`inputPacket:`'s block) — a
//!   TCP segment to `240.0.0.0/8`, or to the `"Shadowrocket"`-prefixed
//!   IPv6 shadow form whose tail's first byte is `240`, consults the
//!   route map and, missing, is answered at the dispatch with a crafted
//!   reset of its own shape: `RST|ACK` unconditionally, `seq` = the
//!   segment's acknowledgement number, `ack` = its sequence + 1.
//!   The map itself is never populated on this platform — `handleAddress:`
//!   only runs for `DLWTcpSocket::tun_connectToAddress:` type-5 sockets,
//!   the `createTCPConnectionThroughTunnelToEndpoint:` provider-API
//!   loopback, and L3 decisions here dial the backend's inner stack
//!   directly — so the unrouted arm is the whole observable contract.

use std::net::Ipv4Addr;

use crate::udp_packet::checksum; // one's-complement, pub(crate)

/// A packet the demux answers itself, instead of the stack.
pub enum Turn {
    /// `rejectTCPPacket4:`/`rejectTCPPacket6:`'s crafted reset.
    Rst(Vec<u8>),
    /// The default arm's echo: the packet written back unchanged.
    Echo(Vec<u8>),
}

/// `translateAndWritePackets:` — the checks that run ahead of the
/// protocol switch. IPv4: a `src == dst` packet goes straight back, and
/// anything that is not ICMP/TCP/UDP follows it. IPv6: only the
/// unowned-protocol arm exists — the source-equals-destination check is
/// an IPv4 quirk in the binary, not a general rule.
pub fn echo_back(packet: &[u8]) -> Option<Vec<u8>> {
    match *packet.first()? >> 4 {
        4 => {
            if packet.len() < 20 {
                return None;
            }
            if packet[12..16] == packet[16..20] {
                return Some(packet.to_vec());
            }
            match packet[9] {
                1 | 6 | 17 => None,
                _ => Some(packet.to_vec()),
            }
        }
        6 => {
            if packet.len() < 40 {
                return None;
            }
            match packet[6] {
                6 | 17 | 58 => None,
                _ => Some(packet.to_vec()),
            }
        }
        _ => None,
    }
}

/// The demux's TCP arm: a segment to the black hole earns the crafted
/// reset; every other segment is declined so the stack decides.
pub fn black_hole_rst(packet: &[u8], black_hole: Ipv4Addr) -> Option<Vec<u8>> {
    match *packet.first()? >> 4 {
        4 => {
            if packet.len() < 40 || packet[9] != 6 || packet[16..20] != black_hole.octets() {
                return None;
            }
            rst4(packet)
        }
        6 => {
            // The v6 arm only fires on the mapped form: first eight
            // bytes zero, then either byte order of the `00 00 FF FF`
            // lwIP marker, then the black hole's four.
            if packet.len() < 60 || packet[6] != 6 {
                return None;
            }
            let dst = &packet[24..40];
            let marker = &dst[8..12];
            if dst[..8] != [0; 8]
                || !(marker == [0, 0, 0xFF, 0xFF] || marker == [0xFF, 0xFF, 0, 0])
                || dst[12..16] != black_hole.octets()
            {
                return None;
            }
            rst6(packet)
        }
        _ => None,
    }
}

/// `handleSideStorePacket:` — the SideStore interop bounce, gated ahead of
/// the protocol switch on the app-group flag and the literal destination:
/// IPv4 to `10.7.0.1` (the dword the binary compares, `0x0100070A` on the
/// wire). The whole packet returns with its source and destination swapped
/// and the header checksum repaired — SideStore reads the bounce as proof
/// its tunnel is alive. The flag check stays with the caller, matching the
/// binary's `sideStoreCompatibility` guard.
pub fn side_store_echo(packet: &[u8]) -> Option<Vec<u8>> {
    if packet.first()? >> 4 != 4 || packet.len() < 20 {
        return None;
    }
    if packet[16..20] != [10, 7, 0, 1] {
        return None;
    }
    let mut out = packet.to_vec();
    out[12..16].copy_from_slice(&packet[16..20]);
    out[16..20].copy_from_slice(&packet[12..16]);
    out[10..12].fill(0);
    let ihl = ((out[0] as usize) & 0x0F) * 4;
    let sum = checksum(&out[..ihl.clamp(20, out.len())]);
    out[10..12].copy_from_slice(&sum.to_be_bytes());
    Some(out)
}

/// `shouldRouteIPv4Address:`/`shouldRouteIPv6Address:`'s unconditional
/// halves — the CGNAT range `100.64.0.0/10` and Tailscale's ULA
/// `fd7a:115c:a1e0::/48`. The subnet-route half needs a running Tailscale
/// socket, which this platform never has, so it is not consulted. The
/// caller checks the `tailscaleEnabled` flag, matching the demux.
pub fn is_tailscale_address(packet: &[u8]) -> bool {
    match packet.first().map(|b| b >> 4) {
        Some(4) => packet.len() >= 20 && packet[16] == 100 && (packet[17] & 0xC0) == 0x40,
        Some(6) => packet.len() >= 40 && packet[24..30] == [0xFD, 0x7A, 0x11, 0x5C, 0xA1, 0xE0],
        _ => false,
    }
}

/// `DLWLwipRouteManager`'s demux gate and unrouted answer, in one: the
/// gate is the same one `translateAndWritePackets:` runs — IPv4 TCP whose
/// destination's first octet is `240`, or IPv6 TCP whose destination is
/// the `"Shadowrocket"`-prefixed shadow form with `240` as the tail's
/// first byte. The route map this platform can never populate stands in
/// for the miss, so the answer is the crafted reset directly.
pub fn route_rst(packet: &[u8]) -> Option<Vec<u8>> {
    match *packet.first()? >> 4 {
        4 => {
            if packet.len() < 40 || packet[9] != 6 || packet[16] != 240 {
                return None;
            }
            let mut out = packet[..40].to_vec();
            out[12..16].copy_from_slice(&packet[16..20]);
            out[16..20].copy_from_slice(&packet[12..16]);
            out[2..4].copy_from_slice(&40u16.to_be_bytes());
            out[10..12].fill(0);
            // `sub_1000210C0` sums the header over its IHL — bounded by the
            // truncated frame for a packet that arrived with options.
            let ihl = ((out[0] as usize) & 0x0F) * 4;
            let ip_sum = checksum(&out[..ihl.clamp(20, out.len())]);
            out[10..12].copy_from_slice(&ip_sum.to_be_bytes());
            write_route_rst(&mut out, 20, &packet[20..40]);
            let mut pseudo = Vec::with_capacity(32);
            pseudo.extend_from_slice(&out[12..20]);
            pseudo.extend_from_slice(&[0, 6, 0, 20]);
            pseudo.extend_from_slice(&out[20..40]);
            out[36..38].copy_from_slice(&checksum(&pseudo).to_be_bytes());
            Some(out)
        }
        6 => {
            if packet.len() < 60 || packet[6] != 6 {
                return None;
            }
            let dst = &packet[24..40];
            if dst[..12] != b"Shadowrocket"[..] || dst[12] != 240 {
                return None;
            }
            let mut out = packet[..60].to_vec();
            out[8..24].copy_from_slice(&packet[24..40]);
            out[24..40].copy_from_slice(&packet[8..24]);
            out[4..6].copy_from_slice(&20u16.to_be_bytes());
            write_route_rst(&mut out, 40, &packet[40..60]);
            let mut pseudo = Vec::with_capacity(56);
            pseudo.extend_from_slice(&out[8..40]);
            pseudo.extend_from_slice(&20u32.to_be_bytes());
            pseudo.extend_from_slice(&[0, 0, 0, 6]);
            pseudo.extend_from_slice(&out[40..60]);
            out[56..58].copy_from_slice(&checksum(&pseudo).to_be_bytes());
            Some(out)
        }
        _ => None,
    }
}

/// `rejectTCPPacket4:` — a 40-byte frame: the copied header pair with
/// the addresses swapped, IHL and length normalised, and the TCP head
/// rebuilt as a reset.
fn rst4(packet: &[u8]) -> Option<Vec<u8>> {
    let ihl = (packet[0] as usize & 0x0F) * 4;
    if ihl < 20 || packet.len() < ihl + 14 {
        return None;
    }
    let total = u16::from_be_bytes([packet[2], packet[3]]) as u32;
    let flags_in = packet[33];
    let tcp_head = ((packet[ihl + 12] >> 2) & 0x3C) as u32;

    let mut out = packet[..40].to_vec();
    out[0] = (out[0] & 0xF0) | 5;
    out[2..4].copy_from_slice(&40u16.to_be_bytes());
    out[12..16].copy_from_slice(&packet[16..20]);
    out[16..20].copy_from_slice(&packet[12..16]);
    out[10..12].fill(0);
    let ip_sum = checksum(&out[..20]);
    out[10..12].copy_from_slice(&ip_sum.to_be_bytes());
    write_rst(
        &mut out,
        20,
        &packet[20..40],
        flags_in,
        total - ihl as u32 - tcp_head,
    );
    // IPv4 pseudo-header: swapped addresses, protocol 6, length 20.
    let mut pseudo = Vec::with_capacity(32);
    pseudo.extend_from_slice(&out[12..20]);
    pseudo.extend_from_slice(&[0, 6, 0, 20]);
    pseudo.extend_from_slice(&out[20..40]);
    out[36..38].copy_from_slice(&checksum(&pseudo).to_be_bytes());
    Some(out)
}

/// `rejectTCPPacket6:` — the same reset over a 60-byte IPv6 frame.
fn rst6(packet: &[u8]) -> Option<Vec<u8>> {
    let payload_len = u16::from_be_bytes([packet[4], packet[5]]) as u32;
    let flags_in = packet[53];
    let tcp_head = ((packet[52] >> 2) & 0x3C) as u32;

    let mut out = packet[..60].to_vec();
    out[8..24].copy_from_slice(&packet[24..40]);
    out[24..40].copy_from_slice(&packet[8..24]);
    out[4..6].copy_from_slice(&20u16.to_be_bytes());
    write_rst(
        &mut out,
        40,
        &packet[40..60],
        flags_in,
        payload_len - tcp_head,
    );
    // IPv6 pseudo-header: swapped addresses, length, next header 6.
    let mut pseudo = Vec::with_capacity(56);
    pseudo.extend_from_slice(&out[8..40]);
    pseudo.extend_from_slice(&20u32.to_be_bytes());
    pseudo.extend_from_slice(&[0, 0, 0, 6]);
    pseudo.extend_from_slice(&out[40..60]);
    out[56..58].copy_from_slice(&checksum(&pseudo).to_be_bytes());
    Some(out)
}

/// The shared TCP reset head at `off` in `out`: ports swapped, and the
/// sequence/acknowledgement pair the binary computes — a bare RST (`seq`
/// = the incoming acknowledgement) when the segment carried ACK, else
/// RST|ACK whose `ack` owns the consumed sequence space. `consumed` is
/// the segment's byte count: payload plus the SYN and FIN flags, which
/// each take one.
fn write_rst(out: &mut [u8], off: usize, tcp_in: &[u8], flags_in: u8, consumed: u32) {
    out[off..off + 2].copy_from_slice(&tcp_in[2..4]);
    out[off + 2..off + 4].copy_from_slice(&tcp_in[0..2]);
    if flags_in & 0x10 != 0 {
        out[off + 4..off + 8].copy_from_slice(&tcp_in[8..12]);
        out[off + 8..off + 12].fill(0);
        out[off + 13] = 0x04;
    } else {
        let seq_in = u32::from_be_bytes([tcp_in[4], tcp_in[5], tcp_in[6], tcp_in[7]]);
        // SYN and FIN each consume a sequence number of their own.
        let consumed = consumed + (flags_in & 0x01) as u32 + ((flags_in >> 1) & 0x01) as u32;
        out[off + 4..off + 8].fill(0);
        out[off + 8..off + 12].copy_from_slice(&seq_in.wrapping_add(consumed).to_be_bytes());
        out[off + 13] = 0x14;
    }
    out[off + 12] = (tcp_in[12] & 0x0F) | 0x50;
    out[off + 14..off + 20].fill(0);
}

/// The RouteManager arm's reset head — its own shape, not `write_rst`'s:
/// `RST|ACK` regardless of what the segment carried, `seq` copied from the
/// incoming acknowledgement field, `ack` one number past the incoming
/// sequence. The data-offset, window and urgent bytes keep whatever the
/// packet already had — the binary's inline block touches nothing else.
fn write_route_rst(out: &mut [u8], off: usize, tcp_in: &[u8]) {
    out[off..off + 2].copy_from_slice(&tcp_in[2..4]);
    out[off + 2..off + 4].copy_from_slice(&tcp_in[0..2]);
    out[off + 4..off + 8].copy_from_slice(&tcp_in[8..12]);
    let seq_in = u32::from_be_bytes([tcp_in[4], tcp_in[5], tcp_in[6], tcp_in[7]]);
    out[off + 8..off + 12].copy_from_slice(&seq_in.wrapping_add(1).to_be_bytes());
    out[off + 13] = 0x14;
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::Ipv4Addr;

    const HOLE: Ipv4Addr = Ipv4Addr::new(198, 18, 0, 4);

    /// A minimal IPv4+TCP SYN to `dst`, with the checksum a receiver
    /// would check already fixed.
    fn syn4(dst: Ipv4Addr, flags: u8) -> Vec<u8> {
        let mut p = vec![0u8; 40];
        p[0] = 0x45;
        p[2..4].copy_from_slice(&40u16.to_be_bytes());
        p[8] = 64;
        p[9] = 6;
        p[12..16].copy_from_slice(&[192, 168, 1, 7]);
        p[16..20].copy_from_slice(&dst.octets());
        let ip_sum = checksum(&p[..20]);
        p[10..12].copy_from_slice(&ip_sum.to_be_bytes());
        p[20..22].copy_from_slice(&40000u16.to_be_bytes());
        p[22..24].copy_from_slice(&443u16.to_be_bytes());
        p[24..28].copy_from_slice(&0x1111_2222u32.to_be_bytes());
        p[32] = 0x50;
        p[33] = flags;
        p
    }

    /// A minimal IPv6+TCP SYN to `dst`.
    fn syn6(dst: [u8; 16], flags: u8) -> Vec<u8> {
        let mut p = vec![0u8; 60];
        p[0] = 0x60;
        p[4..6].copy_from_slice(&20u16.to_be_bytes());
        p[6] = 6;
        p[7] = 64;
        p[8..24].copy_from_slice(&[0x20; 16]);
        p[24..40].copy_from_slice(&dst);
        p[40..42].copy_from_slice(&40000u16.to_be_bytes());
        p[42..44].copy_from_slice(&443u16.to_be_bytes());
        p[44..48].copy_from_slice(&0x3333_4444u32.to_be_bytes());
        p[52] = 0x50;
        p[53] = flags;
        p
    }

    #[test]
    fn a_syn_to_the_black_hole_earns_rst_ack() {
        let rst = black_hole_rst(&syn4(HOLE, 0x02), HOLE).expect("a reset");
        assert_eq!(rst.len(), 40);
        assert_eq!(rst[9], 6, "still TCP");
        assert_eq!(&rst[12..16], &HOLE.octets(), "the hole answers");
        assert_eq!(&rst[16..20], &[192, 168, 1, 7], "back to the client");
        // Ports swapped: the reply speaks from 443 to 40000.
        let mut ports = [0u8; 4];
        ports[..2].copy_from_slice(&443u16.to_be_bytes());
        ports[2..].copy_from_slice(&40000u16.to_be_bytes());
        assert_eq!(&rst[20..24], &ports);
        // SYN (no ACK in): seq = 0, ack = seq + 1 (SYN consumes one).
        assert_eq!(&rst[24..28], &[0, 0, 0, 0]);
        assert_eq!(
            u32::from_be_bytes(rst[28..32].try_into().unwrap()),
            0x1111_2223
        );
        assert_eq!(rst[33], 0x14, "RST|ACK");
        assert_eq!(rst[32] & 0xF0, 0x50, "20-byte TCP head");
        // Both checksums must verify against the wire bytes.
        assert_eq!(checksum(&rst[..20]), 0, "the header checksum is right");
        let mut pseudo = Vec::new();
        pseudo.extend_from_slice(&rst[12..20]);
        pseudo.extend_from_slice(&[0, 6, 0, 20]);
        pseudo.extend_from_slice(&rst[20..40]);
        assert_eq!(checksum(&pseudo), 0, "the TCP checksum is right");
    }

    #[test]
    fn an_ack_segment_earns_a_bare_rst() {
        let rst = black_hole_rst(&syn4(HOLE, 0x10), HOLE).expect("a reset");
        assert_eq!(rst[33], 0x04, "RST only — the segment itself had ACK");
        // seq = the incoming acknowledgement field (zero in the fixture).
        assert_eq!(&rst[24..28], &[0, 0, 0, 0]);
        assert_eq!(&rst[28..32], &[0, 0, 0, 0], "no ack is owed");
    }

    #[test]
    fn a_mapped_v6_black_hole_syn_earns_rst_ack() {
        let mut dst = [0u8; 16];
        dst[8..12].copy_from_slice(&[0, 0, 0xFF, 0xFF]);
        dst[12..16].copy_from_slice(&HOLE.octets());
        let rst = black_hole_rst(&syn6(dst, 0x02), HOLE).expect("a reset");
        assert_eq!(rst.len(), 60);
        assert_eq!(rst[6], 6);
        assert_eq!(&rst[8..24], &dst, "the hole answers");
        assert_eq!(&rst[24..40], &[0x20; 16], "back to the client");
        assert_eq!(u16::from_be_bytes([rst[4], rst[5]]), 20);
        assert_eq!(rst[53], 0x14);
        let mut pseudo = Vec::new();
        pseudo.extend_from_slice(&rst[8..40]);
        pseudo.extend_from_slice(&20u32.to_be_bytes());
        pseudo.extend_from_slice(&[0, 0, 0, 6]);
        pseudo.extend_from_slice(&rst[40..60]);
        assert_eq!(checksum(&pseudo), 0);
    }

    #[test]
    fn the_other_marker_byte_order_resets_too() {
        let mut dst = [0u8; 16];
        dst[8..12].copy_from_slice(&[0xFF, 0xFF, 0, 0]);
        dst[12..16].copy_from_slice(&HOLE.octets());
        assert!(black_hole_rst(&syn6(dst, 0x02), HOLE).is_some());
    }

    #[test]
    fn ordinary_tcp_is_left_to_the_stack() {
        let real: Ipv4Addr = Ipv4Addr::new(203, 0, 113, 9);
        assert!(black_hole_rst(&syn4(real, 0x02), HOLE).is_none());
        // An unmapped v6 destination is not the hole either.
        let mut dst = [0u8; 16];
        dst[15] = 9;
        assert!(black_hole_rst(&syn6(dst, 0x02), HOLE).is_none());
        // A mapped v6 member that is not the hole flows like v6.
        dst[8..12].copy_from_slice(&[0, 0, 0xFF, 0xFF]);
        dst[12..16].copy_from_slice(&[198, 18, 0, 9]);
        assert!(black_hole_rst(&syn6(dst, 0x02), HOLE).is_none());
        // UDP to the hole is the UDP arm's problem, not this one's.
        let mut udp = syn4(HOLE, 0x02);
        udp[9] = 17;
        assert!(black_hole_rst(&udp, HOLE).is_none());
    }

    #[test]
    fn echo_back_covers_src_eq_dst_and_unowned_protocols() {
        let mut p = syn4(HOLE, 0x02);
        let src = p[12..16].to_vec();
        p[16..20].copy_from_slice(&src);
        assert!(echo_back(&p).is_some(), "src == dst echoes");
        let mut gre = syn4(HOLE, 0x02);
        gre[9] = 47;
        assert!(echo_back(&gre).is_some(), "GRE is nobody's tunnel");
        let mut v6 = syn6([0x20; 16], 0x02);
        v6[6] = 47;
        assert!(echo_back(&v6).is_some(), "GRE6 is nobody's tunnel");
        // TCP, UDP, ICMP stay with the stack and the tunnels.
        assert!(echo_back(&syn4(HOLE, 0x02)).is_none());
        let mut u = syn4(HOLE, 0x02);
        u[9] = 17;
        assert!(echo_back(&u).is_none());
        assert!(echo_back(&syn6([0x20; 16], 0x02)).is_none());
    }

    /// The shadow-route gate: TCP to `240/8` is the RouteManager's, and with
    /// the route table this platform never populates the answer is always
    /// the crafted reset — `RST|ACK` unconditionally, not `write_rst`'s
    /// ACK-conditioned shape.
    #[test]
    fn a_syn_to_a_shadow_address_earns_the_route_reset() {
        let dst: Ipv4Addr = Ipv4Addr::new(240, 0, 0, 7);
        let rst = route_rst(&syn4(dst, 0x02)).expect("a reset");
        assert_eq!(rst.len(), 40);
        assert_eq!(&rst[12..16], &dst.octets(), "the shadow answers");
        assert_eq!(&rst[16..20], &[192, 168, 1, 7], "back to the client");
        assert_eq!(rst[33], 0x14, "RST|ACK — always this flag");
        // seq = the incoming ack field (zero on a SYN); ack = seq + 1.
        assert_eq!(&rst[24..28], &[0, 0, 0, 0]);
        assert_eq!(
            u32::from_be_bytes(rst[28..32].try_into().unwrap()),
            0x1111_2223
        );
        assert_eq!(checksum(&rst[..20]), 0, "the header checksum is right");
        let mut pseudo = Vec::new();
        pseudo.extend_from_slice(&rst[12..20]);
        pseudo.extend_from_slice(&[0, 6, 0, 20]);
        pseudo.extend_from_slice(&rst[20..40]);
        assert_eq!(checksum(&pseudo), 0, "the TCP checksum is right");
    }

    /// An ACK-bearing segment gets the same `RST|ACK` — where `write_rst`
    /// would have sent a bare RST, the route arm copies the incoming ack
    /// into seq and still owns seq + 1.
    #[test]
    fn an_ack_segment_earns_rst_ack_from_the_route_arm() {
        let mut p = syn4(Ipv4Addr::new(240, 1, 2, 3), 0x10);
        p[28..32].copy_from_slice(&0x9999_0000u32.to_be_bytes()); // an ack field
        let rst = route_rst(&p).expect("a reset");
        assert_eq!(rst[33], 0x14, "RST|ACK even for an ACK segment");
        assert_eq!(
            u32::from_be_bytes(rst[24..28].try_into().unwrap()),
            0x9999_0000,
            "seq is the segment's own acknowledgement"
        );
        assert_eq!(
            u32::from_be_bytes(rst[28..32].try_into().unwrap()),
            0x1111_2223,
            "ack owns one number past its sequence"
        );
    }

    /// The v6 shadow form is `"Shadowrocket"` plus a tail whose first byte
    /// is 240 — the demux's exact gate; a plain v6 240-prefixed address is
    /// not it.
    #[test]
    fn the_v6_shadow_form_resets_and_a_plain_v6_does_not() {
        let mut dst = [0u8; 16];
        dst[..12].copy_from_slice(b"Shadowrocket");
        dst[12] = 240;
        dst[15] = 9;
        let rst = route_rst(&syn6(dst, 0x02)).expect("a reset");
        assert_eq!(rst.len(), 60);
        assert_eq!(&rst[8..24], &dst, "the shadow answers");
        assert_eq!(&rst[24..40], &[0x20; 16]);
        assert_eq!(rst[53], 0x14);
        assert_eq!(
            u32::from_be_bytes(rst[48..52].try_into().unwrap()),
            0x3333_4445,
            "ack = seq + 1"
        );

        dst[12] = 241;
        assert!(
            route_rst(&syn6(dst, 0x02)).is_none(),
            "tail byte is the gate"
        );
        let mut plain = [0u8; 16];
        plain[0] = 240;
        assert!(
            route_rst(&syn6(plain, 0x02)).is_none(),
            "a v6 address that merely starts with 240 is not the shadow form"
        );
        // UDP to a shadow address is not the TCP arm's business.
        let mut udp = syn4(Ipv4Addr::new(240, 0, 0, 1), 0x02);
        udp[9] = 17;
        assert!(route_rst(&udp).is_none());
    }

    /// `handleSideStorePacket:` — a packet to 10.7.0.1 returns with its
    /// addresses swapped and the checksum repaired, whatever its protocol.
    #[test]
    fn a_sidestore_probe_bounces_with_swapped_addresses() {
        let probe = syn4(Ipv4Addr::new(10, 7, 0, 1), 0x02);
        let back = side_store_echo(&probe).expect("a bounce");
        assert_eq!(back.len(), probe.len(), "the whole packet returns");
        assert_eq!(&back[12..16], &[10, 7, 0, 1], "the probe address speaks");
        assert_eq!(&back[16..20], &[192, 168, 1, 7], "back to the client");
        assert_eq!(checksum(&back[..20]), 0, "the checksum is repaired");

        // Only the literal address bounces; v6 and other v4 dsts do not.
        assert!(side_store_echo(&syn4(Ipv4Addr::new(10, 7, 0, 2), 0x02)).is_none());
        let mut dst6 = [0u8; 16];
        dst6[12..16].copy_from_slice(&[10, 7, 0, 1]);
        assert!(side_store_echo(&syn6(dst6, 0x02)).is_none());
    }

    /// The tailnet ranges the demux claims unconditionally: `100.64/10` and
    /// `fd7a:115c:a1e0::/48` — the boundaries and the misses.
    #[test]
    fn the_tailnet_ranges_match_the_binarys_tests() {
        // 100.64.0.0/10: dst[0]==100 && (dst[1]&0xC0)==0x40 — edges included.
        assert!(is_tailscale_address(&syn4(
            Ipv4Addr::new(100, 64, 0, 1),
            0x02
        )));
        assert!(is_tailscale_address(&syn4(
            Ipv4Addr::new(100, 127, 255, 254),
            0x02
        )));
        assert!(!is_tailscale_address(&syn4(
            Ipv4Addr::new(100, 128, 0, 1),
            0x02
        )));
        assert!(!is_tailscale_address(&syn4(
            Ipv4Addr::new(100, 63, 255, 255),
            0x02
        )));
        assert!(!is_tailscale_address(&syn4(
            Ipv4Addr::new(99, 64, 0, 1),
            0x02
        )));

        // fd7a:115c:a1e0::/48 — the Tailscale ULA prefix.
        let mut dst6 = [0u8; 16];
        dst6[..6].copy_from_slice(&[0xFD, 0x7A, 0x11, 0x5C, 0xA1, 0xE0]);
        assert!(is_tailscale_address(&syn6(dst6, 0x02)));
        dst6[5] = 0xE1;
        assert!(!is_tailscale_address(&syn6(dst6, 0x02)));
    }
}
