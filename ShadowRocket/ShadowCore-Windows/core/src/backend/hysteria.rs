//! `DLWHysteriaBackend`/`DLWHysteria2Backend` + `DLWHysteriaSession`: Hysteria
//! v1 and Hysteria2 over QUIC, cloned from the PacketTunnel binary.
//!
//! Binary evidence (`DLWHysteriaSession_*`, `DLWHysteriaBackend_*`,
//! `DLWHysteria2Backend_*`, plus the Hysteria 2 protocol spec which the
//! decompiled constants match exactly):
//!
//! - `setup` — `type == "Hysteria2"` sets flag `0x400` (v2) and mtu 1252
//!   (IPv4) / 1232 (IPv6); else 1200. `obfs == "xplus"` or `"salamander"` with
//!   a nonempty `obfsParam` sets `0x10` (UDP-level obfs). `proto ==
//!   "wechat-video"` sets `0x40` (13-byte fake prefix per datagram).
//! - `setupQuicConnection` — QUIC/TLS with ALPN `server.alpns` else `h3` (v2)
//!   / `hysteria` (v1), SNI `peer` else `host`. Congestion: `upmbps == "auto"`
//!   -> BBR, else brutal at `upmbps` bps.
//! - Post-handshake (`sub_10019FE7C`): v2 -> `setupHTTP3` (open control +
//!   QPACK enc/dec uni streams) then `sendHyteria2AuthRequest`; v1 ->
//!   `sendHyteriaClientHello`.
//! - v2 auth (`sendHyteria2AuthRequest`): an HTTP/3 `POST /auth` request on a
//!   bidi stream — `:method POST, :scheme https, :authority hysteria, :path
//!   /auth, content-length: 0, user-agent: <NSURLSession default>,
//!   hysteria-auth: <password>, hysteria-cc-rx: <downmbps>,
//!   hysteria-padding: <256..2047 random alnum>`. The response (`recv_header`
//!   / `sub_1001A34F8`) requires `:status == 233`; `hysteria-udp` /
//!   `hysteria-cc-rx` / `hysteria-padding` are logged only.
//! - v1 hello (`sendHyteriaClientHello`): `[0x03][upBps:8BE][downBps:8BE]
//!   [pwLen:2BE][password]` on a bidi stream; the first response byte nonzero
//!   completes the handshake (`notifyDidReceiveData` flag `0x4000`).
//! - v2 TCP (`backendHandshake`): `[varint 0x401][varint addrlen]
//!   ["host:port"][varint padlen][64..511 random pad]`. Response
//!   (`backendReadData`): `[status:1][varint msglen][msg][varint padlen]
//!   [pad]`; `status == 0` hands the remaining bytes to the payload relay.
//! - v1 TCP (`DLWHysteriaBackend::backendHandshake`): `[0x00][hostLen:2BE]
//!   [host][port:2BE]`; response `[ok:1][sessId:4BE][msgLen:2BE][msg]` — a
//!   nonzero first byte carries the server-assigned session id and succeeds.
//! - v2 UDP (`backendWriteData`): QUIC DATAGRAM `[sessId:4BE][msgId:2BE]
//!   [fragId:u8][fragCount:u8][varint addrLen]["host:port"][frag]`; fragment
//!   payload cap `1152 - (varintLen + addrLen)` so a datagram never exceeds
//!   1160 bytes; `msgId = arc4random_uniform(0xFFFF) + 1` per packet.
//! - v1 UDP: handshake sends `[01 00 00 00 00]`; packets
//!   `[sessId:4BE][hostLen:2BE][host][port:2BE][msgId:2BE][fragId][fragCount]
//!   [fragLen:2BE][frag]` with cap `1160 - (hostLen + 14)`.
//! - UDP inbound (both): drop when len < 8, sessId mismatch, or
//!   `fragCount <= fragId`; `fragCount == 1` delivers directly, else
//!   reassemble by msgId/fragId and concatenate in index order.
//! - `obfsBytes:length:encoded:` — outbound salt is `arc4random` bytes; mask
//!   is `BLAKE2b-256(obfsParam + salt)` when `flags & 0x400` (v2 salamander,
//!   8-byte salt) else `SHA256(obfsParam + salt)` (xplus/v1, 16-byte salt);
//!   XORs `md[i & 31]` over the payload. `wechat-video` prepends
//!   `[08 A1][seq:4BE][18 10 F5 00][22 30][30]` before the obfs layer.
//! - `sendBytes` flag `0x80000000` routes to `writev_datagram` (QUIC
//!   DATAGRAM); otherwise `writev_stream` on the proxy bidi stream.

use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::net::{IpAddr, SocketAddr};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use blake2::digest::consts::U32;
use blake2::Blake2b;
use quinn_proto::StreamId;
// blake2 0.10 uses digest 0.10, sha2 0.11 digest 0.11 — two `Digest` traits.
use blake2::Digest as Blake2Digest;
use sha2::{Digest, Sha256};

use crate::backend::{Backend, Datagrams, Server};
use crate::h3::{self, qpack};
use crate::io_util::Stream;
use crate::quic::{self, Quic};
use crate::ssr::rand_bytes;

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

/// `-[DLWHysteriaSession setupTimer]`'s hopTimer `repeatInterval:` —
/// 30_000_000_000ns = 30s.
const HOP_INTERVAL: Duration = Duration::from_secs(30);

fn resolve(host: &str, port: u16) -> io::Result<SocketAddr> {
    // `didLookupWithRemoteAddrress:` failure → `resolve fail`; the UDP
    // socket connects only the IPv4-preferred family.
    crate::dns_tunnel::resolve_udp_dial(host, port).map_err(|_| invalid("resolve fail"))
}

/// `hy_conv_bandwidth`: parse `<num>[b|k|m|g|p|t]` — `b` divides by 8 (the
/// value is already bytes/sec), `k`/`m`/`g`/`p`/`t` multiply by the bit-rate
/// unit (125 / 125000 / 125000000 / 125000000000). Zero or unparsable ->
/// `"auto"`.
fn conv_bandwidth(s: &str) -> String {
    let s = s.trim();
    let digits: usize = s.bytes().take_while(|b| b.is_ascii_digit()).count();
    let num: u64 = s[..digits].parse().unwrap_or(0);
    if num == 0 {
        return "auto".to_string();
    }
    let mult: u64 = match s.as_bytes().get(digits).copied().unwrap_or(b'm') {
        b'b' | b'B' => return (num >> 3).to_string(),
        b'k' | b'K' => 125,
        b'g' | b'G' => 125_000_000,
        b'p' | b'P' | b't' | b'T' => 125_000_000_000,
        _ => 125_000, // "m"/"mbps" and bare numbers are megabits
    };
    (num * mult).to_string()
}

/// `sendHyteriaClientHello`'s rate derivation — unlike the session's
/// `hy_conv_bandwidth` copy, the hello multiplies the RAW string's
/// `intValue` by 125000 in u32 (`"1g"` → 1 Mbps, not 1 Gbps), zero or
/// unparsable → 12500000.
fn hello_rate(raw: &str) -> u64 {
    let mbps = super::ns_int_value(raw);
    if mbps == 0 {
        12_500_000
    } else {
        (mbps as u32).wrapping_mul(125_000) as u64
    }
}

/// `-[DLWHysteriaSession setup]`'s session MTU: v2 → 1252 on an IPv4
/// remote / 1232 on IPv6 (`isIPv4PreferredOverIPv6` picks the family),
/// v1 → 1200; a non-empty `obfsParam` subtracts 8 for the obfs salt.
fn session_mtu(v2: bool, remote: &SocketAddr, session_obfs: bool) -> u16 {
    let mtu = if v2 {
        if remote.is_ipv6() {
            1232
        } else {
            1252
        }
    } else {
        1200
    };
    if session_obfs {
        mtu - 8
    } else {
        mtu
    }
}

/// The `arc4random_uniform(0x1C0) + 64` handshake padding length.
fn pad_len() -> usize {
    let mut b = [0u8; 2];
    rand_bytes(&mut b);
    (u16::from_be_bytes(b) % 0x1C0) as usize + 64
}

/// The auth `hysteria-padding` value — `arc4random_uniform(0x700) + 256`
/// alphanumeric bytes (`aAbcdefghijklmn_5` table mapping).
fn auth_padding() -> Vec<u8> {
    const ALNUM: &[u8] = b"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    let mut b = [0u8; 2];
    rand_bytes(&mut b);
    let n = (u16::from_be_bytes(b) % 0x700) as usize + 256;
    let mut pad = vec![0u8; n];
    rand_bytes(&mut pad);
    for c in &mut pad {
        *c = ALNUM[(*c % 62) as usize];
    }
    pad
}

// ---------------------------------------------------------------------------
// UDP-level obfuscation (`obfsBytes:length:encoded:` + the wechat-video head)
// ---------------------------------------------------------------------------

/// `flags & 0x10` (salt+XOR) and `flags & 0x40` (13-byte fake prefix). Both
/// wrap every UDP packet the session sends — including QUIC handshake ones.
struct HyObfs {
    /// `server.obfsParam` — the XOR-mask key.
    key: Vec<u8>,
    /// `flags & 0x400` — v2 salamander: 8-byte salt + BLAKE2b-256; v1/xplus:
    /// 16-byte salt + SHA256.
    salamander: bool,
    /// `server.proto == "wechat-video"` — the fixed 13-byte prefix.
    wechat: bool,
    /// `self->sn++` — the wechat-video sequence counter.
    sn: u32,
}

impl HyObfs {
    fn salt_len(&self) -> usize {
        if self.salamander {
            8
        } else {
            16
        }
    }

    fn mask(&self, salt: &[u8]) -> [u8; 32] {
        if self.salamander {
            let mut h = Blake2b::<U32>::new();
            h.update(&self.key);
            h.update(salt);
            h.finalize().into()
        } else {
            let mut h = Sha256::new();
            h.update(&self.key);
            h.update(salt);
            h.finalize().into()
        }
    }
}

impl quic::DatagramObfs for HyObfs {
    fn wrap(&mut self, pkt: &mut Vec<u8>) {
        let mut out = Vec::with_capacity(pkt.len() + self.salt_len() + 13);
        if self.wechat {
            out.extend_from_slice(&[0x08, 0xA1]);
            out.extend_from_slice(&self.sn.to_be_bytes());
            self.sn = self.sn.wrapping_add(1);
            out.extend_from_slice(&[0x18, 0x10, 0xF5, 0x00, 0x22, 0x30, 0x30]);
        }
        if !self.key.is_empty() {
            let salt_len = self.salt_len();
            let mut salt = vec![0u8; salt_len];
            rand_bytes(&mut salt);
            let mask = self.mask(&salt);
            out.extend_from_slice(&salt);
            out.extend(pkt.iter().enumerate().map(|(i, &b)| b ^ mask[i & 0x1F]));
        } else {
            out.extend_from_slice(pkt);
        }
        *pkt = out;
    }

    fn unwrap(&mut self, pkt: &mut Vec<u8>) -> bool {
        if self.wechat {
            if pkt.len() < 13 {
                return false;
            }
            pkt.drain(..13);
        }
        if !self.key.is_empty() {
            let salt_len = self.salt_len();
            if pkt.len() <= salt_len {
                return false;
            }
            let mask = self.mask(&pkt[..salt_len]);
            for (i, b) in pkt[salt_len..].iter_mut().enumerate() {
                *b ^= mask[i & 0x1F];
            }
            pkt.drain(..salt_len);
        }
        true
    }
}

// ---------------------------------------------------------------------------
// Wire codecs (testable without a QUIC connection)
// ---------------------------------------------------------------------------

/// `host:port` — `addressData` (`-[DLWHysteria2Backend addressData]`): IPv6 is
/// bracketed; the bytes are UTF-8. Returns the raw address string.
fn addr_bytes(host: &str, port: u16) -> Vec<u8> {
    let addr = match host.parse::<IpAddr>() {
        Ok(IpAddr::V6(ip)) => format!("[{ip}]:{port}"),
        _ => format!("{host}:{port}"),
    };
    addr.into_bytes()
}

/// The v2 TCP request — `-[DLWHysteria2Backend backendHandshake]`:
/// `[varint 0x401][varint addrLen]["host:port"][varint padLen][rand pad]`.
fn v2_tcp_request(addr: &[u8]) -> Vec<u8> {
    let pad = pad_len();
    let mut out = Vec::with_capacity(addr.len() + pad + 16);
    h3::put_varint(&mut out, 0x401);
    h3::put_varint(&mut out, addr.len() as u64);
    out.extend_from_slice(addr);
    h3::put_varint(&mut out, pad as u64);
    let mut p = vec![0u8; pad];
    rand_bytes(&mut p);
    out.extend_from_slice(&p);
    out
}

/// The v1 TCP request — `-[DLWHysteriaBackend backendHandshake]`:
/// `[0x00][hostLen:2BE][host][port:2BE]` (no padding on v1).
fn v1_tcp_request(host: &str, port: u16) -> Vec<u8> {
    let host = host.as_bytes();
    let mut out = Vec::with_capacity(host.len() + 5);
    out.push(0x00);
    out.extend_from_slice(&(host.len() as u16).to_be_bytes());
    out.extend_from_slice(host);
    out.extend_from_slice(&port.to_be_bytes());
    out
}

/// Incremental parse of the v2 TCP response —
/// `[status][varint msgLen][msg][varint padLen][pad]`. Returns `Err` on a
/// nonzero status (the message is the server's reason), `Ok(None)` while the
/// buffer holds an incomplete response, and `Ok(Some(n))` once `status == 0`
/// is fully consumed (`n` = bytes the response used; the rest is payload).
fn v2_parse_response(buf: &[u8]) -> io::Result<Option<usize>> {
    let Some(&status) = buf.first() else {
        return Ok(None);
    };
    let Some((mlen, n1)) = h3::get_varint(&buf[1..]) else {
        return Ok(None);
    };
    let mstart = 1 + n1;
    let Some(mend) = mstart.checked_add(mlen as usize) else {
        return Ok(None);
    };
    if buf.len() < mend {
        return Ok(None);
    }
    let msg = &buf[mstart..mend];
    let Some((plen, n2)) = h3::get_varint(&buf[mend..]) else {
        return Ok(None);
    };
    let total = mend + n2 + plen as usize;
    if buf.len() < total {
        return Ok(None);
    }
    if status != 0 {
        return Err(invalid(format!(
            "hysteria2: server refused (status {status}): {}",
            String::from_utf8_lossy(msg)
        )));
    }
    Ok(Some(total))
}

/// The v1 stream response — `[ok:1][sessId:4BE][msgLen:2BE][msg]`. A zero
/// first byte is a refusal; nonzero carries the assigned session id and
/// succeeds when `len == 7 + msgLen` exactly (`*a4 = 4` vs `= 2`).
/// Returns `Ok(None)` while truncated.
fn v1_parse_response(buf: &[u8]) -> io::Result<Option<(u32, usize)>> {
    let Some(&ok) = buf.first() else {
        return Ok(None);
    };
    if ok == 0 {
        return Err(invalid("hysteria: server refused the stream"));
    }
    if buf.len() < 7 {
        return Ok(None);
    }
    let sess = u32::from_be_bytes([buf[1], buf[2], buf[3], buf[4]]);
    let mlen = u16::from_be_bytes([buf[5], buf[6]]) as usize;
    if buf.len() != 7 + mlen {
        if buf.len() > 7 + mlen {
            // The binary requires `msgLen + 7 == length` exactly.
            return Err(invalid("hysteria: malformed server response length"));
        }
        return Ok(None);
    }
    Ok(Some((sess, 7 + mlen)))
}

/// The v2 UDPMessage codec — `backendWriteData`/`backendReadData` for
/// `isDatagram` on `DLWHysteria2Backend`.
struct V2Codec {
    /// `self->super.sessionId` — the per-channel id echoed in every datagram.
    session: u32,
    /// `addressData` — the `host:port` bytes repeated in every fragment.
    addr: Vec<u8>,
    /// Fragment reassembly keyed by msgId (`self->frags`-style state).
    msg_id: u16,
    frag_msg: u16,
    frags: HashMap<u8, Vec<u8>>,
    frag_total: usize,
    frag_count: u8,
    inbound: super::datagram_queue::DatagramQueue,
}

impl V2Codec {
    fn new(session: u32, addr: Vec<u8>) -> V2Codec {
        V2Codec {
            session,
            addr,
            msg_id: 0,
            frag_msg: 0,
            frags: HashMap::new(),
            frag_total: 0,
            frag_count: 0,
            inbound: super::datagram_queue::DatagramQueue::new(),
        }
    }

    /// `backendWriteData` — fragment `data` into `count` datagram bodies.
    /// `cap = 1152 - (varintLen(addrLen) + addrLen)` per fragment; every
    /// fragment re-carries the full head + address.
    fn encode(&mut self, data: &[u8]) -> Vec<Vec<u8>> {
        let head = h3::varint_len(self.addr.len() as u64) + self.addr.len() + 8;
        let cap = 1152usize.saturating_sub(head - 8).max(1);
        let count = if data.is_empty() {
            0
        } else {
            data.len().div_ceil(cap) as u8
        };
        if count == 0 {
            return Vec::new();
        }
        // `arc4random_uniform(0xFFFF) + 1` — a random nonzero message id.
        let mut b = [0u8; 2];
        rand_bytes(&mut b);
        self.msg_id = u16::from_be_bytes(b) % 0xFFFF + 1;
        let mut out = Vec::with_capacity(count as usize);
        let mut off = 0usize;
        let mut frag = 0u8;
        while off < data.len() {
            let n = (data.len() - off).min(cap);
            let mut pkt = Vec::with_capacity(head + n);
            pkt.extend_from_slice(&self.session.to_be_bytes());
            pkt.extend_from_slice(&self.msg_id.to_be_bytes());
            pkt.push(frag);
            pkt.push(count);
            h3::put_varint(&mut pkt, self.addr.len() as u64);
            pkt.extend_from_slice(&self.addr);
            pkt.extend_from_slice(&data[off..off + n]);
            out.push(pkt);
            off += n;
            frag += 1;
        }
        out
    }

    /// `backendReadData` — validate and deliver one datagram payload.
    fn feed(&mut self, d: &[u8]) {
        // `< 8` drops, then session id, then `fragCount > fragId`.
        if d.len() <= 8 {
            return;
        }
        let sess = u32::from_be_bytes([d[0], d[1], d[2], d[3]]);
        if sess != self.session {
            return;
        }
        let msg = u16::from_be_bytes([d[4], d[5]]);
        let frag_id = d[6];
        let frag_cnt = d[7];
        if frag_cnt <= frag_id {
            return;
        }
        let Some((alen, n)) = h3::get_varint(&d[8..]) else {
            return;
        };
        let astart = 8 + n;
        if d.len() < astart + alen as usize {
            return;
        }
        let payload = &d[astart + alen as usize..];
        if frag_cnt == 1 {
            self.inbound.push_back(payload.to_vec());
            return;
        }
        // New message id -> reset the assembly map (the binary starts a fresh
        // map when the message id changes).
        if msg != self.frag_msg || self.frag_count != frag_cnt {
            self.frags.clear();
            self.frag_msg = msg;
            self.frag_count = frag_cnt;
            self.frag_total = 0;
        }
        self.frags
            .entry(frag_id)
            .or_insert_with(|| payload.to_vec());
        self.frag_total = self.frags.values().map(Vec::len).sum();
        if self.frags.len() == frag_cnt as usize {
            let mut data = Vec::with_capacity(self.frag_total);
            for i in 0..frag_cnt {
                if let Some(f) = self.frags.get(&i) {
                    data.extend_from_slice(f);
                }
            }
            self.frags.clear();
            self.frag_total = 0;
            self.inbound.push_back(data);
        }
    }
}

/// The v1 UDPMessage codec — `DLWHysteriaBackend`'s datagram branch:
/// `[sessId:4BE][hostLen:2BE][host][port:2BE][msgId:2BE][fragId][fragCount]
/// [fragLen:2BE][frag]`, cap `1160 - (hostLen + 14)` per fragment.
struct V1Codec {
    session: u32,
    host: String,
    port: u16,
    msg_id: u16,
    frag_msg: u16,
    frags: HashMap<u8, Vec<u8>>,
    frag_count: u8,
    inbound: super::datagram_queue::DatagramQueue,
}

impl V1Codec {
    fn new(session: u32, host: String, port: u16) -> V1Codec {
        V1Codec {
            session,
            host,
            port,
            msg_id: 0,
            frag_msg: 0,
            frags: HashMap::new(),
            frag_count: 0,
            inbound: super::datagram_queue::DatagramQueue::new(),
        }
    }

    fn set_session(&mut self, session: u32) {
        self.session = session;
    }

    fn encode(&mut self, data: &[u8]) -> Vec<Vec<u8>> {
        let host = self.host.as_bytes();
        let head = host.len() + 14;
        let cap = 1160usize.saturating_sub(head).max(1);
        if data.is_empty() {
            return Vec::new();
        }
        let count = data.len().div_ceil(cap) as u8;
        let mut b = [0u8; 2];
        rand_bytes(&mut b);
        self.msg_id = u16::from_be_bytes(b) % 0xFFFF + 1;
        let mut out = Vec::with_capacity(count as usize);
        let mut off = 0usize;
        let mut frag = 0u8;
        while off < data.len() {
            let n = (data.len() - off).min(cap);
            let mut pkt = Vec::with_capacity(head + n);
            pkt.extend_from_slice(&self.session.to_be_bytes());
            pkt.extend_from_slice(&(host.len() as u16).to_be_bytes());
            pkt.extend_from_slice(host);
            pkt.extend_from_slice(&self.port.to_be_bytes());
            pkt.extend_from_slice(&self.msg_id.to_be_bytes());
            pkt.push(frag);
            pkt.push(count);
            pkt.extend_from_slice(&(n as u16).to_be_bytes());
            pkt.extend_from_slice(&data[off..off + n]);
            out.push(pkt);
            off += n;
            frag += 1;
        }
        out
    }

    fn feed(&mut self, d: &[u8]) {
        if d.len() <= 9 {
            return;
        }
        let sess = u32::from_be_bytes([d[0], d[1], d[2], d[3]]);
        if sess != self.session {
            return;
        }
        let hlen = u16::from_be_bytes([d[4], d[5]]) as usize;
        let fixed = 6 + hlen;
        if d.len() < fixed + 8 {
            return;
        }
        // port at fixed..fixed+2 (skipped), then msgId/fragId/fragCount.
        let msg = u16::from_be_bytes([d[fixed + 2], d[fixed + 3]]);
        let frag_id = d[fixed + 4];
        let frag_cnt = d[fixed + 5];
        let flen = u16::from_be_bytes([d[fixed + 6], d[fixed + 7]]) as usize;
        let total = fixed + 8 + flen;
        if frag_cnt <= frag_id || d.len() != total {
            return;
        }
        let payload = &d[fixed + 8..];
        if frag_cnt == 1 {
            self.inbound.push_back(payload.to_vec());
            return;
        }
        if msg != self.frag_msg || self.frag_count != frag_cnt {
            self.frags.clear();
            self.frag_msg = msg;
            self.frag_count = frag_cnt;
        }
        self.frags
            .entry(frag_id)
            .or_insert_with(|| payload.to_vec());
        if self.frags.len() == frag_cnt as usize {
            let mut data = Vec::new();
            for i in 0..frag_cnt {
                if let Some(f) = self.frags.get(&i) {
                    data.extend_from_slice(f);
                }
            }
            self.frags.clear();
            self.inbound.push_back(data);
        }
    }
}

// ---------------------------------------------------------------------------
// The session — one QUIC connection per channel
// ---------------------------------------------------------------------------

/// Roles for remote-opened uni streams once their type byte arrives.
#[derive(Clone, Copy, PartialEq)]
enum UniRole {
    Control,
    QpackEnc,
    QpackDec,
    Unknown,
}

/// `DLWHysteriaSession` — QUIC + (v2: H3 control streams + auth request |
/// v1: control-stream hello) + the proxy channel.
struct Session {
    q: Quic,
    v2: bool,
    dead: Option<String>,
    /// `setupTimer`'s hopTimer arm: `hasMultiPort` re-picks the remote port
    /// on a 30s dispatch timer (`hopSocket`); `None` on single-port nodes.
    hop_at: Option<Instant>,
    /// The dial spec `retarget` re-resolves on each hop.
    dial: super::DialAddr,
    /// H3 control streams we opened (v2): `[0x00]`+SETTINGS / `[0x02]` /
    /// `[0x03]` prefixes already sent.
    h3_started: bool,
    h3_client: Option<h3::client::Client>,
    /// The auth request stream (v2) and its buffered response bytes.
    auth_stream: Option<StreamId>,
    auth_buf: Vec<u8>,
    /// Auth state: `None` pending, `Some(Err)` failed, `Some(Ok)` ready.
    auth: Option<Result<(), String>>,
    qpack_dec: qpack::Decoder,
    /// Buffered bytes on the peer's control/qpack-encoder streams.
    peer_ctrl_buf: Vec<u8>,
    peer_enc_buf: Vec<u8>,
    /// Accepted remote uni streams not yet classified + their role/buffer.
    fresh_uni: Vec<StreamId>,
    uni_role: HashMap<StreamId, UniRole>,
    /// The v1 control stream and its single-byte hello response.
    ctrl_stream: Option<StreamId>,
    hello_done: bool,
    /// The backend session id — v1: assigned by the server response; v2: a
    /// random u32 minted at UDP channel creation.
    session_id: u32,
}

impl Session {
    /// `setupQuicConnection` + handshake + the post-handshake auth/hello.
    fn connect(cfg: &Arc<Cfg>, udp: bool) -> io::Result<Session> {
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
        // `setupQuicConnection`: `alpn.length` non-empty →
        // `SSL_set_alpn_protos_array(server.alpns)` verbatim (an
        // all-separator string rides as an empty list); empty → the
        // literal fallbacks `02 68 33` ("h3") for v2, `08 "hysteria"` v1.
        tls.alpn_protocols = if cfg.alpn.is_empty() {
            vec![if cfg.v2 {
                b"h3".to_vec()
            } else {
                b"hysteria".to_vec()
            }]
        } else {
            cfg.alpns.clone()
        };
        // `setup`'s mtu arm — `session_mtu`.
        let mtu = session_mtu(cfg.v2, &remote, cfg.session_obfs);
        let mut q = if let Some(obfs) = cfg.obfs.as_ref().map(|o| o.build(cfg.v2)) {
            Quic::new_obfs_mtu(
                remote,
                &cfg.sni,
                Arc::new(tls),
                quic::transport_config_hysteria(cfg.keepalive, &cfg.cc, mtu),
                obfs,
                mtu,
            )?
        } else {
            Quic::new_mtu(
                remote,
                &cfg.sni,
                Arc::new(tls),
                quic::transport_config_hysteria(cfg.keepalive, &cfg.cc, mtu),
                mtu,
            )?
        };
        // `flags & 0x100` without a read error → `closeWithReason:@"handshake
        // failed"` (doReceiveDataWithSocket). The session-level
        // `handshakeTimer` (setupTimer) fires `startAfter:2s` →
        // `closeWithReason:@"handshake timeout"` — tighter than ngtcp2's
        // 10 s transport timeout, so it is the effective deadline here.
        q.wait_connected(Duration::from_secs(2))
            .map_err(|_| invalid("handshake failed"))?;
        let mut s = Session {
            q,
            v2: cfg.v2,
            dead: None,
            // `setupTimer`: `hasMultiPort` arms a 30s `hopTimer`.
            hop_at: cfg
                .dial
                .has_multi_port()
                .then(|| Instant::now() + HOP_INTERVAL),
            dial: cfg.dial.clone(),
            h3_started: false,
            h3_client: None,
            auth_stream: None,
            auth_buf: Vec::new(),
            auth: None,
            qpack_dec: qpack::Decoder::new(),
            peer_ctrl_buf: Vec::new(),
            peer_enc_buf: Vec::new(),
            fresh_uni: Vec::new(),
            uni_role: HashMap::new(),
            ctrl_stream: None,
            hello_done: false,
            session_id: 0,
        };
        if cfg.v2 {
            s.start_h3()?;
            s.send_auth(cfg)?;
            // `flags & 0x200` (supportsTFO): `sendHyteria2AuthRequest` sets
            // `flags|1` + `notifyDidHandshake` once the request is out —
            // the response wait is skipped, a rejection surfaces late.
            if cfg.tfo {
                s.auth = Some(Ok(()));
            }
        } else {
            s.send_hello(cfg)?;
            if cfg.tfo {
                s.hello_done = true;
            }
        }
        // Wait for the auth/hello response before the channel is usable —
        // the proxy request on a fresh stream would otherwise race it.
        let deadline = Instant::now() + Duration::from_secs(10);
        loop {
            s.pump()?;
            if let Some(reason) = s.q.lost() {
                // `doReceiveDataWithSocket` — `sslError` names the kill
                // `cert verify error => %s`, any other read_pkt failure
                // `ngtcp2_conn_read_pkt => %s`.
                let named = if s.q.lost_crypto() {
                    format!("cert verify error => {reason}")
                } else {
                    format!("ngtcp2_conn_read_pkt => {reason}")
                };
                return Err(io::Error::new(io::ErrorKind::ConnectionRefused, named));
            }
            if cfg.v2 {
                match &s.auth {
                    Some(Ok(())) => break,
                    Some(Err(e)) => {
                        return Err(io::Error::new(io::ErrorKind::PermissionDenied, e.clone()))
                    }
                    None => {}
                }
            } else if s.hello_done {
                break;
            }
            if Instant::now() >= deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "hysteria: auth/hello timed out",
                ));
            }
            s.q.poll_wait(Duration::from_millis(50))?;
        }
        if cfg.v2 && udp {
            // v2 UDP session ids are client-minted (`initWithDelegate:…
            // sessionId:` receives a random u32 per channel).
            let mut b = [0u8; 4];
            rand_bytes(&mut b);
            s.session_id = u32::from_be_bytes(b);
        }
        Ok(s)
    }

    /// `setupHTTP3`: open the control + QPACK encoder/decoder uni streams and
    /// write their type bytes (and the SETTINGS frame on control).
    fn start_h3(&mut self) -> io::Result<()> {
        let mut client = h3::client::Client::new(false);
        let ctrl = self
            .q
            .open_uni()
            .ok_or_else(|| invalid("hysteria2: no uni stream for control"))?;
        let mut ctrl_head = Vec::new();
        h3::put_varint(&mut ctrl_head, h3::STREAM_CONTROL);
        ctrl_head.extend_from_slice(&h3::frame(h3::FRAME_SETTINGS, &h3::settings_payload()));
        let mut off = 0;
        while off < ctrl_head.len() {
            off += self.q.stream_write(ctrl, &ctrl_head[off..])?;
        }
        client.local_stream(h3::STREAM_CONTROL, ctrl);
        for typ in [h3::STREAM_QPACK_ENC, h3::STREAM_QPACK_DEC] {
            let id = self
                .q
                .open_uni()
                .ok_or_else(|| invalid("hysteria2: no uni stream for qpack"))?;
            let mut t = Vec::new();
            h3::put_varint(&mut t, typ);
            while !t.is_empty() {
                let n = self.q.stream_write(id, &t)?;
                t.drain(..n);
            }
            client.local_stream(typ, id);
        }
        self.h3_client = Some(client);
        self.h3_started = true;
        Ok(())
    }

    /// `sendHyteria2AuthRequest`: HEADERS(POST /auth …) + FIN on a bidi
    /// stream. The header set is the binary's nv table verbatim.
    fn send_auth(&mut self, cfg: &Cfg) -> io::Result<()> {
        let id = self
            .q
            .open_bidi()
            .ok_or_else(|| invalid("ngtcp2_conn_open_bidi_stream => ERR_STREAM_ID_BLOCKED"))?;
        let pad = auth_padding();
        let fields: Vec<(String, String)> = vec![
            (":method".into(), "POST".into()),
            (":scheme".into(), "https".into()),
            (":authority".into(), "hysteria".into()),
            (":path".into(), "/auth".into()),
            ("content-length".into(), "0".into()),
            ("user-agent".into(), cfg.ua.clone()),
            ("hysteria-auth".into(), cfg.password.clone()),
            ("hysteria-cc-rx".into(), cfg.down_bps.clone()),
            (
                "hysteria-padding".into(),
                String::from_utf8_lossy(&pad).into_owned(),
            ),
        ];
        let refs: Vec<(&str, &str)> = fields
            .iter()
            .map(|(n, v)| (n.as_str(), v.as_str()))
            .collect();
        let block = qpack::encode_block(&refs);
        let head = h3::frame(h3::FRAME_HEADERS, &block);
        let mut off = 0;
        while off < head.len() {
            off += self.q.stream_write(id, &head[off..])?;
        }
        self.q.stream_finish(id)?;
        self.auth_stream = Some(id);
        self.h3_client.as_mut().unwrap().request(id);
        Ok(())
    }

    /// `sendHyteriaClientHello` (v1): `[0x03][up:8BE][down:8BE][pwLen:2BE][pw]`
    /// on the control bidi stream.
    fn send_hello(&mut self, cfg: &Cfg) -> io::Result<()> {
        // `sendHyteriaClientHello` — `open_bidi_stream` <0 →
        // `ngtcp2_conn_open_bidi_stream => %s` kill.
        let id = self
            .q
            .open_bidi()
            .ok_or_else(|| invalid("ngtcp2_conn_open_bidi_stream => ERR_STREAM_ID_BLOCKED"))?;
        // `sendHyteriaClientHello` — the rate fields come from the raw
        // `upmbps`/`downmbps` `intValue`, not the converted bps strings.
        let (up, down) = (cfg.hello_up, cfg.hello_down);
        let pw = cfg.password.as_bytes();
        let mut msg = Vec::with_capacity(pw.len() + 19);
        msg.push(0x03);
        msg.extend_from_slice(&up.to_be_bytes());
        msg.extend_from_slice(&down.to_be_bytes());
        msg.extend_from_slice(&(pw.len() as u16).to_be_bytes());
        msg.extend_from_slice(pw);
        let mut off = 0;
        while off < msg.len() {
            off += self.q.stream_write(id, &msg[off..])?;
        }
        self.ctrl_stream = Some(id);
        Ok(())
    }

    /// A `pump` is owed without a socket wake — a conn timer (retransmit,
    /// ACK delay, keepalive, idle) or the 30 s `hopTimer` firing. Lets
    /// stream ops that can proceed skip the full pump.
    fn pump_due(&mut self) -> bool {
        self.q.timer_due() || self.hop_at.is_some_and(|at| Instant::now() >= at)
    }

    /// Pump the transport and feed the H3 control channels / auth response.
    fn pump(&mut self) -> io::Result<()> {
        if self.dead.is_some() {
            return Ok(());
        }
        // `hopTimer` (`repeatInterval:30s`, fires while byte+208 set — the
        // session's connected flag): `hopSocket` rebinds the UDP socket to a
        // re-picked `finalPort`. `createSocket` failure → `closeWithReason`.
        if let Some(at) = self.hop_at {
            if Instant::now() >= at {
                let remote = resolve(self.dial.host(), self.dial.port())?;
                self.q.retarget(remote)?;
                self.hop_at = Some(Instant::now() + HOP_INTERVAL);
            }
        }
        if let Err(e) = self.q.pump() {
            // UDP socket death → `doReceiveEOF` → `receive eof` (the
            // binary reconnects; here the session dies with the reason).
            if e.raw_os_error().is_some() {
                self.dead = Some("receive eof".into());
                return Ok(());
            }
            return Err(e);
        }
        // `handleSocketError` — a non-transient sendmsg errno is fatal.
        if let Some(e) = self.q.send_err() {
            let reason = format!("sendmsg returned error: {e}");
            self.dead = Some(reason);
            return Ok(());
        }
        if let Some(reason) = self.q.lost() {
            // `doReceiveDataWithSocket` — `sslError` → `cert verify error
            // => %s`, else `ngtcp2_conn_read_pkt => %s` (the binary
            // reconnects on the retriable codes; this port dies with the
            // named reason).
            self.dead = Some(if self.q.lost_crypto() {
                format!("cert verify error => {reason}")
            } else {
                format!("ngtcp2_conn_read_pkt => {reason}")
            });
            return Ok(());
        }
        if self.v2 {
            if let Some(client) = self.h3_client.as_mut() {
                if let Err(error) = client.pump(&mut self.q) {
                    let reason = error.to_string();
                    self.auth.get_or_insert_with(|| Err(reason.clone()));
                    self.dead = Some(reason);
                    return Ok(());
                }
                if self.auth.is_none() {
                    if let Some(status) = client.status {
                        self.auth = Some(if status == 233 {
                            Ok(())
                        } else {
                            Err(format!("hysteria2: auth failed, status {status}"))
                        });
                    }
                }
            }
            return Ok(());
        }
        // Drain every stream-event queue — nothing else in this session
        // consumes them, so without this they grow per inbound packet
        // (bounded only by the HashSet dedup). Then gate the whole H3
        // sweep on "housekeeping work exists": during a paced upload the
        // pump runs per flow-control wake and the events belong to the
        // proxy bidi stream, not control/QPACK/auth — the sweep's ~10
        // empty stream_reads per cycle were the dominant ~700 CPU-s/GiB
        // in the hy2/up bench cell. `fresh_uni` pending keeps the sweep
        // armed until the type byte lands.
        let mut work = self.q.uni_pending() || !self.fresh_uni.is_empty();
        while let Some(id) = self.q.take_readable() {
            if self.fresh_uni.contains(&id)
                || self.uni_role.contains_key(&id)
                || self.auth_stream == Some(id)
                || self.ctrl_stream == Some(id)
            {
                work = true;
            }
        }
        while self.q.take_writable().is_some() {}
        while self.q.take_finished().is_some() {}
        while self.q.take_stopped().is_some() {}
        if !work {
            return Ok(());
        }
        // Classify freshly accepted remote uni streams by their type byte.
        while let Some(id) = self.q.accept_uni() {
            self.fresh_uni.push(id);
        }
        let mut i = 0;
        while i < self.fresh_uni.len() {
            let id = self.fresh_uni[i];
            let mut t = [0u8; 1];
            match self.q.stream_read(id, &mut t) {
                Ok(1) => {
                    let role = match t[0] {
                        0x00 => UniRole::Control,
                        0x02 => UniRole::QpackEnc,
                        0x03 => UniRole::QpackDec,
                        _ => UniRole::Unknown,
                    };
                    self.uni_role.insert(id, role);
                    self.fresh_uni.remove(i);
                }
                Ok(_) => {
                    self.fresh_uni.remove(i);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => i += 1,
                Err(_) => {
                    self.fresh_uni.remove(i);
                }
            }
        }
        // Drain the classified control/encoder streams.
        let roles: Vec<(StreamId, UniRole)> =
            self.uni_role.iter().map(|(&id, &r)| (id, r)).collect();
        for (id, role) in roles {
            let mut buf = [0u8; 8192];
            loop {
                match self.q.stream_read(id, &mut buf) {
                    Ok(0) => break,
                    Ok(n) => match role {
                        UniRole::Control => {
                            self.peer_ctrl_buf.extend_from_slice(&buf[..n]);
                            while let Some((_t, _p)) = h3::pop_frame(&mut self.peer_ctrl_buf) {}
                        }
                        UniRole::QpackEnc => {
                            self.peer_enc_buf.extend_from_slice(&buf[..n]);
                            match self.qpack_dec.feed_encoder(&self.peer_enc_buf) {
                                Ok(n) => {
                                    self.peer_enc_buf.drain(..n);
                                }
                                Err(_) => {
                                    self.peer_enc_buf.clear();
                                }
                            }
                        }
                        _ => {}
                    },
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => break,
                }
            }
        }
        // The v2 auth response: HEADERS on our request stream.
        if self.v2 && self.auth.is_none() {
            if let Some(id) = self.auth_stream {
                let mut buf = [0u8; 8192];
                loop {
                    match self.q.stream_read(id, &mut buf) {
                        Ok(0) => break,
                        Ok(n) => {
                            self.auth_buf.extend_from_slice(&buf[..n]);
                            while let Some((typ, payload)) = h3::pop_frame(&mut self.auth_buf) {
                                if typ == h3::FRAME_HEADERS {
                                    match self.qpack_dec.decode_block(&payload) {
                                        Ok(fields) => {
                                            let status = fields
                                                .iter()
                                                .find(|(n, _)| n == ":status")
                                                .map(|(_, v)| v.clone());
                                            self.auth = Some(match status.as_deref() {
                                                Some("233") => Ok(()),
                                                other => Err(format!(
                                                    "hysteria2: auth failed, status {other:?}"
                                                )),
                                            });
                                        }
                                        Err(e) => {
                                            self.auth = Some(Err(format!(
                                                "hysteria2: bad auth headers: {e}"
                                            )))
                                        }
                                    }
                                }
                            }
                            if self.auth.is_some() {
                                break;
                            }
                        }
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(_) => {
                            self.auth = Some(Err("hysteria2: auth stream closed".into()));
                            break;
                        }
                    }
                }
            }
        }
        // The v1 hello response: one byte on the control stream.
        if !self.v2 && !self.hello_done {
            if let Some(id) = self.ctrl_stream {
                let mut b = [0u8; 1];
                match self.q.stream_read(id, &mut b) {
                    Ok(1) => {
                        if b[0] == 0 {
                            return Err(invalid("hysteria: server hello refused"));
                        }
                        self.hello_done = true;
                    }
                    Ok(_) => {}
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
                    Err(e) => return Err(e),
                }
            }
        }
        Ok(())
    }
}

// ---------------------------------------------------------------------------
// Backend
// ---------------------------------------------------------------------------

/// Which UDP-level obfuscation the server configured (`-[DLWHysteriaSession
/// setup]`'s flag decisions).
struct ObfsCfg {
    key: Vec<u8>,
    salamander: bool,
    wechat: bool,
}

impl ObfsCfg {
    fn build(&self, v2: bool) -> Box<dyn quic::DatagramObfs> {
        Box::new(HyObfs {
            key: self.key.clone(),
            // `flags & 0x400` (the v2 marker) selects 8-byte salt + BLAKE2b.
            salamander: self.salamander && v2,
            wechat: self.wechat,
            sn: 0,
        })
    }
}

struct Cfg {
    v2: bool,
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
    /// `alpn.length != 0`, so an all-separator value still suppresses
    /// the `h3`/`hysteria` fallback while yielding an empty ALPN list.
    alpn: String,
    /// `server.alpns` resolved at Cfg build — the charset-split list the
    /// binary feeds `SSL_set_alpn_protos_array` when `alpn` is non-empty.
    alpns: Vec<Vec<u8>>,
    password: String,
    /// `upmbps`/`downmbps` run through `hy_conv_bandwidth` — the wire strings.
    up_bps: String,
    down_bps: String,
    /// The v1 hello's rate fields — `sendHyteriaClientHello` reads the RAW
    /// `upmbps`/`downmbps` strings (`server.upmbps`, not the session's
    /// converted copy): `[NSString intValue]` (leading digits only, so
    /// `1g` parses as 1) × 125000 in u32, zero → 12500000.
    hello_up: u64,
    hello_down: u64,
    ua: String,
    keepalive: u64,
    /// Congestion selector — "auto" -> BBR, a rate -> brutal-style pacing.
    cc: String,
    obfs: Option<ObfsCfg>,
    /// `setup`'s obfs arm: `obfsParam` non-empty → `flags|0x10` and
    /// `mtu -= 8` (the session-obfs salt prefix costs 8 bytes).
    session_obfs: bool,
    /// `supportsTFO` → session `flags | 0x200`: the handshake is reported
    /// done as soon as the auth/hello request is sent, without waiting on
    /// the server's response (`notifyDidHandshake` from the send path).
    tfo: bool,
    name: &'static str,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    let v2 = srv.kind.eq_ignore_ascii_case("Hysteria2");
    let sni = if !srv.sni.is_empty() {
        srv.sni.clone()
    } else if !srv.peer.is_empty() {
        srv.peer.clone()
    } else {
        srv.host.clone()
    };
    let obfs = {
        let has_param = !srv.obfs_param.is_empty();
        let (salt, wechat) = (
            srv.obfs.eq_ignore_ascii_case("xplus") || srv.obfs.eq_ignore_ascii_case("salamander"),
            srv.proto.eq_ignore_ascii_case("wechat-video"),
        );
        if !salt && !wechat {
            None
        } else {
            Some(ObfsCfg {
                key: if has_param {
                    srv.obfs_param.clone().into_bytes()
                } else {
                    Vec::new()
                },
                salamander: srv.obfs.eq_ignore_ascii_case("salamander"),
                wechat,
            })
        }
    };
    Ok(Box::new(Hysteria {
        cfg: Arc::new(Cfg {
            v2,
            host: srv.host.clone(),
            port: srv.port,
            dial: srv.dial_addr(),
            sni,
            insecure: srv.allow_insecure,
            pin: srv.pin_sha256(),
            alpn: srv.alpn.clone(),
            alpns: srv.alpns(),
            password: srv.password.clone(),
            up_bps: conv_bandwidth(&srv.upmbps),
            down_bps: conv_bandwidth(&srv.downmbps),
            hello_up: hello_rate(&srv.upmbps),
            hello_down: hello_rate(&srv.downmbps),
            ua: "Shadowrocket/2.0 (iOS)".into(),
            keepalive: if srv.keepalive < 5 { 30 } else { srv.keepalive },
            // The binary picks BBR when `upmbps == "auto"` else its custom
            // brutal pacer — quinn has no brutal controller, so BBR always.
            cc: "bbr".into(),
            obfs,
            session_obfs: !srv.obfs_param.is_empty(),
            tfo: srv.supports_tfo(),
            name: if v2 { "hysteria2" } else { "hysteria" },
        }),
    }))
}

impl Backend for Hysteria {
    fn name(&self) -> &str {
        self.cfg.name
    }

    /// TCP: fresh session, then the version's request on a bidi stream.
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid(format!("hysteria: bad target {target:?}")))?;
        let port: u16 = port.parse().map_err(|_| invalid("hysteria: bad port"))?;
        let mut s = Session::connect(&self.cfg, false)?;
        // `doWriteData` — `ngtcp2_conn_open_bidi_stream` <0 →
        // `can't create new stream => %s` (-206 = ERR_STREAM_ID_BLOCKED).
        let sid =
            s.q.open_bidi()
                .ok_or_else(|| invalid("can't create new stream => ERR_STREAM_ID_BLOCKED"))?;
        let req = if self.cfg.v2 {
            v2_tcp_request(&addr_bytes(host, port))
        } else {
            v1_tcp_request(host, port)
        };
        let mut off = 0;
        while off < req.len() {
            off += s.q.stream_write(sid, &req[off..])?;
        }
        // The response handshake is parsed incrementally before payload.
        let mut buf = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(10);
        let used = loop {
            s.pump()?;
            let mut tmp = [0u8; 8192];
            match s.q.stream_read(sid, &mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "hysteria: stream closed in handshake",
                    ))
                }
                Ok(n) => buf.extend_from_slice(&tmp[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => return Err(e),
            }
            let res = if self.cfg.v2 {
                match v2_parse_response(&buf) {
                    Ok(u) => u.map(|used| (0u32, used)),
                    Err(e) => return Err(e),
                }
            } else {
                match v1_parse_response(&buf) {
                    Ok(u) => u,
                    Err(e) => return Err(e),
                }
            };
            match res {
                Some((sess, used)) => {
                    if !self.cfg.v2 {
                        s.session_id = sess;
                    }
                    break used;
                }
                None => {}
            }
            if Instant::now() >= deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "hysteria: stream response timed out",
                ));
            }
            s.q.poll_wait(Duration::from_millis(50))?;
        };
        buf.drain(..used);
        Ok(Box::new(HyStream {
            sess: Arc::new(Mutex::new(s)),
            id: sid,
            leftover: buf,
            fin_sent: false,
            nb: std::cell::Cell::new(false),
            killed: Arc::new(std::sync::atomic::AtomicBool::new(false)),
        }))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// UDP: fresh session + session id, then QUIC DATAGRAMs.
    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let mut s = Session::connect(&self.cfg, true)?;
        if self.cfg.v2 {
            let codec = V2Codec::new(s.session_id, addr_bytes(host, port));
            Ok(Box::new(HyUdp {
                sess: Arc::new(Mutex::new(s)),
                v2: Some(codec),
                v1: None,
                ctrl: None,
            }))
        } else {
            // v1: the request rides a *bidi stream* — `[01][hostlen=0:2BE]
            // [port=0:2BE]` (PacketTunnel sends no hint address) — and the
            // response `[ok][sessId:4BE][msgLen:2BE][msg]` assigns the session
            // id. The stream must stay open for the session's lifetime.
            let ctrl =
                s.q.open_bidi()
                    .ok_or_else(|| invalid("can't create new stream => ERR_STREAM_ID_BLOCKED"))?;
            s.q.stream_write(ctrl, &[0x01, 0x00, 0x00, 0x00, 0x00])?;
            let mut codec = V1Codec::new(0, host.to_string(), port);
            let deadline = Instant::now() + Duration::from_secs(10);
            let mut buf = Vec::new();
            let mut done = false;
            while !done {
                s.pump()?;
                let mut chunk = [0u8; 1024];
                loop {
                    match s.q.stream_read(ctrl, &mut chunk) {
                        Ok(0) => break,
                        Ok(n) => buf.extend_from_slice(&chunk[..n]),
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(e) => return Err(e),
                    }
                }
                if let Some((sess, used)) = v1_parse_response(&buf)? {
                    let _ = used;
                    codec.set_session(sess);
                    s.session_id = sess;
                    done = true;
                }
                if done {
                    break;
                }
                if Instant::now() >= deadline {
                    return Err(io::Error::new(
                        io::ErrorKind::TimedOut,
                        "hysteria: udp session assignment timed out",
                    ));
                }
                s.q.poll_wait(Duration::from_millis(50))?;
            }
            Ok(Box::new(HyUdp {
                sess: Arc::new(Mutex::new(s)),
                v2: None,
                v1: Some(codec),
                ctrl: Some(ctrl),
            }))
        }
    }
}

/// `Backend` impl marker — the concrete type behind `dyn Backend`.
struct Hysteria {
    cfg: Arc<Cfg>,
}

/// The TCP channel — one bidi stream on the session.
struct HyStream {
    sess: Arc<Mutex<Session>>,
    id: StreamId,
    /// Response bytes past the handshake — already-read payload.
    leftover: Vec<u8>,
    fin_sent: bool,
    /// Caller-visible raw mode — `set_nonblocking(true)` makes a
    /// flow-control `Blocked` surface as `WouldBlock` instead of
    /// parking on the QUIC socket. Per-handle intent, like
    /// `TcpStreamBox::raw`.
    nb: std::cell::Cell<bool>,
    /// Whole-flow abort flag — shared across `dup` halves so `kill()`
    /// wakes a sibling parked in read/write without needing the session
    /// mutex it may be holding.
    killed: Arc<std::sync::atomic::AtomicBool>,
}

impl HyStream {
    /// The steady-state stream op — mirrors `QuicStream::io`: a
    /// `Blocked` write/read is flow-control backpressure, not an error;
    /// park on the QUIC socket and retry. `nb` callers keep the raw
    /// `WouldBlock`; a killed stream aborts the park within one 50 ms
    /// poll interval. The session mutex is **released while parked** —
    /// a blocked reader must not starve the sibling writer on the same
    /// stream.
    ///
    /// Event-driven like `doReceiveDataWithSocket:`: the pump (socket
    /// drain + H3 control feeds) runs only when the socket wakes, when a
    /// timer/hop is due (`pump_due`), or for an `nb` one-shot — an op
    /// that proceeds immediately pays no session bookkeeping.
    fn io<R>(&self, mut op: impl FnMut(&mut Session) -> io::Result<R>) -> io::Result<R> {
        let mut woke = false;
        loop {
            let mut s = self.sess.lock().expect("hysteria session");
            if self.killed.load(std::sync::atomic::Ordering::Acquire) {
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    "hysteria: stream killed",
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

impl Read for HyStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if !self.leftover.is_empty() {
            let n = self.leftover.len().min(buf.len());
            buf[..n].copy_from_slice(&self.leftover[..n]);
            self.leftover.drain(..n);
            return Ok(n);
        }
        let id = self.id;
        self.io(|s| s.q.stream_read(id, buf))
    }
}

impl Write for HyStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        if self.fin_sent {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "hysteria: FIN sent",
            ));
        }
        let id = self.id;
        self.io(|s| {
            let r = s.q.stream_write(id, buf);
            // `doWriteDataWithSocket` — a non-transient errno is
            // `write %s => %u error => %s`, a session kill; ngtcp2's
            // {-221,-222,-223} arm only closes the stream and stays BrokenPipe.
            if let Some(e) = s.q.send_err() {
                let reason = format!("write stream => {} error => {e}", u64::from(id));
                s.dead = Some(reason.clone());
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, reason));
            }
            r
        })
    }

    fn flush(&mut self) -> io::Result<()> {
        self.sess.lock().expect("hysteria session").pump()
    }
}

impl Stream for HyStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(HyStream {
            sess: Arc::clone(&self.sess),
            id: self.id,
            leftover: self.leftover.clone(),
            fin_sent: self.fin_sent,
            nb: std::cell::Cell::new(self.nb.get()),
            killed: Arc::clone(&self.killed),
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
                // The wire abort must actually queue — a reset failure
                // (dead transport, closed stream) surfaces to the caller
                // instead of pretending the peer was told.
                s.q.stream_reset(self.id, 0)?;
                return Ok(());
            }
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
        // Never report a wire abort that was never queued.
        Err(io::Error::new(
            io::ErrorKind::TimedOut,
            "hysteria: kill could not queue the reset (session lock held)",
        ))
    }

    fn set_nonblocking(&self, nb: bool) -> io::Result<()> {
        self.nb.set(nb);
        Ok(())
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.sess.lock().expect("hysteria session");
        s.q.stream_finish(self.id)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.sess.lock().expect("hysteria session").q.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.sess.lock().expect("hysteria session").q.wants_write()
    }
}

/// The UDP channel — QUIC DATAGRAMs through the version's codec.
struct HyUdp {
    sess: Arc<Mutex<Session>>,
    v2: Option<V2Codec>,
    v1: Option<V1Codec>,
    /// The v1 control stream — spec: it must stay open while the session
    /// lives; closing it terminates the UDP session.
    ctrl: Option<StreamId>,
}

impl Datagrams for HyUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut s = self.sess.lock().expect("hysteria session");
        if let Some(e) = s.dead.take() {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
        }
        s.pump()?;
        let frames = if let Some(c) = self.v2.as_mut() {
            c.encode(data)
        } else if let Some(c) = self.v1.as_mut() {
            c.encode(data)
        } else {
            return Err(invalid("hysteria: udp channel uninitialised"));
        };
        for f in frames {
            // Same `write %s => %u error => %s` kill — `datagram` arm;
            // datagram items carry streamId 0.
            if let Err(e) = s.q.send_datagram(&f) {
                if let Some(se) = s.q.send_err() {
                    let reason = format!("write datagram => 0 error => {se}");
                    s.dead = Some(reason.clone());
                    return Err(io::Error::new(io::ErrorKind::ConnectionAborted, reason));
                }
                return Err(e);
            }
        }
        Ok(())
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut s = self.sess.lock().expect("hysteria session");
        if let Some(e) = s.dead.take() {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
        }
        s.pump()?;
        // Feed datagrams through the codec; deliver complete payloads.
        while let Some(d) = s.q.recv_datagram() {
            if let Some(c) = self.v2.as_mut() {
                c.feed(&d);
            } else if let Some(c) = self.v1.as_mut() {
                c.feed(&d);
            }
        }
        let ready = if let Some(c) = self.v2.as_mut() {
            c.inbound.pop_front()
        } else if let Some(c) = self.v1.as_mut() {
            c.inbound.pop_front()
        } else {
            None
        };
        match ready {
            Some(payload) => {
                let n = payload.len().min(buf.len());
                buf[..n].copy_from_slice(&payload[..n]);
                Ok(n)
            }
            None if s.dead.is_some() => Err(io::Error::new(
                io::ErrorKind::ConnectionAborted,
                s.dead.take().unwrap_or_default(),
            )),
            None => Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "hysteria: no datagram",
            )),
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.sess.lock().expect("hysteria session").q.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.sess.lock().expect("hysteria session").q.wants_write()
    }
}

impl Drop for HyUdp {
    /// Closing the v1 control stream signals the session's termination.
    fn drop(&mut self) {
        if let Some(ctrl) = self.ctrl {
            if let Ok(mut s) = self.sess.lock() {
                let _ = s.q.stream_finish(ctrl);
                let _ = s.q.pump();
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::quic::DatagramObfs;

    fn srv(kind: &str) -> Server {
        Server {
            kind: kind.into(),
            host: "127.0.0.1".into(),
            port: 443,
            password: "pw".into(),
            ..Default::default()
        }
    }

    /// `[varint 0x401][varint addrlen]["host:port"][varint padlen][pad]` —
    /// the head + lengths parse back; padding is random so only the frame is
    /// asserted.
    #[test]
    fn v2_tcp_request_layout() {
        let addr = addr_bytes("example.com", 443);
        let req = v2_tcp_request(&addr);
        let (id, n1) = h3::get_varint(&req).unwrap();
        assert_eq!(id, 0x401);
        let (alen, n2) = h3::get_varint(&req[n1..]).unwrap();
        assert_eq!(alen as usize, addr.len());
        let aend = n1 + n2 + addr.len();
        assert_eq!(&req[n1 + n2..aend], &addr[..]);
        let (plen, n3) = h3::get_varint(&req[aend..]).unwrap();
        assert!((64..=511).contains(&plen));
        assert_eq!(req.len(), aend + n3 + plen as usize);
    }

    #[test]
    fn v1_tcp_request_layout() {
        let req = v1_tcp_request("example.com", 443);
        assert_eq!(req[0], 0x00);
        let hlen = u16::from_be_bytes([req[1], req[2]]) as usize;
        assert_eq!(hlen, 11);
        assert_eq!(&req[3..14], b"example.com");
        assert_eq!(&req[14..16], &443u16.to_be_bytes());
    }

    #[test]
    fn v2_response_parse_ok_then_payload() {
        // `[0x00][varint msglen=0][varint padlen=2][pad]` + payload byte.
        let resp = [0x00, 0x00, 0x02, 0xAA, 0xBB, 0xCC];
        assert_eq!(v2_parse_response(&resp).unwrap(), Some(5));
    }

    #[test]
    fn v2_response_parse_refusal() {
        // status 1 + msg "no".
        let resp = [0x01, 0x02, b'n', b'o', 0x00];
        let e = v2_parse_response(&resp).unwrap_err();
        assert!(e.to_string().contains("status 1"));
    }

    #[test]
    fn v2_response_incremental() {
        // Truncated prefix — None until the whole response arrives.
        let full = [0x00, 0x40, 0x00]; // status 0, varint msglen=0? no: 0x40 needs 2nd byte
        assert!(v2_parse_response(&full[..2]).unwrap().is_none());
        // `[status 0][msglen 2-byte varint = 1][msg][padlen 0]`
        let r = [0x00, 0x40, 0x01, b'x', 0x00];
        assert_eq!(v2_parse_response(&r).unwrap(), Some(5));
    }

    #[test]
    fn v1_response_assigns_session() {
        // `[ok=1][sessid 0x11223344][msglen 2]["hi"]`
        let r = [0x01, 0x11, 0x22, 0x33, 0x44, 0x00, 0x02, b'h', b'i'];
        assert_eq!(v1_parse_response(&r).unwrap(), Some((0x11223344, 9)));
        assert!(v1_parse_response(&[0x00]).is_err());
        assert!(v1_parse_response(&r[..4]).unwrap().is_none());
    }

    #[test]
    fn completed_datagrams_bound_hysteria_codecs_after_reassembly() {
        let mut enc2 = V2Codec::new(7, addr_bytes("example.com", 443));
        let mut dec2 = V2Codec::new(7, addr_bytes("example.com", 443));
        let mut enc1 = V1Codec::new(7, "example.com".into(), 443);
        let mut dec1 = V1Codec::new(7, "example.com".into(), 443);
        for sequence in 0..128u8 {
            let payload = vec![sequence; 3000];
            for packet in enc2.encode(&payload).iter().rev() {
                dec2.feed(packet);
            }
            for packet in enc1.encode(&payload).iter().rev() {
                dec1.feed(packet);
            }
        }
        for sequence in 64..128u8 {
            let expected = vec![sequence; 3000];
            assert_eq!(dec2.inbound.pop_front().as_ref(), Some(&expected));
            assert_eq!(dec1.inbound.pop_front().as_ref(), Some(&expected));
        }
        assert!(dec1.inbound.is_empty());
        assert!(dec2.inbound.is_empty());
        for packet in enc2.encode(b"resumed") {
            dec2.feed(&packet);
        }
        for packet in enc1.encode(b"resumed") {
            dec1.feed(&packet);
        }
        assert_eq!(dec1.inbound.pop_front().as_deref(), Some(&b"resumed"[..]));
        assert_eq!(dec2.inbound.pop_front().as_deref(), Some(&b"resumed"[..]));
    }

    #[test]
    fn v2_udp_round_trip() {
        let mut enc = V2Codec::new(0xDEADBEEF, addr_bytes("10.0.0.1", 53));
        let mut dec = V2Codec::new(0xDEADBEEF, addr_bytes("10.0.0.1", 53));
        let payload = b"hello hysteria";
        for pkt in enc.encode(payload) {
            dec.feed(&pkt);
        }
        assert_eq!(dec.inbound.pop_front().unwrap(), payload.to_vec());
    }

    #[test]
    fn v2_udp_fragments_and_reassembles() {
        let mut enc = V2Codec::new(7, addr_bytes("example.com", 443));
        let mut dec = V2Codec::new(7, addr_bytes("example.com", 443));
        let payload = vec![0xABu8; 3000];
        let frames = enc.encode(&payload);
        assert!(frames.len() > 1);
        assert!(frames.iter().all(|f| f.len() <= 1160));
        // Out of order delivery reassembles in index order.
        for f in frames.iter().rev() {
            dec.feed(f);
        }
        assert_eq!(dec.inbound.pop_front().unwrap(), payload);
    }

    #[test]
    fn v2_udp_rejects_wrong_session() {
        let mut dec = V2Codec::new(7, addr_bytes("a", 1));
        let mut enc = V2Codec::new(8, addr_bytes("a", 1));
        for f in enc.encode(b"x") {
            dec.feed(&f);
        }
        assert!(dec.inbound.is_empty());
        // Too-short and frag_count<=frag_id drop silently.
        dec.feed(&[0, 0, 0, 7, 0, 1, 3, 1, 0]); // fragid 3 > count 1 -> drop
        assert!(dec.inbound.is_empty());
    }

    #[test]
    fn v1_udp_round_trip() {
        let mut enc = V1Codec::new(0x55, "example.com".into(), 443);
        let mut dec = V1Codec::new(0x55, "example.com".into(), 443);
        let payload = vec![7u8; 2500];
        for f in enc.encode(&payload) {
            assert!(f.len() <= 1160);
            dec.feed(&f);
        }
        assert_eq!(dec.inbound.pop_front().unwrap(), payload);
    }

    #[test]
    fn obfs_salamander_round_trip() {
        let mut w = HyObfs {
            key: b"secret".to_vec(),
            salamander: true,
            wechat: false,
            sn: 0,
        };
        let mut r = HyObfs {
            key: b"secret".to_vec(),
            salamander: true,
            wechat: false,
            sn: 0,
        };
        let mut pkt = b"quic payload bytes".to_vec();
        w.wrap(&mut pkt);
        assert!(r.unwrap(&mut pkt));
        assert_eq!(pkt, b"quic payload bytes");
    }

    #[test]
    fn obfs_wechat_prefix_and_xplus() {
        let mut w = HyObfs {
            key: b"k".to_vec(),
            salamander: false,
            wechat: true,
            sn: 0,
        };
        let mut r = HyObfs {
            key: b"k".to_vec(),
            salamander: false,
            wechat: true,
            sn: 0,
        };
        let mut pkt = b"data".to_vec();
        w.wrap(&mut pkt);
        // `[08 A1][sn:4BE=0][18 10 F5 00][22 30][30][salt:16][xored]`
        assert_eq!(&pkt[..2], &[0x08, 0xA1]);
        assert_eq!(&pkt[6..13], &[0x18, 0x10, 0xF5, 0x00, 0x22, 0x30, 0x30]);
        assert!(r.unwrap(&mut pkt));
        assert_eq!(pkt, b"data");
    }

    #[test]
    fn bandwidth_conversion() {
        assert_eq!(conv_bandwidth(""), "auto");
        assert_eq!(conv_bandwidth("0"), "auto");
        assert_eq!(conv_bandwidth("100"), "12500000"); // 100 Mbps in B/s
        assert_eq!(conv_bandwidth("10m"), "1250000");
        assert_eq!(conv_bandwidth("1g"), "125000000");
        assert_eq!(conv_bandwidth("500k"), "62500");
        assert_eq!(conv_bandwidth("8000b"), "1000"); // bits -> bytes
    }

    /// The v1 hello's rate fields use `intValue(raw) * 125000` in u32 —
    /// suffixes are ignored, so `1g` reports 1 Mbps, and 0/empty → the
    /// 100 Mbps default.
    #[test]
    fn hello_rate_uses_the_raw_intvalue() {
        assert_eq!(hello_rate(""), 12_500_000);
        assert_eq!(hello_rate("auto"), 12_500_000);
        assert_eq!(hello_rate("100"), 12_500_000);

        assert_eq!(hello_rate("1g"), 125_000); // intValue reads the 1 only
        assert_eq!(hello_rate("500k"), 62_500_000); // 500 * 125000
        assert_eq!(hello_rate("99999"), (99999u32.wrapping_mul(125_000)) as u64);
    }

    /// `setup`'s mtu arms — the transport param mirrors the value.
    #[test]
    fn session_mtu_per_family_and_obfs() {
        let v4: SocketAddr = "1.2.3.4:443".parse().unwrap();
        let v6: SocketAddr = "[::1]:443".parse().unwrap();
        assert_eq!(session_mtu(true, &v4, false), 1252);
        assert_eq!(session_mtu(true, &v6, false), 1232);
        assert_eq!(session_mtu(false, &v4, false), 1200);
        assert_eq!(session_mtu(false, &v6, false), 1200);
        assert_eq!(session_mtu(true, &v4, true), 1244);
        assert_eq!(session_mtu(true, &v6, true), 1224);
        assert_eq!(session_mtu(false, &v4, true), 1192);
        // quinn-proto has no public initial_mtu getter — Debug prints it.
        let dbg = format!("{:?}", crate::quic::transport_config_mtu(30, "", 1252));
        assert!(dbg.contains("initial_mtu: 1252"), "{dbg}");
        assert!(dbg.contains("min_mtu: 1252"), "{dbg}");
        let dbg = format!("{:?}", crate::quic::transport_config(30, ""));
        assert!(dbg.contains("initial_mtu: 1200"), "{dbg}");
    }

    /// `setupQuicConnection` (0x10019c038) transport params — 8 MiB stream
    /// windows, 20 MiB conn, 1024 bidi / 100 uni streams, datagram 1232 —
    /// distinct from the TUIC-class `transport_config`.
    #[test]
    fn hysteria_transport_params_match_the_binary() {
        let dbg = format!("{:?}", crate::quic::transport_config_hysteria(30, "", 1252));
        assert!(dbg.contains("stream_receive_window: 8388608"), "{dbg}");
        assert!(dbg.contains("receive_window: 20971520"), "{dbg}");
        assert!(dbg.contains("max_concurrent_bidi_streams: 1024"), "{dbg}");
        assert!(dbg.contains("max_concurrent_uni_streams: 100"), "{dbg}");
        assert!(
            dbg.contains("datagram_receive_buffer_size: Some(1232)"),
            "{dbg}"
        );
        assert!(dbg.contains("initial_mtu: 1252"), "{dbg}");
        // TUIC-class stays 128 KiB streams, 64 MiB conn ceiling, 100/100.
        let dbg = format!("{:?}", crate::quic::transport_config(30, ""));
        assert!(dbg.contains("stream_receive_window: 131072"), "{dbg}");
        assert!(dbg.contains("receive_window: 67108864"), "{dbg}");
        assert!(dbg.contains("max_concurrent_bidi_streams: 100"), "{dbg}");
        assert!(
            dbg.contains("datagram_receive_buffer_size: Some(65536)"),
            "{dbg}"
        );
        // DoQ/HTTP3/XHTTP3-class — 128 KiB all four windows, 1024/20.
        let dbg = format!("{:?}", crate::quic::transport_config_h3(30, ""));
        assert!(dbg.contains("receive_window: 131072"), "{dbg}");
        assert!(dbg.contains("max_concurrent_bidi_streams: 1024"), "{dbg}");
        assert!(dbg.contains("max_concurrent_uni_streams: 20"), "{dbg}");
        // QuicSocket-class — 128 KiB all four windows, 128 bidi / 0 uni,
        // no DATAGRAM extension.
        let dbg = format!("{:?}", crate::quic::transport_config_quicsocket(30, ""));
        assert!(dbg.contains("receive_window: 131072"), "{dbg}");
        assert!(dbg.contains("max_concurrent_bidi_streams: 128"), "{dbg}");
        assert!(dbg.contains("max_concurrent_uni_streams: 0"), "{dbg}");
        assert!(dbg.contains("datagram_receive_buffer_size: None"), "{dbg}");
    }

    #[test]
    fn registry_builds_both_versions() {
        assert!(new(&srv("Hysteria")).is_ok());
        assert!(new(&srv("Hysteria2")).is_ok());
        let b = new(&srv("Hysteria2")).unwrap();
        assert_eq!(b.name(), "hysteria2");
        assert!(b.udp_capable());
    }

    /// Live leg: sing-box serves Hysteria2 — TCP CONNECT through the node.
    /// Run by interop.sh with SHADOWCORE_HY2_* env vars.
    #[test]
    #[ignore]
    fn hysteria2_reaches_the_origin_through_a_node() {
        let port: u16 = std::env::var("SHADOWCORE_HY2_PORT")
            .unwrap_or_else(|_| "14433".into())
            .parse()
            .unwrap();
        let password = std::env::var("SHADOWCORE_HY2_PASSWORD").unwrap_or_else(|_| "hy2-pw".into());
        let hpkp = std::env::var("SHADOWCORE_HY2_CERT")
            .unwrap_or_else(|_| "core/artifacts/hy2-ca.der".into());
        let hpkp = crate::tls::pin_hex_of_file(&hpkp).expect("pin");
        let target =
            std::env::var("SHADOWCORE_HY2_TARGET").unwrap_or_else(|_| "127.0.0.1:18080".into());
        let srv = Server {
            kind: "Hysteria2".into(),
            host: "127.0.0.1".into(),
            port,
            password,
            sni: std::env::var("SHADOWCORE_HY2_SNI").unwrap_or_else(|_| "shadowcore.test".into()),
            hpkp,
            obfs: std::env::var("SHADOWCORE_HY2_OBFS").unwrap_or_default(),
            obfs_param: std::env::var("SHADOWCORE_HY2_OBFSPW").unwrap_or_default(),
            ..Default::default()
        };
        let backend = new(&srv).unwrap();
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET /origin-marker HTTP/1.0\r\n\r\n")
            .unwrap();
        let mut resp = Vec::new();
        let mut tmp = [0u8; 4096];
        let deadline = Instant::now() + crate::testscale::dur_secs(15 as u64);
        loop {
            match conn.read(&mut tmp) {
                Ok(0) => break,
                Ok(n) => {
                    resp.extend_from_slice(&tmp[..n]);
                    if resp.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        break;
                    }
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    if Instant::now() > deadline {
                        panic!("hysteria2: no response within the deadline");
                    }
                    std::thread::sleep(Duration::from_millis(20));
                }
                Err(e) => panic!("hysteria2 read: {e}"),
            }
            if Instant::now() > deadline {
                panic!("hysteria2: no response within the deadline");
            }
        }
        assert!(resp.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"));
    }

    fn v1_server() -> Server {
        let port: u16 = std::env::var("SHADOWCORE_HY1_PORT")
            .unwrap_or_else(|_| "14434".into())
            .parse()
            .unwrap();
        Server {
            kind: "Hysteria".into(),
            host: "127.0.0.1".into(),
            port,
            password: std::env::var("SHADOWCORE_HY1_PASSWORD").unwrap_or_else(|_| "hy1-pw".into()),
            sni: std::env::var("SHADOWCORE_HY1_SNI").unwrap_or_else(|_| "shadowcore.test".into()),
            hpkp: crate::tls::pin_hex_of_file(
                &std::env::var("SHADOWCORE_HY1_CERT")
                    .unwrap_or_else(|_| "core/artifacts/hy2/ca.der".into()),
            )
            .expect("pin"),
            obfs: std::env::var("SHADOWCORE_HY1_OBFS").unwrap_or_default(),
            obfs_param: std::env::var("SHADOWCORE_HY1_OBFSPW").unwrap_or_default(),
            ..Default::default()
        }
    }

    /// Live leg: sing-box serves Hysteria v1 — binary hello + TCP target.
    #[test]
    #[ignore]
    fn hysteria1_reaches_the_origin_through_a_node() {
        let srv = v1_server();
        let target =
            std::env::var("SHADOWCORE_HY1_TARGET").unwrap_or_else(|_| "127.0.0.1:18080".into());
        let backend = new(&srv).unwrap();
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET /origin-marker HTTP/1.0\r\n\r\n")
            .unwrap();
        let mut resp = Vec::new();
        let mut tmp = [0u8; 4096];
        let deadline = Instant::now() + crate::testscale::dur_secs(15 as u64);
        loop {
            match conn.read(&mut tmp) {
                Ok(0) => break,
                Ok(n) => {
                    resp.extend_from_slice(&tmp[..n]);
                    if resp.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        break;
                    }
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    if Instant::now() > deadline {
                        panic!("hysteria v1: no response within the deadline");
                    }
                    std::thread::sleep(Duration::from_millis(20));
                }
                Err(e) => panic!("hysteria v1 read: {e}"),
            }
            if Instant::now() > deadline {
                panic!("hysteria v1: no response within the deadline");
            }
        }
        assert!(resp.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"));
    }

    /// Live leg: sing-box serves Hysteria v1 — UDP associate + echo.
    #[test]
    #[ignore]
    fn hysteria1_carries_a_datagram_both_ways_through_a_node() {
        let srv = v1_server();
        let echo: u16 = std::env::var("SHADOWCORE_HY1_ECHO")
            .unwrap_or_else(|_| "15353".into())
            .parse()
            .unwrap();
        let backend = new(&srv).unwrap();
        let mut udp = backend
            .dial_udp("127.0.0.1", echo, 0, false)
            .expect("dial_udp");
        udp.send(b"hy1-echo-payload").unwrap();
        let mut buf = [0u8; 2048];
        let deadline = Instant::now() + crate::testscale::dur_secs(15 as u64);
        loop {
            match udp.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], b"hy1-echo-payload");
                    break;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    if Instant::now() > deadline {
                        panic!("hysteria v1: no datagram within the deadline");
                    }
                    std::thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("hysteria v1 recv: {e}"),
            }
        }
    }

    /// Live leg: sing-box serves Hysteria2 — UDP datagram through the node.
    #[test]
    #[ignore]
    fn hysteria2_carries_a_datagram_both_ways_through_a_node() {
        let port: u16 = std::env::var("SHADOWCORE_HY2_PORT")
            .unwrap_or_else(|_| "14433".into())
            .parse()
            .unwrap();
        let password = std::env::var("SHADOWCORE_HY2_PASSWORD").unwrap_or_else(|_| "hy2-pw".into());
        let hpkp = std::env::var("SHADOWCORE_HY2_CERT")
            .unwrap_or_else(|_| "core/artifacts/hy2-ca.der".into());
        let hpkp = crate::tls::pin_hex_of_file(&hpkp).expect("pin");
        let echo: u16 = std::env::var("SHADOWCORE_HY2_ECHO")
            .unwrap_or_else(|_| "15353".into())
            .parse()
            .unwrap();
        let srv = Server {
            kind: "Hysteria2".into(),
            host: "127.0.0.1".into(),
            port,
            password,
            sni: std::env::var("SHADOWCORE_HY2_SNI").unwrap_or_else(|_| "shadowcore.test".into()),
            hpkp,
            obfs: std::env::var("SHADOWCORE_HY2_OBFS").unwrap_or_default(),
            obfs_param: std::env::var("SHADOWCORE_HY2_OBFSPW").unwrap_or_default(),
            ..Default::default()
        };
        let backend = new(&srv).unwrap();
        let mut udp = backend
            .dial_udp("127.0.0.1", echo, 0, false)
            .expect("dial_udp");
        // QUIC DATAGRAMs are unreliable by design — a packet that overtakes
        // the server's session setup is dropped like any lost datagram, so
        // the leg resends the payload on a timer (as a real app would).
        udp.send(b"hy2-echo-payload").unwrap();
        let mut buf = [0u8; 2048];
        let deadline = Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut resend = Instant::now() + crate::testscale::dur_ms(600 as u64);
        loop {
            match udp.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], b"hy2-echo-payload");
                    break;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    if Instant::now() > deadline {
                        panic!("hysteria2: no datagram within the deadline");
                    }
                    if Instant::now() > resend {
                        udp.send(b"hy2-echo-payload").unwrap();
                        resend = Instant::now() + crate::testscale::dur_ms(600 as u64);
                    }
                    std::thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("hysteria2 recv: {e}"),
            }
        }
    }

    /// Hysteria2 over QUIC against sing-box's own inbound — the QUIC
    /// handshake, auth, and TCP-request framing all checked by code we did
    /// not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn hysteria2_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-hy2"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut s = srv("Hysteria2");
        s.port = port;
        s.password = "shadowcore-hy2".into();
        s.sni = "pkcs12-test".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box hysteria2 node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "hysteria2/sing-box");
        let _ = node_proc.kill();
    }

    /// Hysteria v1 over QUIC against sing-box's own hysteria inbound —
    /// the 0x03 hello carries the raw `password` bytes; sing-box compares
    /// them against `auth_str`. ALPN `hysteria` is the v1 wire name.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn hysteria1_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"hysteria","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"up_mbps":100,"down_mbps":100,"users":[{"name":"t","auth_str":"shadowcore-hy1"}],"tls":{"enabled":true,"alpn":["hysteria"],"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut s = srv("Hysteria");
        s.port = port;
        s.password = "shadowcore-hy1".into();
        s.sni = "pkcs12-test".into();
        s.alpn = "hysteria".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box hysteria node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "hysteria1/sing-box");
        let _ = node_proc.kill();
    }

    /// Hysteria2 UDP leg against sing-box — the QUIC-DATAGRAM session
    /// round-trips a datagram through code we did not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn hysteria2_carries_a_datagram_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_udp_echo, sing_box_node, udp_echo_origin};
        let origin = udp_echo_origin();
        // SC_PEER_PORT pins the cell at an externally-run peer (used to
        // capture the peer's own trace log when the wire flakes).
        let (port, mut node_proc) = match std::env::var("SC_PEER_PORT") {
            Ok(p) => (p.parse().unwrap(), None),
            Err(_) => {
                let (p, n) = sing_box_node(
                    r#"{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-hy2"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
                );
                (p, Some(n))
            }
        };
        let mut s = srv("Hysteria2");
        s.port = port;
        s.password = "shadowcore-hy2".into();
        s.sni = "pkcs12-test".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        // QUIC DATAGRAMs are lossy by design; a dead session gets a fresh
        // reconnect like the binary's hopSocket logic.
        let mut last_err = String::new();
        for _ in 0..4 {
            let mut chan = backend
                .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
                .expect("dial_udp");
            match std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                assert_udp_echo(
                    &mut *chan,
                    b"SHADOWCORE-ORIGIN-OK",
                    "hysteria2-udp/sing-box",
                );
            })) {
                Ok(()) => {
                    if let Some(n) = node_proc.as_mut() {
                        let _ = n.kill();
                    }
                    return;
                }
                Err(e) => {
                    last_err = e
                        .downcast_ref::<String>()
                        .cloned()
                        .or_else(|| e.downcast_ref::<&str>().map(|s| s.to_string()))
                        .unwrap_or_else(|| "panic".into());
                    if !last_err.contains("closed by peer") {
                        std::panic::resume_unwind(e);
                    }
                }
            }
        }
        panic!("hysteria2-udp/sing-box: peer closed every fresh session: {last_err}");
    }

    /// Hysteria v1's UDP leg — the `[01][0][0]` associate request on a
    /// bidi stream assigns a session id, then QUIC DATAGRAMs carry
    /// `[sessId:4][addr][len][p]` both ways through the node.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn hysteria1_carries_a_datagram_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_udp_echo, sing_box_node, udp_echo_origin};
        let origin = udp_echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"hysteria","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"up_mbps":100,"down_mbps":100,"users":[{"name":"t","auth_str":"shadowcore-hy1"}],"tls":{"enabled":true,"alpn":["hysteria"],"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut s = srv("Hysteria");
        s.port = port;
        s.password = "shadowcore-hy1".into();
        s.sni = "pkcs12-test".into();
        s.alpn = "hysteria".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
            .expect("dial_udp");
        assert_udp_echo(
            &mut *chan,
            b"SHADOWCORE-ORIGIN-OK",
            "hysteria1-udp/sing-box",
        );
        let _ = node_proc.kill();
    }

    /// B0 repro: a bulk upload through the hy2 backend — 16 MiB into a
    /// discard sink, exactly what `hy2-quic/up/cN` does. Reports the byte
    /// offset and backend error if the write path breaks.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn hysteria2_bulk_upload_to_a_sing_box_node() {
        use crate::backend::interop_test::sing_box_node;
        let sink = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = sink.local_addr().unwrap();
        let seen = std::sync::Arc::new(std::sync::atomic::AtomicU64::new(0));
        let seen2 = std::sync::Arc::clone(&seen);
        std::thread::spawn(move || {
            for s in sink.incoming().flatten() {
                let seen3 = std::sync::Arc::clone(&seen2);
                std::thread::spawn(move || {
                    let mut s = s;
                    let mut b = vec![0u8; 65536];
                    while let Ok(n) = s.read(&mut b) {
                        if n == 0 {
                            break;
                        }
                        seen3.fetch_add(n as u64, std::sync::atomic::Ordering::Relaxed);
                    }
                });
            }
        });
        let (port, _node) = sing_box_node(
            r#"{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-hy2"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut s = srv("Hysteria2");
        s.port = port;
        s.password = "shadowcore-hy2".into();
        s.sni = "pkcs12-test".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&addr.to_string()).expect("dial");
        let total = 16usize << 20;
        let b = vec![0xA5u8; 65536];
        let mut left = total;
        let t0 = std::time::Instant::now();
        while left > 0 {
            let w = left.min(b.len());
            match conn.write(&b[..w]) {
                Ok(0) => panic!("write zero at {}", total - left),
                Ok(n) => left -= n,
                Err(e) => panic!("write error at {} of {total}: {e}", total - left),
            }
        }
        let _ = conn.flush();
        conn.shutdown_write().unwrap();
        // Wait for the sink to see all bytes or stall (8s bound).
        let d0 = std::time::Instant::now();
        while seen.load(std::sync::atomic::Ordering::Relaxed) < total as u64
            && d0.elapsed() < std::time::Duration::from_secs(8)
        {
            std::thread::sleep(std::time::Duration::from_millis(25));
        }
        eprintln!(
            "hy2 bulk upload: wrote {total} in {:?}; sink saw {}",
            t0.elapsed(),
            seen.load(std::sync::atomic::Ordering::Relaxed)
        );
        assert_eq!(
            seen.load(std::sync::atomic::Ordering::Relaxed),
            total as u64,
            "sink shortfall"
        );
    }

    /// A minimal in-process hysteria2 peer: real QUIC handshake (ALPN
    /// "h3"), drinks the H3 control/QPACK uni streams, answers the auth
    /// request with HEADERS `:status 233` + FIN, answers the TCP channel
    /// request with `[0x00][varint 0][varint 0]`, then reports the first
    /// peer-observed `ReadError::Reset` on the channel stream.
    fn hy2_reset_peer(sock: std::net::UdpSocket, report: std::sync::mpsc::Sender<u64>) {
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
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let qtls = qp::crypto::rustls::QuicServerConfig::try_from(tls).expect("quic tls");
        let mut scfg = qp::ServerConfig::with_crypto(Arc::new(qtls));
        scfg.transport_config(crate::quic::transport_config(5, ""));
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
        let mut auth_answered = false;
        let mut chan_answered = false;
        let mut rx = vec![0u8; 65536];
        let mut out = Vec::with_capacity(16384);
        let mut tx = Vec::with_capacity(16384);
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
        while Instant::now() < deadline {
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
                // WSAECONNRESET after a peer port went away is transient,
                // not fatal — same fix as echo_server_opts in quic.rs.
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
                // Drain client uni streams (control + qpack enc/dec).
                while c.streams().accept(quinn_proto::Dir::Uni).is_some() {}
                while let Some(id) = c.streams().accept(quinn_proto::Dir::Bi) {
                    bi_seen.push(id);
                }
                for (idx, &id) in bi_seen.iter().enumerate() {
                    // Read whatever arrived; a peer reset ends the test.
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
                        if idx >= 1 {
                            let _ = report.send(code.into_inner());
                            return;
                        }
                    }
                    if idx == 0 {
                        // Auth stream: HEADERS :status 233 + FIN, once.
                        if !auth_answered {
                            let block = qpack::encode_block(&[(":status", "233")]);
                            let head = crate::h3::frame(crate::h3::FRAME_HEADERS, &block);
                            if c.send_stream(id).write(&head).is_ok() {
                                let _ = c.send_stream(id).finish();
                                auth_answered = true;
                            }
                        }
                    } else if !chan_answered {
                        // TCP channel: the [varint 0x401]… request — the
                        // accept response is 3 zero bytes.
                        if c.send_stream(id).write(&[0x00, 0x00, 0x00]).is_ok() {
                            chan_answered = true;
                        }
                    }
                }
                while c.poll().is_some() {}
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

    /// `closeSocket:` on an hysteria2 channel: the peer observes a real
    /// RESET_STREAM on the wire — the abort isn't just a local wakeup.
    /// This is the R046-F04 arm for the `HyStream` wrapper.
    #[test]
    fn hysteria2_kill_reaches_peer_as_wire_reset() {
        let sock = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = sock.local_addr().unwrap().port();
        let (tx_ev, rx_ev) = std::sync::mpsc::channel();
        std::thread::spawn(move || hy2_reset_peer(sock, tx_ev));

        let s = Server {
            kind: "Hysteria2".into(),
            host: "127.0.0.1".into(),
            port,
            password: "pw".into(),
            sni: "pkcs12-test".into(),
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        let conn = backend.dial("127.0.0.1:443").expect("dial");
        let wr = conn.dup().expect("dup");
        // Park a sibling read so kill() contends with a live operation —
        // the bounded lock retry is what lets the reset reach the wire.
        let parked = std::thread::spawn(move || {
            let mut rd = conn;
            let mut buf = [0u8; 64];
            let _ = rd.read(&mut buf);
        });
        std::thread::sleep(Duration::from_millis(200));
        wr.kill().expect("kill");
        match rx_ev.recv_timeout(crate::testscale::dur_secs(5 as u64)) {
            Ok(_code) => {}
            Err(e) => panic!("hy2 peer never saw the reset: {e}"),
        }
        let _ = parked.join();
    }
}
