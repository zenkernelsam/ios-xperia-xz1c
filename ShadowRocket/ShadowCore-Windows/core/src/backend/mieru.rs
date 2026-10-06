//! A28: Mieru — clone of PacketTunnel's `DLWMieruBackend`/`DLWMieruSession`/
//! `DLWMieruCipher`/`DLWMieruTrafficPattern` (the mieru v3 wire protocol).
//!
//! Config keys: `proto` = "udp" selects the UDP transport (anything else is
//! TCP), `user`/`password` feed the key schedule, `ota` stamps the user-hint
//! into nonces, `obfsParam` carries the base64url traffic-pattern blob.
//!
//! Key schedule (client side):
//!   hashedPassword = SHA256(password ‖ 0x00 ‖ user)
//!   salt           = SHA256(u64BE(120·llround(t/120)))      [timeSalts idx 1]
//!   key            = PBKDF2-HMAC-SHA256(hashedPassword, salt, 64, 32)
//! AEAD is XChaCha20-Poly1305: 24-byte nonce, 16-byte tag.
//!
//! Wire packet = enc(meta32) ‖ rand(prefixLen) ‖ enc(payload) ‖ rand(suffixLen).
//! TCP uses implicit nonces (first packet carries nonce‖ct, later packets are
//! bare ct and each decrypt call advances the nonce by one). UDP prepends the
//! random nonce per packet and encrypts metadata and payload under it.

use std::collections::{BTreeMap, VecDeque};
use std::io::{self, Read, Write};
use std::net::UdpSocket;
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use chacha20poly1305::aead::{Aead, KeyInit};
use chacha20poly1305::{XChaCha20Poly1305, XNonce};
use hmac::{Hmac, Mac};
use sha2::{Digest, Sha256};

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::socks::encode_addr_parts;

const NONCE_LEN: usize = 24;
const TAG_LEN: usize = 16;
const META_LEN: usize = 32;
const META_CT: usize = META_LEN + TAG_LEN;
const META_WIRE_FIRST: usize = NONCE_LEN + META_CT; // 72
const KEY_ITER: u32 = 64;
const KEY_REFRESH: u64 = 120;
const MAX_OPEN_PAYLOAD: usize = 1024;
const UDP_MTU: usize = 1200;
const TCP_MTU: usize = 0x8000;
const BATCH: usize = 0x8000;
const WINDOW: u16 = 0xFFFF;
const RTO_INIT_MS: u64 = 500;
const RTO_MAX_MS: u64 = 8000;
const TX_LIMIT: u32 = 20;
const HANDSHAKE_MS: u64 = 10_000;

// openSessionRequest/Response, closeSessionRequest/Response, data, ack.
const T_OPEN_REQ: u8 = 2;
const T_OPEN_RESP: u8 = 3;
const T_CLOSE_REQ: u8 = 4;
const T_CLOSE_RESP: u8 = 5;
const T_DATA_C2S: u8 = 6;
const T_DATA_S2C: u8 = 7;
const T_ACK_C2S: u8 = 8;
const T_ACK_S2C: u8 = 9;

const COMMON64: &[u8; 64] = b"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_-";

fn sha256(d: &[u8]) -> [u8; 32] {
    let mut h = Sha256::new();
    h.update(d);
    h.finalize().into()
}

fn rand_bytes(buf: &mut [u8]) {
    let _ = getrandom::fill(buf);
}

fn rand_below(n: u32) -> u32 {
    if n == 0 {
        return 0;
    }
    (getrandom::u64().unwrap_or(0) % n as u64) as u32
}

/// `hashedPasswordWithUser:password:` — SHA256(password ‖ 0x00 ‖ user).
fn hashed_password(user: &str, password: &str) -> [u8; 32] {
    let mut v = Vec::with_capacity(password.len() + 1 + user.len());
    v.extend_from_slice(password.as_bytes());
    v.push(0);
    v.extend_from_slice(user.as_bytes());
    sha256(&v)
}

/// `timeSaltsAtDate:` — salts at round(t/120)·120 ± 120, SHA256 of the u64BE
/// epoch each. Index 1 is the current bucket the client encrypts under.
fn time_salts(now_unix: u64) -> [[u8; 32]; 3] {
    let rounded = 120u64 * ((now_unix as f64 / 120.0).round() as u64);
    let mut out = [[0u8; 32]; 3];
    for (i, t) in [
        rounded.saturating_sub(120),
        rounded,
        rounded.saturating_add(120),
    ]
    .iter()
    .enumerate()
    {
        out[i] = sha256(&t.to_be_bytes());
    }
    out
}

/// `deriveKeyWithHashedPassword:salt:` — PBKDF2-HMAC-SHA256, 64 iterations,
/// 32-byte output (a single block).
fn derive_key(hp: &[u8; 32], salt: &[u8; 32]) -> [u8; 32] {
    let mut msg = Vec::with_capacity(salt.len() + 4);
    msg.extend_from_slice(salt);
    msg.extend_from_slice(&1u32.to_be_bytes());
    let mut mac = <Hmac<Sha256> as KeyInit>::new_from_slice(hp).expect("hmac key");
    mac.update(&msg);
    let mut u = mac.finalize().into_bytes();
    let mut t = u;
    for _ in 1..KEY_ITER {
        let mut mac = <Hmac<Sha256> as KeyInit>::new_from_slice(hp).expect("hmac key");
        mac.update(&u);
        u = mac.finalize().into_bytes();
        for i in 0..32 {
            t[i] ^= u[i];
        }
    }
    t.into()
}

/// `sub_1000C5494` — deterministic value in `[0, range)` from
/// `SHA256(input)[0..4] & 0x7fffffff % range` (big-endian load).
fn det(range: u64, input: &str) -> u64 {
    if range == 0 {
        return 0;
    }
    let md = sha256(input.as_bytes());
    let v = (((md[0] & 0x7f) as u64) << 24)
        | ((md[1] as u64) << 16)
        | ((md[2] as u64) << 8)
        | md[3] as u64;
    v % range
}

fn hostname() -> String {
    std::env::var("COMPUTERNAME")
        .or_else(|_| std::env::var("HOSTNAME"))
        .unwrap_or_default()
}

// ---------------------------------------------------------------------------
// DLWMieruTrafficPattern
// ---------------------------------------------------------------------------

/// The decoded protobuf-lite traffic pattern. `nonce_type == -1` marks the
/// absent-pattern default (first-8-byte common64 rewrite).
struct TrafficPattern {
    seed: i64,
    unlock_all: bool,
    tcp_frag_enable: bool,
    tcp_frag_max_sleep_ms: u64,
    nonce_type: i64,
    nonce_apply_all: bool,
    nonce_min: u64,
    nonce_max: u64,
    nonce_custom: Vec<Vec<u8>>,
}

struct Fields {
    seed: Option<i64>,
    unlock_all: Option<bool>,
    tcp_enable: Option<bool>,
    tcp_sleep: Option<u64>,
    n_type: Option<i64>,
    n_apply: Option<bool>,
    n_min: Option<u64>,
    n_max: Option<u64>,
    n_custom: Vec<Vec<u8>>,
}

/// One protobuf field: returns (field_no, wire_type, bytes consumed after the
/// tag, payload). Varints are 10-byte capped; LEN fields carry their slice.
fn next_field(buf: &[u8], off: usize) -> Option<(u64, u64, usize, &[u8])> {
    let mut tag = 0u64;
    let mut shift = 0u32;
    let mut i = off;
    loop {
        let b = *buf.get(i)?;
        tag |= ((b & 0x7f) as u64) << shift;
        i += 1;
        if b & 0x80 == 0 {
            break;
        }
        if shift > 56 {
            return None;
        }
        shift += 7;
    }
    let (no, wt) = (tag >> 3, tag & 7);
    match wt {
        0 => {
            let mut _v = 0u64;
            let mut shift = 0u32;
            let mut j = i;
            loop {
                let b = *buf.get(j)?;
                _v |= ((b & 0x7f) as u64) << shift;
                j += 1;
                if b & 0x80 == 0 {
                    break;
                }
                if shift > 56 {
                    return None;
                }
                shift += 7;
            }
            Some((no, wt, j - off, &buf[i..j]))
        }
        2 => {
            let mut n = 0u64;
            let mut shift = 0u32;
            let mut j = i;
            loop {
                let b = *buf.get(j)?;
                n |= ((b & 0x7f) as u64) << shift;
                j += 1;
                if b & 0x80 == 0 {
                    break;
                }
                if shift > 56 {
                    return None;
                }
                shift += 7;
            }
            if n as usize > buf.len() - j {
                return None;
            }
            Some((no, wt, j - off + n as usize, &buf[j..j + n as usize]))
        }
        5 => Some((no, wt, (i - off) + 4, buf.get(i..i + 4)?)),
        1 => Some((no, wt, (i - off) + 8, buf.get(i..i + 8)?)),
        _ => None,
    }
}

fn field_varint(v: &[u8]) -> u64 {
    let mut out = 0u64;
    for (i, b) in v.iter().enumerate() {
        out |= ((b & 0x7f) as u64) << (7 * i);
    }
    out
}

fn hex_decode(d: &[u8]) -> Option<Vec<u8>> {
    fn nib(b: u8) -> Option<u8> {
        match b {
            b'0'..=b'9' => Some(b - b'0'),
            b'a'..=b'f' => Some(b - b'a' + 10),
            b'A'..=b'F' => Some(b - b'A' + 10),
            _ => None,
        }
    }
    if d.len() % 2 != 0 {
        return None;
    }
    let mut out = Vec::with_capacity(d.len() / 2);
    for pair in d.chunks_exact(2) {
        out.push(nib(pair[0])? << 4 | nib(pair[1])?);
    }
    Some(out)
}

impl TrafficPattern {
    /// `patternWithEncodedString:` — URL-safe base64 → protobuf-lite decode →
    /// deterministic defaults. Returns `None` on any malformed input.
    fn parse(encoded: &str) -> Option<TrafficPattern> {
        let s: String = encoded
            .trim()
            .chars()
            .filter(|c| !c.is_whitespace())
            .map(|c| match c {
                '-' => '+',
                '_' => '/',
                c => c,
            })
            .collect();
        if s.len() % 4 == 1 {
            return None;
        }
        let padded = format!("{}{}", s, "=".repeat((4 - s.len() % 4) % 4));
        let raw = crate::ssr::base64_decode(&padded)?;
        if raw.is_empty() {
            return None;
        }
        let mut f = Fields {
            seed: None,
            unlock_all: None,
            tcp_enable: None,
            tcp_sleep: None,
            n_type: None,
            n_apply: None,
            n_min: None,
            n_max: None,
            n_custom: Vec::new(),
        };
        let mut off = 0usize;
        while off < raw.len() {
            let (no, wt, consumed, payload) = next_field(&raw, off)?;
            match (no, wt) {
                (1, 0) => f.seed = Some(field_varint(payload) as i64),
                (2, 0) => f.unlock_all = Some(field_varint(payload) != 0),
                (3, 2) => {
                    // TCPFragment: 1=enable, 2=maxSleepMs ≤ 100.
                    let mut o = 0usize;
                    while o < payload.len() {
                        let (sno, swt, sc, sp) = next_field(payload, o)?;
                        match (sno, swt) {
                            (1, 0) => f.tcp_enable = Some(field_varint(sp) != 0),
                            (2, 0) => {
                                let v = field_varint(sp);
                                if v > 100 {
                                    return None;
                                }
                                f.tcp_sleep = Some(v);
                            }
                            _ => {}
                        }
                        o += sc;
                    }
                }
                (4, 2) => {
                    // NoncePattern: 1=type, 2=applyAll, 3=min ≤12, 4=max ≤12,
                    // 5=repeated hex string ≤ 12 bytes.
                    let mut o = 0usize;
                    while o < payload.len() {
                        let (sno, swt, sc, sp) = next_field(payload, o)?;
                        match (sno, swt) {
                            (1, 0) => f.n_type = Some(field_varint(sp) as i64),
                            (2, 0) => f.n_apply = Some(field_varint(sp) != 0),
                            (3, 0) => {
                                let v = field_varint(sp);
                                if v > 12 {
                                    return None;
                                }
                                f.n_min = Some(v);
                            }
                            (4, 0) => {
                                let v = field_varint(sp);
                                if v > 12 {
                                    return None;
                                }
                                f.n_max = Some(v);
                            }
                            (5, 2) => {
                                let h = hex_decode(sp)?;
                                if h.len() > 12 {
                                    return None;
                                }
                                if !h.is_empty() {
                                    f.n_custom.push(h);
                                }
                            }
                            _ => {}
                        }
                        o += sc;
                    }
                }
                _ => {}
            }
            off += consumed;
        }
        if let (Some(a), Some(b)) = (f.n_min, f.n_max) {
            if a > b {
                return None;
            }
        }
        Some(Self::effective(f))
    }

    /// `applyEffectiveTrafficPattern` — every unset field is filled
    /// deterministically from `seed` (`SHA256("<seed>:<name>")` driven), and
    /// `unlockAll` widens the implicit ranges.
    fn effective(f: Fields) -> TrafficPattern {
        let seed = f
            .seed
            .unwrap_or_else(|| det(0x7fffffff, &hostname()) as i64);
        let restricted = !f.unlock_all.unwrap_or(false);
        let tcp_frag_enable = f.tcp_enable.unwrap_or(if restricted {
            false
        } else {
            det(2, &format!("{seed}:tcpFragment.enable")) == 1
        });
        let tcp_frag_max_sleep_ms = f.tcp_sleep.unwrap_or(if restricted {
            0
        } else {
            det(100, &format!("{seed}:tcpFragment.maxSleepMs")) + 1
        });
        let nonce_type = f.n_type.unwrap_or(if restricted {
            det(2, &format!("{seed}:nonce.type")) as i64 + 1
        } else {
            det(3, &format!("{seed}:nonce.type")) as i64
        });
        let nonce_apply_all = f
            .n_apply
            .unwrap_or(det(2, &format!("{seed}:nonce.applyToAllUDPPacket")) == 1);
        let nonce_min = f.n_min.unwrap_or(if restricted {
            det(7, &format!("{seed}:nonce.minLen")) + 6
        } else {
            det(13, &format!("{seed}:nonce.minLen"))
        });
        let nonce_max = f.n_max.unwrap_or({
            let span = 13 - nonce_min.min(12);
            det(span, &format!("{seed}:nonce.maxLen")) + nonce_min
        });
        TrafficPattern {
            seed,
            unlock_all: f.unlock_all.unwrap_or(false),
            tcp_frag_enable,
            tcp_frag_max_sleep_ms,
            nonce_type,
            nonce_apply_all,
            nonce_min,
            nonce_max,
            nonce_custom: f.n_custom,
        }
    }

    /// `trafficPatternNoncePrefixLength` — uniform in [min, max] clamped to 12,
    /// or max when the range is inverted.
    fn nonce_prefix_len(&self) -> usize {
        let min = self.nonce_min.min(12);
        let max = self.nonce_max.min(12);
        if self.nonce_max >= min && max != min {
            min as usize + rand_below((max - min + 1) as u32) as usize
        } else {
            max as usize
        }
    }
}

// ---------------------------------------------------------------------------
// DLWMieruCipher
// ---------------------------------------------------------------------------

struct Cipher {
    aead: XChaCha20Poly1305,
    key: [u8; 32],
    /// `implicitNonceMode` — TCP; every encrypt advances the nonce, which is
    /// only sent on the first packet.
    implicit: bool,
    nonce: Option<[u8; NONCE_LEN]>,
    /// `stateless` — UDP; a fresh random nonce per packet.
    stateless: bool,
    pattern: Option<Arc<TrafficPattern>>,
    user: String,
    /// `userHintIsMandatory` — `ota` in the server description.
    hint: bool,
    gen: u64,
}

fn inc_nonce(n: &mut [u8; NONCE_LEN]) {
    for b in n.iter_mut().rev() {
        let (v, carry) = b.overflowing_add(1);
        *b = v;
        if !carry {
            break;
        }
    }
}

impl Cipher {
    /// `clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:`.
    fn client(
        user: &str,
        password: &str,
        stateless: bool,
        pattern: Option<Arc<TrafficPattern>>,
        hint: bool,
    ) -> Cipher {
        let hp = hashed_password(user, password);
        let now = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .unwrap_or_default()
            .as_secs();
        let key = derive_key(&hp, &time_salts(now)[1]);
        Cipher {
            aead: XChaCha20Poly1305::new_from_slice(&key).expect("32-byte key"),
            key,
            implicit: !stateless,
            nonce: None,
            stateless,
            pattern,
            user: user.to_string(),
            hint,
            gen: 0,
        }
    }

    /// `peerCipher` — same key and shape, independent nonce state.
    fn peer(&self) -> Cipher {
        Cipher {
            aead: XChaCha20Poly1305::new_from_slice(&self.key).expect("32-byte key"),
            key: self.key,
            implicit: self.implicit,
            nonce: None,
            stateless: self.stateless,
            pattern: self.pattern.clone(),
            user: self.user.clone(),
            hint: self.hint,
            gen: 0,
        }
    }

    /// `randomNonce` — 24 random bytes, then the traffic-pattern rewrite and
    /// the user hint, then `generatedNonceCount++`.
    fn random_nonce(&mut self) -> [u8; NONCE_LEN] {
        let mut n = [0u8; NONCE_LEN];
        rand_bytes(&mut n);
        self.apply_pattern(&mut n);
        self.apply_user_hint(&mut n);
        self.gen += 1;
        n
    }

    /// `applyTrafficPatternToNonce:` — `hasNoncePattern` false (no pattern or
    /// explicit `nonceType: -1`) always lands on the common64-8 default and
    /// bypasses the stateless/applyToAll gate.
    fn apply_pattern(&mut self, n: &mut [u8; NONCE_LEN]) {
        let Some(p) = self.pattern.clone() else {
            for b in n.iter_mut().take(8) {
                *b = COMMON64[(*b & 0x3f) as usize];
            }
            return;
        };
        if p.nonce_type == -1 {
            for b in n.iter_mut().take(8) {
                *b = COMMON64[(*b & 0x3f) as usize];
            }
            return;
        }
        // Stateless ciphers only pattern the first packet unless the pattern
        // asks for every UDP packet.
        if self.stateless && self.gen > 0 && !p.nonce_apply_all {
            return;
        }
        match p.nonce_type {
            1 => {
                let len = p.nonce_prefix_len().min(NONCE_LEN);
                for b in n.iter_mut().take(len) {
                    if !(0x20..=0x7e).contains(b) {
                        let low = *b & 0x7f;
                        *b = if (0x20..=0x7e).contains(&low) {
                            low
                        } else {
                            rand_below(95) as u8 + 0x20
                        };
                    }
                }
            }
            2 => {
                let len = p.nonce_prefix_len().min(NONCE_LEN);
                for b in n.iter_mut().take(len) {
                    *b = COMMON64[(*b & 0x3f) as usize];
                }
            }
            3 => {
                if !p.nonce_custom.is_empty() {
                    let i = rand_below(p.nonce_custom.len() as u32) as usize;
                    let src = &p.nonce_custom[i];
                    let take = src.len().min(NONCE_LEN);
                    n[..take].copy_from_slice(&src[..take]);
                }
            }
            _ => {}
        }
    }

    /// `applyUserHintToNonceIfNeeded:` — `SHA256(user ‖ nonce[0..16])[0..4]`
    /// stamped into `nonce[20..24]` when `ota` is set and the user is nonempty.
    fn apply_user_hint(&self, n: &mut [u8; NONCE_LEN]) {
        if !self.hint || self.user.is_empty() || n.len() < 20 {
            return;
        }
        let mut v = Vec::with_capacity(self.user.len() + 16);
        v.extend_from_slice(self.user.as_bytes());
        v.extend_from_slice(&n[..16]);
        let md = sha256(&v);
        n[20..24].copy_from_slice(&md[..4]);
    }

    /// `encrypt:` — implicit mode stores/sends the nonce on the first packet
    /// and increments it per call afterwards.
    fn encrypt(&mut self, pt: &[u8]) -> io::Result<Vec<u8>> {
        if self.implicit {
            if let Some(n) = &mut self.nonce {
                inc_nonce(n);
                let nonce = *n;
                return self.seal(&nonce, pt);
            }
            let n = self.random_nonce();
            self.nonce = Some(n);
            let mut out = Vec::with_capacity(NONCE_LEN + pt.len() + TAG_LEN);
            out.extend_from_slice(&n);
            out.extend_from_slice(&self.seal(&n, pt)?);
            Ok(out)
        } else {
            let n = self.random_nonce();
            let mut out = Vec::with_capacity(NONCE_LEN + pt.len() + TAG_LEN);
            out.extend_from_slice(&n);
            out.extend_from_slice(&self.seal(&n, pt)?);
            Ok(out)
        }
    }

    /// `encrypt:nonce:` — explicit-nonce seal (UDP payload shares the nonce).
    fn encrypt_with(&self, nonce: &[u8; NONCE_LEN], pt: &[u8]) -> io::Result<Vec<u8>> {
        self.seal(nonce, pt)
    }

    fn seal(&self, nonce: &[u8; NONCE_LEN], pt: &[u8]) -> io::Result<Vec<u8>> {
        self.aead
            .encrypt(&XNonce::try_from(&nonce[..]).expect("24-byte nonce"), pt)
            .map_err(|_| io::Error::new(io::ErrorKind::Other, "xchacha20 encrypt failed"))
    }

    /// `decryptBytes:length:advanceState:error:` — `commit=false` is the TCP
    /// metadata peek (decrypts under the next implicit nonce without taking
    /// the state).
    fn decrypt(&mut self, wire: &[u8], commit: bool) -> io::Result<Vec<u8>> {
        let (nonce, body): ([u8; NONCE_LEN], &[u8]) = if self.implicit {
            match self.nonce {
                Some(cur) => {
                    let mut n = cur;
                    inc_nonce(&mut n);
                    if commit {
                        self.nonce = Some(n);
                    }
                    (n, wire)
                }
                None => {
                    if wire.len() < NONCE_LEN {
                        return Err(io::Error::new(
                            io::ErrorKind::InvalidData,
                            "ciphertext is smaller than nonce size",
                        ));
                    }
                    let mut n = [0u8; NONCE_LEN];
                    n.copy_from_slice(&wire[..NONCE_LEN]);
                    if commit {
                        self.nonce = Some(n);
                    }
                    (n, &wire[NONCE_LEN..])
                }
            }
        } else {
            if wire.len() < NONCE_LEN {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "ciphertext is smaller than nonce size",
                ));
            }
            let mut n = [0u8; NONCE_LEN];
            n.copy_from_slice(&wire[..NONCE_LEN]);
            (n, &wire[NONCE_LEN..])
        };
        if body.len() < TAG_LEN {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "invalid mieru decrypt parameters",
            ));
        }
        self.aead
            .decrypt(&XNonce::try_from(&nonce[..]).expect("24-byte nonce"), body)
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "xchacha20 decrypt failed"))
    }

    /// `decrypt:nonce:` — explicit-nonce open (UDP payload under the wire's
    /// own nonce).
    fn decrypt_with(&self, nonce: &[u8; NONCE_LEN], ct: &[u8]) -> io::Result<Vec<u8>> {
        if ct.len() < TAG_LEN {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "invalid mieru decrypt parameters",
            ));
        }
        self.aead
            .decrypt(&XNonce::try_from(&nonce[..]).expect("24-byte nonce"), ct)
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "xchacha20 decrypt failed"))
    }

    /// `expectedMetadataLength` — 72 while the implicit nonce is not yet
    /// established (or for stateless), 48 afterwards.
    fn expected_meta(&self) -> usize {
        if !self.implicit || self.nonce.is_none() {
            META_WIRE_FIRST
        } else {
            META_CT
        }
    }
}

// ---------------------------------------------------------------------------
// DLWMieruSegment metadata (32 bytes)
// ---------------------------------------------------------------------------

#[derive(Clone, Copy, Default, PartialEq, Eq, Debug)]
struct Meta {
    ty: u8,
    sid: u32,
    seq: u32,
    // session types
    status: u8,
    // data/ack types
    un_ack: u32,
    window: u16,
    fragment: u8,
    prefix: u8,
    payload_len: u16,
    suffix: u8,
}

impl Meta {
    fn marshal(&self, now_unix: u64) -> [u8; META_LEN] {
        let mut b = [0u8; META_LEN];
        b[0] = self.ty;
        b[2..6].copy_from_slice(&((now_unix / 60) as u32).to_be_bytes());
        b[6..10].copy_from_slice(&self.sid.to_be_bytes());
        b[10..14].copy_from_slice(&self.seq.to_be_bytes());
        if (2..=5).contains(&self.ty) {
            b[14] = self.status;
            b[15..17].copy_from_slice(&self.payload_len.to_be_bytes());
            b[17] = self.suffix;
        } else {
            b[14..18].copy_from_slice(&self.un_ack.to_be_bytes());
            b[18..20].copy_from_slice(&self.window.to_be_bytes());
            b[20] = self.fragment;
            b[21] = self.prefix;
            b[22..24].copy_from_slice(&self.payload_len.to_be_bytes());
            b[24] = self.suffix;
        }
        b
    }

    /// `parseMetadataBytes:length:` — exactly 32 bytes, types 2..=9.
    fn parse(b: &[u8; META_LEN]) -> Option<Meta> {
        let ty = b[0];
        if !(2..=5).contains(&ty) && !(6..=9).contains(&ty) {
            return None;
        }
        let mut m = Meta {
            ty,
            sid: u32::from_be_bytes(b[6..10].try_into().unwrap()),
            seq: u32::from_be_bytes(b[10..14].try_into().unwrap()),
            ..Default::default()
        };
        if (2..=5).contains(&ty) {
            m.status = b[14];
            m.payload_len = u16::from_be_bytes(b[15..17].try_into().unwrap());
            m.suffix = b[17];
        } else {
            m.un_ack = u32::from_be_bytes(b[14..18].try_into().unwrap());
            m.window = u16::from_be_bytes(b[18..20].try_into().unwrap());
            m.fragment = b[20];
            m.prefix = b[21];
            m.payload_len = u16::from_be_bytes(b[22..24].try_into().unwrap());
            m.suffix = b[24];
        }
        Some(m)
    }
}

fn now_unix() -> u64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs()
}

/// Global protocol-session counter (`qword_100801510`): post-incrementing
/// from 0 with a retry-on-zero, so the first issued id is 1.
static NEXT_SID: AtomicU64 = AtomicU64::new(0);

fn next_sid() -> u32 {
    loop {
        let v = NEXT_SID.fetch_add(1, Ordering::Relaxed);
        if v != 0 {
            return v as u32;
        }
    }
}

// ---------------------------------------------------------------------------
// DLWMieruSession — one stream's worth of state (each dial maps one flow)
// ---------------------------------------------------------------------------

/// A queued/segmented outbound unit (DLWMieruWritePacket + its segment).
struct OutSeg {
    meta: Meta,
    payload: Vec<u8>,
}

/// A UDP retransmission slot (DLWMieruWritePacket in `sendBuffer`).
struct Pending {
    meta: Meta,
    payload: Vec<u8>,
    tx: u32,
    rto_ms: u64,
    next_tx: Instant,
}

/// The SOCKS5-reply parser state machine (`backendReadData:`). Bytes feed
/// into `socks_buf`; `done` leaves any surplus in `socks_buf` for the plain
/// flow.
struct SocksReply {
    state: u8, // 0 header, 1 atyp, 2 domain len, 3 body, 4 done
    rep: u8,
    pending: usize,
    done: bool,
}

/// Byte-level payload delivery: the SOCKS5 reply consumes the head; stream
/// mode then exposes the rest raw while datagram mode extracts frames.
enum Plain {
    /// cmd=1 — proxied TCP stream bytes.
    Stream(VecDeque<u8>),
    /// cmd=3 — wrapped datagrams.
    Dgram {
        buf: Vec<u8>,
        ready: VecDeque<Vec<u8>>,
    },
}

struct Session {
    udp_transport: bool,
    datagram_flow: bool,
    send_c: Cipher,
    recv_c: Cipher,
    sid: u32,
    next_send: u32,
    next_recv: u32,
    opened: bool,
    closing: bool,
    peer_fin: bool,
    dead: Option<String>,
    wq: VecDeque<OutSeg>,
    /// Pending wire bytes the nonblocking socket did not take (TCP).
    pending_wire: Vec<u8>,
    in_buf: Vec<u8>,
    in_off: usize,
    send_buf: BTreeMap<u32, Pending>,
    recv_buf: BTreeMap<u32, Vec<u8>>,
    socks: SocksReply,
    socks_buf: Vec<u8>,
    plain: Plain,
    /// The datagram flow's fixed destination, wrapped into every outbound
    /// datagram (`wrapDatagram:` reads `endpoint`).
    dest_addr: Vec<u8>,
}

impl Session {
    fn new(srv: &Server, udp_transport: bool, datagram_flow: bool) -> Session {
        let pattern = TrafficPattern::parse(&srv.obfs_param).map(Arc::new);
        let send_c = Cipher::client(&srv.user, &srv.password, udp_transport, pattern, srv.ota);
        let recv_c = send_c.peer();
        Session {
            udp_transport,
            datagram_flow,
            send_c,
            recv_c,
            sid: next_sid(),
            next_send: 0,
            next_recv: 0,
            opened: false,
            closing: false,
            peer_fin: false,
            dead: None,
            wq: VecDeque::new(),
            pending_wire: Vec::new(),
            in_buf: Vec::new(),
            in_off: 0,
            send_buf: BTreeMap::new(),
            recv_buf: BTreeMap::new(),
            socks: SocksReply {
                state: 0,
                rep: 255,
                pending: 0,
                done: false,
            },
            socks_buf: Vec::new(),
            plain: if datagram_flow {
                Plain::Dgram {
                    buf: Vec::new(),
                    ready: VecDeque::new(),
                }
            } else {
                Plain::Stream(VecDeque::new())
            },
            dest_addr: Vec::new(),
        }
    }

    fn mtu(&self) -> usize {
        if self.udp_transport {
            UDP_MTU
        } else {
            TCP_MTU
        }
    }

    /// `writePayload:` — first send opens with type 2 carrying ≤1024 bytes;
    /// the remainder becomes type-6 fragments at transport MTU inside 32KiB
    /// batches with the fragment field counting down per batch.
    fn write_payload(&mut self, data: &[u8]) {
        let mut off = 0usize;
        if !self.opened {
            let n = data.len().min(MAX_OPEN_PAYLOAD);
            let seq = self.next_send;
            self.next_send = self.next_send.wrapping_add(1);
            self.wq.push_back(OutSeg {
                meta: Meta {
                    ty: T_OPEN_REQ,
                    sid: self.sid,
                    seq,
                    payload_len: n as u16,
                    ..Default::default()
                },
                payload: data[..n].to_vec(),
            });
            self.opened = true;
            off = n;
        }
        while off < data.len() {
            let batch = (data.len() - off).min(BATCH);
            let end = off + batch;
            let mtu = self.mtu();
            let mut frags = batch.div_ceil(mtu) as i64;
            while off < end {
                let n = mtu.min(end - off);
                frags -= 1;
                let seq = self.next_send;
                self.next_send = self.next_send.wrapping_add(1);
                self.wq.push_back(OutSeg {
                    meta: Meta {
                        ty: T_DATA_C2S,
                        sid: self.sid,
                        seq,
                        un_ack: self.next_recv,
                        window: WINDOW,
                        fragment: frags.min(255).max(0) as u8,
                        payload_len: n as u16,
                        ..Default::default()
                    },
                    payload: data[off..off + n].to_vec(),
                });
                off += n;
            }
        }
    }

    /// `closeStreamWithId:` — enqueue a close request.
    fn enqueue_close(&mut self) {
        if self.closing {
            return;
        }
        self.closing = true;
        let seq = self.next_send;
        self.next_send = self.next_send.wrapping_add(1);
        self.wq.push_back(OutSeg {
            meta: Meta {
                ty: T_CLOSE_REQ,
                sid: self.sid,
                seq,
                ..Default::default()
            },
            payload: Vec::new(),
        });
    }

    /// `serializeSegment:` for the TCP transport.
    fn serialize_tcp(&mut self, seg: &OutSeg) -> io::Result<Vec<u8>> {
        let meta = seg.meta.marshal(now_unix());
        let mut out = self.send_c.encrypt(&meta)?;
        if seg.meta.prefix > 0 {
            let start = out.len();
            out.resize(start + seg.meta.prefix as usize, 0);
            rand_bytes(&mut out[start..]);
        }
        if !seg.payload.is_empty() {
            out.extend_from_slice(&self.send_c.encrypt(&seg.payload)?);
        }
        if seg.meta.suffix > 0 {
            let start = out.len();
            out.resize(start + seg.meta.suffix as usize, 0);
            rand_bytes(&mut out[start..]);
        }
        Ok(out)
    }

    /// `serializeDatagramSegment:` — nonce ‖ enc(meta) ‖ rand ‖ enc(payload) ‖
    /// rand, both ciphertexts under the same nonce.
    fn serialize_udp(&mut self, seg: &OutSeg) -> io::Result<Vec<u8>> {
        let meta = seg.meta.marshal(now_unix());
        let nonce = self.send_c.random_nonce();
        let meta_ct = self.send_c.encrypt_with(&nonce, &meta)?;
        let mut out = Vec::with_capacity(
            NONCE_LEN
                + meta_ct.len()
                + seg.meta.prefix as usize
                + seg.payload.len()
                + TAG_LEN
                + seg.meta.suffix as usize,
        );
        out.extend_from_slice(&nonce);
        out.extend_from_slice(&meta_ct);
        if seg.meta.prefix > 0 {
            let start = out.len();
            out.resize(start + seg.meta.prefix as usize, 0);
            rand_bytes(&mut out[start..]);
        }
        if !seg.payload.is_empty() {
            out.extend_from_slice(&self.send_c.encrypt_with(&nonce, &seg.payload)?);
        }
        if seg.meta.suffix > 0 {
            let start = out.len();
            out.resize(start + seg.meta.suffix as usize, 0);
            rand_bytes(&mut out[start..]);
        }
        Ok(out)
    }

    fn serialize(&mut self, seg: &OutSeg) -> io::Result<Vec<u8>> {
        if self.udp_transport {
            self.serialize_udp(seg)
        } else {
            self.serialize_tcp(seg)
        }
    }

    fn ackable(ty: u8) -> bool {
        matches!(ty, T_OPEN_REQ | T_CLOSE_REQ | T_DATA_C2S)
    }

    /// `sendAckForStream:` — UDP only.
    fn ack_seg(&mut self) {
        if !self.udp_transport {
            return;
        }
        let seq = self.next_send.checked_sub(1).unwrap_or(0);
        self.wq.push_back(OutSeg {
            meta: Meta {
                ty: T_ACK_C2S,
                sid: self.sid,
                seq,
                un_ack: self.next_recv,
                window: WINDOW,
                ..Default::default()
            },
            payload: Vec::new(),
        });
    }

    /// `dispatchParsedMeta:payload:` for the single client stream.
    fn dispatch(&mut self, meta: Meta, payload: Vec<u8>) {
        if meta.ty == T_DATA_S2C || meta.ty == T_ACK_S2C {
            self.ack_sent(meta.un_ack);
        }
        match meta.ty {
            T_OPEN_RESP => {
                self.send_buf.remove(&0);
                if meta.seq == self.next_recv {
                    self.next_recv = self.next_recv.wrapping_add(1);
                    if !payload.is_empty() {
                        self.on_payload(payload);
                    }
                }
                self.ack_seg();
            }
            T_CLOSE_REQ => {
                // `sendCloseResponseForSessionId:seq:` then finish.
                let seq = self.next_send;
                self.next_send = self.next_send.wrapping_add(1);
                self.wq.push_back(OutSeg {
                    meta: Meta {
                        ty: T_CLOSE_RESP,
                        sid: self.sid,
                        seq,
                        ..Default::default()
                    },
                    payload: Vec::new(),
                });
                self.peer_fin = true;
            }
            T_CLOSE_RESP => self.peer_fin = true,
            T_DATA_S2C => {
                if self.peer_fin {
                    // Stream is gone; late data is dropped like the binary's
                    // lookup miss on `protocolStreams`.
                    self.ack_seg();
                    return;
                }
                if meta.seq == self.next_recv {
                    self.next_recv = self.next_recv.wrapping_add(1);
                    if !payload.is_empty() {
                        self.on_payload(payload);
                    }
                    // `deliverBufferedPacketsForStream:` — drain in order.
                    while let Some(p) = self.recv_buf.remove(&self.next_recv) {
                        self.next_recv = self.next_recv.wrapping_add(1);
                        if !p.is_empty() {
                            self.on_payload(p);
                        }
                    }
                } else if meta.seq.wrapping_sub(self.next_recv) < 0x8000_0000 {
                    self.recv_buf.insert(meta.seq, payload);
                }
                self.ack_seg();
            }
            _ => {}
        }
    }

    /// `ackSentPacketsForStream:upToSeq:` — drop every pending seq < unAck.
    fn ack_sent(&mut self, un_ack: u32) {
        let keys: Vec<u32> = self.send_buf.keys().copied().collect();
        for k in keys {
            if k < un_ack {
                self.send_buf.remove(&k);
            }
        }
    }

    /// Feed stream/dgram plaintext through the SOCKS5 reply parser first.
    fn on_payload(&mut self, payload: Vec<u8>) {
        if !self.socks.done {
            self.socks_buf.extend_from_slice(&payload);
            self.socks_run();
            if !self.socks.done {
                return;
            }
            // Surplus beyond the reply belongs to the plain flow.
            let rest = std::mem::take(&mut self.socks_buf);
            self.deliver_plain(rest);
        } else {
            self.deliver_plain(payload);
        }
    }

    fn deliver_plain(&mut self, rest: Vec<u8>) {
        if rest.is_empty() {
            return;
        }
        match &mut self.plain {
            Plain::Stream(rx) => rx.extend(rest.iter().copied()),
            Plain::Dgram { buf, ready } => {
                buf.extend_from_slice(&rest);
                // `backendReadNextDatagram` — pull complete frames.
                loop {
                    if buf.len() < 4 {
                        break;
                    }
                    if buf[0] != 0 {
                        buf.clear();
                        break;
                    }
                    let body = u16::from_be_bytes([buf[1], buf[2]]) as usize;
                    if buf.len() < body + 4 {
                        break;
                    }
                    let hdr_ok = buf[body + 3] == 0xFF
                        && body >= 6
                        && buf[3] == 0
                        && buf[4] == 0
                        && buf[5] == 0;
                    if !hdr_ok {
                        buf.clear();
                        break;
                    }
                    let hdr = match buf[6] {
                        1 => 10,
                        3 => 7 + buf[7] as usize,
                        4 => 22,
                        _ => {
                            buf.clear();
                            break;
                        }
                    };
                    if body < hdr {
                        buf.clear();
                        break;
                    }
                    ready.push_back(buf[3 + hdr..3 + body].to_vec());
                    buf.drain(..body + 4);
                }
            }
        }
    }

    /// `backendReadData:` states 0-3 — consume the SOCKS5 reply head out of
    /// `socks_buf`, leaving the reply surplus in place for `on_payload`.
    fn socks_run(&mut self) {
        loop {
            match self.socks.state {
                0 => {
                    if self.socks_buf.len() < 3 {
                        return;
                    }
                    if self.socks_buf[0] != 5 {
                        self.dead = Some("mieru: bad socks5 reply version".into());
                        self.socks.rep = 255;
                        self.socks.state = 4;
                        self.socks.done = true;
                        self.socks_buf.clear();
                        return;
                    }
                    self.socks.rep = self.socks_buf[1];
                    self.socks_buf.drain(..3);
                    self.socks.state = 1;
                }
                1 => {
                    if self.socks_buf.is_empty() {
                        return;
                    }
                    let atyp = self.socks_buf[0];
                    self.socks_buf.drain(..1);
                    match atyp {
                        1 => {
                            self.socks.pending = 6;
                            self.socks.state = 3;
                        }
                        4 => {
                            self.socks.pending = 18;
                            self.socks.state = 3;
                        }
                        3 => self.socks.state = 2,
                        _ => {
                            self.dead = Some("mieru: bad atyp in reply".into());
                            self.socks.state = 4;
                            self.socks.done = true;
                            self.socks_buf.clear();
                            return;
                        }
                    }
                }
                2 => {
                    if self.socks_buf.is_empty() {
                        return;
                    }
                    self.socks.pending = self.socks_buf[0] as usize + 2;
                    self.socks_buf.drain(..1);
                    self.socks.state = 3;
                }
                3 => {
                    if self.socks_buf.len() < self.socks.pending {
                        return;
                    }
                    self.socks_buf.drain(..self.socks.pending);
                    self.socks.state = 4;
                    self.socks.done = true;
                    if self.socks.rep != 0 {
                        self.dead = Some(format!("mieru: proxy replied rep={}", self.socks.rep));
                    }
                    return;
                }
                _ => return,
            }
        }
    }

    /// `retransmitPendingUdpPackets` — fire every due send-buffer slot.
    /// Returns `Err` when the 20-transmission limit trips (session close).
    fn retransmit(&mut self, w: &mut dyn FnMut(&[u8]) -> io::Result<()>) -> io::Result<()> {
        if !self.udp_transport {
            return Ok(());
        }
        let now = Instant::now();
        let keys: Vec<u32> = self.send_buf.keys().copied().collect();
        for k in keys {
            let due = self
                .send_buf
                .get(&k)
                .map(|p| p.next_tx <= now)
                .unwrap_or(false);
            if !due {
                continue;
            }
            let mut meta = {
                let p = self.send_buf.get(&k).unwrap();
                if p.tx >= TX_LIMIT {
                    self.dead = Some("mieru udp retransmit limit reached".into());
                    return Err(io::Error::new(
                        io::ErrorKind::TimedOut,
                        "mieru udp retransmit limit reached",
                    ));
                }
                p.meta
            };
            if meta.ty == T_DATA_C2S {
                meta.un_ack = self.next_recv;
            }
            let wire = {
                let p = self.send_buf.get(&k).unwrap();
                self.serialize(&OutSeg {
                    meta,
                    payload: p.payload.clone(),
                })
                .map_err(|_| {
                    self.dead = Some("mieru udp retransmit serialize failed".into());
                    io::Error::new(
                        io::ErrorKind::InvalidData,
                        "mieru udp retransmit serialize failed",
                    )
                })?
            };
            {
                let p = self.send_buf.get_mut(&k).unwrap();
                p.meta = meta;
                p.tx += 1;
                p.rto_ms = (p.rto_ms.saturating_mul(2)).min(RTO_MAX_MS);
                p.next_tx = now + Duration::from_millis(p.rto_ms);
            }
            w(&wire)?;
        }
        Ok(())
    }

    /// `parseAvailableSegments` — drain `in_buf` of complete TCP frames.
    fn parse_tcp(&mut self) -> io::Result<()> {
        loop {
            let avail = self.in_buf.len() - self.in_off;
            let meta_len = self.recv_c.expected_meta();
            if avail < meta_len {
                return Ok(());
            }
            // Peek at the metadata without committing the implicit nonce.
            let wire = self.in_buf[self.in_off..self.in_off + meta_len].to_vec();
            let plain = self.recv_c.decrypt(&wire, false).map_err(|_| {
                self.dead = Some("mieru decrypt metadata failed".into());
                io::Error::new(io::ErrorKind::InvalidData, "mieru decrypt metadata failed")
            })?;
            let mut m32 = [0u8; META_LEN];
            if plain.len() != META_LEN {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "invalid mieru metadata",
                ));
            }
            m32.copy_from_slice(&plain);
            let meta = Meta::parse(&m32).ok_or_else(|| {
                io::Error::new(io::ErrorKind::InvalidData, "invalid mieru metadata")
            })?;
            let payload_ct = if meta.payload_len > 0 {
                meta.payload_len as usize + TAG_LEN
            } else {
                0
            };
            let total = meta_len + meta.prefix as usize + payload_ct + meta.suffix as usize;
            if avail < total {
                return Ok(());
            }
            // Commit the metadata decrypt, then the payload decrypt (next
            // implicit nonce each call — same as the sender).
            let plain = self.recv_c.decrypt(&wire, true).map_err(|_| {
                self.dead = Some("mieru decrypt metadata failed".into());
                io::Error::new(io::ErrorKind::InvalidData, "mieru decrypt metadata failed")
            })?;
            debug_assert_eq!(plain.len(), META_LEN);
            let payload = if meta.payload_len > 0 {
                let start = self.in_off + meta_len + meta.prefix as usize;
                let ct = self.in_buf[start..start + payload_ct].to_vec();
                self.recv_c.decrypt(&ct, true).map_err(|_| {
                    self.dead = Some("mieru decrypt payload failed".into());
                    io::Error::new(io::ErrorKind::InvalidData, "mieru decrypt payload failed")
                })?
            } else {
                Vec::new()
            };
            self.in_off += total;
            self.dispatch(meta, payload);
            // Compact like `prepareIncomingBufferForAppendingLength`.
            if self.in_off == self.in_buf.len() {
                self.in_buf.clear();
                self.in_off = 0;
            } else if self.in_off > 0x10000 {
                self.in_buf.drain(..self.in_off);
                self.in_off = 0;
            }
        }
    }

    /// `parseDatagramSegment:` — one UDP wire datagram. Any malformed packet
    /// is dropped (the binary logs and continues), never kills the session.
    fn parse_udp(&mut self, d: &[u8]) -> io::Result<()> {
        let meta_len = self.recv_c.expected_meta();
        if d.len() < meta_len {
            return Ok(());
        }
        let Ok(plain) = self.recv_c.decrypt(&d[..meta_len], true) else {
            return Ok(());
        };
        let mut m32 = [0u8; META_LEN];
        if plain.len() != META_LEN {
            return Ok(());
        }
        m32.copy_from_slice(&plain);
        let Some(meta) = Meta::parse(&m32) else {
            return Ok(());
        };
        let payload_ct = if meta.payload_len > 0 {
            meta.payload_len as usize + TAG_LEN
        } else {
            0
        };
        if d.len() != meta_len + meta.prefix as usize + payload_ct + meta.suffix as usize {
            return Ok(());
        }
        let payload = if meta.payload_len > 0 {
            let mut nonce = [0u8; NONCE_LEN];
            nonce.copy_from_slice(&d[..NONCE_LEN]);
            let start = meta_len + meta.prefix as usize;
            match self
                .recv_c
                .decrypt_with(&nonce, &d[start..start + payload_ct])
            {
                Ok(p) => p,
                Err(_) => return Ok(()),
            }
        } else {
            Vec::new()
        };
        self.dispatch(meta, payload);
        Ok(())
    }

    /// `wants_write`-equivalent: queued output, a partial wire write, or a
    /// retransmit already due.
    fn wants_write(&self) -> bool {
        if !self.wq.is_empty() || !self.pending_wire.is_empty() {
            return true;
        }
        let now = Instant::now();
        self.send_buf.values().any(|p| p.next_tx <= now)
    }
}

// ---------------------------------------------------------------------------
// Transport IO
// ---------------------------------------------------------------------------

enum Io {
    Tcp(Box<dyn Stream>),
    Udp(UdpSocket),
}

struct Inner {
    sess: Session,
    io: Io,
    srv_pattern_tcp_frag: bool,
    srv_pattern_sleep_ms: u64,
}

impl Inner {
    fn poll_socket(&self) -> crate::poller::Socket {
        match &self.io {
            Io::Tcp(t) => t.poll_socket().unwrap_or(usize::MAX as _),
            Io::Udp(u) => crate::poller::socket(u),
        }
    }

    /// `sendUdpWireData` / the TCP wire write: push one serialized segment.
    /// On TCP the bytes append to `pending_wire`; the nonblocking socket takes
    /// as much as fits now and the rest is drained by `wants_write` wakeups.
    fn send_wire(&mut self, wire: &[u8]) -> io::Result<()> {
        match &self.io {
            Io::Tcp(_) => {
                self.sess.pending_wire.extend_from_slice(wire);
                self.flush_pending()
            }
            Io::Udp(u) => {
                // `sendUdpWireData:` — errno!=EAGAIN kills with `mieru udp
                // send error`, a short datagram write with `mieru udp
                // partial send => %zd/%lu`.
                let n = u.send(wire).map_err(|e| {
                    io::Error::new(io::ErrorKind::Other, format!("mieru udp send error => {e}"))
                })?;
                if n != wire.len() {
                    return Err(io::Error::new(
                        io::ErrorKind::Other,
                        format!("mieru udp partial send => {n}/{}", wire.len()),
                    ));
                }
                Ok(())
            }
        }
    }

    fn flush_pending(&mut self) -> io::Result<()> {
        let Io::Tcp(t) = &mut self.io else {
            return Ok(());
        };
        while !self.sess.pending_wire.is_empty() {
            let n = self.sess.pending_wire.len().min(8192);
            match t.write(&self.sess.pending_wire[..n]) {
                Ok(0) => break,
                Ok(w) => {
                    self.sess.pending_wire.drain(..w);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => return Err(e),
            }
        }
        Ok(())
    }

    /// `maybeDequeueWrite` — drain the segment queue onto the transport.
    fn flush_queue(&mut self) -> io::Result<()> {
        while let Some(seg) = self.sess.wq.pop_front() {
            let wire = self.sess.serialize(&seg)?;
            if let Io::Udp(u) = &self.io {
                let n = u.send(&wire).map_err(|e| {
                    io::Error::new(io::ErrorKind::Other, format!("mieru udp send error => {e}"))
                })?;
                if n != wire.len() {
                    return Err(io::Error::new(
                        io::ErrorKind::Other,
                        format!("mieru udp partial send => {n}/{}", wire.len()),
                    ));
                }
                // `sendUdpPacket:` — ackable segments join send_buf.
                if Session::ackable(seg.meta.ty) {
                    let p = Pending {
                        meta: seg.meta,
                        payload: seg.payload.clone(),
                        tx: 1,
                        rto_ms: RTO_INIT_MS,
                        next_tx: Instant::now() + Duration::from_millis(RTO_INIT_MS),
                    };
                    self.sess.send_buf.insert(seg.meta.seq, p);
                }
            } else if self.srv_pattern_tcp_frag && wire.len() > 1 {
                // `writeTCPWire:` — optional traffic-pattern split.
                self.write_tcp_fragments(&wire)?;
            } else {
                self.send_wire(&wire)?;
            }
        }
        Ok(())
    }

    /// `writeNextTrafficPatternWireFragment` — split a wire packet into
    /// `sqrt`-sized random fragments with uniform sleeps.
    fn write_tcp_fragments(&mut self, wire: &[u8]) -> io::Result<()> {
        let total = wire.len();
        let mut off = 0usize;
        while off < total {
            let base = (total as f64).sqrt() as usize + 1;
            let half = total >> 1;
            let frag = if half > base {
                let span = half - base + 1;
                base + rand_below(span.min(u32::MAX as usize) as u32) as usize
            } else {
                base
            }
            .min(total - off);
            self.send_wire(&wire[off..off + frag])?;
            off += frag;
            if off < total && self.srv_pattern_sleep_ms > 0 {
                let ms = rand_below((self.srv_pattern_sleep_ms + 1).min(u32::MAX as u64) as u32);
                if ms > 0 {
                    std::thread::sleep(Duration::from_millis(ms as u64));
                }
            }
        }
        Ok(())
    }

    /// Drain the socket and parse whatever arrived.
    fn pump(&mut self) -> io::Result<()> {
        if let Some(e) = &self.sess.dead {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
        }
        // Retransmit due packets first (UDP).
        let mut send_err = None;
        self.sess.retransmit(&mut |wire| {
            if let Io::Udp(u) = &self.io {
                if let Err(e) = u.send(wire) {
                    send_err = Some(io::Error::new(
                        io::ErrorKind::Other,
                        format!("mieru udp send error => {e}"),
                    ));
                }
            }
            Ok(())
        })?;
        if let Some(e) = send_err {
            return Err(e);
        }
        self.flush_queue()?;
        match &mut self.io {
            Io::Tcp(t) => {
                let mut tmp = [0u8; 4096];
                loop {
                    match t.read(&mut tmp) {
                        Ok(0) => {
                            self.sess.peer_fin = true;
                            break;
                        }
                        Ok(n) => self.sess.in_buf.extend_from_slice(&tmp[..n]),
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(e) => return Err(e),
                    }
                }
                self.sess.parse_tcp()?;
            }
            Io::Udp(u) => {
                let mut tmp = [0u8; 65535];
                loop {
                    match u.recv(&mut tmp) {
                        Ok(0) => {
                            self.sess.dead = Some("mieru udp receive eof".into());
                            return Err(io::Error::new(
                                io::ErrorKind::UnexpectedEof,
                                "mieru udp receive eof",
                            ));
                        }
                        Ok(n) => {
                            let d = tmp[..n].to_vec();
                            self.sess.parse_udp(&d)?;
                        }
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(e) => {
                            self.sess.dead = Some(format!("mieru udp recv error => {e}"));
                            return Err(io::Error::new(
                                io::ErrorKind::Other,
                                format!("mieru udp recv error => {e}"),
                            ));
                        }
                    }
                }
            }
        }
        Ok(())
    }
}

// ---------------------------------------------------------------------------
// Backend plumbing: connect + handshake
// ---------------------------------------------------------------------------

/// `[0x05][cmd][0x00][atyp|addr|port]` — the request carried in the open
/// segment's payload.
fn socks_request(addr: &[u8], datagram: bool) -> Vec<u8> {
    let mut v = Vec::with_capacity(3 + addr.len());
    v.push(5);
    v.push(if datagram { 3 } else { 1 });
    v.push(0);
    v.extend_from_slice(addr);
    v
}

/// Drive a session until the SOCKS5 reply has been consumed (or the deadline
/// passes). The socket is still blocking here.
fn handshake(inner: &mut Inner, deadline: Instant) -> io::Result<()> {
    loop {
        inner.pump()?;
        if inner.sess.dead.is_some() {
            return Err(io::Error::new(
                io::ErrorKind::ConnectionRefused,
                inner.sess.dead.clone().unwrap(),
            ));
        }
        if inner.sess.socks.done {
            return Ok(());
        }
        if Instant::now() > deadline {
            return Err(io::Error::new(
                io::ErrorKind::TimedOut,
                "mieru: handshake timed out",
            ));
        }
        // Blocking wait for the next packet: poll with a 50ms slice so the
        // UDP retransmit timers keep running.
        let sock = inner.poll_socket();
        let mut fds = [crate::poller::PollFd::new(sock, crate::poller::POLLIN)];
        let _ = crate::poller::poll(&mut fds, 50);
    }
}

fn open(srv: &Server, target_addr: &[u8], datagram: bool) -> io::Result<Inner> {
    open_over(srv, None, target_addr, datagram)
}

/// `open` parameterised on the carrier: a chained exit's pipe arrives
/// through `over`, the same seam `dial_over` uses for stream flows.
fn open_over(
    srv: &Server,
    over: Option<Box<dyn Stream>>,
    target_addr: &[u8],
    datagram: bool,
) -> io::Result<Inner> {
    // `[server.proto isEqualToString:@"udp"]` — exact match in the binary.
    let udp = srv.proto == "udp";
    let mut sess = Session::new(srv, udp, datagram);
    let req = socks_request(target_addr, datagram);
    sess.write_payload(&req);
    let pattern = TrafficPattern::parse(&srv.obfs_param);
    let (frag, sleep) = pattern
        .as_ref()
        .map(|p| (p.tcp_frag_enable, p.tcp_frag_max_sleep_ms))
        .unwrap_or((false, 0));
    let io = if let Some(t) = over {
        Io::Tcp(t)
    } else if udp {
        let u = UdpSocket::bind(if srv.host.contains(':') {
            "[::]:0"
        } else {
            "0.0.0.0:0"
        })?;
        let addr = crate::dns_tunnel::resolve_udp_dial(&srv.dial_host(), srv.final_port())
            .map_err(|_| io::Error::new(io::ErrorKind::NotFound, "mieru: resolve empty"))?;
        u.connect(addr)?;
        crate::poller::udp_no_connreset(&u);
        Io::Udp(u)
    } else {
        let t = crate::chain_proxy::connect_server(srv)?;
        Io::Tcp(srv.shadow_tls_over(t)?)
    };
    let mut inner = Inner {
        sess,
        io,
        srv_pattern_tcp_frag: frag,
        srv_pattern_sleep_ms: sleep,
    };
    // The pump loops on WouldBlock — nonblocking must be set before the
    // synchronous handshake drive.
    match &inner.io {
        Io::Tcp(t) => t.set_nonblocking(true)?,
        Io::Udp(u) => u.set_nonblocking(true)?,
    }
    let deadline = Instant::now() + Duration::from_millis(HANDSHAKE_MS);
    handshake(&mut inner, deadline)?;
    Ok(inner)
}

// ---------------------------------------------------------------------------
// Stream / Datagrams wrappers
// ---------------------------------------------------------------------------

struct MieruStream {
    inner: Arc<Mutex<Inner>>,
}

impl Read for MieruStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut i = self.inner.lock().expect("mieru session");
        loop {
            if let Plain::Stream(rx) = &mut i.sess.plain {
                if !rx.is_empty() {
                    let n = rx.len().min(buf.len());
                    for (j, b) in rx.drain(..n).enumerate() {
                        buf[j] = b;
                    }
                    return Ok(n);
                }
            }
            if i.sess.peer_fin {
                return Ok(0);
            }
            if let Some(e) = &i.sess.dead {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
            }
            i.pump()?;
            if let Plain::Stream(rx) = &mut i.sess.plain {
                if rx.is_empty() {
                    return Err(io::Error::new(io::ErrorKind::WouldBlock, "mieru: no data"));
                }
            }
        }
    }
}

impl Write for MieruStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut i = self.inner.lock().expect("mieru session");
        if let Some(e) = &i.sess.dead {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
        }
        i.sess.write_payload(buf);
        i.flush_queue()?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut i = self.inner.lock().expect("mieru session");
        i.flush_queue()?;
        i.pump()
    }
}

impl Stream for MieruStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(MieruStream {
            inner: Arc::clone(&self.inner),
        }))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut i = self.inner.lock().expect("mieru session");
        i.sess.enqueue_close();
        i.flush_queue()
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        let i = self.inner.lock().expect("mieru session");
        match &i.io {
            Io::Tcp(t) => t.set_nonblocking(on),
            Io::Udp(u) => u.set_nonblocking(on),
        }
    }

    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(self.inner.lock().expect("mieru session").poll_socket())
    }

    fn wants_write(&self) -> bool {
        self.inner.lock().expect("mieru session").sess.wants_write()
    }
}

impl Drop for MieruStream {
    /// `closeStreamWithId:` on teardown — best-effort close request.
    fn drop(&mut self) {
        if let Ok(mut i) = self.inner.lock() {
            i.sess.enqueue_close();
            let _ = i.flush_queue();
        }
    }
}

struct MieruUdp {
    inner: Arc<Mutex<Inner>>,
}

impl Datagrams for MieruUdp {
    /// `backendWriteData:` — `wrapDatagram:` then stream write.
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut i = self.inner.lock().expect("mieru session");
        if let Some(e) = &i.sess.dead {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
        }
        // wrapDatagram: [0][len:2BE][000][atyp|addr|port][payload][0xFF]
        let addr = i.sess.dest_addr.clone();
        let body = 3 + addr.len() + data.len();
        if body > 0xFFFF {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "mieru: datagram too large",
            ));
        }
        let mut frame = Vec::with_capacity(body + 4);
        frame.push(0);
        frame.extend_from_slice(&(body as u16).to_be_bytes());
        frame.extend_from_slice(&[0, 0, 0]);
        frame.extend_from_slice(&addr);
        frame.extend_from_slice(data);
        frame.push(0xFF);
        i.sess.write_payload(&frame);
        i.flush_queue()
    }

    /// `backendReadData:` state 4 for datagrams — `backendReadNextDatagram`.
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut i = self.inner.lock().expect("mieru session");
        i.pump()?;
        if let Some(e) = &i.sess.dead {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
        }
        if let Plain::Dgram { ready, .. } = &mut i.sess.plain {
            if let Some(p) = ready.pop_front() {
                let n = p.len().min(buf.len());
                buf[..n].copy_from_slice(&p[..n]);
                return Ok(n);
            }
        }
        if i.sess.peer_fin {
            return Err(io::Error::new(
                io::ErrorKind::ConnectionAborted,
                "mieru: closed",
            ));
        }
        Err(io::Error::new(
            io::ErrorKind::WouldBlock,
            "mieru: no datagram",
        ))
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(self.inner.lock().expect("mieru session").poll_socket())
    }

    fn wants_write(&self) -> bool {
        self.inner.lock().expect("mieru session").sess.wants_write()
    }
}

impl Drop for MieruUdp {
    /// Close like the stream does: emit the close request best-effort.
    fn drop(&mut self) {
        if let Ok(mut i) = self.inner.lock() {
            i.sess.enqueue_close();
            let _ = i.flush_queue();
        }
    }
}

// ---------------------------------------------------------------------------
// Backend factory
// ---------------------------------------------------------------------------

struct Mieru {
    srv: Server,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    Ok(Box::new(Mieru { srv: srv.clone() }))
}

impl Backend for Mieru {
    fn name(&self) -> &str {
        "Mieru"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port_s) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad target {target}"))
        })?;
        let host = host
            .strip_prefix('[')
            .and_then(|h| h.strip_suffix(']'))
            .unwrap_or(host);
        let port: u16 = port_s.parse().map_err(|_| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad port {port_s}"))
        })?;
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let inner = open(&self.srv, &addr, false)?;
        Ok(Box::new(MieruStream {
            inner: Arc::new(Mutex::new(inner)),
        }))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut inner = open(&self.srv, &addr, true)?;
        inner.sess.dest_addr = addr;
        Ok(Box::new(MieruUdp {
            inner: Arc::new(Mutex::new(inner)),
        }))
    }

    /// `socketWithServer:`'s `supportsRelay` arm — a TCP-mode mieru's
    /// datagram session rides the forward hop's pipe (`DLWTcpRelaySocket`).
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut inner = open_over(&self.srv, Some(transport), &addr, true)?;
        inner.sess.dest_addr = addr;
        Ok(Box::new(MieruUdp {
            inner: Arc::new(Mutex::new(inner)),
        }))
    }

    /// `udp && supportsUdp` — only the TCP transport can ride a chained
    /// stream; `proto=udp` keeps its own UDP socket.
    fn udp_over_transport(&self) -> bool {
        self.srv.proto != "udp"
    }
}

// ---------------------------------------------------------------------------
// Regression tests - codec, framing, session state, pattern shaping.
// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::Instant as StdInstant;

    fn srv(over: impl Fn(&mut Server)) -> Server {
        let mut s = Server::default();
        s.host = "127.0.0.1".into();
        s.port = 2999;
        s.user = "alice".into();
        s.password = "secret".into();
        over(&mut s);
        s
    }

    #[test]
    fn metadata_roundtrips_for_session_and_data_types() {
        let m = Meta {
            ty: T_OPEN_REQ,
            sid: 0x11223344,
            seq: 7,
            status: 0xAB,
            payload_len: 513,
            suffix: 9,
            ..Default::default()
        };
        let b = m.marshal(1_700_000_061);
        assert_eq!(b[0], 2);
        assert_eq!(&b[2..6], &((1_700_000_061u64 / 60) as u32).to_be_bytes());
        assert_eq!(&b[6..10], &0x11223344u32.to_be_bytes());
        assert_eq!(&b[10..14], &7u32.to_be_bytes());
        assert_eq!(b[14], 0xAB);
        assert_eq!(&b[15..17], &513u16.to_be_bytes());
        assert_eq!(b[17], 9);
        assert_eq!(Meta::parse(&b).unwrap(), m);

        let d = Meta {
            ty: T_DATA_C2S,
            sid: 1,
            seq: 2,
            un_ack: 3,
            window: 4,
            fragment: 5,
            prefix: 6,
            payload_len: 7,
            suffix: 8,
            ..Default::default()
        };
        let b = d.marshal(60);
        assert_eq!(&b[14..18], &3u32.to_be_bytes());
        assert_eq!(&b[18..20], &4u16.to_be_bytes());
        assert_eq!(b[20], 5);
        assert_eq!(b[21], 6);
        assert_eq!(&b[22..24], &7u16.to_be_bytes());
        assert_eq!(b[24], 8);
        assert_eq!(Meta::parse(&b).unwrap(), d);
    }

    #[test]
    fn metadata_rejects_types_outside_2_to_9() {
        for ty in [0u8, 1, 10, 11, 255] {
            let mut b = [0u8; META_LEN];
            b[0] = ty;
            assert!(Meta::parse(&b).is_none(), "type {ty} must be rejected");
        }
        for ty in 2u8..=9 {
            let mut b = [0u8; META_LEN];
            b[0] = ty;
            assert!(Meta::parse(&b).is_some(), "type {ty} must parse");
        }
    }

    #[test]
    fn key_schedule_matches_independent_pbkdf2() {
        // Python hashlib.pbkdf2_hmac("sha256", sha256(b"secret\x00alice"),
        // sha256(u64be(1700000040)), 64, 32).
        let hp = hashed_password("alice", "secret");
        assert_eq!(
            hex(&hp),
            "67b378bdeeeb08cba0d9b00d6087d4b5873da34042df8d02a50a30d22982780c"
        );
        let salts = time_salts(1_700_000_000);
        assert_eq!(
            hex(&salts[0]),
            "bf71147373a00aa9438b806fc65fef28ecd092f6ea992578e28dbbaeb914fa61"
        );
        assert_eq!(
            hex(&salts[1]),
            "a93a74ae995047bb8ec3d7f2584a97d4bfffe25c81d83d19552e1bee60cda822"
        );
        assert_eq!(
            hex(&salts[2]),
            "2112b9b256a032448e53a023924713e19f9fef67e59cb6448bd3faff128f485d"
        );
        // The client encrypts under index 1 - the rounded-current bucket.
        let key = derive_key(&hp, &salts[1]);
        assert_eq!(
            hex(&key),
            "5a6f31e64d069e26a69872e574c1fac00d5bad8595de4f01744b11ea596c315a"
        );
    }

    #[test]
    fn implicit_nonce_advances_and_first_packet_carries_it() {
        let mut c = Cipher::client("alice", "secret", false, None, false);
        let w1 = c.encrypt(b"meta").unwrap();
        assert_eq!(w1.len(), NONCE_LEN + 4 + TAG_LEN);
        let w2 = c.encrypt(b"more").unwrap();
        assert_eq!(w2.len(), 4 + TAG_LEN);

        let mut r = c.peer();
        let p1 = r.decrypt(&w1, true).unwrap();
        assert_eq!(p1, b"meta");
        let p2 = r.decrypt(&w2, true).unwrap();
        assert_eq!(p2, b"more");
        // A non-commit peek must leave the nonce state untouched.
        let mut r2 = c.peer();
        let pk = r2.decrypt(&w1, false).unwrap();
        assert_eq!(pk, b"meta");
        let pk2 = r2.decrypt(&w1, true).unwrap();
        assert_eq!(pk2, b"meta");
    }

    #[test]
    fn stateless_cipher_prepends_fresh_nonce_each_time() {
        let mut c = Cipher::client("alice", "secret", true, None, false);
        let w1 = c.encrypt(b"x").unwrap();
        let w2 = c.encrypt(b"x").unwrap();
        assert_eq!(w1.len(), NONCE_LEN + 1 + TAG_LEN);
        assert_ne!(&w1[..NONCE_LEN], &w2[..NONCE_LEN]);
        let mut r = c.peer();
        assert_eq!(r.decrypt(&w1, true).unwrap(), b"x");
        assert_eq!(r.decrypt(&w2, true).unwrap(), b"x");
    }

    #[test]
    fn user_hint_stamps_nonce_tail() {
        // ota -> nonce[20..24] = SHA256(user || nonce[0..16])[0..4].
        let mut c = Cipher::client("alice", "secret", true, None, true);
        let w = c.encrypt(b"hi").unwrap();
        let nonce = &w[..NONCE_LEN];
        let mut v = b"alice".to_vec();
        v.extend_from_slice(&nonce[..16]);
        let md = sha256(&v);
        assert_eq!(&nonce[20..24], &md[..4]);
    }

    #[test]
    fn default_pattern_rewrites_first_eight_bytes_to_common64() {
        let mut c = Cipher::client("alice", "secret", true, None, false);
        let w = c.encrypt(b"x").unwrap();
        for b in &w[..8] {
            assert!(
                COMMON64.contains(b),
                "byte {b:#x} outside the common64 alphabet"
            );
        }
    }

    #[test]
    fn traffic_pattern_decodes_the_protobuf_blob() {
        // seed=42, unlockAll=1, tcpFrag{enable=1,sleep=10},
        // nonce{type=2,applyAll=1,min=8,max=12}
        let p = TrafficPattern::parse("CCoQARoECAEQCiIICAIQARgIIAw").unwrap();
        assert_eq!(p.seed, 42);
        assert!(p.unlock_all);
        assert!(p.tcp_frag_enable);
        assert_eq!(p.tcp_frag_max_sleep_ms, 10);
        assert_eq!(p.nonce_type, 2);
        assert!(p.nonce_apply_all);
        assert_eq!(p.nonce_min, 8);
        assert_eq!(p.nonce_max, 12);
        // Malformed inputs are rejected, not defaulted.
        assert!(TrafficPattern::parse("!!!").is_none());
        assert!(TrafficPattern::parse("").is_none());
    }

    #[test]
    fn udp_wire_packet_shares_one_nonce_and_round_trips() {
        let s = srv(|_| {});
        let mut sess = Session::new(&s, true, false);
        sess.write_payload(b"hello");
        let seg = sess.wq.pop_front().unwrap();
        assert_eq!(seg.meta.ty, T_OPEN_REQ);
        let wire = sess.serialize(&seg).unwrap();
        let nonce: [u8; NONCE_LEN] = wire[..NONCE_LEN].try_into().unwrap();
        let peer = sess.send_c.peer();
        let meta_plain = peer
            .decrypt_with(&nonce, &wire[NONCE_LEN..NONCE_LEN + META_CT])
            .unwrap();
        let meta = Meta::parse(&meta_plain.try_into().unwrap()).unwrap();
        assert_eq!(meta.ty, T_OPEN_REQ);
        assert_eq!(meta.sid, sess.sid);
        assert_eq!(meta.seq, 0);
        assert_eq!(meta.payload_len as usize, 5);
        let pt = peer
            .decrypt_with(&nonce, &wire[NONCE_LEN + META_CT..])
            .unwrap();
        assert_eq!(pt, b"hello");
    }

    #[test]
    fn tcp_wire_packets_use_one_implicit_nonce() {
        let s = srv(|_| {});
        let mut sess = Session::new(&s, false, false);
        sess.write_payload(b"ping");
        let s1 = sess.wq.pop_front().unwrap();
        let w1 = sess.serialize(&s1).unwrap();
        sess.write_payload(b"pong");
        let s2 = sess.wq.pop_front().unwrap();
        let w2 = sess.serialize(&s2).unwrap();
        // First wire packet carries nonce || meta_ct || payload_ct.
        assert_eq!(w1.len(), NONCE_LEN + META_CT + 4 + TAG_LEN);
        // Second carries only meta_ct || payload_ct.
        assert_eq!(w2.len(), META_CT + 4 + TAG_LEN);
    }

    #[test]
    fn wrapdatagram_and_readnext_are_inverse() {
        let mut sess = Session::new(&srv(|_| {}), true, true);
        sess.socks.done = true;
        let addr = encode_addr_parts("93.184.216.34", 53).unwrap();
        let body = 3 + addr.len() + 3;
        let mut frame = vec![0u8];
        frame.extend_from_slice(&(body as u16).to_be_bytes());
        frame.extend_from_slice(&[0, 0, 0]);
        frame.extend_from_slice(&addr);
        frame.extend_from_slice(b"abc");
        frame.push(0xFF);
        sess.deliver_plain(frame);
        match &mut sess.plain {
            Plain::Dgram { ready, .. } => {
                assert_eq!(ready.pop_front().unwrap(), b"abc");
            }
            _ => panic!("dgram flow expected"),
        }
    }

    #[test]
    fn socks_reply_state_machine_consumes_across_chunks() {
        let mut sess = Session::new(&srv(|_| {}), false, false);
        sess.on_payload(vec![0x05, 0x00]);
        assert!(!sess.socks.done);
        sess.on_payload(vec![0x00, 0x01, 1, 2, 3, 4, 0, 80]);
        assert!(sess.socks.done);
        assert!(sess.dead.is_none());
        sess.on_payload(b"DATA".to_vec());
        match &mut sess.plain {
            Plain::Stream(rx) => assert_eq!(Vec::from_iter(rx.drain(..)), b"DATA"),
            _ => panic!("stream flow expected"),
        }
    }

    #[test]
    fn socks_reply_failure_is_fatal() {
        let mut sess = Session::new(&srv(|_| {}), false, false);
        sess.on_payload(vec![0x05, 0x07, 0x00, 0x01, 0, 0, 0, 0, 0, 0]);
        assert!(sess.socks.done);
        assert!(sess.dead.is_some());
    }

    #[test]
    fn udp_out_of_order_data_is_buffered_then_delivered() {
        let mut sess = Session::new(&srv(|_| {}), true, false);
        sess.socks.done = true;
        sess.opened = true;
        sess.next_recv = 1;
        // seq 2 arrives before seq 1 -> buffered; seq 1 drains both in order.
        sess.dispatch(
            Meta {
                ty: T_DATA_S2C,
                sid: sess.sid,
                seq: 2,
                payload_len: 1,
                ..Default::default()
            },
            b"C".to_vec(),
        );
        match &sess.plain {
            Plain::Stream(rx) => assert!(rx.is_empty()),
            _ => panic!(),
        }
        sess.dispatch(
            Meta {
                ty: T_DATA_S2C,
                sid: sess.sid,
                seq: 1,
                payload_len: 1,
                ..Default::default()
            },
            b"B".to_vec(),
        );
        match &sess.plain {
            Plain::Stream(rx) => assert_eq!(Vec::from_iter(rx.clone()), b"BC"),
            _ => panic!(),
        }
        assert_eq!(sess.next_recv, 3);
        let acks: Vec<u8> = sess.wq.iter().map(|s| s.meta.ty).collect();
        assert_eq!(acks, vec![T_ACK_C2S, T_ACK_C2S]);
    }

    #[test]
    fn ack_clears_send_buffer_below_unack() {
        let mut sess = Session::new(&srv(|_| {}), true, false);
        for seq in 0..3u32 {
            sess.send_buf.insert(
                seq,
                Pending {
                    meta: Meta {
                        ty: T_DATA_C2S,
                        seq,
                        ..Default::default()
                    },
                    payload: Vec::new(),
                    tx: 1,
                    rto_ms: RTO_INIT_MS,
                    next_tx: Instant::now(),
                },
            );
        }
        sess.dispatch(
            Meta {
                ty: T_ACK_S2C,
                sid: sess.sid,
                seq: 0,
                un_ack: 2,
                ..Default::default()
            },
            Vec::new(),
        );
        let left: Vec<u32> = sess.send_buf.keys().copied().collect();
        assert_eq!(left, vec![2]);
    }

    #[test]
    fn open_request_caps_payload_at_1024_then_chunks_data() {
        let mut sess = Session::new(&srv(|_| {}), false, false);
        sess.write_payload(&vec![0xABu8; 3000]);
        assert_eq!(sess.wq[0].meta.ty, T_OPEN_REQ);
        assert_eq!(sess.wq[0].meta.payload_len as usize, MAX_OPEN_PAYLOAD);
        assert_eq!(sess.wq[1].meta.ty, T_DATA_C2S);
        assert_eq!(
            sess.wq[1].meta.payload_len as usize,
            3000 - MAX_OPEN_PAYLOAD
        );
    }

    #[test]
    fn udp_retransmit_backoff_doubles() {
        let mut sess = Session::new(&srv(|_| {}), true, false);
        sess.send_buf.insert(
            0,
            Pending {
                meta: Meta {
                    ty: T_DATA_C2S,
                    seq: 0,
                    ..Default::default()
                },
                payload: b"x".to_vec(),
                tx: 1,
                rto_ms: RTO_INIT_MS,
                next_tx: Instant::now() - Duration::from_millis(1),
            },
        );
        let mut sent: Vec<Vec<u8>> = Vec::new();
        sess.retransmit(&mut |w| {
            sent.push(w.to_vec());
            Ok(())
        })
        .unwrap();
        assert_eq!(sent.len(), 1);
        let p = &sess.send_buf[&0];
        assert_eq!(p.tx, 2);
        assert_eq!(p.rto_ms, 1000);
    }

    #[test]
    fn tcp_fragment_lengths_stay_within_bounds() {
        for total in [2usize, 100, 1337, 65535] {
            let mut remaining = total;
            while remaining > 0 {
                let base = (total as f64).sqrt() as usize + 1;
                let half = total >> 1;
                let frag = if half > base {
                    base + rand_below((half - base + 1) as u32) as usize
                } else {
                    base
                }
                .min(remaining);
                assert!(frag >= 1 && frag <= remaining);
                remaining -= frag;
            }
        }
    }

    fn interop_server() -> Server {
        let ep = std::env::var("SHADOWCORE_MIERU_ENDPOINT")
            .expect("set SHADOWCORE_MIERU_ENDPOINT=host:port (scripts/interop.sh does)");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.user = std::env::var("SHADOWCORE_MIERU_USER").unwrap_or_else(|_| "alice".into());
        s.password = std::env::var("SHADOWCORE_MIERU_PASSWORD").unwrap_or_else(|_| "secret".into());
        s.proto = std::env::var("SHADOWCORE_MIERU_TRANSPORT").unwrap_or_else(|_| "tcp".into());
        s.obfs_param = std::env::var("SHADOWCORE_MIERU_TRAFFIC").unwrap_or_else(|_| String::new());
        s.ota = std::env::var("SHADOWCORE_MIERU_OTA").unwrap_or_default() == "1";
        s
    }

    fn read_to_marker<S: Read>(mut s: S, marker: &[u8]) -> Vec<u8> {
        let deadline = StdInstant::now() + crate::testscale::dur_secs(20 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        while StdInstant::now() < deadline {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(marker.len()).any(|w| w == marker) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5))
                }
                Err(e) => panic!("mieru interop read: {e}"),
            }
        }
        got
    }

    /// TCP leg: open session -> socks5 CONNECT -> HTTP through real mita.
    #[test]
    #[ignore = "needs a mita peer: run scripts/interop.sh"]
    fn mieru_reaches_the_origin_through_a_node() {
        let s = interop_server();
        let target = std::env::var("SHADOWCORE_MIERU_TARGET")
            .expect("set SHADOWCORE_MIERU_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: mita.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// Throughput/latency probe: 8 MiB ramp through the node, byte-verified.
    /// Prints MB/s and time-to-first-byte so the perf step leaves evidence.
    #[test]
    #[ignore = "needs a mita peer + origin: run scripts/interop.sh"]
    fn mieru_perf_ramp_through_a_node() {
        let s = interop_server();
        let target = std::env::var("SHADOWCORE_MIERU_TARGET")
            .expect("set SHADOWCORE_MIERU_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let t0 = StdInstant::now();
        let mut conn = backend.dial(&target).expect("dial");
        let dial_ms = t0.elapsed().as_secs_f64() * 1000.0;
        conn.write_all(
            b"GET /big?n=8388608 HTTP/1.1\r\nHost: mita.test\r\nConnection: close\r\n\r\n",
        )
        .expect("write");
        conn.flush().expect("flush");
        let deadline = StdInstant::now() + crate::testscale::dur_secs(120 as u64);
        let mut got = Vec::with_capacity(8 << 20);
        let mut ttfb = None;
        let mut buf = [0u8; 65536];
        while StdInstant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    if ttfb.is_none() {
                        ttfb = Some(t0.elapsed());
                    }
                    got.extend_from_slice(&buf[..n]);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(e) => panic!("mieru perf read: {e}"),
            }
        }
        let secs = t0.elapsed().as_secs_f64();
        // Skip HTTP headers; verify the ramp tail-to-head determinism.
        let body_at = got
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .map(|i| i + 4)
            .unwrap_or(0);
        let body = &got[body_at..];
        let ok = body.iter().enumerate().all(|(i, b)| *b == (i % 251) as u8);
        eprintln!(
            "mieru perf: {} bytes body in {:.2}s = {:.2} MB/s, dial={:.1}ms, ttfb={:?}, ramp_ok={}",
            body.len(),
            secs,
            body.len() as f64 / secs / 1e6,
            dial_ms,
            ttfb,
            ok
        );
        assert_eq!(body.len(), 8 << 20, "short body: {} bytes", body.len());
        assert!(ok, "ramp content mismatch");
    }

    /// UDP leg: cmd=3 association, echo round-trip through real mita. The
    /// session's own ARQ retransmits the datagram until it lands.
    #[test]
    #[ignore = "needs a mita peer: run scripts/interop.sh"]
    fn mieru_carries_a_datagram_both_ways_through_a_node() {
        let s = interop_server();
        let target = std::env::var("SHADOWCORE_MIERU_UDP_TARGET")
            .expect("set SHADOWCORE_MIERU_UDP_TARGET=host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-MIERU-DGRAM";
        chan.send(MSG).expect("send the datagram");
        let deadline = StdInstant::now() + crate::testscale::dur_secs(30 as u64);
        let mut resend = StdInstant::now() + crate::testscale::dur_ms(1200 as u64);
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
                        "mieru: no datagram within the deadline"
                    );
                    if StdInstant::now() > resend {
                        // Application-level resend alongside ARQ, matching the
                        // binary's callers resubmitting on timeout.
                        let _ = chan.send(MSG);
                        resend = StdInstant::now() + crate::testscale::dur_ms(1200 as u64);
                    }
                    std::thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("mieru: recv through the node: {e}"),
            }
        }
    }

    fn hex(b: &[u8]) -> String {
        b.iter().map(|x| format!("{x:02x}")).collect()
    }
}
