//! WireGuard — clone of `DLWWireGuardBackend`/`DLWWireguardSocket`.
//!
//! The original vendors boringtun through a C FFI (`new_tunnel` /
//! `wireguard_read` / `wireguard_write` / `wireguard_force_handshake` /
//! `tunnel_free`, plus AmneziaWG setters) and terminates TCP with a vendored
//! lwIP context (`DLWLwipContext` netif + `DLWLwipSocket` pcbs). We use the
//! same engine — `boringtun`'s `noise::Tunn`, itself already Rust — behind our
//! `TunDevice` adapter, and smoltcp's `Net` plays the lwIP role. The UDP
//! socket is the `DLWRelaySocket` equivalent: `wireguard_read` op
//! WriteToNetwork goes out on it, inbound datagrams feed `decapsulate`.
//!
//! Evidence anchors (PacketTunnel decompile):
//! - `-[DLWWireguardSocket connect]` @0x10002e1a0: `new_tunnel(priv, pub, psk,
//!   keepalive, 0, 0, 0)`; keepalive = `server.keepalive`, 0 → 30, <10 → 10;
//!   `server.password` length ≥ 0x20 is the preshared key.
//! - `-[DLWWireguardSocket doReadData:]` @0x10002eca4: op 1 WriteToNetwork →
//!   relay socket; op 4/6 → `handleIncomingIPPacketWithBytes:`; `reserved`
//!   zeroes bytes 1..4 inbound, `sendSocketBuffer` writes them outbound.
//! - `-[DLWLowSocket setupNetwork]` @0x100024320: `server.ip` addrs,
//!   `server.dns` nameservers, `server.mtu`.
//! - DNS rides inside the tunnel: `sendDNSQuery:` emits the query packet and
//!   `handleIncomingIPv4PacketWithBytes:` routes nameserver replies to
//!   `parseQueryWithBytes:`.

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::net::Net;
use crate::ssr::base64_decode;
use crate::tun::TunDevice;
use boringtun::noise::{Tunn, TunnResult};
use boringtun::x25519::{PublicKey, StaticSecret};
use smoltcp::iface::SocketHandle;
use smoltcp::socket::dns::GetQueryResultError;
use smoltcp::socket::tcp;
use smoltcp::socket::udp::UdpMetadata;
use smoltcp::wire::{IpAddress, IpEndpoint};
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::net::{IpAddr, Ipv4Addr, SocketAddr, UdpSocket};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex, MutexGuard};
use std::time::{Duration, Instant as StdInstant};

/// The wire-facing buffers; the original's `ensureTunnelBuffers` allocates
/// exactly this much (`wireguard_force_handshake(self, writeBuffer, 2048)`).
const WG_BUF: usize = 2048;

/// WireGuard's transport overhead over a bare IP packet is 80 bytes; 1420 is
/// the canonical tunnel MTU. `server.mtu` overrides when set.
const DEFAULT_MTU: usize = 1420;

/// `DLWLwipSocket`'s connect deadline: sessions dial with `withTimeout:-1.0`
/// and `connectToAddress:server:withTimeout:` clamps `supportsL3` targets up
/// to `a5 = 5.0` (0x10008339c), which arms `startConnectTimeout:` (the block
/// at 0x10000F910).
const CONNECT_TIMEOUT: Duration = Duration::from_secs(5);
const DNS_TIMEOUT: Duration = Duration::from_secs(10);

/// First ephemeral port handed to stack sockets; lwIP picks from the same
/// 49152+ range.
const EPHEMERAL_BASE: u16 = 49152;

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidInput, msg.into())
}

fn would_block() -> io::Error {
    io::Error::new(io::ErrorKind::WouldBlock, "wireguard: nothing ready")
}

/// base64 x25519 key — `new_tunnel` rejects anything that is not 32 bytes
/// with the binary's own "invalid x25519 key".
fn b64_key(s: &str) -> Result<[u8; 32], String> {
    let raw = base64_decode(s.trim()).ok_or_else(|| "invalid x25519 key".to_string())?;
    <[u8; 32]>::try_from(raw.as_slice()).map_err(|_| "invalid x25519 key".to_string())
}

/// `server.ip` — comma-separated `addr[/prefix]` list; a bare address takes
/// the natural /32 or /128, matching how the original splits on ','.
fn parse_addrs(s: &str) -> Vec<(IpAddress, u8)> {
    let mut out = Vec::new();
    for part in s.split(',') {
        let part = part.trim();
        if part.is_empty() {
            continue;
        }
        let (addr, prefix) = match part.split_once('/') {
            Some((a, p)) => (a, p.parse::<u8>().unwrap_or(0)),
            None => (part, u8::MAX),
        };
        if let Ok(v4) = addr.parse::<Ipv4Addr>() {
            out.push((
                IpAddress::Ipv4(v4.into()),
                if prefix == u8::MAX {
                    32
                } else {
                    prefix.min(32)
                },
            ));
        } else if let Ok(v6) = addr.parse::<std::net::Ipv6Addr>() {
            out.push((
                IpAddress::Ipv6(v6.into()),
                if prefix == u8::MAX {
                    128
                } else {
                    prefix.min(128)
                },
            ));
        }
    }
    out
}

/// `server.dns` — comma-separated nameserver addresses.
fn parse_dns(s: &str) -> Vec<IpAddress> {
    s.split(',')
        .filter_map(|p| p.trim().parse::<IpAddr>().ok())
        .map(IpAddress::from)
        .collect()
}

/// `server.reserved` — `0x…` parses to the 3 bytes stamped into 1..4 of every
/// WG packet; a bare 9-number list is AmneziaWG config (handled separately).
fn parse_reserved(s: &str) -> Option<[u8; 3]> {
    let s = s.trim();
    if let Some(hex) = s.strip_prefix("0x").or_else(|| s.strip_prefix("0X")) {
        let v = u32::from_str_radix(hex, 16).ok()?;
        return Some([(v >> 16) as u8, (v >> 8) as u8, v as u8]);
    }
    let nums: Vec<u64> = s
        .split(|c: char| !c.is_ascii_digit())
        .filter(|t| !t.is_empty())
        .filter_map(|t| t.parse().ok())
        .collect();
    if nums.len() == 9 {
        return None; // AmneziaWG parameter string — reserved bytes stay unset.
    }
    if nums.len() == 3 {
        return Some([nums[0] as u8, nums[1] as u8, nums[2] as u8]);
    }
    None
}

/// `-[DLWWireguardSocket connect]`: `keepalive` 0 → 30, <10 → 10.
fn conv_keepalive(v: u64) -> u16 {
    if v == 0 {
        30
    } else {
        (v.max(10)).min(u16::MAX as u64) as u16
    }
}

/// `xt_wgobfs` — the payload obfuscator `parseObfsParam` installs for
/// `obfs=xt_wgobfs` when `obfsParam` is nonempty. Wire contract from
/// `wgobfs_init_key`/`wgobfs_obfs_payload`/`wgobfs_deobfs_payload`:
///
/// - key = `obfsParam` UTF-8 bytes repeated to fill / truncated to 32B.
/// - PRF(seed16, key) = one ChaCha6 block over
///   `sigma || key || seed`, output 64B (only the head is consumed).
/// - send: seed = pkt[16..32] with seed[0]+=42 (43 for a 32B keepalive —
///   `PRF[0] > 0x32` drops ~80% of keepalives). Pad length = first
///   `PRF(seed+i)` byte in `[4, cap]` (cap = 32 if len <= 200 else 8),
///   reseeding per try. A type-1 len-148 / type-2 len-92 packet whose mac2
///   is zero gets mac2 = `PRF(seed+1)[0..16]` and `type |= 0x10`. Then
///   `padlen` PRF bytes are appended, the last pad byte is replaced by
///   `PRF[16] ^ padlen`, and `pkt[0..16] ^= PRF[0..16]`.
/// - receive: recover padlen from the last byte, reject unless it lands in
///   `[4, 32]` and `len >= padlen+32`, un-XOR the head, strip the trailer,
///   restore `type & 0xF` and zero mac2 on marked handshake packets.
#[derive(Clone)]
struct WgObfs {
    key: [u8; 32],
}

impl WgObfs {
    fn new(param: &str) -> Option<Self> {
        let b = param.as_bytes();
        if b.is_empty() {
            return None;
        }
        let mut key = [0u8; 32];
        if b.len() >= 32 {
            key.copy_from_slice(&b[..32]);
        } else {
            let mut off = 0;
            while off < 32 {
                let n = (32 - off).min(b.len());
                key[off..off + n].copy_from_slice(&b[..n]);
                off += n;
            }
        }
        Some(WgObfs { key })
    }

    /// `sub_1003A24BC` — ChaCha6 block: sigma || key || seed state,
    /// 3 double-rounds, feed-forward, serialized little-endian.
    fn prf(&self, seed: &[u8; 16]) -> [u8; 64] {
        const SIGMA: [u32; 4] = [0x6170_7865, 0x3320_646e, 0x7962_2d32, 0x6b20_6574];
        let mut st = [0u32; 16];
        st[..4].copy_from_slice(&SIGMA);
        for (i, c) in self.key.chunks_exact(4).enumerate() {
            st[4 + i] = u32::from_le_bytes(c.try_into().unwrap());
        }
        for (i, c) in seed.chunks_exact(4).enumerate() {
            st[12 + i] = u32::from_le_bytes(c.try_into().unwrap());
        }
        let init = st;
        for _ in 0..3 {
            quarter(&mut st, 0, 4, 8, 12);
            quarter(&mut st, 1, 5, 9, 13);
            quarter(&mut st, 2, 6, 10, 14);
            quarter(&mut st, 3, 7, 11, 15);
            quarter(&mut st, 0, 5, 10, 15);
            quarter(&mut st, 1, 6, 11, 12);
            quarter(&mut st, 2, 7, 8, 13);
            quarter(&mut st, 3, 4, 9, 14);
        }
        let mut out = [0u8; 64];
        for (i, w) in st.iter().enumerate() {
            out[i * 4..i * 4 + 4].copy_from_slice(&w.wrapping_add(init[i]).to_le_bytes());
        }
        out
    }

    /// `wgobfs_obfs_payload` — pad + scramble `pkt` in place.
    /// Returns false when the packet must be dropped (keepalive lottery).
    fn obfs(&self, pkt: &mut Vec<u8>) -> bool {
        if pkt.len() < 32 {
            return true;
        }
        let len = pkt.len();
        let mut seed: [u8; 16] = pkt[16..32].try_into().unwrap();
        seed[0] = seed[0].wrapping_add(42);
        let ty = pkt[0];
        if ty == 4 && len == 32 {
            seed[0] = seed[0].wrapping_add(1); // 43 total for keepalives
            if self.prf(&seed)[0] > 0x32 {
                return false;
            }
        }
        let cap = if len <= 0xC8 { 32u8 } else { 8u8 };
        let (pad, padlen) = loop {
            seed[0] = seed[0].wrapping_add(1);
            let pad = self.prf(&seed);
            if let Some(&n) = pad[..32].iter().find(|&&b| (4..=cap).contains(&b)) {
                break (pad, n);
            }
        };
        // Handshake marking: zero mac2 -> PRF-fill + type |= 0x10.
        let base = match ty {
            1 if len == 148 => Some(148usize),
            2 if len == 92 => Some(92),
            _ => None,
        };
        if let Some(base) = base {
            if pkt[base - 16..base - 12] == [0, 0, 0, 0] {
                seed[0] = seed[0].wrapping_add(1);
                let m = self.prf(&seed);
                pkt[base - 16..base].copy_from_slice(&m[..16]);
                pkt[0] |= 0x10;
            }
        }
        let n = padlen as usize;
        pkt.extend_from_slice(&pad[..n]);
        let m = self.prf(pkt[16..32].try_into().unwrap());
        pkt[len - 1 + n] = m[16] ^ padlen;
        for i in 0..16 {
            pkt[i] ^= m[i];
        }
        true
    }

    /// `wgobfs_deobfs_payload` — returns the plaintext length or None when
    /// the datagram is not a valid obfs'd WG packet.
    fn deobfs(&self, buf: &mut [u8]) -> Option<usize> {
        let len = buf.len();
        if len < 0x24 {
            return None;
        }
        let m = self.prf(buf[16..32].try_into().unwrap());
        buf[len - 1] ^= m[16];
        let padlen = buf[len - 1] as usize;
        if !(4..=32).contains(&padlen) || len < padlen + 32 {
            return None;
        }
        for i in 0..16 {
            buf[i] ^= m[i];
        }
        let ty = buf[0];
        if ty == 17 || ty == 18 {
            let base = if ty == 17 { 148usize } else { 92 };
            if len != base + padlen {
                return None;
            }
            buf[base - 16..base].fill(0);
        }
        buf[0] = ty & 0xF;
        Some(len - padlen)
    }
}

#[inline]
fn quarter(st: &mut [u32; 16], a: usize, b: usize, c: usize, d: usize) {
    st[a] = st[a].wrapping_add(st[b]);
    st[d] = (st[d] ^ st[a]).rotate_left(16);
    st[c] = st[c].wrapping_add(st[d]);
    st[b] = (st[b] ^ st[c]).rotate_left(12);
    st[a] = st[a].wrapping_add(st[b]);
    st[d] = (st[d] ^ st[a]).rotate_left(8);
    st[c] = st[c].wrapping_add(st[d]);
    st[b] = (st[b] ^ st[c]).rotate_left(7);
}

/// Canonical packet base sizes — `unk_10055FAA8` = {148, 92, 64, 32}.
const AWG_BASE: [usize; 4] = [148, 92, 64, 32];

/// `arc4random_buf` equivalent.
fn rand_bytes(n: usize) -> Vec<u8> {
    let mut v = vec![0u8; n];
    let _ = getrandom::fill(&mut v);
    v
}

/// `arc4random_uniform(n)` — unbiased `[0, n)`; `n == 0` → 0.
fn rand_below(n: u64) -> u64 {
    if n == 0 {
        return 0;
    }
    let zone = u64::MAX - u64::MAX % n;
    loop {
        let r = getrandom::u64().unwrap_or(0);
        if r < zone {
            return r % n;
        }
    }
}

/// `b2s_hash` — `Blake2s256(d1 ‖ d2)`.
fn b2s_hash(d1: &[u8], d2: &[u8]) -> [u8; 32] {
    use blake2::Digest;
    let mut h = blake2::Blake2s256::new();
    h.update(d1);
    h.update(d2);
    h.finalize().into()
}

/// `b2s_keyed_mac_16` — BLAKE2s keyed MAC truncated to 16B.
fn b2s_mac16(key: &[u8], data: &[u8]) -> [u8; 16] {
    use blake2::digest::{FixedOutput, KeyInit, Update};
    let mut m = blake2::Blake2sMac::new_from_slice(key).expect("key");
    Update::update(&mut m, data);
    m.finalize_fixed().into()
}

/// `sub_1000040C4`/`sub_10030B8A0` — ChaCha20-IETF XOR, `{counter=0 || nonce96}`,
/// key = `headerProtectionKey`, nonce = junk prefix head (12B).
fn chacha20_xor(buf: &mut [u8], key: &[u8; 32], nonce: &[u8]) {
    use chacha20::cipher::{KeyIvInit, StreamCipher};
    let mut n = [0u8; 12];
    n.copy_from_slice(&nonce[..12]);
    let mut c = chacha20::ChaCha20::new(key.into(), &n.into());
    c.apply_keystream(buf);
}

/// One tag inside an `i1`..`i5` junk-packet chain — the `DLW*Generator`
/// family created by `generatorForTag:error:`.
#[derive(Clone)]
enum JunkGen {
    /// `<b 0x..>` — literal bytes (`DLWBytesGenerator`); odd hex tail dropped.
    Bytes(Vec<u8>),
    /// `<c>` — global packet counter, big-endian u64 (`DLWPacketCounterGenerator`).
    Counter,
    /// `<t>` — Unix epoch seconds, big-endian u64 (`DLWTimestampGenerator`).
    Timestamp,
    /// `<r N>` — `N` random bytes (`DLWRandomBytesGenerator`).
    Random(u32),
    /// `<rc N>` — `N` random bytes mapped into `[a-zA-Z0-9]`.
    RandomAscii(u32),
    /// `<rd N>` — `N` random decimal digits (`DLWRandomDigitGenerator`).
    RandomDigit(u32),
}

impl JunkGen {
    /// `parseTag:` regex `([a-zA-Z]+)(?:\s+([^>]+))?>` applied per `<..>` piece,
    /// then `generatorForTag:error:` validation.
    fn parse(piece: &str) -> Result<JunkGen, String> {
        let mut end = 0usize;
        for (i, c) in piece.char_indices() {
            if c.is_ascii_alphabetic() {
                end = i + 1;
            } else {
                break;
            }
        }
        if end == 0 {
            return Err("failed to parse tag".into());
        }
        let name = &piece[..end];
        let param = piece[end..].trim();
        match name {
            "b" => {
                // `newBytesGenerator:error:` — requires 0x/0X prefix; an odd
                // trailing nibble is truncated before hex pair decoding.
                let hex = param
                    .strip_prefix("0x")
                    .or_else(|| param.strip_prefix("0X"))
                    .ok_or_else(|| format!("not correct hex: {param}"))?;
                let hex = &hex[..hex.len() & !1];
                let mut v = Vec::with_capacity(hex.len() / 2);
                for c in hex.as_bytes().chunks_exact(2) {
                    let hi = (c[0] as char).to_digit(16);
                    let lo = (c[1] as char).to_digit(16);
                    match (hi, lo) {
                        (Some(h), Some(l)) => v.push((h * 16 + l) as u8),
                        _ => return Err(format!("not correct hex: {param}")),
                    }
                }
                Ok(JunkGen::Bytes(v))
            }
            "c" if param.is_empty() => Ok(JunkGen::Counter),
            "c" => Err("counter param needs to be empty".into()),
            "t" if param.is_empty() => Ok(JunkGen::Timestamp),
            "t" => Err("timestamp param needs to be empty".into()),
            "r" | "rc" | "rd" => {
                let n: u32 = param.trim().parse().map_err(|_| "bad size".to_string())?;
                if n >= 0x3E9 {
                    return Err("size must be less than 1000".into());
                }
                Ok(match name {
                    "r" => JunkGen::Random(n),
                    "rc" => JunkGen::RandomAscii(n),
                    _ => JunkGen::RandomDigit(n),
                })
            }
            _ => Err(format!("unknown tag: {name}")),
        }
    }

    /// `generate` — append this tag's bytes; `ctr` is the shared packet counter.
    fn write(&self, out: &mut Vec<u8>, ctr: u64) {
        match self {
            JunkGen::Bytes(b) => out.extend_from_slice(b),
            JunkGen::Counter => out.extend_from_slice(&ctr.to_be_bytes()),
            JunkGen::Timestamp => {
                let t = std::time::SystemTime::now()
                    .duration_since(std::time::UNIX_EPOCH)
                    .unwrap_or_default()
                    .as_secs();
                out.extend_from_slice(&t.to_be_bytes());
            }
            JunkGen::Random(n) => out.extend_from_slice(&rand_bytes(*n as usize)),
            JunkGen::RandomAscii(n) => {
                const CHARS: &[u8; 62] =
                    b"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
                out.extend(
                    rand_bytes(*n as usize)
                        .iter()
                        .map(|b| CHARS[(*b % 62) as usize]),
                );
            }
            JunkGen::RandomDigit(n) => {
                out.extend(rand_bytes(*n as usize).iter().map(|b| (b % 10) | 0x30));
            }
        }
    }
}

/// `sub_100152C04` — `"N"` or `"N-M"` u32 range; single value -> `{N,N}`;
/// `M >= N` and both fit u32.
fn parse_range(s: &str) -> Option<(u32, u32)> {
    let s = s.trim();
    let (a, b) = match s.split_once('-') {
        Some((a, b)) => (a.trim().parse::<u64>().ok()?, b.trim().parse::<u64>().ok()?),
        None => {
            let v = s.parse::<u64>().ok()?;
            (v, v)
        }
    };
    if a > u32::MAX as u64 || b > u32::MAX as u64 || b < a {
        return None;
    }
    Some((a as u32, b as u32))
}

/// `sub_100152CF4` — trimmed lowercase `1|t|true` / `0|f|false`.
fn parse_bool(s: &str) -> Option<bool> {
    match s.trim().to_lowercase().as_str() {
        "1" | "t" | "true" => Some(true),
        "0" | "f" | "false" => Some(false),
        _ => None,
    }
}

/// `DLWAmneziaWGObfuscator` + `DLWAmneziaWGJunkManager` — the socket-layer
/// half of AmneziaWG that `sendSocketBuffer:`/`doReadData:` drive. The
/// vendored fork aliases the wire type before computing mac1, so the socket
/// only sees post-alias packets; our `Tunn` emits canonical types, so `wrap`
/// rewrites the type into the `h_i` range and recomputes mac1 itself
/// (`blake2s128(blake2s256("mac1----" || peer_pub), pkt[0..len-32])`) — the
/// same bytes the fork emits. `unwrap` reverses it for inbound traffic.
///
/// Evidence anchors:
/// - `sendSocketBuffer:` @0x10002f504: initiation -> `generatePacketWithBlock:`
///   burst (i-tag packets then `jc` random junks), then `obfsBuffer:`.
/// - `obfsBuffer:` @0x1000152e24: `s_i` junk prefix, header protection over
///   the whole packet (data: first 16B), random trailer for non-data types
///   (window = 500 for cookie, else `udpWindow`).
/// - `deobfsBuffer:` @0x1000152f7c / `deobfsHeaderProtectedBuffer:` @0x10001531b4:
///   per-type `s_i + base_i == len` (or `<` with trailers) then type in `h_i`.
/// - `initWithString:` @0x1000152034: keyspace `jc jmin jmax s1-4 h1-4 i1-5
///   header_protection_key content_padding_addition random_trailers
///   rekey_after_time rekey_timeout reject_after_time keepalive_timeout
///   max_handshake_attempts disable_cookies`; `s_i+base_i < 1700`; hp needs
///   all `s_i >= 12`; header ranges must not overlap; i-tags consecutive.
struct AwgObfs {
    jc: u16,
    jmin: u16,
    jmax: u16,
    /// `msgTypeToJunkSize` — `s1..s4` per canonical type index.
    junk: [usize; 4],
    /// `magicHeaders` — `h1..h4` `[min,max]` u32 ranges.
    headers: [(u32, u32); 4],
    /// `tagGenerators` — `i1..i5` junk packet chains (each chain = one packet).
    gens: Vec<Vec<JunkGen>>,
    /// `headerProtectionKey` — 32B when header protection is enabled.
    hp_key: Option<[u8; 32]>,
    /// `v3Config.random_trailers`.
    trailers: bool,
    /// `udpWindow` — ratchets to the largest packet size seen.
    udp_window: u64,
    /// `junkPacketCounter` (`qword_100801728`).
    counter: u64,
    /// `blake2s256("mac1----" || our_static_public)` — inbound mac1 rewrite.
    mac1_local: [u8; 32],
    /// `blake2s256("mac1----" || peer_public)` — outbound mac1 rewrite.
    mac1_peer: [u8; 32],
    /// Parsed `wireguard_amneziawg_v3_config_s` fields the vendored fork
    /// consumes internally; kept for config fidelity (boringtun's timer
    /// constants are not socket-tunable).
    #[allow(dead_code)]
    v3: serde_json::Map<String, serde_json::Value>,
}

impl Clone for AwgObfs {
    fn clone(&self) -> Self {
        AwgObfs {
            jc: self.jc,
            jmin: self.jmin,
            jmax: self.jmax,
            junk: self.junk,
            headers: self.headers,
            gens: self.gens.clone(),
            hp_key: self.hp_key,
            trailers: self.trailers,
            udp_window: self.udp_window,
            counter: self.counter,
            mac1_local: self.mac1_local,
            mac1_peer: self.mac1_peer,
            v3: self.v3.clone(),
        }
    }
}

impl AwgObfs {
    /// `settingsWithString:` + `initWithString:` — `obfsParam`/`reserved`
    /// string -> obfuscator, or `None` when the binary would return nil.
    fn new(param: &str, local_pub: &[u8; 32], peer_pub: &[u8; 32]) -> Option<AwgObfs> {
        let dict = Self::settings(param)?;
        if dict.is_empty() {
            return None;
        }
        let num = |k: &str| -> u64 {
            // `unsignedIntValue` — leading digits, tolerates junk suffix.
            match dict.get(k) {
                Some(serde_json::Value::Number(n)) => n.as_u64().unwrap_or(0),
                Some(serde_json::Value::String(s)) => s
                    .trim_start()
                    .split(|c: char| !c.is_ascii_digit())
                    .next()
                    .and_then(|t| t.parse().ok())
                    .unwrap_or(0),
                _ => 0,
            }
        };
        let str_val = |k: &str| dict.get(k).and_then(|v| v.as_str());
        let jc = num("jc") as u16;
        let jmin = num("jmin") as u16;
        let mut jmax = num("jmax") as u16;
        if jc != 0 && jmin == jmax {
            jmax += 1;
        }
        // `initWithString:` per-type loop: s_i (u16) with s_i+base_i < 1700,
        // h_i *string* range (non-string or empty -> default {i+1,i+1}).
        let mut junk = [0usize; 4];
        let mut headers = [(0u32, 0u32); 4];
        for i in 0..4 {
            junk[i] = num(&format!("s{}", i + 1)) as usize;
            if junk[i] + AWG_BASE[i] >= 1700 {
                return None;
            }
            headers[i] = match str_val(&format!("h{}", i + 1)) {
                Some(s) if !s.is_empty() => parse_range(s)?,
                _ => (i as u32 + 1, i as u32 + 1),
            };
        }
        // "headers must not overlap".
        for i in 0..3 {
            for j in i + 1..4 {
                if headers[i].0 <= headers[j].1 && headers[i].1 >= headers[j].0 {
                    return None;
                }
            }
        }
        // `header_protection_key` — 64-hex or base64->32B, nonzero, s_i >= 12.
        let mut hp_key = None;
        if let Some(k) = str_val("header_protection_key") {
            let k = k.trim();
            let raw = if k.len() == 64 {
                (0..32)
                    .map(|i| u8::from_str_radix(&k[i * 2..i * 2 + 2], 16).ok())
                    .collect::<Option<Vec<u8>>>()?
            } else {
                crate::ssr::base64_decode(k).filter(|v| v.len() == 32)?
            };
            let mut key = [0u8; 32];
            key.copy_from_slice(&raw);
            if key.iter().all(|&b| b == 0) {
                return None;
            }
            if junk.iter().any(|&s| s <= 0xB) {
                return None; // every s_i must be at least 12
            }
            hp_key = Some(key);
        }
        let mut trailers = false;
        let mut v3 = serde_json::Map::new();
        if let Some(v) = dict.get("random_trailers") {
            let s = v.as_str().map(str::to_owned).or_else(|| {
                v.as_bool()
                    .map(|b| if b { "true" } else { "false" }.to_string())
            })?;
            trailers = parse_bool(&s)?;
            v3.insert("random_trailers".into(), trailers.into());
        }
        for k in [
            "rekey_after_time",
            "rekey_timeout",
            "reject_after_time",
            "keepalive_timeout",
            "max_handshake_attempts",
            "content_padding_addition",
        ] {
            if let Some(v) = dict.get(k) {
                let ok = match v {
                    serde_json::Value::String(s) => parse_range(s),
                    serde_json::Value::Number(n) => n.as_u64().map(|x| (x as u32, x as u32)),
                    _ => None,
                };
                let _ = ok?;
                v3.insert(k.into(), v.clone());
            }
        }
        if let Some(v) = dict.get("disable_cookies") {
            let b = match v {
                serde_json::Value::String(s) => parse_bool(s)?,
                serde_json::Value::Bool(b) => *b,
                _ => return None,
            };
            v3.insert("disable_cookies".into(), b.into());
        }
        // i1..i5 — `parsePacketGeneratorWithName:input:error:`; must be
        // consecutive starting at i1.
        let mut gens: Vec<Vec<JunkGen>> = Vec::new();
        for i in 1..=5usize {
            match str_val(&format!("i{i}")) {
                Some(spec) if !spec.is_empty() => {
                    // present slot k must be the (k-1)th generator —
                    // "junk packet index should be consecutive"
                    if gens.len() != i - 1 {
                        return None;
                    }
                    gens.push(Self::parse_chain(spec).ok()?);
                }
                _ => {} // missing/empty slot — keep scanning
            }
        }
        Some(AwgObfs {
            jc,
            jmin,
            jmax,
            junk,
            headers,
            gens,
            hp_key,
            trailers,
            udp_window: 500,
            counter: 0,
            mac1_local: b2s_hash(b"mac1----", local_pub),
            mac1_peer: b2s_hash(b"mac1----", peer_pub),
            v3,
        })
    }

    /// `settingsWithString:` — `{` -> JSON dict; else comma-split 9 fields
    /// `[jc, jmin, jmax, s1, s2, h1, h2, h3, h4]` when the string starts with
    /// a digit or `,`.
    fn settings(param: &str) -> Option<serde_json::Map<String, serde_json::Value>> {
        let s = param.trim();
        if s.starts_with('{') {
            return match serde_json::from_str::<serde_json::Value>(s).ok()? {
                serde_json::Value::Object(m) => Some(m),
                _ => None,
            };
        }
        let parts: Vec<&str> = s.split(',').collect();
        if parts.len() == 9 && (s.as_bytes()[0].is_ascii_digit() || s.starts_with(',')) {
            const KEYS: [&str; 9] = ["jc", "jmin", "jmax", "s1", "s2", "h1", "h2", "h3", "h4"];
            let mut m = serde_json::Map::new();
            for (k, v) in KEYS.iter().zip(parts.iter()) {
                m.insert((*k).into(), serde_json::Value::String((*v).to_string()));
            }
            return Some(m);
        }
        None
    }

    /// `parsePacketGeneratorWithName:` — `<tag>..<tag>` chain -> one generator.
    fn parse_chain(spec: &str) -> Result<Vec<JunkGen>, String> {
        let pieces: Vec<&str> = spec.split('<').collect();
        if pieces.len() <= 1 {
            return Err(format!("empty input: {spec}"));
        }
        let mut gens = Vec::new();
        let mut seen_c = false;
        let mut seen_t = false;
        for piece in pieces.iter().skip(1) {
            if piece.is_empty() {
                return Err("empty tag in input".into());
            }
            let gt: Vec<&str> = piece.splitn(2, '>').collect();
            if gt.len() != 2 {
                return Err(format!("ill formatted input: {piece}"));
            }
            let g = JunkGen::parse(gt[0])?;
            match g {
                JunkGen::Counter if !seen_c => seen_c = true,
                JunkGen::Counter => return Err("tag c needs to be unique".into()),
                JunkGen::Timestamp if !seen_t => seen_t = true,
                JunkGen::Timestamp => return Err("tag t needs to be unique".into()),
                _ => {}
            }
            gens.push(g);
        }
        Ok(gens)
    }

    /// `generatePacketWithBlock:` — the pre-initiation burst: i-tag packets
    /// in order (each bumps the packet counter), then `jc` random junks.
    fn junk_burst(&mut self, out: &mut Vec<Vec<u8>>) {
        for chain in &self.gens {
            let mut p = Vec::new();
            for g in chain {
                g.write(&mut p, self.counter);
            }
            self.counter += 1;
            out.push(p);
        }
        self.counter += self.jc as u64;
        for _ in 0..self.jc {
            let n = rand_below((self.jmax - self.jmin) as u64) as usize + self.jmin as usize;
            out.push(rand_bytes(n));
        }
    }

    /// Alias a canonical type index to a random value inside its `h_i` range.
    fn alias(&self, idx: usize) -> u32 {
        let (lo, hi) = self.headers[idx];
        (lo as u64 + rand_below(hi as u64 - lo as u64 + 1)) as u32
    }

    /// Rewrite mac1 over the packet (type already aliased) — what the
    /// vendored fork does before emitting.
    fn fix_mac1(pkt: &mut [u8], key: &[u8; 32]) {
        let n = pkt.len();
        let mac = b2s_mac16(key, &pkt[..n - 32]);
        pkt[n - 32..n - 16].copy_from_slice(&mac);
    }

    /// `sendSocketBuffer:` AWG half — junk burst on initiation, then
    /// `obfsBuffer:` junk prefix + header protection + trailer.
    /// Returns the datagrams to send (empty when the packet must drop).
    fn wrap(&mut self, pkt: &[u8]) -> Vec<Vec<u8>> {
        let mut out = Vec::new();
        if pkt.len() == 148 && pkt[..4] == [1, 0, 0, 0] {
            self.junk_burst(&mut out);
        }
        if pkt.len() < 4 {
            if self.hp_key.is_some() {
                return out; // idx<0 && hp -> -1 -> drop
            }
            out.push(pkt.to_vec());
            return out;
        }
        let ty = u32::from_le_bytes(pkt[..4].try_into().unwrap());
        // Our engine emits canonical types; the binary's fork emits the
        // alias — `messageIndexWithMessageType` sees post-alias, we see
        // pre-alias. Same index either way (ranges may not overlap 1..4 is
        // validated only among configured h_i; canonical types still resolve).
        let idx = match ty {
            1..=4 => (ty - 1) as usize,
            _ => usize::MAX,
        };
        if idx == usize::MAX {
            if self.hp_key.is_none() {
                out.push(pkt.to_vec());
            }
            return out;
        }
        let s = self.junk[idx];
        if s + pkt.len() >= 2048 {
            return out; // capacity guard — binary returns -1 -> drop
        }
        let mut wire = vec![0u8; s + pkt.len()];
        wire[..s].copy_from_slice(&rand_bytes(s));
        let mut p = pkt.to_vec();
        p[..4].copy_from_slice(&self.alias(idx).to_le_bytes());
        if idx <= 1 {
            Self::fix_mac1(&mut p, &self.mac1_peer);
        }
        wire[s..s + p.len()].copy_from_slice(&p);
        let mut total = s + p.len();
        if idx == 3 {
            self.bump_window(total as u64);
        }
        if let Some(key) = &self.hp_key {
            let cover = if idx == 3 { 16 } else { pkt.len() };
            if cover > pkt.len() {
                return out;
            }
            let nonce: Vec<u8> = wire[..12].to_vec();
            chacha20_xor(&mut wire[s..s + cover], key, &nonce);
        }
        if idx != 3 && self.trailers {
            let window = if idx == 2 { 500 } else { self.udp_window };
            if window > total as u64 {
                let t = rand_below(window - total as u64) as usize;
                if total + t > 2048 {
                    return out; // binary: trailer won't fit -> -1 -> drop
                }
                wire.extend_from_slice(&rand_bytes(t));
                total += t;
            }
        }
        wire.truncate(total);
        out.push(wire);
        out
    }

    /// `deobfsBuffer:` — strip junk, restore the canonical type, recompute
    /// mac1. `None` -> drop the datagram. Returns `(packet, idx)`.
    fn unwrap(&mut self, wire: &[u8]) -> Option<(Vec<u8>, usize)> {
        if let Some(key) = self.hp_key {
            return self.unwrap_hp(wire, &key);
        }
        for i in 0..4 {
            let s = self.junk[i];
            if s + 4 > wire.len() {
                continue;
            }
            let ok_len = if i == 3 {
                s + 32 <= wire.len()
            } else {
                s + AWG_BASE[i] == wire.len() || (self.trailers && s + AWG_BASE[i] < wire.len())
            };
            if !ok_len {
                continue;
            }
            let ty = u32::from_le_bytes(wire[s..s + 4].try_into().unwrap());
            if ty < self.headers[i].0 || ty > self.headers[i].1 {
                continue;
            }
            let plen = if i == 3 { wire.len() - s } else { AWG_BASE[i] };
            let mut p = wire[s..s + plen].to_vec();
            self.restore(&mut p, i);
            return Some((p, i));
        }
        None
    }

    /// `deobfsHeaderProtectedBuffer:` — same probe but the candidate type
    /// u32 is ChaCha20-masked (nonce = wire[0..12], counter 0).
    fn unwrap_hp(&self, wire: &[u8], key: &[u8; 32]) -> Option<(Vec<u8>, usize)> {
        if wire.len() < 12 {
            return None;
        }
        let nonce = &wire[..12];
        // `sub_1000040C4(&v19,&v19)` over zeros -> keystream[0..4], the mask
        // the 4-byte type probe XORs away.
        let mut ks = [0u8; 4];
        {
            use chacha20::cipher::{KeyIvInit, StreamCipher};
            let mut n = [0u8; 12];
            n.copy_from_slice(nonce);
            let mut stream = chacha20::ChaCha20::new(key.into(), &n.into());
            stream.apply_keystream(&mut ks);
        }
        for i in 0..4 {
            let s = self.junk[i];
            if s + 4 > wire.len() {
                continue;
            }
            let expect = s + AWG_BASE[i];
            let ok_len = if i == 3 {
                expect <= wire.len()
            } else {
                expect == wire.len() || (self.trailers && expect < wire.len())
            };
            if !ok_len {
                continue;
            }
            let enc_ty = u32::from_le_bytes(wire[s..s + 4].try_into().unwrap());
            let ty = enc_ty ^ u32::from_le_bytes(ks);
            if ty < self.headers[i].0 || ty > self.headers[i].1 {
                continue;
            }
            let plen = if i == 3 { wire.len() - s } else { AWG_BASE[i] };
            let cover = if i == 3 { 16 } else { AWG_BASE[i] };
            if cover > plen {
                return None;
            }
            let mut p = wire[s..s + plen].to_vec();
            chacha20_xor(&mut p[..cover], key, nonce);
            self.restore(&mut p, i);
            return Some((p, i));
        }
        None
    }

    /// Restore the canonical wire type and rewrite mac1 (idx 0/1 only) so
    /// the stock engine accepts the packet.
    fn restore(&self, p: &mut [u8], idx: usize) {
        p[..4].copy_from_slice(&(idx as u32 + 1).to_le_bytes());
        if idx <= 1 {
            Self::fix_mac1(p, &self.mac1_local);
        }
    }

    /// `updateUDPWindowWithPacketSize:` — ratcheting max.
    fn bump_window(&mut self, n: u64) {
        let n = n.min(u32::MAX as u64 - 1);
        if self.udp_window < n {
            self.udp_window = n;
        }
    }
}

struct Cfg {
    endpoint_host: String,
    endpoint_port: u16,
    /// `finalHost:finalPort` — fresh port pick per session bring-up.
    endpoint_dial: super::DialAddr,
    static_private: [u8; 32],
    peer_public: [u8; 32],
    psk: Option<[u8; 32]>,
    keepalive: u16,
    mtu: usize,
    addrs: Vec<(IpAddress, u8)>,
    dns: Vec<IpAddress>,
    reserved: Option<[u8; 3]>,
    wgobfs: Option<WgObfs>,
    awg: Option<AwgObfs>,
}

/// The UDP-bearing half of the tunnel — `DLWRelaySocket` + the boringtun
/// engine, presented as a `TunDevice` so smoltcp drives it like a link.
struct WgDevice {
    sock: UdpSocket,
    tunn: Tunn,
    reserved: Option<[u8; 3]>,
    wgobfs: Option<WgObfs>,
    awg: Option<AwgObfs>,
    /// Nameservers reachable through the tunnel (`server.dns`).
    dns_servers: Vec<IpAddress>,
    /// Decrypted IP packets waiting for the stack to take them.
    rxq: VecDeque<Vec<u8>>,
    /// UDP socket became unusable (ICMP error, close) — fail fast.
    /// `closeWithReason:`'s string once the session is dead.
    dead: Option<&'static str>,
}

impl WgDevice {
    fn new(cfg: &Cfg) -> io::Result<Self> {
        // `GCDAsyncUdpSocket getAddress:fromAddresses:` — first IPv4 when
        // both families resolved, else the first IPv6; no family race.
        let endpoint =
            crate::dns_tunnel::resolve_udp_dial(cfg.endpoint_dial.host(), cfg.endpoint_dial.port())
                .map_err(|_| invalid("wireguard: endpoint resolves to nothing"))?;
        let bind: SocketAddr = if endpoint.is_ipv4() {
            "0.0.0.0:0".parse().unwrap()
        } else {
            "[::]:0".parse().unwrap()
        };
        let sock = UdpSocket::bind(bind)?;
        sock.connect(endpoint)?;
        crate::poller::udp_no_connreset(&sock);
        sock.set_nonblocking(true)?;

        let tunn = Tunn::new(
            StaticSecret::from(cfg.static_private),
            PublicKey::from(cfg.peer_public),
            cfg.psk,
            Some(cfg.keepalive),
            0,
            None,
        );
        let mut dev = WgDevice {
            sock,
            tunn,
            reserved: cfg.reserved,
            wgobfs: cfg.wgobfs.clone(),
            awg: cfg.awg.clone(),
            dns_servers: cfg.dns.clone(),
            rxq: VecDeque::new(),
            dead: None,
        };
        // `sendHandshakePacket` → `wireguard_force_handshake`: the tunnel
        // always opens with an initiation instead of waiting for first data.
        // A send failure here is the binary's "wireguard handshake error".
        dev.force_handshake()
            .map_err(|_| invalid("wireguard handshake error"))?;
        Ok(dev)
    }

    /// Push one WG packet onto the wire — `sendSocketBuffer:` order: the
    /// AWG branch replaces reserved/wgobfs entirely (`if (self->awg)…else`);
    /// otherwise `reserved` stamp into bytes 1..4, then the `wgobfs`
    /// pad/scramble (which may elect to drop a keepalive), then the UDP send.
    /// Failures are the binary's `closeWithReason:` strings verbatim.
    fn wire_send(&mut self, pkt: &[u8]) -> io::Result<()> {
        // `a4 >= 0x801` → "send output oversized".
        if pkt.len() > 0x800 {
            self.dead = Some("send output oversized");
            return Err(invalid("send output oversized"));
        }
        if let Some(awg) = &mut self.awg {
            let ds = awg.wrap(pkt);
            // `obfsBuffer:` returning negative (capacity guard or bad type)
            // is "obfs output oversized" — a close, not a drop.
            if ds.is_empty() {
                self.dead = Some("obfs output oversized");
                return Err(invalid("obfs output oversized"));
            }
            for d in ds {
                if self.sock.send(&d).is_err() {
                    self.dead = Some("write error");
                    return Err(invalid("write error"));
                }
            }
            return Ok(());
        }
        if self.reserved.is_none() && self.wgobfs.is_none() {
            if self.sock.send(pkt).is_err() {
                self.dead = Some("write error");
                return Err(invalid("write error"));
            }
            return Ok(());
        }
        let mut buf = pkt.to_vec();
        if let Some(r) = self.reserved {
            if buf.len() >= 4 {
                buf[1] = r[0];
                buf[2] = r[1];
                buf[3] = r[2];
            }
        }
        if let Some(w) = &self.wgobfs {
            if !w.obfs(&mut buf) {
                return Ok(()); // keepalive lottery loss — silently dropped
            }
        }
        // Post-obfs the binary caps at 0x821: over → "obfs output oversized".
        if buf.len() >= 0x821 {
            self.dead = Some("obfs output oversized");
            return Err(invalid("obfs output oversized"));
        }
        if self.sock.send(&buf).is_err() {
            self.dead = Some("write error");
            return Err(invalid("write error"));
        }
        Ok(())
    }

    /// `sendHandshakePacket` — emit an initiation even with nothing queued.
    fn force_handshake(&mut self) -> io::Result<()> {
        let mut out = [0u8; WG_BUF];
        if let TunnResult::WriteToNetwork(pkt) =
            self.tunn.format_handshake_initiation(&mut out, false)
        {
            let n = pkt.len();
            self.wire_send(&out[..n])?;
        }
        Ok(())
    }

    /// Fold one `TunnResult` into the wire/queue sides. Returns true when the
    /// engine produced output and may have more.
    fn handle_result(&mut self, res: TunnResult<'_>) -> io::Result<bool> {
        match res {
            TunnResult::Done | TunnResult::Err(_) => Ok(false),
            TunnResult::WriteToNetwork(pkt) => {
                self.wire_send(pkt)?;
                Ok(true)
            }
            TunnResult::WriteToTunnelV4(pkt, _) | TunnResult::WriteToTunnelV6(pkt, _) => {
                self.rxq.push_back(pkt.to_vec());
                Ok(true)
            }
        }
    }

    /// Run the engine: queued-packet drain then the timer pass — this is the
    /// binary's `tickTimer`/`sendTickPacket` folded into the poll path. A
    /// timer-pass failure is its "tick error".
    fn pump(&mut self) -> io::Result<()> {
        let mut out = [0u8; WG_BUF];
        loop {
            // decapsulate with an empty datagram drains boringtun's internal
            // queue (packets that waited on the handshake completing).
            let res = self.tunn.decapsulate(None, &[], &mut out);
            if !self.handle_result(res)? {
                break;
            }
        }
        let res = self.tunn.update_timers(&mut out);
        // `sendTickPacket`: the tick itself failing → "tick error"; its
        // output still travels `sendSocketBuffer:` so write/oversize keeps
        // those reasons.
        if let TunnResult::Err(_) = res {
            self.dead = Some("tick error");
            return Err(invalid("tick error"));
        }
        self.handle_result(res)?;
        Ok(())
    }

    /// The descriptor a poll loop waits on — the relay socket.
    fn sock_socket(&self) -> crate::poller::Socket {
        crate::poller::socket(&self.sock)
    }
}

impl TunDevice for WgDevice {
    fn name(&self) -> &str {
        "wg0"
    }

    fn recv(&mut self) -> io::Result<&[u8]> {
        Err(would_block())
    }

    fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
        if let Some(r) = self.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, r));
        }
        let mut inb = [0u8; WG_BUF];
        let mut out = [0u8; WG_BUF];
        loop {
            if let Some(p) = self.rxq.pop_front() {
                let n = p.len().min(dst.len());
                dst[..n].copy_from_slice(&p[..n]);
                return Ok(n);
            }
            // Timers + the queued-packet drain.
            self.pump()?;
            if let Some(p) = self.rxq.pop_front() {
                let n = p.len().min(dst.len());
                dst[..n].copy_from_slice(&p[..n]);
                return Ok(n);
            }
            match self.sock.recv(&mut inb) {
                // `relaySocketDidClose` → `closeWithReason:@"receive eof"`.
                Ok(0) => {
                    self.dead = Some("receive eof");
                    return Ok(0);
                }
                Ok(n) => {
                    // `doReadData:` — AWG `deobfsBuffer:` replaces the whole
                    // reserved/wgobfs path; otherwise wgobfs de-scrambles
                    // first, then the `reserved` bytes are zeroed before the
                    // engine sees it.
                    if self.awg.is_some() {
                        let (pkt, idx) = match self.awg.as_mut().unwrap().unwrap(&inb[..n]) {
                            Some(t) => t,
                            None => continue, // junk packet or unknown type — drop
                        };
                        let res = self.tunn.decapsulate(None, &pkt, &mut out);
                        // `updateUDPWindowWithAuthenticatedPacketSize:` — the
                        // window ratchets only on packets that decrypt.
                        let produced = matches!(
                            res,
                            TunnResult::WriteToTunnelV4(..) | TunnResult::WriteToTunnelV6(..)
                        );
                        self.handle_result(res)?;
                        if produced && idx == 3 {
                            self.awg.as_mut().unwrap().bump_window(n as u64);
                        }
                        continue;
                    }
                    let n = match &self.wgobfs {
                        Some(w) => match w.deobfs(&mut inb[..n]) {
                            Some(n) => n,
                            None => continue, // invalid obfs packet — drop
                        },
                        None => n,
                    };
                    if self.reserved.is_some() && n >= 5 {
                        inb[1] = 0;
                        inb[2] = 0;
                        inb[3] = 0;
                    }
                    let res = self.tunn.decapsulate(None, &inb[..n], &mut out);
                    self.handle_result(res)?;
                    // A handshake answer can unblock the queue — loop to the
                    // pump/drain head so a decrypted packet is returned now.
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(0),
                Err(e) => {
                    // Relay socket failure → `relaySocketDidClose` →
                    // `closeWithReason:@"receive eof"`.
                    self.dead = Some("receive eof");
                    return Err(e);
                }
            }
        }
    }

    fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
        if let Some(r) = self.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, r));
        }
        let mut out = [0u8; WG_BUF];
        // No session yet: boringtun queues the packet internally and the
        // result is the handshake initiation — `send` still has to ship it.
        if let TunnResult::WriteToNetwork(p) = self.tunn.encapsulate(pkt, &mut out) {
            self.wire_send(p)?;
        }
        Ok(())
    }

    fn set_nonblocking(&mut self, _on: bool) -> io::Result<()> {
        Ok(())
    }
}

/// One live tunnel: the stack over `WgDevice`, plus bookkeeping the flows
/// share (ephemeral port cursor, resolver socket lifecycle).
struct Inner {
    net: Net<WgDevice>,
    next_port: u16,
}

impl Inner {
    fn alloc_port(&mut self) -> u16 {
        let p = self.next_port;
        self.next_port = if self.next_port == u16::MAX {
            EPHEMERAL_BASE
        } else {
            self.next_port + 1
        };
        p
    }

    /// `handleIncomingIPPacket…` + `sendRawPacket:` in one pass — pump the
    /// engine and the stack until both go quiet.
    fn pump(&mut self) -> io::Result<()> {
        self.net.dev_mut().pump()?;
        while self.net.poll() {}
        Ok(())
    }

    /// `lookup:` → in-tunnel DNS. The binary pushes the query as an IP packet
    /// into the tunnel and parses nameserver replies on the read path; the
    /// smoltcp dns socket is the same shape.
    fn resolve(&mut self, host: &str) -> io::Result<IpAddr> {
        if let Ok(ip) = host.parse::<IpAddr>() {
            return Ok(ip);
        }
        let servers = self.net.dev_mut().dns_servers.clone();
        if servers.is_empty() {
            return Err(invalid(format!(
                "wireguard: {host} needs resolution but the server declares no dns"
            )));
        }
        let sh = self.net.dns_open(&servers);
        let qh = self
            .net
            .dns_query(sh, host)
            .map_err(|_| invalid(format!("wireguard: dns query rejected for {host}")))?;
        let deadline = StdInstant::now() + DNS_TIMEOUT;
        let out = loop {
            self.pump()?;
            match self.net.dns(sh).get_query_result(qh) {
                Ok(addrs) => break addrs.first().map(|a| (*a).into()),
                Err(GetQueryResultError::Pending) => {
                    if StdInstant::now() >= deadline {
                        break None;
                    }
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(_) => break None,
            }
        };
        self.net.remove(sh);
        out.ok_or_else(|| invalid(format!("wireguard: dns failed for {host}")))
    }
}

/// The per-backend tunnel shared by every flow — the binary keeps one
/// `DLWWireguardSocket` per server and opens lwip pcbs on it per flow.
pub struct WireGuardBackend {
    cfg: Cfg,
    inner: Mutex<Option<Arc<Mutex<Inner>>>>,
}

impl WireGuardBackend {
    fn session(&self) -> io::Result<Arc<Mutex<Inner>>> {
        let mut slot = self.inner.lock().expect("wireguard session slot");
        if let Some(inner) = slot.as_ref() {
            if inner
                .lock()
                .expect("wireguard inner")
                .net
                .dev_mut()
                .dead
                .is_none()
            {
                return Ok(inner.clone());
            }
            // Dead transport — rebuild the tunnel like `connect` does after
            // `closeWithReason:`.
            *slot = None;
        }
        let dev = WgDevice::new(&self.cfg)?;
        let net = Net::with_addrs(dev, &self.cfg.addrs, self.cfg.mtu);
        let inner = Arc::new(Mutex::new(Inner {
            net,
            next_port: EPHEMERAL_BASE,
        }));
        *slot = Some(inner.clone());
        Ok(inner)
    }

    fn wait_connected(inner: &Arc<Mutex<Inner>>, handle: SocketHandle) -> io::Result<()> {
        let deadline = StdInstant::now() + CONNECT_TIMEOUT;
        loop {
            {
                let mut g = inner.lock().expect("wireguard inner");
                g.pump()?;
                let s = g.net.tcp(handle);
                match s.state() {
                    tcp::State::Established => return Ok(()),
                    tcp::State::Closed | tcp::State::CloseWait => {
                        return Err(io::Error::new(
                            io::ErrorKind::ConnectionRefused,
                            "wireguard: flow refused",
                        ))
                    }
                    _ => {}
                }
                if let Some(r) = g.net.dev_mut().dead {
                    return Err(io::Error::new(io::ErrorKind::BrokenPipe, r));
                }
            }
            if StdInstant::now() >= deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "wireguard: connect timed out",
                ));
            }
            std::thread::sleep(Duration::from_millis(3));
        }
    }
}

impl Backend for WireGuardBackend {
    fn name(&self) -> &str {
        "WireGuard"
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// TCP: one lwip pcb per flow — `connectToHost:onPort:` resolves through
    /// the tunnel's own nameservers, then SYNs from a stack-owned source.
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid(format!("wireguard: bad target {target:?}")))?;
        let port: u16 = port.parse().map_err(|_| invalid("wireguard: bad port"))?;
        let inner = self.session()?;
        let (handle, dst) = {
            let mut g = inner.lock().expect("wireguard inner");
            let ip = g.resolve(host)?;
            let local = g.alloc_port();
            let dst = SocketAddr::new(ip, port);
            let handle = g.net.connect(local, dst);
            (handle, dst)
        };
        Self::wait_connected(&inner, handle)?;
        Ok(Box::new(WgStream {
            inner,
            handle,
            dst,
            wants_write: AtomicBool::new(false),
        }))
    }

    /// UDP: a bound udp pcb per association — the original keys flows by
    /// 5-tuple hash in `smap`; a dedicated socket per destination is the same
    /// shape.
    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let inner = self.session()?;
        let (handle, dst) = {
            let mut g = inner.lock().expect("wireguard inner");
            let ip = g.resolve(host)?;
            let local = g.alloc_port();
            let handle = g.net.udp_bind(local);
            (handle, IpEndpoint::new(IpAddress::from(ip), port))
        };
        // Flush the handshake so the first datagram does not wait behind it.
        inner.lock().expect("wireguard inner").pump()?;
        Ok(Box::new(WgUdp { inner, handle, dst }))
    }
}

/// A TCP flow — `DLWLwipSocket`'s pcb-backed read/write contract.
struct WgStream {
    inner: Arc<Mutex<Inner>>,
    handle: SocketHandle,
    dst: SocketAddr,
    wants_write: AtomicBool,
}

impl WgStream {
    fn inner(&self) -> MutexGuard<'_, Inner> {
        self.inner.lock().expect("wireguard inner")
    }
}

impl Read for WgStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner();
        g.pump()?;
        let s = g.net.tcp(self.handle);
        if !s.may_recv() {
            // Remote FIN fully consumed → clean EOF, like `lwipTcpDidClose`.
            return Ok(0);
        }
        match s.recv_slice(buf) {
            Ok(0) => Err(would_block()),
            Ok(n) => Ok(n),
            Err(_) if !s.is_open() => Ok(0),
            Err(_) => Err(would_block()),
        }
    }
}

impl Write for WgStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut g = self.inner();
        g.pump()?;
        let s = g.net.tcp(self.handle);
        if !s.may_send() {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "wireguard: flow closed",
            ));
        }
        let n = s.send_slice(buf).unwrap_or(0);
        if n < buf.len() {
            self.wants_write.store(true, Ordering::Relaxed);
        } else {
            self.wants_write.store(false, Ordering::Relaxed);
        }
        if n == 0 && !buf.is_empty() {
            return Err(would_block());
        }
        g.pump()?;
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut g = self.inner();
        g.pump()
    }
}

impl Stream for WgStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(invalid("wireguard: streams cannot be duplicated"))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut g = self.inner();
        g.net.tcp(self.handle).close();
        g.pump()
    }

    fn set_nonblocking(&self, _on: bool) -> io::Result<()> {
        Ok(())
    }

    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        let mut g = self.inner();
        Some(g.net.dev_mut().sock_socket())
    }

    fn wants_write(&self) -> bool {
        self.wants_write.load(Ordering::Relaxed)
    }
}

impl Drop for WgStream {
    fn drop(&mut self) {
        let mut g = self.inner();
        g.net.tcp(self.handle).abort();
        g.net.remove(self.handle);
        let _ = g.pump();
    }
}

/// A UDP association — one bound udp socket per destination, payload in and
/// out through the tunnel.
struct WgUdp {
    inner: Arc<Mutex<Inner>>,
    handle: SocketHandle,
    dst: IpEndpoint,
}

impl Datagrams for WgUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut g = self.inner.lock().expect("wireguard inner");
        g.pump()?;
        let s = g.net.udp(self.handle);
        s.send_slice(data, UdpMetadata::from(self.dst))
            .map_err(|_| invalid("wireguard: udp send rejected"))?;
        g.pump()
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner.lock().expect("wireguard inner");
        g.pump()?;
        let s = g.net.udp(self.handle);
        loop {
            match s.recv_slice(buf) {
                Ok((n, meta)) => {
                    // The binary keys flows by 5-tuple; an off-destination
                    // datagram landing on our port is not ours.
                    if meta.endpoint.addr == self.dst.addr && meta.endpoint.port == self.dst.port {
                        return Ok(n);
                    }
                }
                Err(_) => return Err(would_block()),
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        let mut g = self.inner.lock().expect("wireguard inner");
        Some(g.net.dev_mut().sock_socket())
    }
}

impl Drop for WgUdp {
    fn drop(&mut self) {
        let mut g = self.inner.lock().expect("wireguard inner");
        g.net.remove(self.handle);
        let _ = g.pump();
    }
}

/// `DLWWireGuardBackend`'s registry builder.
pub fn new(s: &Server) -> Result<Box<dyn Backend>, String> {
    let static_private = b64_key(&s.private_key)?;
    let peer_public = b64_key(&s.public_key)?;
    // `password` is the preshared key when long enough — the binary gates on
    // length ≥ 0x20, not on presence.
    let psk = if s.password.len() >= 0x20 {
        Some(b64_key(&s.password)?)
    } else {
        None
    };
    let addrs = parse_addrs(&s.ip);
    if addrs.is_empty() {
        return Err("wireguard: server.ip declares no tunnel address".into());
    }
    // `parseObfsParam`/`parseReserved` — `obfs=amneziawg` reads `obfsParam`
    // (JSON or 9-field); a 9-number `reserved` reaches the same parser.
    let local_pub = *PublicKey::from(&StaticSecret::from(static_private)).as_bytes();
    // init order: `parseObfsParam` first, then `parseReserved` — a 9-number
    // `reserved` string overwrites the obfsParam obfuscator (possibly nil).
    let awg = if s
        .reserved
        .split(|c: char| !c.is_ascii_digit())
        .filter(|t| !t.is_empty())
        .count()
        == 9
    {
        AwgObfs::new(&s.reserved, &local_pub, &peer_public)
    } else if s.obfs == "amneziawg" {
        AwgObfs::new(&s.obfs_param, &local_pub, &peer_public)
    } else {
        None
    };
    Ok(Box::new(WireGuardBackend {
        cfg: Cfg {
            endpoint_host: s.host.clone(),
            endpoint_port: s.port,
            endpoint_dial: s.dial_addr(),
            static_private,
            peer_public,
            psk,
            keepalive: conv_keepalive(s.keepalive),
            mtu: if s.mtu == 0 {
                DEFAULT_MTU
            } else {
                s.mtu as usize
            },
            addrs,
            dns: parse_dns(&s.dns),
            reserved: parse_reserved(&s.reserved),
            // `parseObfsParam` — `obfs=xt_wgobfs` + nonempty `obfsParam`.
            wgobfs: if s.obfs == "xt_wgobfs" {
                WgObfs::new(&s.obfs_param)
            } else {
                None
            },
            awg,
        },
        inner: Mutex::new(None),
    }))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::{Registry, Server};
    use crate::ssr::base64_encode;

    /// A fixed test pair — any 32 bytes are a legal x25519 scalar.
    fn keypair(seed: u8) -> (String, String) {
        let priv_raw = [seed; 32];
        let priv_ = StaticSecret::from(priv_raw);
        let pub_ = PublicKey::from(&priv_);
        (base64_encode(&priv_raw), base64_encode(pub_.as_bytes()))
    }

    #[test]
    fn b64_key_accepts_a_32_byte_x25519_key() {
        let (priv_b64, _) = keypair(7);
        assert!(b64_key(&priv_b64).is_ok());
        assert!(b64_key("aGk=").is_err(), "short key is refused");
        assert!(b64_key("!!!").is_err(), "garbage is refused");
    }

    #[test]
    fn addrs_parse_v4_v6_bare_and_cidr() {
        let a = parse_addrs("10.0.0.2/32,fd00::2,192.168.1.5");
        assert_eq!(a.len(), 3);
        assert!(matches!(a[0].0, IpAddress::Ipv4(_)) && a[0].1 == 32);
        assert!(matches!(a[1].0, IpAddress::Ipv6(_)) && a[1].1 == 128);
        assert!(matches!(a[2].0, IpAddress::Ipv4(_)) && a[2].1 == 32);
        assert!(parse_addrs("").is_empty());
    }

    #[test]
    fn reserved_parses_hex_and_three_byte_forms() {
        assert_eq!(parse_reserved("0xA1B2C3"), Some([0xA1, 0xB2, 0xC3]));
        assert_eq!(parse_reserved("1, 2, 3"), Some([1, 2, 3]));
        // 9 numbers is the AmneziaWG parameter string, not reserved bytes.
        assert_eq!(parse_reserved("1 2 3 4 5 6 7 8 9"), None);
        assert_eq!(parse_reserved(""), None);
    }

    #[test]
    fn keepalive_clamps_like_the_binary() {
        // `connect`: 0 → 30, <10 → 10, else the value.
        assert_eq!(conv_keepalive(0), 30);
        assert_eq!(conv_keepalive(5), 10);
        assert_eq!(conv_keepalive(25), 25);
    }

    #[test]
    fn registry_builds_wireguard() {
        let (priv_b64, pub_b64) = keypair(3);
        let (_, peer_pub) = keypair(9);
        let r = Registry::builtin();
        let s = Server {
            kind: "WireGuard".into(),
            host: "127.0.0.1".into(),
            port: 15120,
            private_key: priv_b64,
            public_key: peer_pub,
            ip: "10.99.0.2/32".into(),
            ..Default::default()
        };
        assert!(r.build(&s).is_ok(), "a complete description builds");
        let mut bad = s.clone();
        bad.private_key = String::new();
        assert!(r.build(&bad).is_err(), "a missing key is refused up front");
        let _ = pub_b64;
    }

    /// The reserved-byte stamp the original writes into bytes 1..3 of every
    /// outgoing WG packet — verified on the wire against a loopback socket.
    #[test]
    fn reserved_bytes_are_stamped_on_the_wire() {
        let (priv_b64, _) = keypair(1);
        let (_, pub_b64) = keypair(2);
        let s = Server {
            kind: "WireGuard".into(),
            host: "127.0.0.1".into(),
            port: 0,
            private_key: priv_b64,
            public_key: pub_b64,
            ip: "10.99.0.2/32".into(),
            reserved: "0xA1B2C3".into(),
            ..Default::default()
        };
        // Bind a real loopback peer to catch what the device sends.
        let catcher = UdpSocket::bind("127.0.0.1:0").unwrap();
        let addr = catcher.local_addr().unwrap();
        let mut s = s;
        s.port = addr.port();
        let cfg = Cfg {
            endpoint_host: s.host.clone(),
            endpoint_port: s.port,
            endpoint_dial: s.dial_addr(),
            static_private: b64_key(&s.private_key).unwrap(),
            peer_public: b64_key(&s.public_key).unwrap(),
            psk: None,
            keepalive: 30,
            mtu: DEFAULT_MTU,
            addrs: parse_addrs(&s.ip),
            dns: vec![],
            reserved: parse_reserved(&s.reserved),
            wgobfs: None,
            awg: None,
        };
        let mut dev = WgDevice::new(&cfg).unwrap();
        // The constructor's force_handshake already sent an initiation.
        catcher
            .set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .unwrap();
        let mut buf = [0u8; 2048];
        let _n = catcher.recv(&mut buf).expect("initiation arrives");
        assert_eq!(buf[0], 1, "a handshake initiation is type 1");
        assert_eq!(&buf[1..4], &[0xA1, 0xB2, 0xC3], "reserved bytes stamped");
        // And inbound zeroing is what the binary does before wireguard_read.
        dev.reserved = Some([0xA1, 0xB2, 0xC3]);
        drop(dev);
        let _ = pub_b64;
    }

    #[test]
    fn wgobfs_key_repeats_and_truncates_obfs_param() {
        // `wgobfs_init_key`: short strings tile, 32+ bytes truncate,
        // empty disables the layer entirely.
        let k = WgObfs::new("abc").unwrap().key;
        assert_eq!(&k[..6], b"abcabc");
        assert_eq!(&k[30..], b"ab");
        let k = WgObfs::new(&"x".repeat(40)).unwrap().key;
        assert_eq!(&k[..], &[b'x'; 32]);
        assert!(WgObfs::new("").is_none());
    }

    #[test]
    fn wgobfs_round_trips_every_message_type() {
        let w = WgObfs::new("obfs-secret").unwrap();
        for (ty, len) in [(1u8, 148usize), (2, 92), (4, 96), (4, 400)] {
            let mut pkt = vec![0u8; len];
            pkt[0] = ty;
            for (i, b) in pkt.iter_mut().enumerate().skip(4) {
                *b = (i as u8).wrapping_mul(31).wrapping_add(7);
            }
            if ty == 1 || ty == 2 {
                pkt[len - 16..len].fill(0); // mac2 zero -> marked
            }
            let orig = pkt.clone();
            assert!(w.obfs(&mut pkt), "type {ty} len {len} must not drop");
            assert!(pkt.len() > orig.len(), "padding appended");
            assert_ne!(&pkt[..16], &orig[..16], "head is scrambled");
            let n = w.deobfs(&mut pkt).expect("deobfs accepts");
            assert_eq!(&pkt[..n], &orig[..], "type {ty} round-trips");
        }
    }

    #[test]
    fn wgobfs_prf_matches_the_chacha6_block_vector() {
        // Golden vector computed independently (RFC 8439 double-rounds x3,
        // sigma || key || seed, feed-forward) from the decompiled
        // `sub_1003A24BC` — pins the port against transcription drift.
        let w = WgObfs::new("obfs-secret").unwrap();
        let seed: [u8; 16] = (16u8..32).collect::<Vec<_>>().try_into().unwrap();
        let expect: [u8; 64] = {
            let h = "70338ec7a5d8fa8ce1ede26b28a370288bfebdbc0fa1fdb5f459857b1a8f3c2435d87212ba74643790cd8dd906b2bf196d70b655ef4744c5b572b036b75c3622";
            let mut v = [0u8; 64];
            for i in 0..64 {
                v[i] = u8::from_str_radix(&h[i * 2..i * 2 + 2], 16).unwrap();
            }
            v
        };
        assert_eq!(w.prf(&seed), expect);
    }

    #[test]
    fn wgobfs_marks_handshakes_and_drops_most_keepalives() {
        let w = WgObfs::new("obfs-secret").unwrap();
        // A zero-mac2 initiation is marked type|0x10 inside the scramble —
        // observable as: deobfs restores type 1 with mac2 re-zeroed.
        let mut init = vec![0u8; 148];
        init[0] = 1;
        init[16] = 9;
        init[100] = 0xAB;
        assert!(w.obfs(&mut init));
        assert_ne!(init[0], 1, "head XOR covers the type byte");
        let n = w.deobfs(&mut init).expect("marked init deobfs");
        assert_eq!(n, 148);
        assert_eq!(init[0], 1, "type restored");
        assert!(init[132..148].iter().all(|&b| b == 0), "mac2 re-zeroed");
        assert_eq!(init[100], 0xAB, "body untouched");
        // Keepalives take the PRF[0] > 0x32 lottery — sweep seeds and
        // require both outcomes to prove the gate exists.
        let mut dropped = 0;
        let mut passed = 0;
        for s in 0u16..=255 {
            let mut ka = vec![0u8; 32];
            ka[0] = 4;
            ka[16] = s as u8;
            if w.obfs(&mut ka) {
                passed += 1;
            } else {
                dropped += 1;
            }
        }
        assert!(
            dropped > 0 && passed > 0,
            "keepalive lottery both ways: {dropped} dropped {passed} passed"
        );
        // Reject junk: short packets and bad padlen markers.
        let mut junk = vec![7u8; 40];
        assert!(w.deobfs(&mut junk).is_none(), "forged packet rejected");
    }

    fn interop_server() -> Server {
        let ep = std::env::var("SHADOWCORE_WG_ENDPOINT")
            .expect("set SHADOWCORE_WG_ENDPOINT=host:port (scripts/interop.sh does)");
        let (host, port) = ep.split_once(':').expect("host:port");
        Server {
            kind: "WireGuard".into(),
            host: host.to_string(),
            port: port.parse().expect("port"),
            private_key: std::env::var("SHADOWCORE_WG_PRIV")
                .expect("client private key (base64 x25519)"),
            public_key: std::env::var("SHADOWCORE_WG_PUB")
                .expect("peer public key (base64 x25519)"),
            password: std::env::var("SHADOWCORE_WG_PSK").unwrap_or_default(),
            ip: std::env::var("SHADOWCORE_WG_IP").unwrap_or_else(|_| "10.99.0.2/32".into()),
            dns: std::env::var("SHADOWCORE_WG_DNS").unwrap_or_default(),
            mtu: std::env::var("SHADOWCORE_WG_MTU")
                .ok()
                .and_then(|v| v.parse().ok())
                .unwrap_or(0),
            keepalive: 0,
            obfs: std::env::var("SHADOWCORE_WG_OBFS").unwrap_or_default(),
            obfs_param: std::env::var("SHADOWCORE_WG_OBFSPARAM").unwrap_or_default(),
            ..Default::default()
        }
    }

    fn read_to_marker(conn: &mut dyn Stream, marker: &[u8]) -> Vec<u8> {
        let deadline = StdInstant::now() + crate::testscale::dur_secs(20 as u64);
        let mut got = Vec::with_capacity(64);
        let mut buf = [0u8; 4096];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(marker.len()).any(|w| w == marker) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        StdInstant::now() < deadline,
                        "wireguard: peer stalled; marker never arrived"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("wireguard: read through the tunnel: {e}"),
            }
        }
        got
    }

    /// TCP leg: handshake + TCP flow through a real wireguard-go/gVisor peer —
    /// `dial` to the peer's tunnel IP, HTTP marker back.
    #[test]
    #[ignore = "needs a wireguard peer: run scripts/interop.sh"]
    fn wireguard_reaches_the_origin_through_the_tunnel() {
        let s = interop_server();
        let target = std::env::var("SHADOWCORE_WG_TARGET")
            .expect("set the in-tunnel origin address (e.g. 10.99.0.1:80)");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: wg.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// UDP leg: one association through the tunnel to the peer's echo socket.
    #[test]
    #[ignore = "needs a wireguard peer: run scripts/interop.sh"]
    fn wireguard_carries_a_datagram_both_ways() {
        let s = interop_server();
        let target = std::env::var("SHADOWCORE_WG_UDP_TARGET")
            .expect("set the in-tunnel echo address (e.g. 10.99.0.1:15353)");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-WG-DGRAM";
        chan.send(MSG).expect("send the datagram");
        let deadline = StdInstant::now() + crate::testscale::dur_secs(20 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        StdInstant::now() < deadline,
                        "wireguard: no datagram within the deadline"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("wireguard: recv through the tunnel: {e}"),
            }
        }
    }

    /// DNS leg: `dial` on a name resolves through the tunnel's own nameserver —
    /// the binary's `sendDNSQuery:`/`parseQueryWithBytes:` contract.
    #[test]
    #[ignore = "needs a wireguard peer: run scripts/interop.sh"]
    fn wireguard_resolves_a_name_inside_the_tunnel() {
        let s = interop_server();
        assert!(!s.dns.is_empty(), "the leg needs SHADOWCORE_WG_DNS");
        let name = std::env::var("SHADOWCORE_WG_DNSNAME").unwrap_or_else(|_| "wg.test".into());
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&format!("{name}:80"))
            .expect("dial through in-tunnel dns");
        conn.write_all(
            b"GET / HTTP/1.1
Host: wg.test
Connection: close

",
        )
        .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// `settingsWithString:` — 9-field comma shorthand and JSON dict; the
    /// same rejection rules the binary applies (range/overlap/consecutive).
    #[test]
    fn awg_settings_parse_shorthand_and_json() {
        let lp = [7u8; 32];
        let pp = [9u8; 32];
        let a = AwgObfs::new("4,10,60,32,24,6,7,8,9", &lp, &pp).unwrap();
        assert_eq!((a.jc, a.jmin, a.jmax), (4, 10, 60));
        assert_eq!(a.junk, [32, 24, 0, 0]); // shorthand carries s1,s2 only
        assert_eq!(a.headers, [(6, 6), (7, 7), (8, 8), (9, 9)]);
        assert_eq!(a.udp_window, 500);
        // jc>0 && jmin==jmax -> jmax+1 (initWithString)
        let a = AwgObfs::new("1,50,50,0,0,1,2,3,4", &lp, &pp).unwrap();
        assert_eq!((a.jmin, a.jmax), (50, 51));
        // Non-nine comma lists and garbage produce no obfuscator.
        assert!(AwgObfs::new("1,2,3", &lp, &pp).is_none());
        assert!(AwgObfs::new("nonsense", &lp, &pp).is_none());
        assert!(AwgObfs::new("", &lp, &pp).is_none());
        // JSON form — s3/s4 exist only here.
        let j = r#"{"jc":2,"jmin":20,"jmax":40,"s1":16,"s2":24,"s3":8,"s4":4,"h1":"100-200","h2":"300","h3":"400","h4":"500","random_trailers":"true"}"#;
        let a = AwgObfs::new(j, &lp, &pp).unwrap();
        assert_eq!(a.junk, [16, 24, 8, 4]);
        assert_eq!(a.headers[0], (100, 200));
        assert!(a.trailers);
        // s_i + base_i >= 1700 rejected ("smaller than max segment size").
        assert!(AwgObfs::new(
            r#"{"s1":1600,"h1":"5","h2":"6","h3":"7","h4":"8"}"#,
            &lp,
            &pp
        )
        .is_none());
        // Overlapping header ranges rejected ("headers must not overlap").
        assert!(AwgObfs::new(
            r#"{"h1":"5-20","h2":"10-30","h3":"40","h4":"50"}"#,
            &lp,
            &pp
        )
        .is_none());
        // A bare JSON number for h_i is not a string -> default range.
        let a = AwgObfs::new(r#"{"h1":77,"h2":"2","h3":"3","h4":"4"}"#, &lp, &pp).unwrap();
        assert_eq!(a.headers[0], (1, 1));
    }

    /// `parsePacketGeneratorWithName:` + `generatorForTag:` — the tag grammar
    /// and the generated packet contents.
    #[test]
    fn awg_tag_chains_parse_and_generate() {
        let lp = [7u8; 32];
        let pp = [9u8; 32];
        let mut a = AwgObfs::new(
            r#"{"i1":"<b 0xdeadbeef><c><t>","i2":"<r 20><rc 10><rd 5>","i3":"<b 0x0a><r 1>"}"#,
            &lp,
            &pp,
        )
        .unwrap();
        assert_eq!(a.gens.len(), 3);
        let mut out = Vec::new();
        a.junk_burst(&mut out);
        assert_eq!(out.len(), 3);
        assert_eq!(&out[0][..4], &[0xde, 0xad, 0xbe, 0xef]);
        assert_eq!(out[0].len(), 4 + 8 + 8); // <b> + <c> + <t>
        assert_eq!(u64::from_be_bytes(out[0][4..12].try_into().unwrap()), 0);
        assert_eq!(out[1].len(), 20 + 10 + 5);
        assert!(out[1][20..30].iter().all(|b| b.is_ascii_alphanumeric()));
        assert!(out[1][30..35].iter().all(|b| b.is_ascii_digit()));
        assert_eq!(out[2].len(), 1 + 1); // <b 0x0a> + <r 1>
                                         // i-tags must be consecutive from i1.
        assert!(AwgObfs::new(r#"{"i2":"<r 3>"}"#, &lp, &pp).is_none());
        // `c`/`t` are unique inside a chain.
        assert!(AwgObfs::new(r#"{"i1":"<c><c>"}"#, &lp, &pp).is_none());
        assert!(AwgObfs::new(r#"{"i1":"<t><t>"}"#, &lp, &pp).is_none());
        // Random sizes cap below 0x3E9 (the "less than 1000" message is off
        // by one — the comparison is `size >= 1001`).
        assert!(AwgObfs::new(r#"{"i1":"<r 1001>"}"#, &lp, &pp).is_none());
        // `<b>` needs a hex prefix; params on <c>/<t> are rejected.
        assert!(AwgObfs::new(r#"{"i1":"<b dead>"}"#, &lp, &pp).is_none());
        assert!(AwgObfs::new(r#"{"i1":"<c 4>"}"#, &lp, &pp).is_none());
        // The shared packet counter ticks once per generated i-packet —
        // the second burst reads 3.
        let mut out2 = Vec::new();
        a.junk_burst(&mut out2);
        assert_eq!(u64::from_be_bytes(out2[0][4..12].try_into().unwrap()), 3);
    }

    /// `obfsBuffer:`/`deobfsBuffer:` — junk prefix + h_i alias + mac1 rewrite,
    /// junk burst before initiation, trailers for non-data types.
    #[test]
    fn awg_wrap_unwrap_round_trips_every_type() {
        let lp = [7u8; 32];
        let pp = [9u8; 32];
        let mut a = AwgObfs::new("3,10,30,8,16,11,12,13,14", &lp, &pp).unwrap();
        // Initiation: 3 random junks first (each 10..30B, all undecodable),
        // then the s1-prefixed aliased packet.
        let mut init = vec![0u8; 148];
        init[0] = 1;
        init[60] = 0xAB;
        let out = a.wrap(&init);
        assert_eq!(out.len(), 4);
        for j in &out[..3] {
            assert!((10..30).contains(&j.len()));
            assert!(a.unwrap(j).is_none(), "random junk must not decode");
        }
        let w = &out[3];
        assert_eq!(w.len(), 8 + 148);
        assert_eq!(u32::from_le_bytes(w[8..12].try_into().unwrap()), 11);
        let (p, idx) = a.unwrap(w).unwrap();
        assert_eq!((idx, p.len()), (0, 148));
        assert_eq!(u32::from_le_bytes(p[..4].try_into().unwrap()), 1);
        assert_eq!(p[60], 0xAB);
        // Response (s2=16, h2=12): no burst on non-initiation.
        let mut resp = vec![0u8; 92];
        resp[0] = 2;
        let out = a.wrap(&resp);
        assert_eq!(out.len(), 1);
        let (p, idx) = a.unwrap(&out[0]).unwrap();
        assert_eq!((idx, p.len(), p[0]), (1, 92, 2));
        // Cookie (s3=0, h3=13): bare aliased packet.
        let mut ck = vec![0u8; 64];
        ck[0] = 3;
        let w = &a.wrap(&ck)[0];
        assert_eq!(w.len(), 64);
        let (p, idx) = a.unwrap(w).unwrap();
        assert_eq!((idx, p[0]), (2, 3));
        // Data (s4=0, h4=14): any length, no trailer.
        let mut d = vec![0u8; 80];
        d[0] = 4;
        let w = &a.wrap(&d)[0];
        assert_eq!(w.len(), 80);
        let (p, idx) = a.unwrap(w).unwrap();
        assert_eq!((idx, p.len(), p[0]), (3, 80, 4));
        // Junk-sized packet with no matching type must drop.
        assert!(a.unwrap(&rand_bytes(77)).is_none());
    }

    /// The vendored fork computes mac1 over the *aliased* type; our socket
    /// rewrite must produce byte-identical output and reverse it inbound.
    #[test]
    fn awg_wrap_rewrites_mac1_over_the_alias() {
        let lp = [7u8; 32];
        let pp = [9u8; 32];
        let mut a = AwgObfs::new("0,0,0,0,0,101,202,303,404", &lp, &pp).unwrap();
        let mut init = vec![0u8; 148];
        init[0] = 1;
        for (i, b) in init.iter_mut().enumerate().skip(4) {
            *b = i as u8;
        }
        let w = a.wrap(&init).pop().unwrap();
        assert_eq!(u32::from_le_bytes(w[..4].try_into().unwrap()), 101);
        // mac1 = blake2s128(key=blake2s256("mac1----"||peer_pub), pkt[..116]).
        let expect = b2s_mac16(&b2s_hash(b"mac1----", &pp), &w[..116]);
        assert_eq!(&w[116..132], &expect[..]);
        // Inbound restore: canonical type + mac1 keyed to *our* public key.
        let (p, idx) = a.unwrap(&w).unwrap();
        assert_eq!(idx, 0);
        assert_eq!(u32::from_le_bytes(p[..4].try_into().unwrap()), 1);
        let expect = b2s_mac16(&b2s_hash(b"mac1----", &lp), &p[..116]);
        assert_eq!(&p[116..132], &expect[..]);
    }

    /// `deobfsHeaderProtectedBuffer:` — the wire type is ChaCha20-masked,
    /// nonce = junk head, coverage = whole handshake / first 16B of data.
    #[test]
    fn awg_header_protection_scrambles_and_probes() {
        let lp = [7u8; 32];
        let pp = [9u8; 32];
        let cfg = format!(
            r#"{{"s1":12,"s2":16,"s3":13,"s4":14,"h1":"21","h2":"22","h3":"23","h4":"24","header_protection_key":"{}"}}"#,
            "aa".repeat(32)
        );
        let mut a = AwgObfs::new(&cfg, &lp, &pp).unwrap();
        assert!(a.hp_key.is_some());
        let mut init = vec![0u8; 148];
        init[0] = 1;
        init[60] = 0xAB;
        let w = &a.wrap(&init)[0];
        assert_eq!(w.len(), 12 + 148);
        assert_ne!(u32::from_le_bytes(w[12..16].try_into().unwrap()), 21);
        let (p, idx) = a.unwrap(w).unwrap();
        assert_eq!((idx, p.len()), (0, 148));
        assert_eq!(p[0], 1);
        assert_eq!(p[60], 0xAB);
        // hp needs every s_i >= 12.
        let bad = cfg.replace(r#""s2":16"#, r#""s2":8"#);
        assert!(AwgObfs::new(&bad, &lp, &pp).is_none());
        // random_trailers: non-data packets grow within udpWindow=500.
        let mut b = AwgObfs::new(
            r#"{"s1":0,"s2":0,"h1":"31","h2":"32","h3":"33","h4":"34","random_trailers":"true"}"#,
            &lp,
            &pp,
        )
        .unwrap();
        let mut resp = vec![0u8; 92];
        resp[0] = 2;
        let w = &b.wrap(&resp)[0];
        assert!(w.len() >= 92 && w.len() < 500);
        let (p, idx) = b.unwrap(w).unwrap();
        assert_eq!((idx, p.len(), p[0]), (1, 92, 2));
    }
}
