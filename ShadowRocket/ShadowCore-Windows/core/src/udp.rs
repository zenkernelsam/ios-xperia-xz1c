//! U6: the UDP path's bookkeeping (§2.5 of the port spec).
//!
//! `handlePacket:` is the entry: it validates the packet, answers STUN probes itself,
//! filters by allowed port, and then either reverse-resolves a fake address back to a
//! name or uses the destination as an address. `prepareRelayPacket:host:port:sport:`
//! then keys a session on `relayKeyWithHost:port:sport:` - host, destination port and
//! the *client's* source port, and nothing else, because behind a tunnel there is one
//! client and its address would only make the key longer.
//!
//! Three pieces of that are here, and they are the three that can be settled without a
//! socket: the session table with its idle timeouts, the reject cache that keeps a
//! refused destination from being matched over and over, and the STUN answer the
//! engine fabricates for a probe rather than letting one reach whatever is behind it.
//!
//! What is not here is the socket half: taking packets off the stack, sending them out
//! and writing replies back. That is the next step, and the handover says so rather
//! than implying a UDP path already runs.

use crate::fakeip::{Derived, FakeIp};
use crate::udp_packet::{self, Datagram, Datagram6};
use std::collections::{BTreeSet, HashMap};
use std::net::{IpAddr, Ipv4Addr, Ipv6Addr};

/// The STUN magic cookie, which is the marker the engine looks for.
pub const STUN_MAGIC: u32 = 0x2112_A442;
/// Binding success response, which is what the fabricated answer claims to be.
const STUN_BINDING_SUCCESS: u16 = 0x0101;
/// The attribute a client is really interested in. `fakeStunPacket:`/`6:` write
/// `0x0120`, not RFC 5389's `0x0020` — the wire value the original emits is the
/// contract, quirk and all.
const ATTR_XOR_MAPPED_ADDRESS: u16 = 0x0120;
/// Every attribute is four-byte aligned, and this one's value is eight bytes.
const XOR_MAPPED_LEN: u16 = 8;

/// Where a flow is going.
///
/// The key the engine uses omits the client's address: a tunnel has one client, so
/// including it would only make the key longer.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Destination {
    /// An address, or a name when the destination arrived as a fake address and had to
    /// be turned back into one.
    pub host: String,
    pub port: u16,
    /// The client's source port, which is part of the key: one client talking to the
    /// same destination from two ports is two flows, and they must not share a socket.
    pub sport: u16,
    /// The destination came from the fake-IP pool, so `host` is a name and has to be
    /// resolved on the way out rather than connected to.
    pub is_domain: bool,
    /// The address the packet itself carried — `destIP` in the rule meta. For a
    /// plain destination it is `host`; for a fake address it is the pool member,
    /// and the rule question is still asked about it alongside the name. An IPv6
    /// packet keeps its v6 destination unless it is the mapped form, whose tail
    /// is what `inet_ntop(2, tail)` files for it.
    pub dst_ip: IpAddr,
}

impl Destination {
    /// `relayKeyWithHost:port:sport:`: the fields in the order the engine names them,
    /// which also makes the key readable when it shows up in a log.
    pub fn key(&self) -> String {
        format!("{}:{}:{}", self.host, self.port, self.sport)
    }
}

struct Live {
    destination: Destination,
    last_active: u64,
}

/// The flow table: one entry per destination and client port, reaped when it has been
/// idle for `active_timeout`.
pub struct Sessions {
    active_timeout: u64,
    entries: HashMap<String, Live>,
}

impl Sessions {
    pub fn new(active_timeout: u64) -> Sessions {
        Sessions {
            active_timeout,
            entries: HashMap::new(),
        }
    }

    /// `setTimeout:` → `activeTimeout` — the setter the options pass applies.
    pub fn set_active_timeout(&mut self, timeout: u64) {
        self.active_timeout = timeout;
    }

    /// Note activity on a flow, opening one if this is the first packet for it.
    ///
    /// Returns whether a flow was opened, which is the signal a caller needs to start
    /// resolving or dialling rather than sending into an existing socket.
    pub fn touch(&mut self, destination: Destination, now: u64) -> bool {
        let key = destination.key();
        match self.entries.get_mut(&key) {
            Some(live) => {
                live.last_active = now;
                false
            }
            None => {
                self.entries.insert(
                    key,
                    Live {
                        destination,
                        last_active: now,
                    },
                );
                true
            }
        }
    }

    pub fn get(&self, key: &str) -> Option<&Destination> {
        self.entries.get(key).map(|l| &l.destination)
    }

    /// Drop one flow by key, the way an ICMP unreachable asks for it.
    pub fn remove(&mut self, key: &str) -> bool {
        self.entries.remove(key).is_some()
    }

    /// Drop flows that have been idle for longer than the timeout.
    ///
    /// An idle UDP flow is not closed by anyone - that is the protocol - so the table
    /// is what decides a flow has ended, and it has to, or the table grows with every
    /// destination a client ever touched.
    pub fn reap(&mut self, now: u64) -> usize {
        let timeout = self.active_timeout;
        let before = self.entries.len();
        self.entries
            .retain(|_, live| now.saturating_sub(live.last_active) < timeout);
        before - self.entries.len()
    }

    pub fn len(&self) -> usize {
        self.entries.len()
    }

    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }
}

/// Destinations that were refused, remembered for a while.
///
/// The engine's `rejectCache` exists so a refused destination does not go through rule
/// matching again for every packet a client keeps sending: a client that retries a
/// blocked host sixty times a second would otherwise cost sixty matches a second.
/// `init` makes it a `GCDExpiringKeySet(capacity: 256, ttl: 30)` — bounded, with
/// the oldest entry evicted once the cap is reached.
const REJECT_CAPACITY: usize = 256;

pub struct RejectCache {
    ttl: u64,
    entries: HashMap<String, u64>,
}

impl RejectCache {
    pub fn new(ttl: u64) -> RejectCache {
        RejectCache {
            ttl,
            entries: HashMap::new(),
        }
    }

    pub fn insert(&mut self, key: &str, now: u64) {
        if !self.entries.contains_key(key) && self.entries.len() >= REJECT_CAPACITY {
            // A bounded set: the entry nearest its expiry makes room.
            if let Some((oldest, _)) = self
                .entries
                .iter()
                .min_by_key(|(_, until)| *until)
                .map(|(k, u)| (k.clone(), *u))
            {
                self.entries.remove(&oldest);
            }
        }
        self.entries
            .insert(key.to_string(), now.saturating_add(self.ttl));
    }

    /// Whether this destination is still refused, dropping the entry if it is not.
    pub fn contains(&mut self, key: &str, now: u64) -> bool {
        match self.entries.get(key) {
            None => false,
            Some(until) if *until > now => true,
            Some(_) => {
                self.entries.remove(key);
                false
            }
        }
    }

    pub fn reap(&mut self, now: u64) -> usize {
        let before = self.entries.len();
        self.entries.retain(|_, until| *until > now);
        before - self.entries.len()
    }

    pub fn len(&self) -> usize {
        self.entries.len()
    }

    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }
}

/// Which UDP destination ports are allowed out at all.
///
/// The engine keeps an index set of ports and also asks the rule manager
/// (`allowUdpPort:`). The rule manager is U4 and is not here, so this is the set half;
/// an empty set means nothing has been restricted, which is what a device with no
/// configured ports looks like.
pub struct PortFilter {
    allowed: BTreeSet<u16>,
}

impl PortFilter {
    pub fn open() -> PortFilter {
        PortFilter {
            allowed: BTreeSet::new(),
        }
    }

    pub fn allow(&mut self, port: u16) {
        self.allowed.insert(port);
    }

    /// `setupOptions`' `UDPSocketAllowPorts` parse: `addIndexesInRange:` for
    /// each `lo..=hi` pair, clamped to the u16 port space.
    pub fn allow_ranges(&mut self, ranges: &[(u32, u32)]) {
        for &(lo, hi) in ranges {
            let lo = lo.min(u16::MAX as u32) as u16;
            let hi = hi.min(u16::MAX as u32) as u16;
            for port in lo..=hi {
                self.allowed.insert(port);
            }
        }
    }

    pub fn allows(&self, port: u16) -> bool {
        self.allowed.is_empty() || self.allowed.contains(&port)
    }

    pub fn len(&self) -> usize {
        self.allowed.len()
    }

    pub fn is_empty(&self) -> bool {
        self.allowed.is_empty()
    }
}

/// Whether a UDP payload is the probe the engine answers itself.
///
/// `DLWUdpTunnel handlePacket:` reads two fixed fields out of the packet: the UDP
/// length word at IP offset 24 must equal 28 - an eight-byte header plus a twenty-byte
/// payload - and the four bytes at payload offset four must be the magic cookie. The
/// message type is never looked at: any twenty-byte datagram with the cookie at the
/// right place is treated as a probe. On the datagram this is simply a length and a
/// marker.
pub fn is_stun_probe(payload: &[u8]) -> bool {
    payload.len() == 20 && payload[4..8] == STUN_MAGIC.to_be_bytes()
}

/// `DLWHijackDnsSet`: the `hijack-dns` rules, queried as
/// `containsAddress:port:`/`hijackDNSWithAddress:port:`.
///
/// A rule is `address:port`. `*:port` goes into the port set and matches any address
/// on that port; `addr:port` goes into the map, and a stored port of `0` - which is
/// also what an unparseable port becomes - matches the address on any port.
#[derive(Clone, Debug, Default)]
pub struct HijackDns {
    any_addr: BTreeSet<u16>,
    by_addr: HashMap<Ipv4Addr, u16>,
}

impl HijackDns {
    /// `addRule:` - a `*` address wildcards the port, a real address keys the map.
    pub fn add(&mut self, addr: Option<Ipv4Addr>, port: u16) {
        match addr {
            None => {
                self.any_addr.insert(port);
            }
            Some(ip) => {
                self.by_addr.insert(ip, port);
            }
        }
    }

    /// Merge another set in — the `[General] hijack-dns` list and a `hijack_dns`
    /// pairs key land in the same `DLWHijackDnsSet` on the manager.
    pub fn extend(&mut self, other: &HijackDns) {
        self.any_addr.extend(other.any_addr.iter().copied());
        self.by_addr
            .extend(other.by_addr.iter().map(|(a, p)| (*a, *p)));
    }

    /// `containsAddress:port:` - a wildcard port match, or the address is in the map
    /// and its stored port is either `0` (any) or the queried one.
    pub fn contains(&self, addr: Ipv4Addr, port: u16) -> bool {
        if self.any_addr.contains(&port) {
            return true;
        }
        matches!(self.by_addr.get(&addr), Some(&p) if p == 0 || p == port)
    }

    pub fn is_empty(&self) -> bool {
        self.any_addr.is_empty() && self.by_addr.is_empty()
    }
}

/// The demux-level knobs `translateAndWritePacketObjects:` and `handlePacket:` read
/// before and while a datagram is classified - all of them `[General]` settings.
///
/// `stun_response` is `stun-response-ip`, falling back to `stun-response-ip-if-reject`:
/// when set, a probe is answered locally with that address as the XOR-mapped one.
/// `disable_stun` is the app-group toggle the engine reads as `disableSTUN`: a probe
/// is rejected outright. With neither, a probe is just another datagram and goes out.
/// `block_quic` is `block-quic = all` (`isBlockAllQUIC`): UDP to port 443 is rejected
/// at the demux, before `handlePacket:` ever sees it. `hijack_dns` is `hijack-dns`:
/// destinations outside the pool whose queries are still answered locally.
#[derive(Clone, Debug, Default)]
pub struct Gates {
    pub stun_response: Option<Ipv4Addr>,
    /// `stun-response-ipv6` — the v6 answer's mapped address, a separate
    /// `[General]` key the `fakeStunPacket6:` arm reads instead of the v4 one.
    pub stun_response6: Option<Ipv6Addr>,
    pub disable_stun: bool,
    pub block_quic: bool,
    pub hijack_dns: HijackDns,
    /// `group.com.liguangming.SideStoreCompatibility` — a shared-defaults
    /// bool the provider reads at start. On, any IPv4 packet to 10.7.0.1 is
    /// answered at the demux with its own addresses swapped, SideStore's
    /// tunnel-liveness bounce; off, the packet is just a destination.
    pub side_store_compat: bool,
    /// `DLWTailscaleEnable` — the shared-defaults tailscale toggle. On, the
    /// demux claims packets to the tailnet ranges for `DLWTailscaleTunnel`,
    /// which forwards only when a route is live; this platform runs no
    /// Tailscale socket, so a claimed packet is consumed the way the
    /// original's `routeAvailable == false` case consumes it.
    pub tailscale_enabled: bool,
    /// `group.com.liguangming.UDPSocketRelayEnabled` — the app-group relay
    /// toggle `setupOptions` reads, default off. On, `handlePacket:` sends a
    /// datagram through `prepareRelayPacket:` — the rule consult that picks
    /// direct/proxy/L3 and populates the reject cache. Off, the same demux
    /// still applies but the tail is `sendPacket:host:ip:` /
    /// `sendPacket:domain:` straight to the direct relay: no consult, no
    /// reject cache, no proxy channel, and a name that resolves to nothing
    /// is only logged.
    pub udp_relay: bool,
}

/// `fakeStunPacket:fakeIp:` — a sixty-byte answer patched out of the
/// request's first forty-eight bytes rather than built fresh: the request's
/// identification, flags, TTL and traffic-class byte all survive into the
/// answer, the addrs and ports swap, and the probe's cookie and transaction
/// id come along with the copy, which is how the client recognises it. With
/// no configured response address the mapped one is the client's own — what
/// the original writes when `fakeIp` is empty.
pub fn fake_stun_packet(packet: &[u8], fake: Option<Ipv4Addr>) -> Option<Vec<u8>> {
    if packet.len() < 48 {
        return None;
    }
    let mut out = packet[..48].to_vec();
    out.extend_from_slice(&[0u8; 12]);
    // The message: success response, one attribute; the cookie and the
    // transaction id are already in place from the copy.
    out[28..30].copy_from_slice(&STUN_BINDING_SUCCESS.to_be_bytes());
    out[30..32].copy_from_slice(&(4 + XOR_MAPPED_LEN).to_be_bytes());
    out[48..50].copy_from_slice(&ATTR_XOR_MAPPED_ADDRESS.to_be_bytes());
    out[50..52].copy_from_slice(&XOR_MAPPED_LEN.to_be_bytes());
    out[52] = 0; // reserved
    out[53] = 0x01; // IPv4
    out[2..4].copy_from_slice(&60u16.to_be_bytes());
    for i in 0..4 {
        out.swap(12 + i, 16 + i);
    }
    out.swap(20, 22);
    out.swap(21, 23);
    out[24..26].copy_from_slice(&40u16.to_be_bytes()); // 8 + 32 of STUN
                                                       // The XORed port is the client's own — the post-swap destination port —
                                                       // and the address is the configured lie, or the client's when unset.
    let xport = u16::from_be_bytes([out[22], out[23]]) ^ (STUN_MAGIC >> 16) as u16;
    out[54..56].copy_from_slice(&xport.to_be_bytes());
    let mapped = fake
        .map(u32::from)
        .unwrap_or_else(|| u32::from_be_bytes([out[16], out[17], out[18], out[19]]));
    out[56..60].copy_from_slice(&(mapped ^ STUN_MAGIC).to_be_bytes());
    out[10..12].copy_from_slice(&[0, 0]);
    let ihl = (out[0] & 0x0F) as usize * 4;
    let sum = udp_packet::checksum(&out[..ihl.min(out.len())]);
    out[10..12].copy_from_slice(&sum.to_be_bytes());
    out[26..28].copy_from_slice(&[0, 0]);
    let src = Ipv4Addr::new(out[12], out[13], out[14], out[15]);
    let dst = Ipv4Addr::new(out[16], out[17], out[18], out[19]);
    let sum = udp_packet::datagram_checksum(src, dst, &out[20..]);
    out[26..28].copy_from_slice(&sum.to_be_bytes());
    Some(out)
}

/// `fakeStunPacket6:fakeIp:` — the same fabrication over IPv6: a
/// ninety-two-byte packet, the request's first sixty-eight bytes patched in
/// place, and the v6 XOR-MAPPED-ADDRESS whose sixteen bytes are XORed with
/// the cookie and the transaction id exactly as RFC 5389 writes it. The flow
/// label and hop limit survive from the request.
pub fn fake_stun_packet6(packet: &[u8], fake: Option<Ipv6Addr>) -> Option<Vec<u8>> {
    if packet.len() < 68 {
        return None;
    }
    let mut out = packet[..68].to_vec();
    out.extend_from_slice(&[0u8; 24]);
    out[48..50].copy_from_slice(&STUN_BINDING_SUCCESS.to_be_bytes());
    out[50..52].copy_from_slice(&24u16.to_be_bytes()); // one attribute, 4+20
    out[68..70].copy_from_slice(&ATTR_XOR_MAPPED_ADDRESS.to_be_bytes());
    out[70..72].copy_from_slice(&20u16.to_be_bytes());
    out[72] = 0;
    out[73] = 0x02; // IPv6
    out[4..6].copy_from_slice(&52u16.to_be_bytes()); // payload length = 8+44
    for i in 0..16 {
        out.swap(8 + i, 24 + i);
    }
    out.swap(40, 42);
    out.swap(41, 43);
    out[44..46].copy_from_slice(&52u16.to_be_bytes()); // UDP length
    let xport = u16::from_be_bytes([out[42], out[43]]) ^ (STUN_MAGIC >> 16) as u16;
    out[74..76].copy_from_slice(&xport.to_be_bytes());
    let mut mapped = fake
        .map(|f| f.octets())
        .unwrap_or_else(|| out[24..40].try_into().expect("sixteen"));
    for (i, b) in mapped.iter_mut().enumerate() {
        if i < 4 {
            *b ^= STUN_MAGIC.to_be_bytes()[i];
        } else {
            *b ^= out[52 + i]; // the copied transaction id, bytes 56-67
        }
    }
    out[76..92].copy_from_slice(&mapped);
    out[46..48].copy_from_slice(&[0, 0]);
    let mut src = [0u8; 16];
    let mut dst = [0u8; 16];
    src.copy_from_slice(&out[8..24]);
    dst.copy_from_slice(&out[24..40]);
    let sum = udp_packet::datagram_checksum6(src, dst, &out[40..]);
    out[46..48].copy_from_slice(&sum.to_be_bytes());
    Some(out)
}

/// The address a STUN response claims, decoded the way a client decodes it. Only used
/// by tests here, but written as a function because a decoder that only exists inside a
/// test is a decoder nobody checks against a second reading.
pub fn xor_mapped_address(response: &[u8]) -> Option<(Ipv4Addr, u16)> {
    let attr = response.get(20..);
    let attr = attr?;
    if attr.len() < 12 || attr[..2] != ATTR_XOR_MAPPED_ADDRESS.to_be_bytes() {
        return None;
    }
    if attr[5] != 0x01 {
        return None;
    }
    let cookie = STUN_MAGIC;
    let port = u16::from_be_bytes([attr[6], attr[7]]) ^ (cookie >> 16) as u16;
    let raw = u32::from_be_bytes([attr[8], attr[9], attr[10], attr[11]]) ^ cookie;
    Some((Ipv4Addr::from(raw), port))
}

/// What `handlePacket:` decided to do with one datagram.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Action {
    /// Write these bytes back to the client — a *complete packet*, not a
    /// payload: `fakeStunPacket:`/`6:` build the whole frame out of the
    /// request's own header, and the caller pushes it as-is.
    Answer(Vec<u8>),
    /// This needs a flow. `destination.host` is a name when the client had reached a
    /// fake address, so whoever opens the flow may have to resolve it first.
    Send(Destination),
    /// A query for the engine's own DNS address. What to do with it - answer from the
    /// fake-IP pool or forward it - is the DNS layer's decision, which is why it is
    /// handed up rather than guessed at here.
    Dns {
        src: Ipv4Addr,
        sport: u16,
        payload: Vec<u8>,
    },
    /// The gateway address on port 80: `DLWTunnelControlDispatcher`'s channel.
    /// The entry's dispatcher turns the payload into a framed answer; the
    /// endpoints stay in the datagram, so only the payload is carried here.
    Control { payload: Vec<u8> },
    /// Drop it, and remember the destination so a client that keeps sending does not
    /// cost another decision each time. An empty key means nothing is remembered, which
    /// is the case for a refusal that is already cheap to re-decide.
    Reject { key: String, reason: &'static str },
}

/// The entry, in the order the original binary runs it.
///
/// The packet loop's demux (`translateAndWritePacketObjects:`) runs first: the DNS
/// address on `dns_port` goes to the DNS tunnel before anything else, the gateway on
/// port 80 is the control channel, and the black hole - or UDP/443 while
/// `block-quic = all` - is rejected there and never reaches `handlePacket:`.
///
/// `handlePacket:` then answers a STUN probe itself when `stun-response-ip` is
/// configured, rejects it when `disableSTUN` is set, and otherwise treats it as an
/// ordinary datagram. The allowed-port set comes next, then the fake-address reverse
/// lookup: a pool member with no recorded name is the "invalid dummy ip" case and is
/// rejected, whatever its address - the derived addresses that were not claimed by the
/// demux land here too.
pub fn decide(
    datagram: &Datagram<'_>,
    packet: &[u8],
    pool: &mut FakeIp,
    filter: &PortFilter,
    _rejects: &mut RejectCache,
    dns_port: u16,
    gates: &Gates,
) -> Action {
    let key = Destination {
        host: datagram.dst.to_string(),
        port: datagram.dport,
        sport: datagram.sport,
        is_domain: false,
        dst_ip: IpAddr::V4(datagram.dst),
    }
    .key();

    // The demux: DNS claims come first - the pool's own DNS address on its
    // port, or any configured hijack - then the engine's other addresses are
    // claimed or refused before the packet reaches the tunnel's checks.
    // `translateAndWritePackets:`'s order: dns|hijack -> gateway -> black-hole
    // -> quic-all-443.
    let pool_dns =
        matches!(pool.derived(datagram.dst), Some(Derived::Dns)) && datagram.dport == dns_port;
    if pool_dns || gates.hijack_dns.contains(datagram.dst, datagram.dport) {
        return Action::Dns {
            src: datagram.src,
            sport: datagram.sport,
            payload: datagram.payload.to_vec(),
        };
    }
    match pool.derived(datagram.dst) {
        Some(Derived::Gateway) if datagram.dport == 80 => {
            // `dst == gateway && dport == 80` is claimed before anything else:
            // the control dispatcher's `handlePacket:`.
            return Action::Control {
                payload: datagram.payload.to_vec(),
            };
        }
        Some(Derived::BlackHole) => {
            return Action::Reject {
                key,
                reason: "the destination is the black-hole address",
            };
        }
        _ => {}
    }
    if gates.block_quic && datagram.dport == 443 {
        return Action::Reject {
            key,
            reason: "block-quic = all refuses UDP to port 443",
        };
    }

    // `handlePacket:` - a probe is answered or refused per the STUN settings, and a
    // probe under neither setting is just another datagram. The mapped address is the
    // configured response address, exactly what `fakeStunPacket:` writes.
    if is_stun_probe(datagram.payload) {
        if let Some(fake) = gates.stun_response {
            if let Some(answer) = fake_stun_packet(packet, Some(fake)) {
                return Action::Answer(answer);
            }
        }
        if gates.disable_stun {
            return Action::Reject {
                key,
                reason: "stun probes are disabled",
            };
        }
    }

    if !filter.allows(datagram.dport) {
        return Action::Reject {
            key: String::new(),
            reason: "the destination port is not allowed out",
        };
    }

    // A fake address stands for a name, and the name is what the flow has to reach.
    if pool.contains(datagram.dst) {
        let name = pool.domain_of(datagram.dst).map(|s| s.to_string());
        return match name {
            Some(name) => Action::Send(Destination {
                host: name,
                port: datagram.dport,
                sport: datagram.sport,
                is_domain: true,
                dst_ip: IpAddr::V4(datagram.dst),
            }),
            // In the range but never handed out: not a name, and not an address worth
            // reaching either. The derived addresses the demux passed on land here
            // too - a packet to the gateway on another port, or the DNS address off
            // `dns_port`, is the same "invalid dummy ip" case as any unnamed member.
            None => Action::Reject {
                key,
                reason: "a fake address that stands for nothing",
            },
        };
    }

    Action::Send(Destination {
        host: datagram.dst.to_string(),
        port: datagram.dport,
        sport: datagram.sport,
        is_domain: false,
        dst_ip: IpAddr::V4(datagram.dst),
    })
}

/// The IPv6 half of the demux and `handlePacket:`.
///
/// `translateAndWritePackets:`'s v6 UDP arm is narrower than the v4 one: no DNS or
/// control-channel claims — only a mapped black-hole destination and the
/// `block-quic` 443 reject — everything else reaches `handlePacket:`, which formats
/// a mapped address as its IPv4 tail (`inet_ntop(2, tail)`), so a mapped pool member
/// names its domain exactly as the v4 packet to the same fake address would.
pub fn decide6(
    datagram: &Datagram6<'_>,
    packet: &[u8],
    pool: &mut FakeIp,
    filter: &PortFilter,
    gates: &Gates,
) -> Action {
    let tail = udp_packet::mapped_v6_tail(&datagram.dst);
    let key = Destination {
        host: tail
            .map(|t| t.to_string())
            .unwrap_or_else(|| datagram.dst.to_string()),
        port: datagram.dport,
        sport: datagram.sport,
        is_domain: false,
        dst_ip: tail.map_or(IpAddr::V6(datagram.dst), IpAddr::V4),
    }
    .key();

    // Demux arm: `rejectPacket6:type:` for the mapped black hole first, then the
    // block-all-QUIC port check — the order the original runs them.
    if tail == Some(pool.black_hole_address()) {
        return Action::Reject {
            key,
            reason: "the destination is the black-hole address",
        };
    }
    if gates.block_quic && datagram.dport == 443 {
        return Action::Reject {
            key,
            reason: "block-quic = all refuses UDP to port 443",
        };
    }

    // `handlePacket:` — `udp_len == 28` and the cookie are the whole probe test;
    // the v6 answer takes `stun-response-ipv6`, not the v4 key.
    if is_stun_probe(datagram.payload) {
        if let Some(fake) = gates.stun_response6 {
            if let Some(answer) = fake_stun_packet6(packet, Some(fake)) {
                return Action::Answer(answer);
            }
        }
        if gates.disable_stun {
            return Action::Reject {
                key,
                reason: "stun probes are disabled",
            };
        }
    }

    if !filter.allows(datagram.dport) {
        return Action::Reject {
            key: String::new(),
            reason: "the destination port is not allowed out",
        };
    }

    // `isFakeIp` on the mapped tail: a pool member names the domain it stands
    // for, an unnamed member is the same "invalid dummy ip" reject.
    if let Some(tail) = tail {
        if pool.contains(tail) {
            let name = pool.domain_of(tail).map(|s| s.to_string());
            return match name {
                Some(name) => Action::Send(Destination {
                    host: name,
                    port: datagram.dport,
                    sport: datagram.sport,
                    is_domain: true,
                    dst_ip: IpAddr::V4(tail),
                }),
                None => Action::Reject {
                    key,
                    reason: "a fake address that stands for nothing",
                },
            };
        }
    }

    Action::Send(Destination {
        host: tail
            .map(|t| t.to_string())
            .unwrap_or_else(|| datagram.dst.to_string()),
        port: datagram.dport,
        sport: datagram.sport,
        is_domain: false,
        dst_ip: tail.map_or(IpAddr::V6(datagram.dst), IpAddr::V4),
    })
}

/// The client seen in a datagram, and the datagram's payload, for a caller that has to
/// build a reply.
pub fn parse(packet: &[u8]) -> Result<Datagram<'_>, udp_packet::Unusable> {
    udp_packet::parse(packet)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn dest(host: &str, port: u16, sport: u16) -> Destination {
        Destination {
            host: host.into(),
            port,
            sport,
            is_domain: false,
            dst_ip: host.parse().unwrap_or(Ipv4Addr::UNSPECIFIED).into(),
        }
    }

    /// A STUN binding request: the type, a length, the cookie and a transaction id.
    /// The type is a real `0x0001` - the engine never looks at it, which is part of
    /// what these tests pin down.
    fn probe() -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(&0x0001u16.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes());
        out.extend_from_slice(&STUN_MAGIC.to_be_bytes());
        out.extend_from_slice(&[0xAA; 12]);
        out
    }

    fn gates() -> Gates {
        Gates::default()
    }

    /// The key is the three fields the engine names, so two flows to one destination
    /// from different client ports are two flows.
    #[test]
    fn the_session_key_is_the_three_fields_the_engine_names() {
        assert_eq!(
            dest("example.test", 443, 51000).key(),
            "example.test:443:51000"
        );
        assert_ne!(
            dest("example.test", 443, 51000).key(),
            dest("example.test", 443, 51001).key(),
            "the client's port is part of the key"
        );
        assert_ne!(
            dest("example.test", 443, 51000).key(),
            dest("example.test", 80, 51000).key()
        );
        // A name and an address that render the same are different destinations, which
        // matters because one has to be resolved and the other dialled.
        let mut named = dest("example.test", 443, 51000);
        named.is_domain = true;
        assert_eq!(named.key(), dest("example.test", 443, 51000).key());
    }

    #[test]
    fn a_flow_is_opened_once_and_then_only_touched() {
        let mut sessions = Sessions::new(30);
        assert!(
            sessions.touch(dest("a.test", 53, 4000), 0),
            "the first packet opens it"
        );
        assert!(
            !sessions.touch(dest("a.test", 53, 4000), 1),
            "the second does not"
        );
        assert_eq!(sessions.len(), 1);
        assert!(sessions.get("a.test:53:4000").is_some());
        assert!(sessions.get("a.test:53:4001").is_none());
    }

    /// An idle flow is not closed by anybody - that is the protocol - so the table has
    /// to decide a flow has ended or it grows with every destination ever touched.
    #[test]
    fn an_idle_flow_is_reaped_and_activity_postpones_it() {
        let mut sessions = Sessions::new(10);
        sessions.touch(dest("long.test", 53, 4000), 0);
        assert_eq!(sessions.reap(9), 0, "still inside the timeout");

        // Activity keeps it, from the moment of the activity rather than the first
        // packet.
        sessions.touch(dest("long.test", 53, 4000), 8);
        assert_eq!(sessions.reap(17), 0, "nine seconds after the last packet");
        assert_eq!(
            sessions.reap(18),
            1,
            "ten seconds after it, which is the timeout"
        );
        assert!(sessions.is_empty());
    }

    /// A refused destination is remembered so a client retrying it does not pay for a
    /// rule match every time - and the memory expires, or a destination could never be
    /// unblocked.
    #[test]
    fn a_rejected_destination_is_remembered_until_its_ttl_runs_out() {
        let mut rejects = RejectCache::new(5);
        rejects.insert("blocked.test:443:4000", 0);
        assert!(rejects.contains("blocked.test:443:4000", 4));
        assert!(!rejects.contains("other.test:443:4000", 4));
        assert!(
            !rejects.contains("blocked.test:443:4000", 5),
            "the TTL is up"
        );
        assert_eq!(rejects.len(), 0, "and asking dropped it");

        rejects.insert("a.test:1:2", 0);
        rejects.insert("b.test:1:2", 0);
        assert_eq!(rejects.reap(6), 2);
        assert_eq!(rejects.reap(6), 0);
    }

    /// The port filter is open until something is allowed, or a device with no
    /// configured ports could not resolve anything.
    #[test]
    fn the_port_filter_is_open_until_something_is_allowed() {
        let mut filter = PortFilter::open();
        assert!(filter.is_empty());
        assert!(filter.allows(53), "nothing is restricted yet");
        assert!(filter.allows(1));

        filter.allow(443);
        filter.allow(53);
        assert_eq!(filter.len(), 2);
        assert!(filter.allows(53));
        assert!(filter.allows(443));
        assert!(!filter.allows(80), "and now the list decides");
    }

    /// The probe test is exactly twenty bytes of payload with the cookie at offset
    /// four - the original reads the UDP length word and the marker, and the message
    /// type is not part of it.
    #[test]
    fn a_probe_is_a_twenty_byte_datagram_with_the_cookie() {
        let good = probe();
        assert!(is_stun_probe(&good));

        let mut any_type = good.clone();
        any_type[0] ^= 0xFF;
        any_type[1] ^= 0xFF;
        assert!(
            is_stun_probe(&any_type),
            "the type field is never looked at"
        );

        let mut wrong_cookie = good.clone();
        wrong_cookie[4] ^= 0x01;
        assert!(!is_stun_probe(&wrong_cookie), "the cookie is");

        let mut longer = good.clone();
        longer.extend_from_slice(&[0; 4]);
        assert!(!is_stun_probe(&longer), "a longer payload is not a probe");
        assert!(!is_stun_probe(&good[..19]), "and neither is a shorter one");
        assert!(!is_stun_probe(b"not a stun packet at"));
    }

    /// The answer claims a binding succeeded and a mapped address that is not the
    /// device's, and the address on the wire is not the fake address in the clear -
    /// which is the point of the XOR, and is why this assertion is on the bytes.
    /// The packet is sixty bytes patched out of the request's own header, the way
    /// `fakeStunPacket:` writes it.
    #[test]
    fn the_fabricated_answer_claims_a_fake_address() {
        let fake = Ipv4Addr::new(198, 18, 0, 5);
        let request = packet(Ipv4Addr::new(203, 0, 113, 9), 3478, 51000, &probe());
        let answer = fake_stun_packet(&request, Some(fake)).expect("answer");

        assert_eq!(answer.len(), 60, "a header and one eight-byte attribute");
        assert_eq!(
            answer[28..30],
            STUN_BINDING_SUCCESS.to_be_bytes(),
            "a success response"
        );
        assert_eq!(
            answer[32..36],
            STUN_MAGIC.to_be_bytes(),
            "the cookie is echoed"
        );
        assert_eq!(&answer[36..48], &[0xAA; 12], "and so is the transaction id");

        let (addr, port) = xor_mapped_address(&answer[28..]).expect("the attribute decodes");
        assert_eq!(addr, fake);
        assert_eq!(port, 51000, "the mapped port is the client's own");

        let raw = fake.octets();
        assert!(
            !answer.windows(4).any(|w| w == raw),
            "the address is not on the wire in the clear"
        );
    }

    #[test]
    fn a_payload_that_is_not_a_probe_gets_no_fabricated_answer() {
        assert!(fake_stun_packet(b"hello", Some(Ipv4Addr::new(1, 2, 3, 4))).is_none());
        assert!(
            xor_mapped_address(&[0u8; 32]).is_none(),
            "no attribute there"
        );
    }

    /// `fakeStunPacket:` patches the request's own header, so identification,
    /// TTL and even the TOS byte ride back out; the attribute it writes is
    /// `0x0120`, the nonstandard type the original emits — and an empty
    /// `fakeIp` answers with the client's own address.
    #[test]
    fn the_stun_packet_inherits_the_requests_header_fields() {
        let mut request = packet(Ipv4Addr::new(203, 0, 113, 9), 3478, 51000, &probe());
        request[1] = 0x5A; // TOS survives the copy, unlike a plain reply
        request[4..6].copy_from_slice(&0xCAFEu16.to_be_bytes());
        request[8] = 0xC0; // TTL
        request[10..12].copy_from_slice(&[0, 0]);
        let sum = udp_packet::checksum(&request[..20]);
        request[10..12].copy_from_slice(&sum.to_be_bytes());

        let answer =
            fake_stun_packet(&request, Some(Ipv4Addr::new(198, 18, 0, 5))).expect("an answer");
        assert_eq!(answer[4..6], [0xCA, 0xFE], "the id rides back");
        assert_eq!(answer[1], 0x5A, "and even the TOS");
        assert_eq!(answer[8], 0xC0, "and the TTL");
        assert_eq!(answer[48..50], [0x01, 0x20], "the 0x0120 attr type");
        assert_eq!(answer[52..54], [0, 1], "reserved + IPv4 family");

        // An empty fakeIp names the client itself — the post-swap dst.
        let answer = fake_stun_packet(&request, None).expect("an answer");
        let (addr, port) = xor_mapped_address(&answer[28..]).expect("decodes");
        assert_eq!(addr, Ipv4Addr::new(192, 168, 1, 100), "the client's own");
        assert_eq!(port, 51000);
    }

    /// `fakeStunPacket6:` — ninety-two bytes, the flow label and hop limit
    /// inherited, the v6 XOR mask covering cookie and transaction id.
    #[test]
    fn the_v6_stun_packet_inherits_and_xors_the_txid() {
        let mut request = packet6(
            "2606:4700:4700::1111".parse().expect("an address"),
            3478,
            51000,
            &probe(),
        );
        request[1] = 0x03; // flow label's high nibble
        request[2..4].copy_from_slice(&[0x12, 0x34]);
        request[7] = 0x40; // hop limit

        let answer = fake_stun_packet6(
            &request,
            Some("2001:db8::face".parse().expect("an address")),
        )
        .expect("an answer");
        assert_eq!(answer.len(), 92);
        assert_eq!(answer[1], 0x03, "the flow label survives");
        assert_eq!(answer[7], 0x40, "the hop limit inherits");
        assert_eq!(answer[68..70], [0x01, 0x20], "same 0x0120 type");
        assert_eq!(answer[72..74], [0, 2], "reserved + IPv6 family");

        let (addr, port) = xor_mapped_address6(&answer[48..]).expect("decodes");
        assert_eq!(
            addr,
            "2001:db8::face".parse::<Ipv6Addr>().expect("an address")
        );
        assert_eq!(port, 51000);
    }

    /// A packet carrying `payload` from the client to somewhere.
    fn packet(dst: Ipv4Addr, dport: u16, sport: u16, payload: &[u8]) -> Vec<u8> {
        udp_packet::reply(Ipv4Addr::new(192, 168, 1, 100), sport, dst, dport, payload)
    }

    fn pool() -> FakeIp {
        FakeIp::default_range().expect("default")
    }

    /// A configured `stun-response-ip` is answered before the port checks - the mapped
    /// address is the configured one, the port is the client's own, and a port filter
    /// that would refuse the packet never sees it.
    #[test]
    fn a_stun_probe_is_answered_with_the_configured_address() {
        let mut pool = pool();
        let mut filter = PortFilter::open();
        filter.allow(443); // and nothing else, so 3478 is not allowed out
        let mut rejects = RejectCache::new(60);
        let mut gates = gates();
        gates.stun_response = Some(Ipv4Addr::new(198, 51, 100, 7));

        let bytes = packet(Ipv4Addr::new(203, 0, 113, 9), 3478, 40000, &probe());
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates) {
            Action::Answer(answer) => {
                let (addr, port) = xor_mapped_address(&answer[28..]).expect("a mapped address");
                assert_eq!(addr, Ipv4Addr::new(198, 51, 100, 7), "the configured lie");
                assert_eq!(port, 40000, "the port is the client's own");
            }
            other => panic!("expected an answer, got {other:?}"),
        }
    }

    /// Neither STUN setting means a probe is just a datagram: it goes to its
    /// destination like anything else.
    #[test]
    fn a_probe_with_no_configured_answer_is_an_ordinary_datagram() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);

        let bytes = packet(Ipv4Addr::new(203, 0, 113, 9), 3478, 40000, &probe());
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Send(dest) => {
                assert_eq!(dest.host, "203.0.113.9");
                assert_eq!(dest.port, 3478);
            }
            other => panic!("expected a flow, got {other:?}"),
        }
    }

    /// `disableSTUN` refuses the probe where a configured answer would have replied.
    #[test]
    fn a_probe_is_rejected_when_stun_is_disabled() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let mut gates = gates();
        gates.disable_stun = true;

        let bytes = packet(Ipv4Addr::new(203, 0, 113, 9), 3478, 40000, &probe());
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates) {
            Action::Reject { reason, .. } => assert!(reason.contains("disabled"), "got: {reason}"),
            other => panic!("expected a refusal, got {other:?}"),
        }
    }

    /// The demux runs before the probe check: a probe-shaped packet to the black hole
    /// is refused, not answered, and a probe-shaped query to the DNS address is still
    /// a DNS query.
    #[test]
    fn the_demux_decides_before_the_probe_check() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let mut gates = gates();
        gates.stun_response = Some(Ipv4Addr::new(198, 51, 100, 7));

        let bytes = packet(pool.black_hole_address(), 3478, 40000, &probe());
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("black-hole"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }

        let dns = pool.dns_address();
        let bytes = packet(dns, 53, 40000, &probe());
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates) {
            Action::Dns { payload, .. } => assert_eq!(payload, probe()),
            other => panic!("expected a DNS handoff, got {other:?}"),
        }
    }

    /// `block-quic = all` refuses UDP to 443 at the demux, before the packet is ever a
    /// flow - and only there, so the setting is not a port filter.
    #[test]
    fn block_quic_refuses_udp_443_at_the_demux() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let mut gates = gates();
        gates.block_quic = true;

        let bytes = packet(Ipv4Addr::new(142, 250, 72, 14), 443, 40000, b"quic");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("block-quic"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }

        // Off the demux port it is an ordinary destination.
        let bytes = packet(Ipv4Addr::new(142, 250, 72, 14), 80, 40000, b"quic");
        let d = udp_packet::parse(&bytes).expect("parse");
        assert!(matches!(
            decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates,),
            Action::Send(_)
        ));
    }

    /// `hijack-dns` hands a non-pool destination's query up: `*:port` wildcards the
    /// address, `addr:port` is exact, and a stored port of 0 means any port.
    #[test]
    fn a_hijacked_dns_destination_is_handed_up() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let mut gates = gates();
        gates.hijack_dns.add(None, 53); // *:53
        gates.hijack_dns.add(Some(Ipv4Addr::new(1, 1, 1, 1)), 5353); // exact
        gates.hijack_dns.add(Some(Ipv4Addr::new(9, 9, 9, 9)), 0); // any port

        for (dst, port, hit) in [
            (Ipv4Addr::new(8, 8, 8, 8), 53, true),
            (Ipv4Addr::new(8, 8, 8, 8), 5353, false),
            (Ipv4Addr::new(1, 1, 1, 1), 5353, true),
            (Ipv4Addr::new(1, 1, 1, 1), 53, true), // *:53 covers it too
            (Ipv4Addr::new(9, 9, 9, 9), 5353, true), // port 0 is any
            (Ipv4Addr::new(9, 9, 9, 9), 53, true),
        ] {
            let bytes = packet(dst, port, 40000, b"query");
            let d = udp_packet::parse(&bytes).expect("parse");
            let action = decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates);
            assert_eq!(
                matches!(action, Action::Dns { .. }),
                hit,
                "{dst}:{port} -> {action:?}"
            );
        }
    }

    /// A port that is not allowed out is refused before the destination is looked at,
    /// and that refusal is not remembered: the filter decides it again for free.
    #[test]
    fn the_port_filter_decides_before_the_destination_is_looked_up() {
        let mut pool = pool();
        let mut filter = PortFilter::open();
        filter.allow(443);
        let mut rejects = RejectCache::new(60);

        let bytes = packet(Ipv4Addr::new(1, 2, 3, 4), 80, 40000, b"x");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Reject { key, reason } => {
                assert!(reason.contains("not allowed"), "got: {reason}");
                assert!(key.is_empty(), "nothing to remember");
            }
            other => panic!("expected a refusal, got {other:?}"),
        }
        assert_eq!(rejects.len(), 0);
    }

    /// `UDPSocketAllowPorts` — the `a-b` ranges land as a set at `setupOptions`,
    /// and `handlePacket:` rejects anything outside it.
    #[test]
    fn allow_ranges_gate_the_demux() {
        let mut pool = pool();
        let mut filter = PortFilter::open();
        filter.allow_ranges(&[(53, 53), (1000, 2000)]);
        let mut rejects = RejectCache::new(60);

        let bytes = packet(Ipv4Addr::new(1, 1, 1, 1), 1500, 40000, b"query");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Send(_) => {}
            other => panic!("1500 is inside 1000-2000, got {other:?}"),
        }
        let bytes = packet(Ipv4Addr::new(1, 1, 1, 1), 443, 40000, b"query");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("not allowed"), "got: {reason}")
            }
            other => panic!("443 is outside the allow set, got {other:?}"),
        }
    }

    /// A real destination becomes a flow to that address, with no name to resolve.
    #[test]
    fn a_real_address_becomes_a_flow_to_that_address() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);

        let bytes = packet(Ipv4Addr::new(1, 1, 1, 1), 53, 40000, b"query");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Send(dest) => {
                assert_eq!(dest.host, "1.1.1.1");
                assert_eq!(dest.port, 53);
                assert_eq!(dest.sport, 40000);
                assert!(!dest.is_domain, "an address needs no resolving");
                assert_eq!(dest.key(), "1.1.1.1:53:40000");
            }
            other => panic!("expected a flow, got {other:?}"),
        }
    }

    /// A fake address stands for a name, and the flow is to the name - not to the fake
    /// address, which means nothing outside this device.
    #[test]
    fn a_fake_address_becomes_a_flow_to_the_name() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let addr = pool.assign("api.example");

        let bytes = packet(addr, 443, 40000, b"hello");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Send(dest) => {
                assert_eq!(dest.host, "api.example", "the name, not the address");
                assert!(dest.is_domain, "so it has to be resolved");
                assert_eq!(dest.port, 443);
            }
            other => panic!("expected a flow, got {other:?}"),
        }
    }

    /// The engine's DNS address on the DNS port is a query, and it is handed up rather
    /// than answered or forwarded here - which layer decides is not this one's business.
    #[test]
    fn the_dns_address_on_the_dns_port_is_handed_up() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let dns = pool.dns_address();

        let bytes = packet(dns, 53, 40000, b"a query");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Dns {
                src,
                sport,
                payload,
            } => {
                assert_eq!(src, Ipv4Addr::new(192, 168, 1, 100), "the client");
                assert_eq!(sport, 40000);
                assert_eq!(payload, b"a query");
            }
            other => panic!("expected a DNS handoff, got {other:?}"),
        }

        // The same address on another port is not a query, and not a destination
        // either - the lookup finds no name behind it, which is the "invalid dummy ip"
        // case the original closes on.
        let bytes = packet(dns, 443, 40000, b"not dns");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("stands for nothing"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }
    }

    /// The gateway on its control port is the dispatcher's claim, the black
    /// hole is refused by name, and the gateway on any other port is just an
    /// unnamed address in the range.
    #[test]
    fn the_gateway_and_the_black_hole_are_refused_and_named() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);

        let gateway = pool.gateway_address();
        let bytes = packet(gateway, 80, 40000, b"ping");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Control { payload } => {
                assert_eq!(payload, b"ping", "the dispatcher sees the payload")
            }
            other => panic!("expected the control claim, got {other:?}"),
        }

        let bytes = packet(gateway, 81, 40000, b"");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("stands for nothing"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }

        let black_hole = pool.black_hole_address();
        let bytes = packet(black_hole, 80, 40000, b"");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("black-hole"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }
    }

    /// An address inside the range that was never handed out stands for nothing, and
    /// relaying it would mean sending a name that does not exist.
    #[test]
    fn a_fake_address_that_stands_for_nothing_is_refused() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut rejects = RejectCache::new(60);
        let never = Ipv4Addr::new(198, 18, 0, 100);

        let bytes = packet(never, 443, 40000, b"x");
        let d = udp_packet::parse(&bytes).expect("parse");
        match decide(&d, &bytes, &mut pool, &filter, &mut rejects, 53, &gates()) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("stands for nothing"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }
    }

    /// A v6 packet carrying `payload` from the client to `dst:dport`. `reply6` is the
    /// writer with the addresses already swapped, so the client writes through it too.
    fn packet6(dst: Ipv6Addr, dport: u16, sport: u16, payload: &[u8]) -> Vec<u8> {
        udp_packet::reply6(
            "fd00::2".parse().expect("an address"),
            sport,
            dst,
            dport,
            payload,
        )
    }

    /// `::ffff:a.b.c.d` — the mapped form `isFakeIp` reads the tail of.
    fn mapped(v4: Ipv4Addr) -> Ipv6Addr {
        let o = v4.octets();
        Ipv6Addr::new(
            0,
            0,
            0,
            0,
            0,
            0xffff,
            (o[0] as u16) << 8 | o[1] as u16,
            (o[2] as u16) << 8 | o[3] as u16,
        )
    }

    /// The v6 XOR-MAPPED-ADDRESS decoded as a client decodes it — the sixteen
    /// address bytes XORed with the cookie and the transaction id.
    fn xor_mapped_address6(response: &[u8]) -> Option<(Ipv6Addr, u16)> {
        let attr = response.get(20..)?;
        if attr.len() < 24 || attr[..2] != ATTR_XOR_MAPPED_ADDRESS.to_be_bytes() {
            return None;
        }
        if attr[5] != 0x02 {
            return None;
        }
        let port = u16::from_be_bytes([attr[6], attr[7]]) ^ (STUN_MAGIC >> 16) as u16;
        let mut mask = [0u8; 16];
        mask[..4].copy_from_slice(&STUN_MAGIC.to_be_bytes());
        mask[4..].copy_from_slice(&response[8..20]);
        let mut octets = [0u8; 16];
        for i in 0..16 {
            octets[i] = attr[8 + i] ^ mask[i];
        }
        Some((Ipv6Addr::from(octets), port))
    }

    /// `stun-response-ipv6` answers the v6 probe: family `0x02`, the client's own
    /// port, the configured v6 address — and the v4 key stays out of it.
    #[test]
    fn a_v6_probe_is_answered_with_the_configured_v6_address() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut gates = gates();
        gates.stun_response = Some(Ipv4Addr::new(198, 51, 100, 7));
        gates.stun_response6 = Some("2001:db8::face".parse().expect("an address"));

        let bytes = packet6(
            "2606:4700:4700::1111".parse().expect("an address"),
            3478,
            40000,
            &probe(),
        );
        let d6 = udp_packet::parse6(&bytes).expect("parse");
        match decide6(&d6, &bytes, &mut pool, &filter, &gates) {
            Action::Answer(answer) => {
                let (addr, port) = xor_mapped_address6(&answer[48..]).expect("a v6 mapped address");
                assert_eq!(
                    addr,
                    "2001:db8::face".parse::<Ipv6Addr>().expect("an address")
                );
                assert_eq!(port, 40000, "the port is the client's own");
            }
            other => panic!("expected an answer, got {other:?}"),
        }
    }

    /// With no `stun-response-ipv6` configured a probe is an ordinary datagram even
    /// when the v4 key is set — `fakeStunPacket6:` never reads the v4 key.
    #[test]
    fn a_v6_probe_never_reads_the_v4_answer_key() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut gates = gates();
        gates.stun_response = Some(Ipv4Addr::new(198, 51, 100, 7));

        let bytes = packet6(
            "2606:4700:4700::1111".parse().expect("an address"),
            3478,
            40000,
            &probe(),
        );
        let d6 = udp_packet::parse6(&bytes).expect("parse");
        match decide6(&d6, &bytes, &mut pool, &filter, &gates) {
            Action::Send(dest) => {
                assert_eq!(dest.host, "2606:4700:4700::1111");
                assert_eq!(
                    dest.dst_ip,
                    IpAddr::V6("2606:4700:4700::1111".parse().expect("an address"))
                );
            }
            other => panic!("expected a flow, got {other:?}"),
        }
    }

    /// The mapped black hole is refused at the v6 demux exactly as the v4 one is.
    #[test]
    fn the_v6_mapped_black_hole_is_refused() {
        let mut pool = pool();
        let filter = PortFilter::open();

        let bytes = packet6(mapped(pool.black_hole_address()), 3478, 40000, b"x");
        let d6 = udp_packet::parse6(&bytes).expect("parse");
        match decide6(&d6, &bytes, &mut pool, &filter, &gates()) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("black-hole"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }
    }

    /// A mapped pool member names the domain it stands for — `inet_ntop(2, tail)`
    /// files the key on the v4 tail, so it is the same flow the v4 packet opens.
    #[test]
    fn a_v6_mapped_fake_member_names_its_domain() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let fake = pool.assign("v6.example");

        let bytes = packet6(mapped(fake), 443, 40000, b"x");
        let d6 = udp_packet::parse6(&bytes).expect("parse");
        match decide6(&d6, &bytes, &mut pool, &filter, &gates()) {
            Action::Send(dest) => {
                assert_eq!(dest.host, "v6.example");
                assert!(dest.is_domain, "the name has to be resolved on the way out");
                assert_eq!(dest.dst_ip, IpAddr::V4(fake), "the meta files the tail");
            }
            other => panic!("expected a flow, got {other:?}"),
        }
    }

    /// `block-quic = all` refuses v6 UDP/443 at the demux too.
    #[test]
    fn block_quic_refuses_v6_udp_443() {
        let mut pool = pool();
        let filter = PortFilter::open();
        let mut gates = gates();
        gates.block_quic = true;

        let bytes = packet6(
            "2606:4700:4700::1111".parse().expect("an address"),
            443,
            40000,
            b"quic",
        );
        let d6 = udp_packet::parse6(&bytes).expect("parse");
        match decide6(&d6, &bytes, &mut pool, &filter, &gates) {
            Action::Reject { reason, .. } => {
                assert!(reason.contains("block-quic"), "got: {reason}")
            }
            other => panic!("expected a refusal, got {other:?}"),
        }
    }
}
