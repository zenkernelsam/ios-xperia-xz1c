//! `DLWTUICBackend`/`DLWTUICSession`: TUIC v4/v5 and Juicity (version 0) over
//! QUIC — one authenticated session per channel, command streams on top.
//!
//! Binary evidence (`DLWTUICBackend_*`, `DLWTUICSession_*`):
//!
//! - `initWithDelegate:...sessionId:` picks the dialect: `type == "Juicity"`
//!   -> version 0; else `user.length == 36` -> 5; else 4.
//! - `setupQuicConnection` — QUIC (TLS 1.3) with ALPN `server.alpns` else
//!   `h3`, SNI `peer` else `host`, keepalive `< 5 -> 30`, transport params
//!   128KiB stream windows / 100 concurrent streams / idle 2x keepalive /
//!   max udp payload 1200. The QUIC pump lives in `crate::quic`.
//! - `sendAuthenticate` — on a fresh uni stream: v5/v0 write
//!   `[ver:2LE][uuid:16][ekm:32]` where `ekm = SSL_export_keying_material(ssl,
//!   32, label = uuid bytes, context = password)`; v5 finishes the stream, v0
//!   does not. v4 writes `[04][00][blake3(password):32]` + FIN.
//! - `backendHandshake` (TCP) — on the bidi stream: `[version?][0x01][addr]`,
//!   the version byte only when version != 0; then raw payload both ways.
//! - `backendWriteData` (UDP):
//!   v5 `[05][02][assoc:2BE][pkt_id:2BE][frag_total][frag_id][len:2BE]
//!   [addr | 0xFF][data]` — first fragment carries `1150 - addrlen` bytes of
//!   payload, later fragments `0x47D` each and a `0xFF` byte instead of the
//!   address; `pkt_id` counts packets.
//!   v4 `[04][02][assoc:4BE][len:2BE][addr][data]` — no fragmentation.
//!   v0 `[addr][len:2BE][data]` records on a bidi stream; the first write is
//!   prefixed `[03][addr]` (the Juicity bind).
//! - `doWriteDataWithSocket` — `server.udp == 2` sends PACKETs as QUIC
//!   DATAGRAM frames; otherwise each packet goes on a fresh uni stream + FIN.
//!   v0 always uses the bidi stream.
//! - `backendReadData` (UDP) — v5: `[05][02]` head, assoc `@2`, frag fields
//!   `@6/@7`, len `@8`, addr `@10` (`0xFF` on later fragments); requires
//!   `total == hdr + len` and reassembles fragments keyed by frag_id. Length
//!   errors release fragments; complete assembly requires every nonempty
//!   member and releases the table on either success or rejection. v4:
//!   len `@6:8`, atype `@8`, header 15/27/`12 + domlen`, `hdr + len <= total`.
//!   v0: `parseJuicityDatagram` — `[addr][len:2BE][data]` byte-wise records.
//! - `notifyDidReceiveDatagram:native:` — inbound packets arrive as QUIC
//!   datagrams (native) or on remote uni streams (stream mode); the assoc id
//!   at offset 2 routes them.
//! - The v5 receive repair additionally uses the specification's PKT_ID to
//!   separate interleaved packets and reads the source address from the wire.
//!   The native backend's single fragment-ID dictionary cannot provide that
//!   isolation. Bounded/expiring incomplete packets are a Windows resource
//!   policy, not a claim that the binary has the same limits.
//! - `sendDissociate` — uni stream `[ver][03][assoc]` + FIN. `sendHeartbeat` —
//!   every 10 s, `[ver][04]` as a QUIC DATAGRAM.
//!
//! Addresses: v4/v5 `0x01` IPv4 / `0x02` IPv6 / `0x00` domain (`unk_10055F4C0`
//! = 0x00); v0 `0x01` IPv4 / `0x04` IPv6 / `0x03` domain; port big-endian.

use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::net::{IpAddr, SocketAddr};
use std::sync::atomic::{AtomicU32, Ordering};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::quic::{self, Quic};
use quinn_proto::StreamId;

/// Command bytes — the second byte of every command head.
const CMD_CONNECT: u8 = 0x01;
const CMD_PACKET: u8 = 0x02;
const CMD_DISSOCIATE: u8 = 0x03;
const CMD_HEARTBEAT: u8 = 0x04;

/// `dword_1008015B8` — the assoc_id allocator counts up globally.
static NEXT_ASSOC: AtomicU32 = AtomicU32::new(0);

/// First-fragment payload cap: `1150 - addrlen`; later fragments `0x47D`.
const V5_FIRST_CAP: usize = 1150;
const V5_FRAG_CAP: usize = 0x47D;
/// `doWriteQuicDataWithItem`: full v5 wire fragments occupy1160 bytes.
const V5_RECORD_CAP: usize = 1160;
/// Incomplete UDP packets are lossy state, not an unbounded receive queue.
/// Ten seconds matches the independent sing-quic defragger's age; unlike
/// its access-refreshed LRU, duplicates cannot extend this absolute lifetime.
const V5_FRAGMENT_LIFETIME: Duration = Duration::from_secs(10);
const V5_FRAGMENT_PACKETS: usize = 64;
const V5_FRAGMENT_BYTES: usize = 1024 * 1024;
const V5_PACKET_BYTES: usize = u16::MAX as usize;

/// `sendHeartbeat` cadence — `startAfter:1e10 interval:1e10` nanoseconds.
const HEARTBEAT: Duration = Duration::from_secs(10);
/// `-[DLWTUICSession setupTimer]`'s hopTimer `repeatInterval:` —
/// 30_000_000_000ns = 30s.
const HOP_INTERVAL: Duration = Duration::from_secs(30);

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

/// Wire form of one target address (tag + bytes + big-endian port).
fn put_addr(out: &mut Vec<u8>, version: u8, host: &str, port: u16) {
    match host.parse::<IpAddr>() {
        Ok(IpAddr::V4(ip)) => {
            out.push(0x01);
            out.extend_from_slice(&ip.octets());
        }
        Ok(IpAddr::V6(ip)) => {
            out.push(if version == 0 { 0x04 } else { 0x02 });
            out.extend_from_slice(&ip.octets());
        }
        Err(_) => {
            out.push(if version == 0 { 0x03 } else { 0x00 });
            out.push(host.len().min(255) as u8);
            out.extend_from_slice(&host.as_bytes()[..host.len().min(255)]);
        }
    }
    out.extend_from_slice(&port.to_be_bytes());
}

fn resolve(host: &str, port: u16) -> io::Result<SocketAddr> {
    // `didLookupWithRemoteAddrress:` failure → `resolve fail`; the UDP
    // socket connects only the IPv4-preferred family.
    crate::dns_tunnel::resolve_udp_dial(host, port).map_err(|_| invalid("resolve fail"))
}

fn uuid_bytes(user: &str) -> io::Result<[u8; 16]> {
    crate::vmess::parse_uuid(user).map_err(invalid)
}

struct V5Packet {
    id: u16,
    expires: Instant,
    parts: Vec<Option<Vec<u8>>>,
    received: u8,
    bytes: usize,
}

/// Keep the ordinary single incomplete packet inline. Only interleaving
/// allocates the bounded side list; direct indexing replaces fragment hashes.
#[derive(Default)]
struct V5Fragments {
    current: Option<V5Packet>,
    interleaved: Vec<V5Packet>,
    bytes: usize,
    next_expiry: Option<Instant>,
}

impl V5Fragments {
    fn is_empty(&self) -> bool {
        self.current.is_none()
    }

    fn packet_count(&self) -> usize {
        usize::from(self.current.is_some()) + self.interleaved.len()
    }

    fn index(&self, id: u16) -> Option<usize> {
        if self.current.as_ref().is_some_and(|packet| packet.id == id) {
            Some(0)
        } else {
            self.interleaved
                .iter()
                .position(|packet| packet.id == id)
                .map(|n| n + 1)
        }
    }

    fn packet(&self, index: usize) -> &V5Packet {
        if index == 0 {
            self.current.as_ref().unwrap()
        } else {
            &self.interleaved[index - 1]
        }
    }

    fn packet_mut(&mut self, index: usize) -> &mut V5Packet {
        if index == 0 {
            self.current.as_mut().unwrap()
        } else {
            &mut self.interleaved[index - 1]
        }
    }

    fn normalize(&mut self) {
        if self.current.is_none() {
            self.current = self.interleaved.pop();
        }
        if self.interleaved.is_empty() {
            self.interleaved = Vec::new();
        }
        self.next_expiry = self
            .current
            .iter()
            .chain(self.interleaved.iter())
            .map(|p| p.expires)
            .min();
    }

    fn take(&mut self, index: usize) -> V5Packet {
        let packet = if index == 0 {
            self.current.take().unwrap()
        } else {
            self.interleaved.swap_remove(index - 1)
        };
        self.bytes -= packet.bytes;
        self.normalize();
        packet
    }

    fn discard(&mut self, id: u16) {
        if let Some(index) = self.index(id) {
            self.take(index);
        }
    }

    fn expire(&mut self, now: Instant) {
        if self.next_expiry.is_none_or(|deadline| deadline > now) {
            return;
        }
        if self
            .current
            .as_ref()
            .is_some_and(|packet| packet.expires <= now)
        {
            self.bytes -= self.current.take().unwrap().bytes;
        }
        let mut expired_bytes = 0;
        self.interleaved.retain(|packet| {
            if packet.expires <= now {
                expired_bytes += packet.bytes;
                false
            } else {
                true
            }
        });
        self.bytes -= expired_bytes;
        self.normalize();
    }

    fn feed(
        &mut self,
        id: u16,
        total: u8,
        index: u8,
        payload: &[u8],
        now: Instant,
    ) -> Option<Vec<u8>> {
        self.expire(now);
        if let Some(slot) = self.index(id) {
            if self.packet(slot).parts.len() != total as usize {
                // A new declaration cannot reuse fragments from the old one.
                self.take(slot);
            }
        }
        let (old_len, packet_bytes) = self.index(id).map_or((0, 0), |slot| {
            let packet = self.packet(slot);
            (
                packet.parts[index as usize].as_ref().map_or(0, Vec::len),
                packet.bytes,
            )
        });
        if let Some(slot) = self.index(id) {
            if self.packet(slot).parts[index as usize].as_deref() == Some(payload) {
                return None; // identical duplicates neither copy nor refresh age
            }
        }
        let new_packet_bytes = packet_bytes - old_len + payload.len();
        if new_packet_bytes > V5_PACKET_BYTES {
            self.discard(id);
            return None;
        }
        while self.bytes - old_len + payload.len() > V5_FRAGMENT_BYTES
            || (self.index(id).is_none() && self.packet_count() >= V5_FRAGMENT_PACKETS)
        {
            // Bound accepted fragment ownership before allocating its copy.
            // Keep this packet's accepted members; evict the oldest other ID.
            let victim = self
                .current
                .iter()
                .chain(self.interleaved.iter())
                .enumerate()
                .filter(|(_, packet)| packet.id != id)
                .min_by_key(|(_, packet)| packet.expires)
                .map(|(slot, _)| slot)?;
            self.take(victim);
        }
        if self.index(id).is_none() {
            let packet = V5Packet {
                id,
                expires: now + V5_FRAGMENT_LIFETIME,
                parts: vec![None; total as usize],
                received: 0,
                bytes: 0,
            };
            self.next_expiry = Some(
                self.next_expiry
                    .map_or(packet.expires, |at| at.min(packet.expires)),
            );
            if self.current.is_none() {
                self.current = Some(packet);
            } else {
                self.interleaved.push(packet);
            }
        }
        self.bytes = self.bytes - old_len + payload.len();
        let slot = self.index(id).unwrap();
        let packet = self.packet_mut(slot);
        if packet.parts[index as usize].is_none() {
            packet.received += 1;
        }
        packet.parts[index as usize] = Some(payload.to_vec());
        packet.bytes = new_packet_bytes;
        if packet.received as usize != packet.parts.len() {
            return None;
        }
        let packet = self.take(slot);
        // Preserve native all-or-nothing delivery and release on rejection.
        if packet
            .parts
            .iter()
            .any(|part| part.as_ref().is_none_or(Vec::is_empty))
        {
            return None;
        }
        let mut out = Vec::with_capacity(packet.bytes);
        for part in packet.parts {
            out.extend_from_slice(&part.unwrap());
        }
        Some(out)
    }

    #[cfg(test)]
    fn len(&self) -> usize {
        self.current
            .iter()
            .chain(self.interleaved.iter())
            .map(|p| p.received as usize)
            .sum()
    }

    /// Test the retirement of both fragment slots and the interleaving list.
    #[cfg(test)]
    fn capacity(&self) -> usize {
        self.interleaved.capacity()
            + self
                .current
                .iter()
                .chain(self.interleaved.iter())
                .map(|p| p.parts.capacity())
                .sum::<usize>()
    }
}

/// The UDP packet codec — the `backendWriteData`/`backendReadData` datagram
/// branch as a standalone machine so the wire math is testable without a QUIC
/// connection.
struct PacketCodec {
    version: u8,
    /// `spec.v5.assoc_id`/`spec.v4.assoc_id` — u16 on the wire for v5, u32 v4.
    assoc: u32,
    /// `spec.v5.pkt_id` — packet counter, post-incremented per packet.
    pkt_id: u16,
    /// Wire length of the configured target, used by the outgoing encoder.
    addr_len: usize,
    /// The destination this channel relays to (`backend.endpoint`).
    dest: (String, u16),
    /// Association-local v5 packets, separated by packet ID and fragment ID.
    frags: V5Fragments,
    /// `parseJuicityDatagram` state.
    jstate: u8,
    jpending: usize,
    jlen: usize,
    jmsg: Vec<u8>,
    /// Fully parsed inbound payloads, in arrival order.
    inbound: super::datagram_queue::DatagramQueue,
}

impl PacketCodec {
    fn new(version: u8, assoc: u32, dest: (String, u16)) -> PacketCodec {
        let mut tmp = Vec::with_capacity(32);
        put_addr(&mut tmp, version, &dest.0, dest.1);
        PacketCodec {
            version,
            assoc,
            pkt_id: 0,
            addr_len: tmp.len(),
            dest,
            frags: V5Fragments::default(),
            jstate: 0,
            jpending: 0,
            jlen: 0,
            jmsg: Vec::new(),
            inbound: super::datagram_queue::DatagramQueue::new(),
        }
    }

    // ---- send side ----

    /// v5 `[05][02][assoc:2][pktid:2][ft][fi][len:2][addr|0xFF][data]` — all
    /// fragments share the native backend's one owned output buffer.
    fn build_v5(&mut self, data: &[u8]) -> Vec<u8> {
        let first_cap = V5_FIRST_CAP.saturating_sub(self.addr_len);
        self.encode_v5(data, first_cap)
    }

    /// A reliable stream has no DATAGRAM MTU. Send one complete Packet
    /// command: TUIC v5 peers may read exactly one command per uni stream.
    fn build_v5_stream(&mut self, data: &[u8]) -> Vec<u8> {
        self.encode_v5(data, data.len())
    }

    fn encode_v5(&mut self, data: &[u8], first_cap: usize) -> Vec<u8> {
        let frag_total = if data.len() <= first_cap {
            1usize
        } else {
            // The count must describe actual payload-bearing fragments;
            // floor+2 adds an empty member at exact continuation boundaries.
            1 + (data.len() - first_cap).div_ceil(V5_FRAG_CAP)
        };
        let pkt_id = self.pkt_id;
        self.pkt_id = self.pkt_id.wrapping_add(1);
        let mut out = Vec::with_capacity(data.len() + 10 + self.addr_len + (frag_total - 1) * 11);
        let mut off = 0usize;
        for frag_id in 0..frag_total {
            let cap = if frag_id == 0 { first_cap } else { V5_FRAG_CAP };
            let n = cap.min(data.len() - off);
            out.push(5);
            out.push(CMD_PACKET);
            out.extend_from_slice(&(self.assoc as u16).to_be_bytes());
            out.extend_from_slice(&pkt_id.to_be_bytes());
            out.push(frag_total as u8);
            out.push(frag_id as u8);
            out.extend_from_slice(&(n as u16).to_be_bytes());
            if frag_id == 0 {
                put_addr(&mut out, 5, &self.dest.0, self.dest.1);
            } else {
                out.push(0xFF);
            }
            out.extend_from_slice(&data[off..off + n]);
            off += n;
        }
        out
    }

    /// v4 `[04][02][assoc:4][len:2BE][addr][data]`.
    fn build_v4(&self, data: &[u8]) -> Vec<u8> {
        let mut p = Vec::with_capacity(data.len() + self.addr_len + 8);
        p.push(4);
        p.push(CMD_PACKET);
        p.extend_from_slice(&self.assoc.to_be_bytes());
        p.extend_from_slice(&(data.len() as u16).to_be_bytes());
        put_addr(&mut p, 4, &self.dest.0, self.dest.1);
        p.extend_from_slice(data);
        p
    }

    /// Juicity record — `[addr][len:2BE][data]`; `bind` adds the `[03][addr]`
    /// associate prefix the first write carries.
    fn build_v0(&self, data: &[u8], bind: bool) -> Vec<u8> {
        let mut rec = Vec::with_capacity(data.len() + 2 * self.addr_len + 3);
        if bind {
            rec.push(0x03);
            put_addr(&mut rec, 0, &self.dest.0, self.dest.1);
        }
        put_addr(&mut rec, 0, &self.dest.0, self.dest.1);
        rec.extend_from_slice(&(data.len() as u16).to_be_bytes());
        rec.extend_from_slice(data);
        rec
    }

    // ---- receive side ----

    /// `backendReadData` for one inbound datagram or uni-stream command body.
    fn feed(&mut self, d: &[u8]) {
        match self.version {
            5 => self.feed_v5(d),
            4 => self.feed_v4(d),
            _ => self.feed_juicy(d),
        }
    }

    /// v5: strict wire length, source address width and packet-ID isolation.
    fn feed_v5(&mut self, d: &[u8]) {
        if d.len() < 10 || d[0] != 5 || d[1] != CMD_PACKET {
            return;
        }
        if u16::from_be_bytes([d[2], d[3]]) != self.assoc as u16 {
            return;
        }
        let packet_id = u16::from_be_bytes([d[4], d[5]]);
        let frag_total = d[6];
        let frag_id = d[7];
        let len = u16::from_be_bytes([d[8], d[9]]) as usize;
        if packet_wire_len(5, d) != Some(d.len()) {
            // A malformed packet must not erase other IDs in this association.
            self.frags.discard(packet_id);
            return;
        }
        let payload = &d[d.len() - len..];
        if frag_total == 1 {
            self.frags.discard(packet_id);
            self.inbound.push_back(payload.to_vec());
            return;
        }
        if let Some(out) = self
            .frags
            .feed(packet_id, frag_total, frag_id, payload, Instant::now())
        {
            self.inbound.push_back(out);
        }
    }

    /// v4: `hdr + len <= total`, header width from the wire atype.
    fn feed_v4(&mut self, d: &[u8]) {
        if d.len() < 12 || d[0] != 4 || d[1] != CMD_PACKET {
            return;
        }
        if u32::from_be_bytes([d[2], d[3], d[4], d[5]]) != self.assoc {
            return;
        }
        let len = u16::from_be_bytes([d[6], d[7]]) as usize;
        let hdr = match d[8] {
            0x01 => 15,
            0x02 => 27,
            _ => 12 + d[9] as usize,
        };
        if hdr + len > d.len() {
            return;
        }
        self.inbound.push_back(d[hdr..hdr + len].to_vec());
    }

    /// `parseJuicityDatagram` — `[addr][len:2BE][payload]` records as a
    /// byte-wise state machine; partial records accumulate in `jmsg`.
    fn feed_juicy(&mut self, mut d: &[u8]) {
        while !d.is_empty() {
            match self.jstate {
                // Skip the source address — only the payload matters.
                0 => match d[0] {
                    1 => {
                        self.jpending = 6;
                        self.jstate = 2;
                    }
                    3 => self.jstate = 1,
                    4 => {
                        self.jpending = 18;
                        self.jstate = 2;
                    }
                    _ => {}
                },
                1 => {
                    self.jpending = d[0] as usize + 2;
                    self.jstate = 2;
                }
                2 => {
                    // The binary's `v10 < pending` arm zeroes `pending` and
                    // returns, so a record split inside the address field
                    // loses its tail and desyncs the next parse — a bug,
                    // not a contract. The correct partial-skip carry is
                    // kept: `message` stashing exists only for state 5.
                    let take = self.jpending.min(d.len());
                    d = &d[take..];
                    self.jpending -= take;
                    if self.jpending == 0 {
                        self.jstate = 3;
                    }
                    continue;
                }
                3 => {
                    self.jlen = (d[0] as usize) << 8;
                    self.jstate = 4;
                }
                4 => {
                    self.jlen |= d[0] as usize;
                    self.jstate = if self.jlen == 0 { 0 } else { 5 };
                }
                _ => {
                    let take = self.jlen.min(d.len());
                    self.jmsg.extend_from_slice(&d[..take]);
                    self.jlen -= take;
                    d = &d[take..];
                    if self.jlen == 0 {
                        self.jstate = 0;
                        self.inbound.push_back(std::mem::take(&mut self.jmsg));
                    }
                    continue;
                }
            }
            d = &d[1..];
        }
    }
}

/// `sendAuthenticate`: the 50-byte `[ver:2LE][uuid][ekm]` (v5/v0) or
/// `[04][00][blake3(password)]` (v4).
fn auth_message(version: u8, user: &str, password: &str, q: &Quic) -> io::Result<Vec<u8>> {
    if version == 5 || version == 0 {
        let uuid = uuid_bytes(user)?;
        let mut msg = Vec::with_capacity(50);
        msg.extend_from_slice(&(version as u16).to_le_bytes());
        msg.extend_from_slice(&uuid);
        let mut ekm = [0u8; 32];
        q.export_keying_material(&mut ekm, &uuid, password.as_bytes())?;
        msg.extend_from_slice(&ekm);
        Ok(msg)
    } else {
        let mut msg = Vec::with_capacity(34);
        msg.extend_from_slice(&4u16.to_le_bytes());
        msg.extend_from_slice(blake3::hash(password.as_bytes()).as_bytes());
        Ok(msg)
    }
}

/// One QUIC session — `DLWTUICSession` minus the session-group pooling: a
/// fresh connection per channel, which the wire shape does not depend on.
struct Session {
    q: Quic,
    version: u8,
    /// `server.udp`: 2 -> QUIC DATAGRAM packets, else uni stream per packet.
    udp_stream_mode: bool,
    dead: Option<String>,
    /// Remote uni streams carrying inbound PACKET commands (stream mode).
    uni_streams: Vec<StreamId>,
    /// Per-uni-stream buffered command bytes until FIN.
    uni_bufs: HashMap<StreamId, Vec<u8>>,
    /// UDP packet codec (parser + builder + assoc state).
    udp: Option<PacketCodec>,
    /// The Juicity UDP bidi stream, opened on first send.
    udp_bidi: Option<StreamId>,
    /// Juicity: the `[0x03][addr]` bind prefix rides the first write.
    ju_bound: bool,
    last_hb: Instant,
    /// `setupTimer`'s hopTimer arm: `hasMultiPort` re-picks the remote port
    /// on a 30s dispatch timer (`hopSocket`); `None` on single-port nodes.
    hop_at: Option<Instant>,
    /// The dial spec `retarget` re-resolves on each hop.
    dial: super::DialAddr,
}

impl Session {
    /// `setupQuicConnection` + handshake + `sendAuthenticate`.
    fn connect(cfg: &Arc<Cfg>) -> io::Result<Session> {
        let remote = resolve(cfg.dial.host(), cfg.dial.port())?;
        let mut tls = if cfg.insecure {
            crate::tls::insecure_config()
        } else if let Some(pin) = cfg.pin {
            rustls::ClientConfig::builder()
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(crate::tls::PinVerify::new(pin)))
                .with_no_client_auth()
        } else {
            rustls::ClientConfig::builder()
                .with_root_certificates(crate::tls::public_roots())
                .with_no_client_auth()
        };
        // `setupQuicConnection`: `alpn.length` non-empty → `server.alpns`
        // verbatim; empty → the literal `02 68 33` ("h3") fallback.
        tls.alpn_protocols = if cfg.alpn.is_empty() {
            vec![b"h3".to_vec()]
        } else {
            cfg.alpns.clone()
        };
        let mut q = Quic::new(
            remote,
            &cfg.sni,
            Arc::new(tls),
            quic::transport_config(cfg.keepalive, &cfg.proto),
        )?;
        q.wait_connected(quic::HANDSHAKE_TIMEOUT)?;
        let msg = auth_message(cfg.version, &cfg.user, &cfg.password, &q)?;
        let sid = q
            .open_uni()
            .ok_or_else(|| invalid("tuic: no uni stream for authenticate"))?;
        let mut off = 0;
        while off < msg.len() {
            off += q.stream_write(sid, &msg[off..])?;
        }
        if cfg.version != 0 {
            q.stream_finish(sid)?;
            // A server drops packets that overtake the authenticate stream —
            // block until the FIN'd send is ACKed before returning the
            // session to callers. v0 never finishes its auth stream, so
            // there is no `Finished` event to wait for there.
            let deadline = Instant::now() + Duration::from_secs(10);
            while !q.stream_acked(sid) && q.lost().is_none() {
                if Instant::now() >= deadline {
                    break;
                }
                q.poll_wait(Duration::from_millis(50))?;
            }
        }
        Ok(Session {
            q,
            version: cfg.version,
            udp_stream_mode: cfg.udp_mode != 2,
            dead: None,
            uni_streams: Vec::new(),
            uni_bufs: HashMap::new(),
            udp: None,
            udp_bidi: None,
            ju_bound: false,
            last_hb: Instant::now(),
            // `setupTimer`: `hasMultiPort` arms a 30s `hopTimer`.
            hop_at: cfg
                .dial
                .has_multi_port()
                .then(|| Instant::now() + HOP_INTERVAL),
            dial: cfg.dial.clone(),
        })
    }

    /// A `pump` is owed without a socket wake — a conn timer (retransmit,
    /// ACK delay, keepalive, idle), the 30 s `hopTimer`, or the 10 s
    /// heartbeat. Lets stream ops that can proceed skip the full pump.
    fn pump_due(&mut self) -> bool {
        self.q.timer_due()
            || self.hop_at.is_some_and(|at| Instant::now() >= at)
            || (self.version != 0 && self.q.is_connected() && self.last_hb.elapsed() >= HEARTBEAT)
    }

    /// Pump the transport, fire the heartbeat, and drain inbound datagrams +
    /// uni-stream commands into the codec's `inbound` queue.
    fn pump(&mut self) -> io::Result<()> {
        if self.dead.is_some() {
            return Ok(());
        }
        if let Some(udp) = self.udp.as_mut() {
            if !udp.frags.is_empty() {
                // The existing UDP receive/poll loop drives expiry even when
                // no new application datagram arrives. No per-packet timer.
                udp.frags.expire(Instant::now());
            }
        }
        // `hopTimer` (`repeatInterval:30s`): `hopSocket` rebinds the UDP
        // socket to a re-picked `finalPort`; `createSocket` failure →
        // `closeWithReason:`.
        if let Some(at) = self.hop_at {
            if Instant::now() >= at {
                let remote = resolve(self.dial.host(), self.dial.port())?;
                self.q.retarget(remote)?;
                self.hop_at = Some(Instant::now() + HOP_INTERVAL);
            }
        }
        if let Err(e) = self.q.pump() {
            // `doReceiveEOF` — a dead UDP socket kills with `receive eof`.
            if e.raw_os_error().is_some() {
                self.dead = Some("receive eof".into());
                return Ok(());
            }
            return Err(e);
        }
        if let Some(reason) = self.q.lost() {
            // `doReceiveDataWithSocket` — `sslError` → `cert verify error
            // => %s`, else `ngtcp2_conn_read_pkt => %s` (the binary
            // reconnects on {-224,-225,-222,-232}; this port dies with
            // the named reason).
            self.dead = Some(if self.q.lost_crypto() {
                format!("cert verify error => {reason}")
            } else {
                format!("ngtcp2_conn_read_pkt => {reason}")
            });
            return Ok(());
        }
        // `[ver][04]` as a QUIC DATAGRAM every 10s (`sendHeartbeat` —
        // `sendBytes` flag 0x80000000 = `writev_datagram`), gated on
        // `type == "TUIC"` in `retryAuthenticate`: Juicity (v0) never
        // heartbeats.
        if self.version != 0 && self.q.is_connected() && self.last_hb.elapsed() >= HEARTBEAT {
            self.last_hb = Instant::now();
            // `sendHeartbeat` opens a fresh uni stream and passes its id
            // to the datagram write — the stream is never used nor closed
            // (it leaks one uni-stream id per beat; when the peer's
            // max_uni_streams is exhausted `open_uni_stream` fails and
            // the beat is skipped entirely).
            if self.q.open_uni().is_some() {
                let _ = self.q.send_datagram(&[self.version, CMD_HEARTBEAT]);
            }
        }
        // Native datagram inbound.
        while let Some(d) = self.q.recv_datagram() {
            if let Some(udp) = self.udp.as_mut() {
                udp.feed(&d);
            }
        }
        // Drain every stream-event queue (this session consumes none of them)
        // and gate the uni-stream sweep on actual work: during a paced
        // proxy upload the pump runs per flow-control wake and the sweep's
        // per-stream `stream_read` WouldBlock probes are pure cost — same
        // fix as the hysteria pump's housekeeping gate.
        let mut work = self.q.uni_pending();
        while let Some(id) = self.q.take_readable() {
            if self.uni_streams.contains(&id) {
                work = true;
            }
        }
        while self.q.take_writable().is_some() {}
        while self.q.take_finished().is_some() {}
        while self.q.take_stopped().is_some() {}
        if !work {
            return Ok(());
        }
        // Remote uni streams (stream-mode Packet commands): accept then drain.
        while let Some(id) = self.q.accept_uni() {
            self.uni_streams.push(id);
        }
        let mut i = 0;
        while i < self.uni_streams.len() {
            let id = self.uni_streams[i];
            let mut buf = [0u8; 16384];
            let mut ended = false;
            // Readiness is edge-like at this layer: a single event can make
            // more than16KiB available. Drain those bytes before parking;
            // another network packet is not required to finish a UDP record.
            loop {
                match self.q.stream_read(id, &mut buf) {
                    Ok(0) => {
                        if let Some(mut data) = self.uni_bufs.remove(&id) {
                            self.feed_stream_command(&mut data);
                        }
                        ended = true;
                        break;
                    }
                    Ok(n) => {
                        let mut acc = self.uni_bufs.remove(&id).unwrap_or_default();
                        acc.extend_from_slice(&buf[..n]);
                        self.feed_stream_command(&mut acc);
                        if !acc.is_empty() {
                            self.uni_bufs.insert(id, acc);
                        }
                        if self.q.stream_closed(id) {
                            self.uni_bufs.remove(&id);
                            ended = true;
                            break;
                        }
                    }
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => {
                        self.uni_bufs.remove(&id);
                        ended = true;
                        break;
                    }
                }
            }
            if ended {
                self.uni_streams.swap_remove(i);
                self.q.retire_receive(id);
            } else {
                i += 1;
            }
        }
        // Juicity UDP records ride the UDP bidi stream.
        if self.version == 0 {
            if let Some(id) = self.udp_bidi {
                let mut buf = [0u8; 16384];
                loop {
                    match self.q.stream_read(id, &mut buf) {
                        Ok(0) => break,
                        Ok(n) => {
                            if let Some(udp) = self.udp.as_mut() {
                                udp.feed_juicy(&buf[..n]);
                            }
                        }
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(e) => return Err(e),
                    }
                }
            }
        }
        Ok(())
    }

    /// Consume every complete command at the front of `data`, leaving any
    /// partial tail buffered for the next read. Commands are self-delimiting
    /// so a stream that never FINs still yields its packets.
    fn feed_stream_command(&mut self, data: &mut Vec<u8>) {
        if self.udp.is_none() {
            return;
        }
        let mut used = 0;
        while used < data.len() {
            match packet_wire_len(self.version, &data[used..]) {
                // Malformed head — drop the rest of this stream's bytes.
                Some(0) => {
                    used = data.len();
                    break;
                }
                // Head not fully buffered yet — wait for more.
                None => break,
                Some(n) if used + n <= data.len() => {
                    self.udp.as_mut().unwrap().feed(&data[used..used + n]);
                    used += n;
                }
                // Complete head, partial body — wait for more.
                Some(_) => break,
            }
        }
        data.drain(..used);
    }
}

/// Bytes one leading command occupies — used to step over stream payloads.
fn packet_wire_len(version: u8, d: &[u8]) -> Option<usize> {
    match version {
        5 => {
            if d.len() < 10 {
                return None;
            }
            if d[0] != 5 || d[1] != CMD_PACKET {
                return Some(0);
            }
            if d[6] == 0 || d[7] >= d[6] {
                return Some(0);
            }
            let len = u16::from_be_bytes([d[8], d[9]]) as usize;
            let address_type = *d.get(10)?;
            let hdr = if d[7] == 0 {
                match address_type {
                    0x00 => 10 + 1 + 1 + *d.get(11)? as usize + 2,
                    0x01 => 10 + 1 + 4 + 2,
                    0x02 => 10 + 1 + 16 + 2,
                    _ => return Some(0),
                }
            } else if address_type == 0xff {
                11
            } else {
                return Some(0);
            };
            (d.len() >= hdr).then_some(hdr + len)
        }
        4 => {
            if d.len() < 12 {
                return None;
            }
            if d[0] != 4 || d[1] != CMD_PACKET {
                return Some(0);
            }
            let len = u16::from_be_bytes([d[6], d[7]]) as usize;
            let hdr = match d[8] {
                0x01 => 15,
                0x02 => 27,
                _ => 12 + d[9] as usize,
            };
            Some(hdr + len)
        }
        _ => Some(0),
    }
}

/// `DLWTUICBackend` — the `TUIC`/`Juicity` registry rows share this builder.
pub struct Tuic {
    cfg: Arc<Cfg>,
}

struct Cfg {
    version: u8,
    host: String,
    port: u16,
    /// `finalHost:finalPort` — fresh port pick per connect.
    dial: super::DialAddr,
    sni: String,
    /// `SSLAllowInsecure` → `SSL_set_verify_enabled(ssl, 0)`.
    insecure: bool,
    /// `GCDAsyncSocketSSLPinSHA256` on the QUIC socket.
    pin: Option<[u8; 32]>,
    /// `server.alpn` — the raw string; `setupQuicConnection` gates on
    /// `alpn.length != 0`.
    alpn: String,
    /// `server.alpns` resolved at Cfg build — the charset-split list the
    /// binary feeds `SSL_set_alpn_protos_array` when `alpn` is non-empty.
    alpns: Vec<Vec<u8>>,
    user: String,
    password: String,
    keepalive: u64,
    /// `server.udp`: 2 -> QUIC DATAGRAM packets, else uni stream per packet.
    udp_mode: u8,
    proto: String,
    name: &'static str,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    let juicity = srv.kind.eq_ignore_ascii_case("Juicity");
    let version = if juicity {
        0
    } else if srv.user.len() == 36 {
        5
    } else {
        4
    };
    let sni = if !srv.sni.is_empty() {
        srv.sni.clone()
    } else if !srv.peer.is_empty() {
        srv.peer.clone()
    } else {
        srv.host.clone()
    };
    Ok(Box::new(Tuic {
        cfg: Arc::new(Cfg {
            version,
            host: srv.host.clone(),
            port: srv.port,
            dial: srv.dial_addr(),
            sni,
            insecure: srv.allow_insecure,
            pin: srv.pin_sha256(),
            alpn: srv.alpn.clone(),
            alpns: srv.alpns(),
            user: srv.user.clone(),
            password: srv.password.clone(),
            keepalive: if srv.keepalive < 5 { 30 } else { srv.keepalive },
            udp_mode: srv.udp,
            proto: srv.proto.clone(),
            name: if juicity { "juicity" } else { "tuic" },
        }),
    }))
}

impl Backend for Tuic {
    fn name(&self) -> &str {
        self.cfg.name
    }

    /// TCP: fresh session, then `[version?][0x01][addr]` on a bidi stream.
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid(format!("tuic: bad target {target:?}")))?;
        let port: u16 = port.parse().map_err(|_| invalid("tuic: bad port"))?;
        let mut s = Session::connect(&self.cfg)?;
        let sid =
            s.q.open_bidi()
                .ok_or_else(|| invalid("tuic: no bidi stream available"))?;
        let mut head = Vec::with_capacity(32);
        if self.cfg.version != 0 {
            head.push(self.cfg.version);
        }
        head.push(CMD_CONNECT);
        put_addr(&mut head, self.cfg.version, host, port);
        let mut off = 0;
        while off < head.len() {
            off += s.q.stream_write(sid, &head[off..])?;
        }
        Ok(Box::new(TuicStream {
            sess: Arc::new(Mutex::new(s)),
            id: sid,
            fin_sent: false,
            nb: std::cell::Cell::new(false),
            killed: std::sync::Arc::new(std::sync::atomic::AtomicBool::new(false)),
        }))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// UDP: fresh session, assoc_id from the global counter.
    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let mut s = Session::connect(&self.cfg)?;
        let assoc = NEXT_ASSOC.fetch_add(1, Ordering::Relaxed) + 1;
        s.udp = Some(PacketCodec::new(
            self.cfg.version,
            assoc,
            (host.to_string(), port),
        ));
        Ok(Box::new(TuicUdp {
            sess: Arc::new(Mutex::new(s)),
            pending: None,
        }))
    }
}

/// The TCP channel — one bidi stream on the session.
struct TuicStream {
    sess: Arc<Mutex<Session>>,
    id: StreamId,
    fin_sent: bool,
    /// Caller-visible raw mode — `set_nonblocking(true)` surfaces a
    /// flow-control `Blocked` as `WouldBlock` instead of parking.
    nb: std::cell::Cell<bool>,
    /// Whole-flow abort — shared across `dup` halves so `kill()` wakes a
    /// sibling parked in read/write without the session mutex.
    killed: std::sync::Arc<std::sync::atomic::AtomicBool>,
}

impl TuicStream {
    /// The steady-state stream op — mirrors `QuicStream::io`: `Blocked`
    /// is flow-control backpressure, wait on the QUIC socket and retry.
    /// `nb` callers keep raw `WouldBlock`; a kill aborts the park within
    /// one 50 ms poll interval. The session mutex is **released while
    /// parked** — a blocked reader must not starve the sibling writer.
    ///
    /// Event-driven like `doReceiveDataWithSocket:`: the pump (socket
    /// drain + datagram/uni feeds + heartbeat) runs only when the socket
    /// wakes, when a timer/hop/heartbeat is due (`pump_due`), or for an
    /// `nb` one-shot — an op that proceeds immediately pays no session
    /// bookkeeping.
    fn io<R>(&self, mut op: impl FnMut(&mut Session) -> io::Result<R>) -> io::Result<R> {
        let mut woke = false;
        loop {
            let mut s = self.sess.lock().expect("tuic session");
            if self.killed.load(std::sync::atomic::Ordering::Acquire) {
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    "tuic: stream killed",
                ));
            }
            if let Some(e) = s.dead.take() {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
            }
            if std::mem::replace(&mut woke, false) || self.nb.get() || s.pump_due() {
                s.pump()?;
            }
            match op(&mut s) {
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock && !self.nb.get() => {
                    // Datagrams already queued (ACKs that reopen the send
                    // window) — pump inline and retry; park only when the
                    // socket is truly empty.
                    if s.q.socket_ready() {
                        s.pump()?;
                        continue;
                    }
                    let readiness = s.q.wait_handle();
                    let wait = s.q.wait_duration(Duration::from_millis(50));
                    drop(s);
                    let _ = readiness.wait(wait);
                    woke = true;
                }
                r => return r,
            }
        }
    }
}

impl Read for TuicStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let id = self.id;
        self.io(|s| s.q.stream_read(id, buf))
    }
}

impl Write for TuicStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        if self.fin_sent {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, "tuic: FIN sent"));
        }
        let id = self.id;
        self.io(|s| {
            let r = s.q.stream_write(id, buf);
            // `doWriteQuicDataWithItem` — a non-transient `sendBytes`
            // errno is `write stream => %u error => %s`, a session kill.
            // Stopped / closed-stream write errors are the -221..-219
            // stream-close arm and stay `BrokenPipe` for the caller.
            if let Some(e) = s.q.send_err() {
                let reason = format!("write stream => {} error => {e}", u64::from(id));
                s.dead = Some(reason.clone());
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, reason));
            }
            r
        })
    }

    fn flush(&mut self) -> io::Result<()> {
        self.sess.lock().expect("tuic session").pump()
    }
}

impl Stream for TuicStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(TuicStream {
            sess: Arc::clone(&self.sess),
            id: self.id,
            fin_sent: self.fin_sent,
            nb: std::cell::Cell::new(self.nb.get()),
            killed: std::sync::Arc::clone(&self.killed),
        }))
    }

    /// `closeSocket` — whole-flow abort: the flag wakes parked sibling
    /// reads within a poll interval; the wire-side reset needs the lock
    /// a parked op now *drops* during its socket wait, so a bounded
    /// retry almost always lands it — the bound means no deadlock.
    fn kill(&self) -> io::Result<()> {
        self.killed
            .store(true, std::sync::atomic::Ordering::Release);
        for _ in 0..40 {
            if let Ok(mut s) = self.sess.try_lock() {
                // The wire abort must actually queue — reset failures
                // surface instead of pretending the peer was told.
                s.q.stream_reset(self.id, 0)?;
                return Ok(());
            }
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
        Err(io::Error::new(
            io::ErrorKind::TimedOut,
            "tuic: kill could not queue the reset (session lock held)",
        ))
    }

    fn set_nonblocking(&self, nb: bool) -> io::Result<()> {
        self.nb.set(nb);
        Ok(())
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.sess.lock().expect("tuic session");
        s.q.stream_finish(self.id)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.sess.lock().expect("tuic session").q.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.sess.lock().expect("tuic session").q.wants_write()
    }
}

/// The datagram channel — packets keyed by `assoc`, either QUIC DATAGRAM
/// frames (`server.udp == 2`) or one uni stream per packet; Juicity records
/// ride one bidi stream.
struct TuicUdp {
    sess: Arc<Mutex<Session>>,
    /// One accepted UDP message may await reliable-stream credit. Admission
    /// of another message is refused until this owner has drained.
    pending: Option<UdpStreamWrite>,
}

struct UdpStreamWrite {
    id: StreamId,
    bytes: Vec<u8>,
    off: usize,
    finish: bool,
}

impl UdpStreamWrite {
    /// Like native currentWrite/bytesDone, retain the original stream and
    /// buffer across a short write. A retry never re-encodes accepted bytes.
    fn advance(&mut self, q: &mut Quic) -> io::Result<bool> {
        while self.off < self.bytes.len() {
            match q.stream_write(self.id, &self.bytes[self.off..]) {
                Ok(0) => return Ok(false),
                Ok(n) => self.off += n,
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                    ) =>
                {
                    return Ok(false);
                }
                Err(e) => return Err(e),
            }
        }
        if self.finish {
            match q.stream_finish(self.id) {
                Ok(()) => {}
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                    ) =>
                {
                    return Ok(false);
                }
                Err(e) => return Err(e),
            }
        }
        Ok(true)
    }

    fn drive(mut self, q: &mut Quic) -> io::Result<Option<Self>> {
        match self.advance(q) {
            Ok(true) => Ok(None),
            Ok(false) => Ok(Some(self)),
            Err(e) => {
                let _ = q.stream_reset(self.id, 0);
                Err(e)
            }
        }
    }
}

impl TuicUdp {
    fn resume(s: &mut Session, pending: &mut Option<UdpStreamWrite>) -> io::Result<bool> {
        if let Some(write) = pending.take() {
            *pending = write.drive(&mut s.q)?;
        }
        Ok(pending.is_none())
    }

    fn queue_stream(
        s: &mut Session,
        pending: &mut Option<UdpStreamWrite>,
        id: StreamId,
        bytes: Vec<u8>,
        finish: bool,
    ) -> io::Result<()> {
        debug_assert!(pending.is_none());
        *pending = UdpStreamWrite {
            id,
            bytes,
            off: 0,
            finish,
        }
        .drive(&mut s.q)?;
        // Ownership of the whole message transferred, even if QUIC accepted
        // only a prefix. WouldBlock is reserved for the next message.
        Ok(())
    }

    /// Native DATAGRAM remains unreliable; do not turn its drop policy into
    /// a reliable queue or force POLLOUT while awaiting stream-level credit.
    fn emit_datagram(s: &mut Session, pkt: &[u8]) -> io::Result<()> {
        let r = s.q.send_datagram(pkt);
        if r.is_err() {
            if let Some(se) = s.q.send_err() {
                // Same `sendBytes` errno arm — the item's streamId is not
                // tracked for datagram sends.
                let reason = format!("write stream => 0 error => {se}");
                s.dead = Some(reason.clone());
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, reason));
            }
        }
        r
    }
}

impl Datagrams for TuicUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if data.len() > u16::MAX as usize {
            return Err(invalid("tuic: datagram exceeds the u16 payload limit"));
        }
        let mut s = self.sess.lock().expect("tuic session");
        if let Some(e) = s.dead.take() {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
        }
        s.pump()?;
        if !Self::resume(&mut s, &mut self.pending)? {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        if s.udp.is_none() {
            return Err(invalid("tuic: udp channel uninitialised"));
        }
        match s.version {
            5 => {
                if s.udp_stream_mode {
                    // Keep the native one-item/one-stream ownership while
                    // encoding one complete command for standard TUIC peers.
                    // Concatenated commands on one stream are not portable:
                    // sing-box reads the first and cancels its remaining tail.
                    let id = s.q.open_uni().ok_or(io::ErrorKind::WouldBlock)?;
                    let packet = s.udp.as_mut().unwrap().build_v5_stream(data);
                    Self::queue_stream(&mut s, &mut self.pending, id, packet, true)
                } else {
                    let packet = s.udp.as_mut().unwrap().build_v5(data);
                    for fragment in packet.chunks(V5_RECORD_CAP) {
                        Self::emit_datagram(&mut s, fragment)?;
                    }
                    Ok(())
                }
            }
            4 => {
                if s.udp_stream_mode {
                    let id = s.q.open_uni().ok_or(io::ErrorKind::WouldBlock)?;
                    let packet = s.udp.as_ref().unwrap().build_v4(data);
                    Self::queue_stream(&mut s, &mut self.pending, id, packet, true)
                } else {
                    let packet = s.udp.as_ref().unwrap().build_v4(data);
                    Self::emit_datagram(&mut s, &packet)
                }
            }
            _ => {
                // Juicity: `[addr][len:2BE][data]` records on the UDP bidi
                // stream; the first write is prefixed `[0x03][addr]`.
                if s.udp_bidi.is_none() {
                    s.udp_bidi = Some(s.q.open_bidi().ok_or(io::ErrorKind::WouldBlock)?);
                }
                let id = s.udp_bidi.unwrap();
                let bind = !s.ju_bound;
                s.ju_bound = true;
                let rec = s.udp.as_ref().unwrap().build_v0(data, bind);
                Self::queue_stream(&mut s, &mut self.pending, id, rec, false)
            }
        }
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut s = self.sess.lock().expect("tuic session");
        loop {
            if let Some(e) = s.dead.take() {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
            }
            let next = s.udp.as_mut().and_then(|u| u.inbound.pop_front());
            if let Some(pkt) = next {
                if pkt.len() > buf.len() {
                    return Err(invalid("tuic: datagram larger than the buffer"));
                }
                buf[..pkt.len()].copy_from_slice(&pkt);
                return Ok(pkt.len());
            }
            s.pump()?;
            Self::resume(&mut s, &mut self.pending)?;
            if s.udp.as_ref().is_none_or(|u| u.inbound.is_empty()) {
                if s.dead.is_some() {
                    continue;
                }
                return Err(io::Error::new(
                    io::ErrorKind::WouldBlock,
                    "tuic: no datagram",
                ));
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.sess.lock().expect("tuic session").q.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.sess.lock().expect("tuic session").q.wants_write()
    }
}

impl Drop for TuicUdp {
    /// `sendDissociate` — uni stream `[ver][03][assoc]` + FIN.
    fn drop(&mut self) {
        // Release the owned application buffer before taking the session
        // lock, then retire any partial stream at the peer as well.
        let partial = self.pending.take().map(|write| write.id);
        if let Ok(mut s) = self.sess.lock() {
            if let Some(id) = partial {
                let _ = s.q.stream_reset(id, 0);
            }
            if s.version == 0 || s.dead.is_some() {
                return;
            }
            let assoc = s.udp.as_ref().map(|u| u.assoc).unwrap_or(0);
            if let Some(sid) = s.q.open_uni() {
                let mut p = Vec::with_capacity(8);
                p.push(s.version);
                p.push(CMD_DISSOCIATE);
                if s.version == 4 {
                    p.extend_from_slice(&assoc.to_be_bytes());
                } else {
                    p.extend_from_slice(&(assoc as u16).to_be_bytes());
                }
                let _ = s.q.stream_write(sid, &p);
                let _ = s.q.stream_finish(sid);
                let _ = s.q.pump();
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn codec(version: u8) -> PacketCodec {
        PacketCodec::new(version, 7, ("127.0.0.1".into(), 80))
    }

    #[test]
    fn addr_encoding_versions() {
        let mut v = Vec::new();
        put_addr(&mut v, 5, "1.2.3.4", 80);
        assert_eq!(v, [1, 1, 2, 3, 4, 0, 80]);
        v.clear();
        put_addr(&mut v, 5, "::1", 443);
        assert_eq!(v[0], 2);
        assert_eq!(v.len(), 19);
        v.clear();
        put_addr(&mut v, 5, "example.com", 53);
        assert_eq!(v[0], 0);
        assert_eq!(v[1], 11);
        assert_eq!(&v[2..13], b"example.com");
        assert_eq!(&v[13..], [0, 53]);
        v.clear();
        put_addr(&mut v, 0, "example.com", 53);
        assert_eq!(v[0], 3);
        v.clear();
        put_addr(&mut v, 0, "::1", 443);
        assert_eq!(v[0], 4);
    }

    #[test]
    fn version_pick() {
        let mut srv = Server {
            kind: "TUIC".into(),
            user: "00000000-0000-0000-0000-000000000000".into(),
            ..Default::default()
        };
        let _ = new(&srv).unwrap();
        srv.user = "not-a-uuid".into();
        let _ = new(&srv).unwrap();
        srv.kind = "Juicity".into();
        let _ = new(&srv).unwrap();
    }

    #[test]
    fn v4_packet_roundtrip() {
        let mut c = codec(4);
        let wire = c.build_v4(b"hello");
        c.feed(&wire);
        assert_eq!(c.inbound.pop_front().unwrap(), b"hello");
        // Truncated or mismatched assoc must drop.
        c.feed(&wire[..wire.len() - 2]);
        let mut bad = wire.clone();
        bad[2] = 9;
        c.feed(&bad);
        assert!(c.inbound.is_empty());
    }

    #[test]
    fn v5_packet_roundtrip_and_fragments() {
        let mut c = codec(5);
        // Single-fragment packet.
        let mut w = vec![5u8, CMD_PACKET];
        w.extend_from_slice(&7u16.to_be_bytes());
        w.extend_from_slice(&0u16.to_be_bytes());
        w.extend_from_slice(&[1, 0]);
        w.extend_from_slice(&5u16.to_be_bytes());
        put_addr(&mut w, 5, "127.0.0.1", 80);
        w.extend_from_slice(b"hello");
        c.feed(&w);
        assert_eq!(c.inbound.pop_front().unwrap(), b"hello");

        // Two-fragment packet: frag0 = addr + "he", frag1 = 0xFF + "llo".
        let mut f0 = vec![5u8, CMD_PACKET];
        f0.extend_from_slice(&7u16.to_be_bytes());
        f0.extend_from_slice(&3u16.to_be_bytes());
        f0.extend_from_slice(&[2, 0]);
        f0.extend_from_slice(&2u16.to_be_bytes());
        put_addr(&mut f0, 5, "127.0.0.1", 80);
        f0.extend_from_slice(b"he");
        let mut f1 = vec![5u8, CMD_PACKET];
        f1.extend_from_slice(&7u16.to_be_bytes());
        f1.extend_from_slice(&3u16.to_be_bytes());
        f1.extend_from_slice(&[2, 1]);
        f1.extend_from_slice(&3u16.to_be_bytes());
        f1.push(0xFF);
        f1.extend_from_slice(b"llo");
        c.feed(&f0);
        assert!(c.inbound.is_empty());
        c.feed(&f1);
        assert_eq!(c.inbound.pop_front().unwrap(), b"hello");
    }

    /// Independent wire fixture: association7, packet0x1234, IPv4 target.
    /// Do not use the production packet builder to validate its receive side.
    fn v5_inbound_fragment(total: u8, index: u8, payload: &[u8]) -> Vec<u8> {
        let mut wire = vec![5, 2, 0, 7, 0x12, 0x34, total, index];
        wire.extend_from_slice(&(payload.len() as u16).to_be_bytes());
        if index == 0 || total == 1 {
            wire.extend_from_slice(&[1, 127, 0, 0, 1, 0, 80]);
        } else {
            wire.push(0xff);
        }
        wire.extend_from_slice(payload);
        wire
    }

    fn v5_packet_id_fragment(packet: u16, total: u8, index: u8, payload: &[u8]) -> Vec<u8> {
        let mut wire = v5_inbound_fragment(total, index, payload);
        wire[4..6].copy_from_slice(&packet.to_be_bytes());
        wire
    }

    #[test]
    fn completed_datagrams_bound_tuic_codec_after_reassembly() {
        let mut c = codec(5);
        for sequence in 0..128u16 {
            c.feed(&v5_packet_id_fragment(
                sequence,
                2,
                0,
                &sequence.to_be_bytes(),
            ));
            c.feed(&v5_packet_id_fragment(sequence, 2, 1, b"tail"));
        }
        for sequence in 64..128u16 {
            let mut expected = sequence.to_be_bytes().to_vec();
            expected.extend_from_slice(b"tail");
            assert_eq!(c.inbound.pop_front(), Some(expected));
        }
        assert!(c.inbound.is_empty());
        c.feed(&v5_packet_id_fragment(200, 1, 0, b"resumed"));
        assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"resumed"[..]));
    }

    #[test]
    fn v5_packet_isolation_interleaved_ids_never_mix() {
        let mut c = codec(5);
        c.feed(&v5_packet_id_fragment(10, 2, 0, b"A-first"));
        c.feed(&v5_packet_id_fragment(11, 2, 1, b"B-last"));
        assert!(
            c.inbound.is_empty(),
            "fragments from different packet IDs cannot complete a message"
        );
        c.feed(&v5_packet_id_fragment(11, 2, 0, b"B-first"));
        assert_eq!(
            c.inbound.pop_front().as_deref(),
            Some(&b"B-firstB-last"[..])
        );
        c.feed(&v5_packet_id_fragment(10, 2, 1, b"A-last"));
        assert_eq!(
            c.inbound.pop_front().as_deref(),
            Some(&b"A-firstA-last"[..])
        );
        assert!(c.inbound.is_empty());
    }

    #[test]
    fn v5_packet_isolation_bad_packet_preserves_others() {
        let mut c = codec(5);
        c.feed(&v5_packet_id_fragment(10, 2, 0, b"safe"));
        let mut bad = v5_packet_id_fragment(11, 2, 1, b"broken");
        bad.pop();
        c.feed(&bad);
        c.feed(&v5_packet_id_fragment(10, 2, 1, b"-tail"));
        assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"safe-tail"[..]));
        assert!(c.inbound.is_empty());
    }

    #[test]
    fn v5_packet_isolation_total_change_retires_old_members() {
        let mut c = codec(5);
        c.feed(&v5_packet_id_fragment(10, 3, 0, b"stale"));
        c.feed(&v5_packet_id_fragment(10, 2, 1, b"-tail"));
        assert!(
            c.inbound.is_empty(),
            "a changed fragment count cannot complete with stale members"
        );
        c.feed(&v5_packet_id_fragment(10, 2, 0, b"fresh"));
        assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"fresh-tail"[..]));
    }

    #[test]
    fn v5_packet_isolation_invalid_fragment_counts_drop() {
        for (total, index) in [(0, 0), (1, 1), (2, 2)] {
            let mut c = codec(5);
            c.feed(&v5_packet_id_fragment(10, total, index, b"invalid"));
            assert!(c.inbound.is_empty());
            assert!(
                c.frags.is_empty(),
                "invalid metadata cannot retain a fragment"
            );
        }
    }

    #[test]
    fn v5_packet_isolation_rejects_oversize_assembly() {
        let mut c = codec(5);
        for index in 0..3 {
            c.feed(&v5_packet_id_fragment(10, 3, index, &vec![index; 30_000]));
        }
        assert!(
            c.inbound.is_empty(),
            "a UDP packet cannot exceed the u16 length ceiling"
        );
        assert!(c.frags.is_empty());
    }

    #[test]
    fn v5_packet_isolation_reads_wire_source_address() {
        let ipv6 = [2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 80];
        let domain = [0, 5, b'a', b'.', b'c', b'o', b'm', 0, 80];
        for address in [&ipv6[..], &domain[..]] {
            let mut c = codec(5); // configured target is IPv4; source may differ
            let mut wire = vec![5, 2, 0, 7, 0, 10, 1, 0, 0, 3];
            wire.extend_from_slice(address);
            wire.extend_from_slice(b"yes");
            c.feed(&wire);
            assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"yes"[..]));
        }
    }

    #[test]
    fn v5_packet_isolation_stream_domain_boundary() {
        let mut wire = vec![
            5, 2, 0, 7, 0, 10, 1, 0, 0, 3, 0, 5, b'a', b'.', b'c', b'o', b'm', 0, 80,
        ];
        wire.extend_from_slice(b"yes");
        assert_eq!(packet_wire_len(5, &wire), Some(wire.len()));
        for end in 10..19 {
            assert_eq!(
                packet_wire_len(5, &wire[..end]),
                None,
                "partial address at {end}"
            );
        }
    }

    #[test]
    fn v5_fragment_expiry_releases_only_old_packets() {
        let mut fragments = V5Fragments::default();
        let start = Instant::now();
        fragments.feed(10, 2, 0, b"expired", start);
        fragments.feed(11, 2, 1, b"-tail", start + Duration::from_secs(9));
        fragments.expire(start + V5_FRAGMENT_LIFETIME - Duration::from_nanos(1));
        assert_eq!(fragments.packet_count(), 2);
        fragments.expire(start + V5_FRAGMENT_LIFETIME);
        assert_eq!(fragments.packet_count(), 1);
        assert_eq!(fragments.bytes, 5);
        assert_eq!(
            fragments
                .feed(11, 2, 0, b"fresh", start + V5_FRAGMENT_LIFETIME)
                .as_deref(),
            Some(&b"fresh-tail"[..])
        );
        assert!(fragments
            .feed(10, 2, 1, b"orphan", start + V5_FRAGMENT_LIFETIME)
            .is_none());
        fragments.expire(start + V5_FRAGMENT_LIFETIME * 2);
        assert_eq!(
            (
                fragments.packet_count(),
                fragments.bytes,
                fragments.capacity()
            ),
            (0, 0, 0)
        );
        assert!(fragments.next_expiry.is_none());
    }

    #[test]
    fn v5_fragment_duplicates_do_not_allocate_or_extend_lifetime() {
        let mut fragments = V5Fragments::default();
        let start = Instant::now();
        fragments.feed(10, 2, 0, b"repeat", start);
        let before = crate::alloc_count::count();
        for _ in 0..1024 {
            assert!(fragments
                .feed(10, 2, 0, b"repeat", start + Duration::from_secs(9))
                .is_none());
        }
        assert_eq!(crate::alloc_count::count() - before, 0);
        assert_eq!((fragments.len(), fragments.bytes), (1, 6));
        fragments.expire(start + V5_FRAGMENT_LIFETIME);
        assert_eq!((fragments.bytes, fragments.capacity()), (0, 0));
    }

    #[test]
    fn v5_fragment_packet_budget_evicts_oldest_and_recovers() {
        let mut fragments = V5Fragments::default();
        let start = Instant::now();
        for id in 0..=V5_FRAGMENT_PACKETS as u16 {
            fragments.feed(
                id,
                2,
                0,
                &id.to_be_bytes(),
                start + Duration::from_millis(id as u64),
            );
            assert!(fragments.packet_count() <= V5_FRAGMENT_PACKETS);
            assert!(fragments.bytes <= V5_FRAGMENT_BYTES);
        }
        assert!(
            fragments.index(0).is_none(),
            "the oldest incomplete packet is evicted"
        );
        let now = start + Duration::from_secs(1);
        let id = V5_FRAGMENT_PACKETS as u16;
        let mut expected = id.to_be_bytes().to_vec();
        expected.extend_from_slice(b"tail");
        assert_eq!(fragments.feed(id, 2, 1, b"tail", now), Some(expected));
        assert!(fragments.feed(0, 2, 1, b"orphan", now).is_none());
        fragments.expire(now + V5_FRAGMENT_LIFETIME);
        assert_eq!(
            (
                fragments.packet_count(),
                fragments.bytes,
                fragments.capacity()
            ),
            (0, 0, 0)
        );
    }

    #[test]
    fn v5_fragment_byte_budget_limits_incomplete_payloads() {
        let mut fragments = V5Fragments::default();
        let start = Instant::now();
        let payload = vec![0x5a; 60_000];
        let mut peak = 0;
        for id in 0..32 {
            fragments.feed(id, 2, 0, &payload, start + Duration::from_millis(id as u64));
            peak = peak.max(fragments.bytes);
            assert!(fragments.bytes <= V5_FRAGMENT_BYTES);
        }
        assert_eq!(fragments.packet_count(), V5_FRAGMENT_BYTES / payload.len());
        assert!(fragments.index(0).is_none());
        let packet = fragments
            .feed(31, 2, 1, b"tail", start + Duration::from_secs(1))
            .unwrap();
        assert_eq!(&packet[..60_000], payload);
        assert_eq!(&packet[60_000..], b"tail");
        fragments.expire(start + V5_FRAGMENT_LIFETIME + Duration::from_secs(1));
        assert_eq!((fragments.bytes, fragments.capacity()), (0, 0));
        eprintln!("TUIC_FRAGMENT_BUDGET offered_packets=32 payload_per_packet=60000 peak_pending_payload={peak} after_expiry_bytes=0 after_expiry_capacity=0");
    }

    #[test]
    fn v5_packet_ids_wrap_and_single_packets_leave_other_ids_intact() {
        let mut c = codec(5);
        c.feed(&v5_packet_id_fragment(u16::MAX, 2, 0, b"old"));
        c.feed(&v5_packet_id_fragment(0, 2, 1, b"-zero"));
        c.feed(&v5_packet_id_fragment(1, 1, 0, b"single"));
        assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"single"[..]));
        c.feed(&v5_packet_id_fragment(0, 2, 0, b"new"));
        c.feed(&v5_packet_id_fragment(u16::MAX, 2, 1, b"-last"));
        assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"new-zero"[..]));
        assert_eq!(c.inbound.pop_front().as_deref(), Some(&b"old-last"[..]));
        assert_eq!((c.frags.bytes, c.frags.capacity()), (0, 0));
    }

    #[test]
    fn v5_packet_address_tags_follow_fragment_position() {
        let mut c = codec(5);
        let mut missing_source = vec![5, 2, 0, 7, 0, 1, 1, 0, 0, 1, 0xff, b'x'];
        c.feed(&missing_source);
        assert!(c.inbound.is_empty());
        // A continuation must use the None tag, not a partial source address.
        missing_source[6] = 2;
        missing_source[7] = 1;
        missing_source[10] = 1;
        c.feed(&missing_source);
        assert_eq!((c.frags.bytes, c.frags.capacity()), (0, 0));
    }

    #[test]
    fn v5_fragment_length_error_retires_pending_payloads() {
        let mut c = codec(5);
        c.feed(&v5_inbound_fragment(2, 0, b"old"));
        assert_eq!(c.frags.len(), 1);

        // The session routes by association before reaching this backend.
        let mut unrelated = v5_inbound_fragment(2, 1, b"tail");
        unrelated[3] = 8;
        unrelated.pop();
        c.feed(&unrelated);
        assert_eq!(
            c.frags.len(),
            1,
            "another association cannot clear this one"
        );

        let mut malformed = v5_inbound_fragment(2, 1, b"tail");
        malformed.pop(); // still a complete header, but not the declared body
        c.feed(&malformed);
        assert!(c.inbound.is_empty());
        assert_eq!((c.frags.len(), c.frags.capacity()), (0, 0));

        c.feed(&v5_inbound_fragment(2, 0, b"new"));
        c.feed(&v5_inbound_fragment(2, 1, b"tail"));
        assert_eq!(c.inbound.pop_front().unwrap(), b"newtail");
        assert!(c.inbound.is_empty());
    }

    #[test]
    fn v5_fragment_missing_index_discards_partial_message() {
        let mut c = codec(5);
        c.feed(&v5_inbound_fragment(2, 0, b"left"));
        c.feed(&v5_inbound_fragment(2, 2, b"wrong-index"));
        // Two stored entries do not imply that indices0 and1 are present.
        assert!(
            c.inbound.is_empty(),
            "must not deliver a partial UDP message"
        );
        assert_eq!((c.frags.len(), c.frags.capacity()), (0, 0));

        c.feed(&v5_inbound_fragment(2, 1, b"right"));
        c.feed(&v5_inbound_fragment(2, 0, b"fresh"));
        assert_eq!(c.inbound.pop_front().unwrap(), b"freshright");
        assert!(c.inbound.is_empty());
    }

    #[test]
    fn v5_fragment_empty_member_discards_partial_message() {
        let mut c = codec(5);
        // The first header is17B, so this reaches native assembly rather
        // than the earlier <12B short-command drop.
        c.feed(&v5_inbound_fragment(2, 0, b""));
        c.feed(&v5_inbound_fragment(2, 1, b"tail"));
        assert!(c.inbound.is_empty(), "an empty member invalidates assembly");
        assert_eq!((c.frags.len(), c.frags.capacity()), (0, 0));
    }

    #[test]
    fn v5_fragment_reordered_duplicates_complete_once_and_release_storage() {
        let mut c = codec(5);
        for wire in [
            v5_inbound_fragment(3, 2, b"C"),
            v5_inbound_fragment(3, 0, b"A"),
            v5_inbound_fragment(3, 0, b"X"),
        ] {
            c.feed(&wire);
            assert!(c.inbound.is_empty());
        }
        c.feed(&v5_inbound_fragment(3, 1, b"B"));
        assert_eq!(c.inbound.pop_front().unwrap(), b"XBC");
        assert!(c.inbound.is_empty());
        assert_eq!((c.frags.len(), c.frags.capacity()), (0, 0));
    }

    #[test]
    fn v5_fragment_assembly_allocates_once_and_retires_table() {
        const PACKETS: usize = 32;
        const FRAGMENTS: u8 = 8;
        let wires: Vec<_> = (0..FRAGMENTS)
            .map(|index| v5_inbound_fragment(FRAGMENTS, index, &vec![index; 1024]))
            .collect();
        let expected: Vec<_> = (0..FRAGMENTS)
            .flat_map(|index| std::iter::repeat_n(index, 1024))
            .collect();
        let mut c = codec(5);
        c.inbound.reserve(1); // isolate fragment/assembly ownership
        let before = crate::alloc_count::count();
        let mut retained_capacity = 0;
        for _ in 0..PACKETS {
            for wire in &wires {
                c.feed(wire);
            }
            assert_eq!(c.inbound.pop_front().unwrap(), expected);
            assert!(c.inbound.is_empty());
            retained_capacity = retained_capacity.max(c.frags.capacity());
        }
        let allocations = crate::alloc_count::count() - before;
        eprintln!("TUIC_FRAGMENT_PROBE packets={PACKETS} bytes_per_packet={} allocations={allocations} retained_table_capacity={retained_capacity}", expected.len());
        // One table, one owned Vec per fragment, and one assembled output.
        assert_eq!(
            (allocations, retained_capacity),
            (PACKETS * (usize::from(FRAGMENTS) + 2), 0)
        );
    }

    #[test]
    fn v5_build_fragments_match_parser() {
        let mut c = codec(5);
        let data = vec![0xABu8; 4000];
        let wire = c.build_v5(&data);
        assert!(wire.chunks(V5_RECORD_CAP).len() >= 3);
        // Frag0 carries the addr; later frags `0xFF`.
        assert_eq!(wire[10], 0x01);
        assert_eq!(wire[V5_RECORD_CAP + 10], 0xFF);
        for pkt in wire.chunks(V5_RECORD_CAP) {
            c.feed(pkt);
        }
        assert_eq!(c.inbound.pop_front().unwrap(), data);
    }

    #[test]
    fn tuic_outbound_encoding_uses_one_owned_allocation() {
        let mut c = codec(5);
        let data = vec![0x5a; 8192];
        for native in [false, true] {
            let before = crate::alloc_count::count();
            let wire = if native {
                c.build_v5(&data)
            } else {
                c.build_v5_stream(&data)
            };
            let allocations = crate::alloc_count::count() - before;
            std::hint::black_box(&wire);
            eprintln!("TUIC_ENCODE_PROBE native_datagram={native} payload_bytes={} allocations={allocations}", data.len());
            assert_eq!(allocations, 1, "one buffer owns the complete packet");
        }
    }

    #[test]
    fn tuic_outbound_exact_fragment_boundary_roundtrips() {
        // IPv4:1143B first payload, then1149B per continuation. Exact
        // boundaries must not advertise an extra empty fragment.
        for size in [1143, 2292, 3441] {
            let mut c = codec(5);
            let payload = vec![0x37; size];
            let wire = c.build_v5(&payload);
            for packet in wire.chunks(V5_RECORD_CAP) {
                c.feed(packet);
            }
            assert_eq!(c.inbound.pop_front(), Some(payload), "{size}B packet");
            assert!(c.inbound.is_empty());
        }
    }

    #[test]
    fn juicy_record_parser() {
        let mut c = codec(0);
        // Inbound records are bare `[addr][len][data]` — the `[03][addr]`
        // bind prefix only exists on the send side.
        let w = c.build_v0(b"hello", false);
        c.feed(&w);
        assert_eq!(c.inbound.pop_front().unwrap(), b"hello");
        // Split mid-record: the state machine must hold the partial head.
        let mut c2 = codec(0);
        let w2 = c2.build_v0(b"hello", false);
        c2.feed(&w2[..4]);
        assert!(c2.inbound.is_empty());
        c2.feed(&w2[4..]);
        assert_eq!(c2.inbound.pop_front().unwrap(), b"hello");
        // Domain-addressed record.
        let mut c3 = codec(0);
        c3.dest = ("example.com".into(), 53);
        let d = c3.build_v0(b"abc", false);
        c3.feed(&d);
        assert_eq!(c3.inbound.pop_front().unwrap(), b"abc");
    }

    #[test]
    fn auth_message_v4_is_blake3() {
        let h = blake3::hash(b"hunter2");
        let mut m = Vec::new();
        m.extend_from_slice(&4u16.to_le_bytes());
        m.extend_from_slice(h.as_bytes());
        assert_eq!(m.len(), 34);
        assert_eq!(&m[..2], [4, 0]);
    }

    #[test]
    fn uuid_parse_shape() {
        let uuid = uuid_bytes("12345678-1234-1234-1234-123456789abc").unwrap();
        assert_eq!(uuid[0], 0x12);
        assert_eq!(uuid[15], 0xbc);
    }

    fn interop_server() -> Server {
        let addr = std::env::var("SHADOWCORE_TUIC_INTEROP")
            .expect("set SHADOWCORE_TUIC_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        Server {
            kind: "TUIC".into(),
            host: host.to_string(),
            port: port.parse().expect("port"),
            // 36-char uuid selects v5 — sing-box's only dialect.
            user: std::env::var("SHADOWCORE_TUIC_UUID")
                .unwrap_or_else(|_| "00000000-0000-0000-0000-000000000000".into()),
            password: std::env::var("SHADOWCORE_TUIC_PASSWORD")
                .unwrap_or_else(|_| "shadowcore-interop".into()),
            hpkp: crate::tls::pin_hex_of_file(
                &std::env::var("SHADOWCORE_TUIC_CERT").expect("pinned CA DER path"),
            )
            .expect("pin"),
            sni: std::env::var("SHADOWCORE_TUIC_SNI").unwrap_or_else(|_| "shadowcore.test".into()),
            alpn: std::env::var("SHADOWCORE_TUIC_ALPN").unwrap_or_default(),
            udp: std::env::var("SHADOWCORE_TUIC_UDP")
                .ok()
                .and_then(|v| v.parse().ok())
                .unwrap_or(2),
            proto: std::env::var("SHADOWCORE_TUIC_CC").unwrap_or_else(|_| "cubic".into()),
            keepalive: 10,
            ..Default::default()
        }
    }

    /// TCP leg: CONNECT `[05][01][addr]` on a bidi stream through a sing-box
    /// `tuic` inbound to a plain HTTP origin — the marker proves the QUIC +
    /// TLS exporter auth + command layer all interop.
    #[test]
    #[ignore = "needs a tuic node: run scripts/interop.sh"]
    fn tuic_v5_reaches_the_origin_through_a_node() {
        let s = interop_server();
        let target = std::env::var("SHADOWCORE_TUIC_TARGET")
            .expect("set the origin address it should reach");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: origin.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");

        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut got = Vec::with_capacity(64);
        let mut buf = [0u8; 4096];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "tuic: peer stalled; the origin marker never arrived"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("tuic: read through the node: {e}"),
            }
        }
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// UDP leg: `[05][02][assoc][pktid][1][0][len][addr][data]` as QUIC
    /// DATAGRAM frames (`udp=2`) against sing-box's `udp_relay_mode=native`,
    /// echoed back through the assoc channel.
    #[test]
    #[ignore = "needs a tuic node: run scripts/interop.sh"]
    fn tuic_v5_carries_a_datagram_both_ways_through_a_node() {
        let s = interop_server();
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-TUIC-DGRAM";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "tuic: no datagram within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("tuic: recv through the node: {e}"),
            }
        }
    }

    /// Same datagram channel in stream mode (`udp != 2`): each packet rides a
    /// fresh uni stream — sing-box `udp_relay_mode=quic`.
    #[test]
    #[ignore = "needs a tuic node: run scripts/interop.sh"]
    fn tuic_v5_stream_mode_carries_a_datagram_both_ways() {
        let mut s = interop_server();
        s.udp = 1;
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let backend = new(&s).expect("backend");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-TUIC-STREAM";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "tuic stream-mode: no datagram within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("tuic stream-mode: recv through the node: {e}"),
            }
        }
    }

    /// TUIC v5 over QUIC against sing-box's own inbound — uuid+ekm auth,
    /// stream open, and the echo path checked by code we did not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn tuic_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"tuic","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014","password":"shadowcore-tuic"}],"congestion_control":"bbr","tls":{"enabled":true,"alpn":["tuic"],"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let s = Server {
            kind: "TUIC".into(),
            host: "127.0.0.1".into(),
            port,
            user: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            password: "shadowcore-tuic".into(),
            sni: "pkcs12-test".into(),
            // The binary's `setupQuicConnection` falls back to ALPN "h3" —
            // sing-box's tuic inbound wants "tuic", set it like a real
            // deployment against that implementation would.
            alpn: "tuic".into(),
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box tuic node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "tuic/sing-box");
        let _ = node_proc.kill();
    }

    /// Exercise reliable UDP packets beyond the driver's16KiB read chunk.
    /// End-of-session SC_QUIC_STATS also exposes retained receive records.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn tuic_udp_stream_large_packets_with_a_sing_box_node() {
        // Preserve the60KB peer-limit diagnostic separately: sing-box
        // currently reports WSAEMSGSIZE on that target-side UDP reply.
        check_tuic_udp_sizes(1, &[1, 1200, 8192, 16384, 60000]);
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn tuic_udp_stream_packets_within_peer_buffer_with_a_sing_box_node() {
        // The independent node accepts16KiB target UDP messages; both
        //32KB and60KB replies hit its own WSAEMSGSIZE receive limit.
        // The controlled QUIC test below retains the full60KB boundary.
        check_tuic_udp_sizes(1, &[1, 1200, 8192, 16000, 16384]);
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn tuic_udp_datagram_fragments_with_a_sing_box_node() {
        // These larger replies require reassembly over the native QUIC
        // DATAGRAM path, independently of the reliable uni-stream parser.
        check_tuic_udp_sizes(2, &[1, 1200, 8192, 16000, 16384]);
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn tuic_udp_stream_cold_fragments_with_a_sing_box_node() {
        // First payload is within the original SOCKS ingress envelope and
        // already requires two TUIC fragments. No small priming exchange.
        check_tuic_udp_sizes(1, &[1400, 2292, 3441]);
    }

    fn check_tuic_udp_sizes(udp_mode: u8, sizes: &[usize]) {
        use crate::backend::interop_test::sing_box_node;
        const COUNT: usize = 20;
        let origin = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(3)))
            .unwrap();
        let target = origin.local_addr().unwrap();
        let origin_worker = std::thread::spawn(move || {
            let mut buf = vec![0u8; 65536];
            for _ in 0..COUNT {
                let (n, peer) = origin.recv_from(&mut buf).unwrap();
                assert_eq!(origin.send_to(&buf[..n], peer).unwrap(), n);
            }
        });
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"tuic","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014","password":"shadowcore-tuic"}],"congestion_control":"bbr","tls":{"enabled":true,"alpn":["tuic"],"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let server = Server {
            kind: "TUIC".into(),
            host: "127.0.0.1".into(),
            port,
            user: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            password: "shadowcore-tuic".into(),
            sni: "pkcs12-test".into(),
            alpn: "tuic".into(),
            udp: udp_mode,
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&server).unwrap();
        let mut channel = backend
            .dial_udp(&target.ip().to_string(), target.port(), 1, false)
            .unwrap();
        let mut received = vec![0u8; 65536];
        for seq in 0..COUNT {
            let mut expected = vec![0x5a; sizes[seq % sizes.len()]];
            expected[0] = seq as u8;
            channel.send(&expected).unwrap();
            let deadline = Instant::now() + crate::testscale::dur_secs(2);
            loop {
                match channel.recv(&mut received) {
                    Ok(n) => {
                        assert_eq!(&received[..n], expected, "packet {seq}");
                        break;
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                        assert!(
                            Instant::now() < deadline,
                            "packet {seq}, {} bytes stalled",
                            expected.len()
                        );
                        crate::poller::poll_one(
                            channel.poll_socket().unwrap(),
                            crate::poller::POLLIN,
                            10,
                        )
                        .unwrap();
                    }
                    Err(e) => panic!("packet {seq}: {e}"),
                }
            }
        }
        // A last stream FIN must retire without requiring another UDP
        // request. No duplicate user packet is permitted during the drain.
        let deadline = Instant::now() + crate::testscale::dur_ms(100);
        while Instant::now() < deadline {
            assert_eq!(
                channel.recv(&mut received).unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            crate::poller::poll_one(channel.poll_socket().unwrap(), crate::poller::POLLIN, 10)
                .unwrap();
        }
        drop(channel);
        origin_worker.join().unwrap();
        let _ = node_proc.kill();
    }

    /// A minimal in-process TUIC v5 peer: real QUIC handshake (ALPN
    /// "tuic"), drains the authenticate uni stream (the transport ACK is
    /// what `Session::connect` waits on), accepts the CONNECT bidi
    /// stream, then reports the first peer-observed `ReadError::Reset`
    /// on it.
    fn tuic_reset_peer(sock: std::net::UdpSocket, report: std::sync::mpsc::Sender<u64>) {
        tuic_test_peer(sock, Some(report), None, None);
    }

    fn tuic_test_peer(
        sock: std::net::UdpSocket,
        report: Option<std::sync::mpsc::Sender<u64>>,
        udp_reply_acked: Option<std::sync::mpsc::Sender<StreamId>>,
        udp_capture: Option<(usize, std::sync::mpsc::Sender<Vec<Vec<u8>>>)>,
    ) {
        tuic_test_peer_controlled(sock, report, udp_reply_acked, udp_capture, None);
    }

    #[derive(Default)]
    struct UdpReadGate {
        read: std::sync::atomic::AtomicBool,
        stop: std::sync::atomic::AtomicBool,
    }

    struct GatedPeer {
        gate: Arc<UdpReadGate>,
        worker: Option<std::thread::JoinHandle<()>>,
    }

    impl Drop for GatedPeer {
        fn drop(&mut self) {
            self.gate.stop.store(true, Ordering::Release);
            if let Some(worker) = self.worker.take() {
                let _ = worker.join();
            }
        }
    }

    fn tuic_test_peer_controlled(
        sock: std::net::UdpSocket,
        report: Option<std::sync::mpsc::Sender<u64>>,
        udp_reply_acked: Option<std::sync::mpsc::Sender<StreamId>>,
        udp_capture: Option<(usize, std::sync::mpsc::Sender<Vec<Vec<u8>>>)>,
        gate: Option<Arc<UdpReadGate>>,
    ) {
        use bytes::BytesMut;
        use quinn_proto as qp;
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"));
        let cert =
            CertificateDer::from(std::fs::read(root.join("src/testdata/pfx_leaf.der")).unwrap());
        let key =
            PrivateKeyDer::try_from(std::fs::read(root.join("src/testdata/pfx_key.der")).unwrap())
                .expect("key der");
        let mut tls = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(vec![cert], key)
            .expect("server tls");
        tls.alpn_protocols = vec![b"tuic".to_vec()];
        let qtls = qp::crypto::rustls::QuicServerConfig::try_from(tls).expect("quic tls");
        let mut scfg = qp::ServerConfig::with_crypto(Arc::new(qtls));
        let mut transport = crate::quic::transport_config(5, "");
        if gate.is_some() {
            Arc::get_mut(&mut transport)
                .unwrap()
                .stream_receive_window(qp::VarInt::from_u32(64));
        }
        scfg.transport_config(transport);
        let mut ep = qp::Endpoint::new(
            Arc::new(qp::EndpointConfig::default()),
            Some(Arc::new(scfg)),
            true,
            None,
        );
        sock.set_nonblocking(true).unwrap();
        let local = sock.local_addr().unwrap().ip();
        let mut conn: Option<(qp::ConnectionHandle, qp::Connection)> = None;
        let mut bi_seen: Vec<StreamId> = Vec::new();
        let mut uni_seen: HashMap<StreamId, Vec<u8>> = HashMap::new();
        let mut auth_stream = None;
        let mut reply_sid = None;
        let mut captured_udp = Vec::new();
        let mut captured_bytes = 0;
        let mut rx = vec![0u8; 65536];
        let mut out = Vec::with_capacity(16384);
        let mut tx = Vec::with_capacity(16384);
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
        while Instant::now() < deadline
            && gate
                .as_ref()
                .is_none_or(|g| !g.stop.load(Ordering::Acquire))
        {
            let now = Instant::now();
            match sock.recv_from(&mut rx) {
                Ok((n, src)) => {
                    let data = BytesMut::from(&rx[..n]);
                    out.clear();
                    match ep.handle(now, src, Some(local), None, data, &mut out) {
                        Some(qp::DatagramEvent::NewConnection(inc)) => {
                            out.clear();
                            match ep.accept(inc, now, &mut out, None) {
                                Ok(new) => conn = Some(new),
                                Err(e) => {
                                    if let Some(t) = e.response {
                                        let _ = sock.send_to(&out[..t.size], t.destination);
                                    }
                                }
                            }
                        }
                        Some(qp::DatagramEvent::ConnectionEvent(_, ev)) => {
                            if let Some((_, c)) = conn.as_mut() {
                                c.handle_event(ev);
                            }
                        }
                        Some(qp::DatagramEvent::Response(t)) => {
                            let _ = sock.send_to(&out[..t.size], t.destination);
                        }
                        None => {}
                    }
                }
                // WSAECONNRESET after a peer port went away is transient.
                Err(ref e)
                    if e.kind() == io::ErrorKind::WouldBlock
                        || e.kind() == io::ErrorKind::ConnectionReset => {}
                Err(_) => break,
            }
            if let Some((h, c)) = conn.as_mut() {
                while let Some(ev) = c.poll_endpoint_events() {
                    if let Some(ce) = ep.handle_event(*h, ev) {
                        c.handle_event(ce);
                    }
                }
                if c.poll_timeout().is_some_and(|t| t <= now) {
                    c.handle_timeout(now);
                }
                // Authenticate/heartbeat uni streams — drain so the
                // client's FIN gets ACKed (Session::connect waits on it).
                while let Some(id) = c.streams().accept(quinn_proto::Dir::Uni) {
                    auth_stream.get_or_insert(id);
                    uni_seen.entry(id).or_default();
                }
                let ids: Vec<_> = uni_seen.keys().copied().collect();
                for id in ids {
                    // Authentication can complete; application reads remain
                    // gated so MAX_STREAM_DATA cannot race the admission check.
                    if Some(id) != auth_stream
                        && gate
                            .as_ref()
                            .is_some_and(|g| !g.read.load(Ordering::Acquire))
                    {
                        continue;
                    }
                    let mut finished = false;
                    {
                        let mut st = c.recv_stream(id);
                        let rd = st.read(true);
                        if let Ok(mut chunks) = rd {
                            loop {
                                match chunks.next(usize::MAX) {
                                    Ok(Some(chunk)) => uni_seen
                                        .get_mut(&id)
                                        .unwrap()
                                        .extend_from_slice(&chunk.bytes),
                                    Ok(None) => {
                                        finished = true;
                                        break;
                                    }
                                    Err(qp::ReadError::Blocked) => break,
                                    Err(qp::ReadError::Reset(code)) if report.is_some() => {
                                        let _ = report.as_ref().unwrap().send(code.into_inner());
                                        return;
                                    }
                                    Err(_) => {
                                        finished = true;
                                        break;
                                    }
                                }
                            }
                            let _ = chunks.finalize();
                        }
                    }
                    if finished {
                        let msg = uni_seen.remove(&id).unwrap();
                        if udp_reply_acked.is_some()
                            && reply_sid.is_none()
                            && msg.starts_with(&[5, 2])
                        {
                            // Independently encode one unfragmented TUIC v5
                            // response on a remote uni stream, then FIN it.
                            let mut packet = vec![5, 2, msg[2], msg[3], 0, 0, 1, 0];
                            packet.extend_from_slice(&60000u16.to_be_bytes());
                            packet.extend_from_slice(&[1, 127, 0, 0, 1, 0, 9]);
                            packet.resize(60017, 0x5a);
                            let sid = c.streams().open(quinn_proto::Dir::Uni).unwrap();
                            assert_eq!(c.send_stream(sid).write(&packet).unwrap(), packet.len());
                            c.send_stream(sid).finish().unwrap();
                            reply_sid = Some(sid);
                        }
                        if let Some((expected_bytes, capture)) = udp_capture.as_ref() {
                            if msg.starts_with(&[5, 2]) {
                                captured_bytes += msg.len();
                                captured_udp.push(msg);
                                if captured_bytes >= *expected_bytes {
                                    capture.send(captured_udp).unwrap();
                                    return;
                                }
                            }
                        }
                    }
                }
                while let Some(id) = c.streams().accept(quinn_proto::Dir::Bi) {
                    bi_seen.push(id);
                }
                for &id in &bi_seen {
                    let err = {
                        let mut st = c.recv_stream(id);
                        let rd = st.read(true);
                        let mut err = None;
                        if let Ok(mut chunks) = rd {
                            loop {
                                match chunks.next(usize::MAX) {
                                    Ok(Some(_)) => {}
                                    Ok(None) => break,
                                    Err(e) => {
                                        err = Some(e);
                                        break;
                                    }
                                }
                            }
                            let _ = chunks.finalize();
                        }
                        err
                    };
                    if let Some(qp::ReadError::Reset(code)) = err {
                        if let Some(report) = report.as_ref() {
                            let _ = report.send(code.into_inner());
                        }
                        return;
                    }
                }
                while let Some(event) = c.poll() {
                    if let qp::Event::Stream(qp::StreamEvent::Finished { id }) = event {
                        if Some(id) == reply_sid {
                            udp_reply_acked.as_ref().unwrap().send(id).unwrap();
                            return;
                        }
                    }
                }
                if c.is_drained() {
                    break;
                }
                tx.clear();
                while let Some(t) = c.poll_transmit(now, 1, &mut tx) {
                    let _ = sock.send_to(&tx[..t.size], t.destination);
                    tx.clear();
                }
            }
            std::thread::sleep(Duration::from_millis(1));
        }
    }

    #[test]
    fn buffered_udp_stream_drains_and_retires_without_another_packet() {
        let socket = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = socket.local_addr().unwrap().port();
        let (report, acked) = std::sync::mpsc::channel();
        let peer = std::thread::spawn(move || tuic_test_peer(socket, None, Some(report), None));
        let server = Server {
            host: "127.0.0.1".into(),
            port,
            ..Default::default()
        };
        let cfg = Arc::new(Cfg {
            version: 5,
            host: server.host.clone(),
            port,
            dial: server.dial_addr(),
            sni: "pkcs12-test".into(),
            insecure: true,
            pin: None,
            alpn: "tuic".into(),
            alpns: vec![b"tuic".to_vec()],
            user: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            password: "shadowcore-tuic".into(),
            keepalive: 30,
            udp_mode: 1,
            proto: String::new(),
            name: "tuic",
        });
        let mut session = Session::connect(&cfg).unwrap();
        session.udp = Some(PacketCodec::new(5, 7, ("127.0.0.1".into(), 9)));
        let mut channel = TuicUdp {
            sess: Arc::new(Mutex::new(session)),
            pending: None,
        };
        channel.send(b"request").unwrap();
        // Drive only the transport until the peer sees every response byte
        // and its FIN acknowledged. The full60KB now waits in QUIC; no
        // later network packet may be needed to drain the application data.
        let deadline = Instant::now() + crate::testscale::dur_secs(3);
        loop {
            channel
                .sess
                .lock()
                .unwrap()
                .q
                .poll_wait(Duration::from_millis(10))
                .unwrap();
            if acked.try_recv().is_ok() {
                break;
            }
            assert!(
                Instant::now() < deadline,
                "response was not fully acknowledged"
            );
        }
        let mut payload = vec![0u8; 60000];
        assert_eq!(channel.recv(&mut payload).unwrap(), payload.len());
        assert!(payload.iter().all(|&b| b == 0x5a));
        {
            let mut s = channel.sess.lock().unwrap();
            assert!(s.uni_streams.is_empty() && s.uni_bufs.is_empty());
            assert_eq!(s.q.retained_receive_records(), 0);
            // Age a partial packet without sleeping or injecting a new
            // application datagram. The regular receive call must reclaim it.
            let expired_at = Instant::now() - V5_FRAGMENT_LIFETIME - Duration::from_secs(1);
            s.udp
                .as_mut()
                .unwrap()
                .frags
                .feed(42, 2, 0, b"expired", expired_at);
            assert_eq!(s.udp.as_ref().unwrap().frags.bytes, 7);
        }
        let _ = channel.recv(&mut payload);
        {
            let s = channel.sess.lock().unwrap();
            let fragments = &s.udp.as_ref().unwrap().frags;
            assert_eq!((fragments.bytes, fragments.capacity()), (0, 0));
        }
        drop(channel);
        peer.join().unwrap();
    }

    #[test]
    fn tuic_outbound_reliable_packet_uses_one_quic_stream() {
        let socket = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = socket.local_addr().unwrap().port();
        let (report, captured) = std::sync::mpsc::channel();
        // Reliable mode: one complete Packet with a17B header and1400B body.
        let peer =
            std::thread::spawn(move || tuic_test_peer(socket, None, None, Some((1417, report))));
        let server = Server {
            kind: "TUIC".into(),
            host: "127.0.0.1".into(),
            port,
            user: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            password: "shadowcore-tuic".into(),
            sni: "pkcs12-test".into(),
            alpn: "tuic".into(),
            udp: 1,
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&server).unwrap();
        let mut channel = backend.dial_udp("127.0.0.1", 9, 1, false).unwrap();
        channel.send(&vec![0x5a; 1400]).unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3);
        let messages = loop {
            if let Ok(messages) = captured.try_recv() {
                break messages;
            }
            // The capture peer intentionally sends no application reply.
            // Drive queued QUIC output while waiting for its wire evidence.
            let _ = channel.recv(&mut [0u8; 2048]);
            assert!(Instant::now() < deadline, "peer did not receive the packet");
            crate::poller::poll_one(channel.poll_socket().unwrap(), crate::poller::POLLIN, 10)
                .unwrap();
        };
        drop(channel);
        peer.join().unwrap();
        assert_eq!(
            messages.len(),
            1,
            "all fragments must use one reliable stream"
        );
        let wire = &messages[0];
        assert_eq!(wire.len(), 1417);
        assert_eq!(&wire[..2], &[5, 2]);
        assert_eq!(&wire[6..8], &[1, 0]);
        assert_eq!(u16::from_be_bytes([wire[8], wire[9]]), 1400);
        assert_eq!(&wire[10..17], &[1, 127, 0, 0, 1, 0, 9]);
        assert_eq!(&wire[17..], vec![0x5a; 1400]);
    }

    fn gated_udp_channel(
        capture: Option<(usize, std::sync::mpsc::Sender<Vec<Vec<u8>>>)>,
        reset: Option<std::sync::mpsc::Sender<u64>>,
    ) -> (Box<dyn Datagrams>, GatedPeer) {
        let socket = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = socket.local_addr().unwrap().port();
        let gate = Arc::new(UdpReadGate::default());
        let peer_gate = Arc::clone(&gate);
        let worker = std::thread::spawn(move || {
            tuic_test_peer_controlled(socket, reset, None, capture, Some(peer_gate));
        });
        let peer = GatedPeer {
            gate,
            worker: Some(worker),
        };
        let server = Server {
            kind: "TUIC".into(),
            host: "127.0.0.1".into(),
            port,
            user: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            password: "shadowcore-tuic".into(),
            sni: "pkcs12-test".into(),
            alpn: "tuic".into(),
            udp: 1,
            allow_insecure: true,
            ..Default::default()
        };
        let channel = new(&server)
            .unwrap()
            .dial_udp("127.0.0.1", 9, 1, false)
            .unwrap();
        (channel, peer)
    }

    #[test]
    fn tuic_backpressure_preserves_accepted_packet_and_bounds_admission() {
        let (report, captured) = std::sync::mpsc::channel();
        let (mut channel, peer) = gated_udp_channel(Some((2 * 1417, report)), None);
        let first = vec![0x5a; 1400];
        let second = vec![0x6b; 1400];
        // The peer allows only64B of this stream and does not consume them.
        // Once a prefix was accepted, the UDP API must own its entire tail.
        channel
            .send(&first)
            .expect("retain the partially accepted packet");
        assert_eq!(
            channel.send(&second).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        peer.gate.read.store(true, Ordering::Release);
        let deadline = Instant::now() + crate::testscale::dur_secs(3);
        let mut second_accepted = false;
        let mut messages = loop {
            if !second_accepted {
                match channel.send(&second) {
                    Ok(()) => second_accepted = true,
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                    Err(e) => panic!("send second packet: {e}"),
                }
            }
            // ACK/credit events, without an application reply, must drive
            // the owned write to completion on the original stream.
            let _ = channel.recv(&mut [0u8; 2048]);
            if let Ok(messages) = captured.try_recv() {
                break messages;
            }
            assert!(
                Instant::now() < deadline,
                "queued UDP write did not complete"
            );
            crate::poller::poll_one(channel.poll_socket().unwrap(), crate::poller::POLLIN, 10)
                .unwrap();
        };
        assert!(second_accepted);
        drop(channel);
        drop(peer);
        assert_eq!(messages.len(), 2, "no abandoned/restarted packet streams");
        messages.sort_by_key(|m| u16::from_be_bytes([m[4], m[5]]));
        for (index, message) in messages.iter().enumerate() {
            assert_eq!(message.len(), 1417);
            assert_eq!(&message[..2], &[5, 2]);
            assert_eq!(u16::from_be_bytes([message[4], message[5]]), index as u16);
            assert_eq!(&message[6..8], &[1, 0]);
            assert_eq!(u16::from_be_bytes([message[8], message[9]]), 1400);
            assert_eq!(&message[10..17], &[1, 127, 0, 0, 1, 0, 9]);
            assert_eq!(
                &message[17..],
                if index == 0 { &first[..] } else { &second[..] }
            );
        }
    }

    #[test]
    fn tuic_backpressure_drop_resets_the_partial_packet_stream() {
        let (report, reset) = std::sync::mpsc::channel();
        let (mut channel, peer) = gated_udp_channel(None, Some(report));
        let _ = channel.send(&vec![0x5a; 1400]);
        drop(channel);
        peer.gate.read.store(true, Ordering::Release);
        assert_eq!(
            reset.recv_timeout(crate::testscale::dur_secs(3)).unwrap(),
            0
        );
        drop(peer);
    }

    /// `closeSocket:` on a TUIC channel: the peer observes a real
    /// RESET_STREAM on the wire — the abort isn't just a local wakeup.
    /// This is the R046-F04 arm for the `TuicStream` wrapper.
    #[test]
    fn tuic_kill_reaches_peer_as_wire_reset() {
        let sock = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = sock.local_addr().unwrap().port();
        let (tx_ev, rx_ev) = std::sync::mpsc::channel();
        std::thread::spawn(move || tuic_reset_peer(sock, tx_ev));

        let s = Server {
            kind: "TUIC".into(),
            host: "127.0.0.1".into(),
            port,
            user: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            password: "pw".into(),
            sni: "pkcs12-test".into(),
            alpn: "tuic".into(),
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        let conn = backend.dial("127.0.0.1:443").expect("dial");
        let wr = conn.dup().expect("dup");
        let parked = std::thread::spawn(move || {
            let mut rd = conn;
            let mut buf = [0u8; 64];
            let _ = rd.read(&mut buf);
        });
        std::thread::sleep(Duration::from_millis(200));
        wr.kill().expect("kill");
        match rx_ev.recv_timeout(crate::testscale::dur_secs(5 as u64)) {
            Ok(_code) => {}
            Err(e) => panic!("tuic peer never saw the reset: {e}"),
        }
        let _ = parked.join();
    }
}
