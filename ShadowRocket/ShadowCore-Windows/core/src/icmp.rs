//! ICMP destination-unreachable handling: `DLWUdpTunnel icmpPacket:`.
//!
//! When the client's stack refuses a UDP reply this tunnel delivered, it emits an
//! ICMP destination-unreachable into the tunnel carrying the refused packet. The
//! original reads the embedded remote-to-client datagram out of it, rebuilds the
//! relay key it was delivered under, and closes that flow immediately: the flow
//! the client just rejected has no reason to live.
//!
//! The packet is consumed either way - an unreachable that cannot be read is not
//! handed back to the stack, because the demux already routed every type-3 (IPv4)
//! or type-1 (IPv6) packet here. Only an ICMP unreachable is claimed at all; echo
//! and the rest of ICMP still belong to the stack.

use std::net::{Ipv4Addr, Ipv6Addr};

use crate::fakeip::FakeIp;
use crate::udp_packet;

/// What an ingress packet meant to the UDP tunnel.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Icmp {
    /// Not an ICMP packet this layer can claim. The packet is declined so the
    /// stack can have it — for the `icmp-auto-reply=false` echo arm it also
    /// stands for the parked raw-socket relay (`sendPacket4:host:`), so the
    /// client's ping simply times out.
    Foreign,
    /// A destination-unreachable the tunnel consumed without a teardown: a
    /// need-fragmentation report (IPv4 code 4), a malformed or non-UDP embedded
    /// packet, or one too short to read. The original drops these where it read
    /// them; they never reach the stack.
    Consumed,
    /// A destination-unreachable naming a flow: the relay key under which the
    /// refused reply was delivered. The caller closes whatever lives under it.
    TearDown(String),
    /// `DLWIcmpTunnel` — a packet the tunnel answers back towards the client:
    /// `mangleIcmpPacket:`'s in-place echo rewrite when `icmp-auto-reply` is
    /// on, or `unreachableIcmpPacket:`'s 48-byte port-unreachable when it is
    /// off and a fake destination maps no name.
    Reply(Vec<u8>),
}

/// The `icmpPacket:` contract: read an ICMP destination-unreachable and name the
/// flow it tears down.
///
/// The embedded datagram runs remote-to-client - it is the reply the client's
/// stack refused - so its *source* is the remote and its *source port* is the
/// remote's port, while its destination port is the client's. The key is the
/// same `host:port:sport` every relay socket is filed under.
///
/// `pool` is consulted for the embedded source exactly as `domainOfAddress:` was:
/// a fake address stands for the name it was minted for, so the key matches the
/// domain-keyed flow that delivered it.
/// map expires against.
///
/// `auto_reply` is `[General] icmp-auto-reply` — `DLWIcmpTunnel`'s gate. The
/// demux routes every IPv4 ICMP packet whose type byte (at the fixed offset
/// 20, the way `bytes+20` reads it) is not 3, and every ICMPv6 packet whose
/// type byte (fixed offset 40) is not 1, to the echo path.
pub fn inspect(packet: &[u8], pool: &FakeIp, auto_reply: bool) -> Icmp {
    let Some(&first) = packet.first() else {
        return Icmp::Foreign;
    };
    match first >> 4 {
        4 if packet.len() >= 21 && packet[9] == 1 && packet[20] != 3 => {
            echo4(packet, pool, auto_reply)
        }
        4 => unreachable4(packet, pool),
        6 if packet.len() >= 41 && packet[6] == 58 && packet[40] != 1 => {
            echo6(packet, pool, auto_reply)
        }
        6 => unreachable6(packet, pool),
        _ => Icmp::Foreign,
    }
}

/// `icmpAutoReply == YES` — `mangleIcmpPacket:`: rewrite the request in place
/// into its reply and hand it straight back. The original reads the ICMP type
/// at the fixed offset 20 and sizes the checksum to `length - 20`, so an IHL
/// larger than five still mangles those bytes — the quirk is kept.
fn echo4(packet: &[u8], pool: &FakeIp, auto_reply: bool) -> Icmp {
    if auto_reply {
        return mangle4(packet);
    }
    // `icmpAutoReply == NO`: a fake destination asks `domainOfAddress:` and
    // either rides a DNS lookup onto the raw-socket ping or, with no name
    // behind it, gets `unreachableIcmpPacket:`'s refusal. A real destination
    // goes to `sendPacket4:host:` — the raw ICMP socket this stack does not
    // open, so the request is declined and times out.
    let dst = Ipv4Addr::new(packet[16], packet[17], packet[18], packet[19]);
    if pool.contains(dst) && pool.domain_of(dst).is_none() {
        return unreachable_reply(packet);
    }
    Icmp::Foreign
}

/// The v6 half: `mangleIcmp6Packet:` when auto-reply is on. Off, a fake
/// destination takes the same `unreachableIcmpPacket:` refusal (the original
/// builds the v4-shaped answer even for a v6 input), and a real one goes to
/// `sendPacket6:` — parked with the raw socket.
fn echo6(packet: &[u8], pool: &FakeIp, auto_reply: bool) -> Icmp {
    if auto_reply {
        return mangle6(packet);
    }
    let mut o = [0u8; 16];
    o.copy_from_slice(&packet[24..40]);
    if pool.is_fake_ip(std::net::IpAddr::V6(Ipv6Addr::from(o))) {
        return unreachable_reply(packet);
    }
    Icmp::Foreign
}

/// `mangleIcmpPacket:` — swap src/dst (the `vrev64_s32` lane swap on bytes
/// 12..20), remap echo-class request types to their replies (8→0, 13→14,
/// 15→16; anything else keeps its type), zero then recompute the IPv4 header
/// checksum over `ihl*4` bytes and the ICMP checksum over `length - 20`.
fn mangle4(packet: &[u8]) -> Icmp {
    // `sub_1000210C0`'s word count is the IHL — its loop always covers at
    // least the fixed 20-byte header, so a degenerate nibble still sums 20.
    let ihl = (4 * usize::from(packet[0] & 0x0f)).max(20);
    if packet.len() < 24 || packet.len() < ihl {
        return Icmp::Foreign;
    }
    let mut out = packet.to_vec();
    out[12..16].copy_from_slice(&packet[16..20]);
    out[16..20].copy_from_slice(&packet[12..16]);
    out[20] = match out[20] {
        8 => 0,
        13 => 14,
        15 => 16,
        t => t,
    };
    out[10..12].copy_from_slice(&[0, 0]);
    out[22..24].copy_from_slice(&[0, 0]);
    let ip = udp_packet::checksum(&out[..ihl]);
    out[10..12].copy_from_slice(&ip.to_be_bytes());
    let icmp = udp_packet::checksum(&out[20..]);
    out[22..24].copy_from_slice(&icmp.to_be_bytes());
    Icmp::Reply(out)
}

/// `mangleIcmp6Packet:` — swap the two 16-byte addresses, remap 128→129 and
/// 139→140, and recompute the ICMPv6 checksum over the pseudo-header.
fn mangle6(packet: &[u8]) -> Icmp {
    if packet.len() < 44 {
        return Icmp::Foreign;
    }
    let mut out = packet.to_vec();
    out[8..24].copy_from_slice(&packet[24..40]);
    out[24..40].copy_from_slice(&packet[8..24]);
    out[40] = match out[40] {
        128 => 129,
        139 => 140,
        t => t,
    };
    out[42..44].copy_from_slice(&[0, 0]);
    let mut sum = Vec::with_capacity(36 + (packet.len() - 40));
    sum.extend_from_slice(&out[8..40]);
    sum.extend_from_slice(&((packet.len() - 40) as u32).to_be_bytes());
    sum.extend_from_slice(&[0, 0, 0, 58]);
    sum.extend_from_slice(&out[40..]);
    let icmp = udp_packet::checksum(&sum);
    out[42..44].copy_from_slice(&icmp.to_be_bytes());
    Icmp::Reply(out)
}

/// `unreachableIcmpPacket:` — a fresh 48-byte IPv4 packet: the original
/// header's first 20 bytes with src/dst swapped and proto forced to 1, then
/// ICMP type 3 code 3 over a zeroed body (`dataWithLength:48` zero-fills the
/// payload — the original datagram is never quoted).
fn unreachable_reply(packet: &[u8]) -> Icmp {
    if packet.len() < 20 {
        return Icmp::Foreign;
    }
    let mut out = vec![0u8; 48];
    out[..20].copy_from_slice(&packet[..20]);
    out[12..16].copy_from_slice(&packet[16..20]);
    out[16..20].copy_from_slice(&packet[12..16]);
    out[9] = 1;
    out[2..4].copy_from_slice(&48u16.to_be_bytes());
    out[20] = 3;
    out[21] = 3;
    out[10..12].copy_from_slice(&[0, 0]);
    // `sub_1000210C0` covers `ihl*4` bytes of the copied header — clamped to
    // the 48-byte frame the original's `dataWithLength:` hands it.
    let hdr = (usize::from(out[0] & 0x0f) * 4).min(out.len());
    let ip = udp_packet::checksum(&out[..hdr]);
    out[10..12].copy_from_slice(&ip.to_be_bytes());
    let icmp = udp_packet::checksum(&out[20..]);
    out[22..24].copy_from_slice(&icmp.to_be_bytes());
    Icmp::Reply(out)
}

/// `rejectPacket:type:` — the ICMP answer the tunnel writes back towards the
/// client for a datagram it refused: `type 0` is a port-unreachable (IPv4
/// 3/3, IPv6 1/4), `type 1` a time-exceeded (IPv4 11/0, IPv6 3/0). The answer
/// echoes the original header and its first payload bytes so the client's
/// stack can pin the refusal to the socket that sent it.
pub fn reject(packet: &[u8], expired: bool) -> Option<Vec<u8>> {
    match packet.first()? >> 4 {
        4 => reject4(packet, expired),
        6 => reject6(packet, expired),
        _ => None,
    }
}

/// `rejectPacket4:type:` — 56 bytes: a fresh IPv4 header with the addresses
/// swapped and proto 1, then the ICMP, then the original header and the first
/// eight bytes of its payload.
fn reject4(packet: &[u8], expired: bool) -> Option<Vec<u8>> {
    if packet.len() < 28 {
        return None;
    }
    let mut out = vec![0u8; 56];
    out[..20].copy_from_slice(&packet[..20]);
    // `vrev64_s32` on the address pair: new src is the original dst.
    out[12..16].copy_from_slice(&packet[16..20]);
    out[16..20].copy_from_slice(&packet[12..16]);
    out[9] = 1;
    out[2..4].copy_from_slice(&56u16.to_be_bytes());
    out[20] = if expired { 11 } else { 3 };
    out[21] = if expired { 0 } else { 3 };
    out[28..48].copy_from_slice(&packet[..20]);
    out[48..56].copy_from_slice(&packet[20..28]);
    // The copied header still carries the original checksum — the field is
    // zeroed before the fresh one is computed, same as `rejectPacket4:`.
    out[10..12].copy_from_slice(&[0, 0]);
    let ip = udp_packet::checksum(&out[..20]);
    out[10..12].copy_from_slice(&ip.to_be_bytes());
    let icmp = udp_packet::checksum(&out[20..]);
    out[22..24].copy_from_slice(&icmp.to_be_bytes());
    Some(out)
}

/// `rejectPacket6:type:` — 96 bytes: the v6 header with src/dst swapped,
/// payload length 56 and next header 58, then the ICMPv6 and the first 48
/// bytes of the original packet.
fn reject6(packet: &[u8], expired: bool) -> Option<Vec<u8>> {
    if packet.len() < 48 {
        return None;
    }
    let mut out = vec![0u8; 96];
    out[..40].copy_from_slice(&packet[..40]);
    out[8..24].copy_from_slice(&packet[24..40]);
    out[24..40].copy_from_slice(&packet[8..24]);
    out[4..6].copy_from_slice(&56u16.to_be_bytes());
    out[6] = 58;
    out[40] = if expired { 3 } else { 1 };
    out[41] = if expired { 0 } else { 4 };
    out[48..].copy_from_slice(&packet[..48]);
    // The ICMPv6 checksum covers the pseudo-header too.
    let mut sum = Vec::with_capacity(32 + 8 + 56);
    sum.extend_from_slice(&out[8..40]);
    sum.extend_from_slice(&56u32.to_be_bytes());
    sum.extend_from_slice(&[0, 0, 0, 58]);
    sum.extend_from_slice(&out[40..]);
    let icmp = udp_packet::checksum(&sum);
    out[42..44].copy_from_slice(&icmp.to_be_bytes());
    Some(out)
}

/// The IPv4 half: ICMP type 3 over an embedded IPv4 UDP datagram.
fn unreachable4(packet: &[u8], pool: &FakeIp) -> Icmp {
    let len = packet.len();
    // The outer header alone has to fit before anything can be read from it.
    if len < 20 {
        return Icmp::Foreign;
    }
    let ihl = 4 * usize::from(packet[0] & 0x0f);
    // An ICMP header behind the IPv4 one: without it there is no type to claim.
    if len < ihl + 8 {
        return Icmp::Foreign;
    }
    if packet[9] != 1 || packet[ihl] != 3 {
        return Icmp::Foreign;
    }
    // From here on the packet is consumed: the demux routed every type-3 here.
    // Need-fragmentation (code 4) is the one the original deliberately ignores.
    if packet[ihl + 1] == 4 {
        return Icmp::Consumed;
    }
    let embedded = ihl + 8;
    if packet[embedded] & 0xf0 != 0x40 {
        return Icmp::Consumed;
    }
    let embedded_ihl = 4 * usize::from(packet[embedded] & 0x0f);
    if len < embedded + embedded_ihl + 16 || packet[embedded + 9] != 17 {
        return Icmp::Consumed;
    }
    let remote = Ipv4Addr::new(
        packet[embedded + 12],
        packet[embedded + 13],
        packet[embedded + 14],
        packet[embedded + 15],
    );
    let name = pool
        .domain_of(remote)
        .map(str::to_string)
        .unwrap_or_else(|| remote.to_string());
    let udp = embedded + embedded_ihl;
    let port = u16::from_be_bytes([packet[udp], packet[udp + 1]]);
    let sport = u16::from_be_bytes([packet[udp + 2], packet[udp + 3]]);
    Icmp::TearDown(format!("{name}:{port}:{sport}"))
}

/// The IPv6 half: ICMPv6 type 1 over an embedded IPv6 UDP datagram.
fn unreachable6(packet: &[u8], pool: &FakeIp) -> Icmp {
    // 40 outer + 8 ICMPv6 + 40 embedded + 8 UDP = the smallest packet that can
    // carry a teardown; every offset below is fixed because IPv6 has no IHL.
    if packet.len() < 96 {
        return Icmp::Foreign;
    }
    if packet[6] != 58 || packet[40] != 1 {
        return Icmp::Foreign;
    }
    if packet[48] & 0xf0 != 0x60 || packet[54] != 17 {
        return Icmp::Consumed;
    }
    let mut octets = [0u8; 16];
    octets.copy_from_slice(&packet[56..72]);
    // An IPv4-mapped source names an IPv4 flow: the original asks the pool for
    // it with the mapped form's last word, exactly as the IPv4 path does. The
    // second mask ({FF,FF,00,00} at bytes 8-11) is the variant the binary also
    // accepts for a mapped address.
    let name = if octets[..8] == [0; 8]
        && (octets[8..12] == [0, 0, 0xff, 0xff] || octets[8..12] == [0xff, 0xff, 0, 0])
    {
        let remote = Ipv4Addr::new(octets[12], octets[13], octets[14], octets[15]);
        pool.domain_of(remote)
            .map(str::to_string)
            .unwrap_or_else(|| remote.to_string())
    } else {
        Ipv6Addr::from(octets).to_string()
    };
    let port = u16::from_be_bytes([packet[88], packet[89]]);
    let sport = u16::from_be_bytes([packet[90], packet[91]]);
    Icmp::TearDown(format!("{name}:{port}:{sport}"))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::fakeip::FakeIp;
    use std::net::Ipv4Addr;

    fn pool() -> FakeIp {
        FakeIp::parse("198.18.0.0/15").expect("the default pool parses")
    }

    /// Build the ICMPv4 unreachable the client's stack would emit: outer IPv4,
    /// ICMP type 3 with `code`, embedding `remote -> client` UDP. The original
    /// asks for 16 bytes past the embedded header, so the datagram carries a few
    /// payload bytes too.
    fn v4_unreachable(
        code: u8,
        remote: Ipv4Addr,
        client: Ipv4Addr,
        port: u16,
        sport: u16,
    ) -> Vec<u8> {
        let mut p = vec![0u8; 20 + 8 + 20 + 16];
        p[0] = 0x45;
        p[9] = 1;
        p[20] = 3;
        p[21] = code;
        let e = 28;
        p[e] = 0x45;
        p[e + 9] = 17;
        p[e + 12..e + 16].copy_from_slice(&remote.octets());
        p[e + 16..e + 20].copy_from_slice(&client.octets());
        let u = e + 20;
        p[u..u + 2].copy_from_slice(&port.to_be_bytes());
        p[u + 2..u + 4].copy_from_slice(&sport.to_be_bytes());
        p
    }

    /// The ICMPv6 form: fixed 40-byte headers throughout.
    fn v6_unreachable(remote: [u8; 16], client: [u8; 16], port: u16, sport: u16) -> Vec<u8> {
        let mut p = vec![0u8; 96];
        p[0] = 0x60;
        p[6] = 58;
        p[40] = 1;
        p[48] = 0x60;
        p[54] = 17;
        p[56..72].copy_from_slice(&remote);
        p[72..88].copy_from_slice(&client);
        p[88..90].copy_from_slice(&port.to_be_bytes());
        p[90..92].copy_from_slice(&sport.to_be_bytes());
        p
    }

    #[test]
    fn a_v4_unreachable_tears_down_the_flow_it_names() {
        let p = v4_unreachable(
            0,
            Ipv4Addr::new(93, 184, 216, 34),
            Ipv4Addr::new(198, 18, 0, 10),
            443,
            53000,
        );
        assert_eq!(
            inspect(&p, &pool(), true),
            Icmp::TearDown("93.184.216.34:443:53000".to_string()),
            "remote:sport-of-embedded:client-port, in the relay key's order"
        );
    }

    #[test]
    fn a_mapped_remote_names_the_domain_behind_it() {
        let mut pool = pool();
        let fake = pool.assign("a.test");
        let p = v4_unreachable(0, fake, Ipv4Addr::new(198, 18, 0, 10), 443, 53000);
        assert_eq!(
            inspect(&p, &pool, true),
            Icmp::TearDown("a.test:443:53000".to_string()),
            "the flow was filed under the name, so the key has to be too"
        );
    }

    #[test]
    fn need_fragmentation_is_consumed_without_a_teardown() {
        let p = v4_unreachable(
            4,
            Ipv4Addr::new(93, 184, 216, 34),
            Ipv4Addr::new(198, 18, 0, 10),
            443,
            53000,
        );
        assert_eq!(inspect(&p, &pool(), true), Icmp::Consumed);
    }

    #[test]
    fn malformed_and_foreign_packets_are_not_claimed() {
        assert_eq!(inspect(&[], &pool(), true), Icmp::Foreign);
        assert_eq!(
            inspect(&[0x45; 19], &pool(), true),
            Icmp::Foreign,
            "too short"
        );
        let mut not_icmp = vec![0u8; 40];
        not_icmp[0] = 0x45;
        not_icmp[9] = 17;
        assert_eq!(inspect(&not_icmp, &pool(), true), Icmp::Foreign);
    }

    #[test]
    fn an_echo_request_is_mangled_into_its_reply() {
        let mut echo = v4_udp(
            Ipv4Addr::new(198, 18, 0, 10),
            Ipv4Addr::new(93, 184, 216, 34),
            53000,
            443,
        );
        echo[9] = 1;
        echo[20] = 8; // echo request
        echo[21] = 0;
        let reply = inspect(&echo, &pool(), true);
        let Icmp::Reply(out) = reply else {
            panic!("an echo request answers, got {reply:?}");
        };
        assert_eq!(out[16..20], echo[12..16], "dst is the client's address");
        assert_eq!(out[12..16], echo[16..20], "src is the remote's");
        assert_eq!(out[20], 0, "echo reply");
        // The checksums are valid: sum the header and the ICMP body to zero.
        assert_eq!(udp_packet::checksum(&out[..20]), 0, "IP header checksum");
        assert_eq!(udp_packet::checksum(&out[20..]), 0, "ICMP checksum");
        // Timestamp and information requests remap the same way.
        let mut ts = echo.clone();
        ts[20] = 13;
        let Icmp::Reply(out) = inspect(&ts, &pool(), true) else {
            panic!("timestamp request answers");
        };
        assert_eq!(out[20], 14, "timestamp reply");
        ts[20] = 15;
        let Icmp::Reply(out) = inspect(&ts, &pool(), true) else {
            panic!("information request answers");
        };
        assert_eq!(out[20], 16, "information reply");
    }

    #[test]
    fn an_auto_reply_off_echo_refuses_an_unnamed_fake() {
        let mut echo = v4_udp(
            Ipv4Addr::new(198, 18, 0, 10),
            Ipv4Addr::new(198, 18, 9, 9),
            53000,
            443,
        );
        echo[9] = 1;
        echo[20] = 8;
        // A fake destination no name maps to: `unreachableIcmpPacket:`.
        let Icmp::Reply(out) = inspect(&echo, &pool(), false) else {
            panic!("a named fake still relays, an unnamed one refuses");
        };
        assert_eq!(out.len(), 48, "`dataWithLength:48`");
        assert_eq!(out[9], 1);
        assert_eq!(out[20], 3, "destination unreachable");
        assert_eq!(out[21], 3, "port unreachable");
        assert_eq!(u16::from_be_bytes([out[2], out[3]]), 48);
        // A fake with a name behind it rides the lookup+relay path — parked
        // with the raw socket — and a real destination goes to
        // `sendPacket4:host:` outright.
        let mut pool = pool();
        let named = pool.assign("ping.test");
        echo[16..20].copy_from_slice(&named.octets());
        assert_eq!(inspect(&echo, &pool, false), Icmp::Foreign);
        echo[16..20].copy_from_slice(&[93, 184, 216, 34]);
        assert_eq!(inspect(&echo, &pool, false), Icmp::Foreign);
    }

    #[test]
    fn a_v6_echo_request_is_mangled_into_its_reply() {
        let remote: [u8; 16] = [0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1];
        let mut p = v6_unreachable(remote, [0xfd; 16], 443, 53000);
        p[40] = 128;
        let Icmp::Reply(out) = inspect(&p, &pool(), true) else {
            panic!("a v6 echo request answers");
        };
        assert_eq!(out[40], 129, "echo reply");
        assert_eq!(&out[8..24], &p[24..40], "src is the remote's");
        assert_eq!(&out[24..40], &p[8..24], "dst is the client's");
        // The pseudo-header checksum sums to zero across the whole message.
        let mut sum = Vec::new();
        sum.extend_from_slice(&out[8..40]);
        sum.extend_from_slice(&((out.len() - 40) as u32).to_be_bytes());
        sum.extend_from_slice(&[0, 0, 0, 58]);
        sum.extend_from_slice(&out[40..]);
        assert_eq!(udp_packet::checksum(&sum), 0, "ICMPv6 checksum");
        p[40] = 139;
        let Icmp::Reply(out) = inspect(&p, &pool(), true) else {
            panic!("a node-information query answers");
        };
        assert_eq!(out[40], 140, "node information response");
    }

    #[test]
    fn a_consumed_unreachable_still_never_reaches_the_stack() {
        let mut bad = v4_unreachable(
            0,
            Ipv4Addr::new(93, 184, 216, 34),
            Ipv4Addr::new(198, 18, 0, 10),
            443,
            53000,
        );
        bad[28 + 9] = 6;
        assert_eq!(inspect(&bad, &pool(), true), Icmp::Consumed, "embedded TCP");
        bad[28] = 0x60;
        assert_eq!(
            inspect(&bad, &pool(), true),
            Icmp::Consumed,
            "embedded IPv6"
        );
    }

    #[test]
    fn a_v6_unreachable_tears_down_by_textual_address() {
        let remote: [u8; 16] = [0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1];
        let p = v6_unreachable(remote, [0; 16], 443, 53000);
        assert_eq!(
            inspect(&p, &pool(), true),
            Icmp::TearDown("2001:db8::1:443:53000".to_string())
        );
    }

    #[test]
    fn a_v4_mapped_v6_remote_asks_the_pool() {
        let mut pool = pool();
        let fake = pool.assign("v6.test");
        let mut remote = [0u8; 16];
        remote[10] = 0xff;
        remote[11] = 0xff;
        remote[12..16].copy_from_slice(&fake.octets());
        let p = v6_unreachable(remote, [0; 16], 443, 53000);
        assert_eq!(
            inspect(&p, &pool, true),
            Icmp::TearDown("v6.test:443:53000".to_string())
        );
    }

    #[test]
    fn v6_foreign_packets_are_not_claimed() {
        let remote: [u8; 16] = [0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1];
        let mut p = v6_unreachable(remote, [0; 16], 443, 53000);
        p[6] = 17;
        assert_eq!(inspect(&p, &pool(), true), Icmp::Foreign, "plain UDP");
        p[6] = 58;
        p[54] = 6;
        assert_eq!(
            inspect(&p, &pool(), true),
            Icmp::Consumed,
            "an unreachable over embedded TCP is still consumed"
        );
    }

    /// An IPv4 datagram the way `from_client` builds one, for the reject
    /// builder to echo.
    fn v4_udp(src: Ipv4Addr, dst: Ipv4Addr, sport: u16, dport: u16) -> Vec<u8> {
        let mut p = vec![0u8; 28];
        p[0] = 0x45;
        p[8] = 64;
        p[9] = 17;
        p[12..16].copy_from_slice(&src.octets());
        p[16..20].copy_from_slice(&dst.octets());
        p[20..22].copy_from_slice(&sport.to_be_bytes());
        p[22..24].copy_from_slice(&dport.to_be_bytes());
        p
    }

    /// `rejectPacket4:type:0` — the port-unreachable: addresses swapped,
    /// proto ICMP, the original header and its first payload bytes embedded.
    #[test]
    fn a_v4_reject_echoes_the_refused_datagram() {
        let packet = v4_udp(
            Ipv4Addr::new(10, 0, 0, 2),
            Ipv4Addr::new(93, 184, 216, 34),
            40000,
            443,
        );
        let answer = reject(&packet, false).expect("an answer");
        assert_eq!(answer.len(), 56);
        assert_eq!(answer[0] >> 4, 4, "still an IPv4 packet");
        assert_eq!(answer[9], 1, "proto icmp");
        assert_eq!(
            u16::from_be_bytes([answer[2], answer[3]]),
            56,
            "total length"
        );
        // src/dst swapped: the answer comes from the refused destination.
        assert_eq!(&answer[12..16], &[93, 184, 216, 34]);
        assert_eq!(&answer[16..20], &[10, 0, 0, 2]);
        assert_eq!((answer[20], answer[21]), (3, 3), "unreachable/port");
        // The embedded datagram is the original, verbatim.
        assert_eq!(&answer[28..48], &packet[..20]);
        assert_eq!(&answer[48..56], &packet[20..28]);
        // Both checksums verify against their contents.
        assert_eq!(udp_packet::checksum(&answer[..20]), 0, "ip checksum");
        assert_eq!(udp_packet::checksum(&answer[20..]), 0, "icmp checksum");
    }

    /// `type:1` is the time-exceeded variant the original also writes.
    #[test]
    fn a_v4_reject_with_type_1_is_time_exceeded() {
        let packet = v4_udp(
            Ipv4Addr::new(10, 0, 0, 2),
            Ipv4Addr::new(93, 184, 216, 34),
            40000,
            443,
        );
        let answer = reject(&packet, true).expect("an answer");
        assert_eq!((answer[20], answer[21]), (11, 0), "time-exceeded");
    }

    /// `rejectPacket6:type:0` — ICMPv6 destination-unreachable, code 4.
    #[test]
    fn a_v6_reject_echoes_the_refused_datagram() {
        let mut packet = vec![0u8; 48];
        packet[0] = 0x60;
        packet[6] = 17;
        packet[8..24]
            .copy_from_slice(&[0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1]);
        packet[24..40].copy_from_slice(&[0xfd, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2]);
        packet[40..42].copy_from_slice(&40000u16.to_be_bytes());
        packet[42..44].copy_from_slice(&443u16.to_be_bytes());
        let answer = reject(&packet, false).expect("an answer");
        assert_eq!(answer.len(), 96);
        assert_eq!(answer[0] >> 4, 6, "still an IPv6 packet");
        assert_eq!(answer[6], 58, "next header icmpv6");
        assert_eq!(
            u16::from_be_bytes([answer[4], answer[5]]),
            56,
            "payload length"
        );
        // src/dst swapped.
        assert_eq!(&answer[8..24], &packet[24..40]);
        assert_eq!(&answer[24..40], &packet[8..24]);
        assert_eq!((answer[40], answer[41]), (1, 4), "unreachable/port");
        assert_eq!(&answer[48..], &packet[..48], "the original embedded");
        // The ICMPv6 checksum covers the pseudo-header plus the message; a
        // valid one sums to zero over both.
        let mut sum = Vec::with_capacity(96);
        sum.extend_from_slice(&answer[8..40]);
        sum.extend_from_slice(&56u32.to_be_bytes());
        sum.extend_from_slice(&[0, 0, 0, 58]);
        sum.extend_from_slice(&answer[40..]);
        assert_eq!(udp_packet::checksum(&sum), 0, "icmp6 checksum verifies");
    }

    #[test]
    fn a_reject_only_answers_ip_packets() {
        assert_eq!(reject(&[], false), None);
        assert_eq!(reject(&[0x10; 40], false), None, "not an IP version");
        assert!(
            reject(&[0x45; 20], false).is_none(),
            "too short to embed a UDP header"
        );
    }
}
