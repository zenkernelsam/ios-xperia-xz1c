//! ShadowsocksR (`DLWSSRBackend`): the PacketTunnel clone of the embedded
//! ssr-libev suite. Evidence is `analysis/.ida-mcp/raw` plus live IDA
//! decompilation; behaviour follows the binary, not the mac tree.
//!
//! Pipeline the backend builds (`encryptBuffer` / `backendReadData`):
//!
//! ```text
//! write:  payload -> proto.client_pre_encrypt -> ss cipher -> obfs.client_encode -> wire
//! read:   wire -> obfs.client_decode -> ss cipher -> proto.client_post_decrypt -> payload
//! ```
//!
//! `sub_10017AAB8(obfs, proto)` constructs both sides from one name table
//! (`new_obfs_class`): proto classes fill vtable slots 6/9/10/11
//! (pre/post encrypt + udp), obfs classes fill slots 7/8 (encode/decode).

pub mod auth_chain;
pub mod cipher;
pub mod obfs;
pub mod proto;

use md5::{Digest, Md5};
use sha1::Sha1;

/// `server_info`: the per-server context every obfs/proto receives in
/// `set_server_info`. Field order follows the struct the binary writes
/// (`host`, `param`, `key`, `key_len`, `tcp_mss`, `overhead`).
#[derive(Clone)]
pub struct ServerInfo {
    /// Server host name, used by http_simple's `Host:` and tls1.2's SNI.
    pub host: String,
    /// Server port; http_simple elides it from `Host:` when it is 80.
    pub port: u16,
    /// `param` (`obfsParam`/`protoParam`) — `uid:key` for the auth family.
    pub param: String,
    /// `obfs_param` kept separately so each side can see both strings.
    pub obfs_param: String,
    /// Master key material (`bytes_to_key(password)`), `key_len` bytes.
    pub key: Vec<u8>,
    /// The send-side cipher iv (`server_info.iv`): the backend fills it after
    /// the encryptor picks one; auth protos hmac `iv‖buf`, auth_chain seeds
    /// its size tables and aca keys from it.
    pub iv: Vec<u8>,
    /// `g_tcp_mss`: 1452 in the relay init path.
    pub tcp_mss: u16,
    /// Protocol overhead, filled by `get_overhead` then adjusted by the
    /// auth_chain peer's first packet.
    pub overhead: u16,
}

/// `init_shift128plus` / `xorshift128plus`: the shared RNG, time-seeded once.
///
/// ```text
/// s1' = s0 ^ (s0 << 23); s1 = s1' ^ s1'>>17 ^ s1 ^ s1>>26 ; ret = s1 + s1_old
/// ```
/// (the exact recurrence in `_xorshift128plus`).
#[derive(Clone)]
pub struct XorShift {
    s0: u64,
    s1: u64,
}

impl XorShift {
    /// `init_shift128plus`: both state words from `time(0)`.
    pub fn seeded() -> XorShift {
        let t = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_secs())
            .unwrap_or(0);
        XorShift {
            s0: t,
            s1: t.wrapping_shl(32) | t,
        }
    }

    /// `shift128plus_init_from_bin`: seed from the first 16 bytes of `bin`
    /// (short input is zero-padded by the binary's copy).
    pub fn from_bin(bin: &[u8]) -> XorShift {
        let mut b = [0u8; 16];
        b[..bin.len().min(16)].copy_from_slice(&bin[..bin.len().min(16)]);
        XorShift {
            s0: u64::from_le_bytes(b[..8].try_into().unwrap()),
            s1: u64::from_le_bytes(b[8..].try_into().unwrap()),
        }
    }

    /// `shift128plus_init_from_bin_datalen`: seed from `bin` whose first two
    /// bytes are replaced by `datalen` (u16 LE), then step the generator a
    /// fixed four times (`v11 = 4; do { … } while (--v11)`).
    pub fn from_bin_datalen(bin: &[u8], datalen: usize) -> XorShift {
        let mut b = [0u8; 16];
        b[..bin.len().min(16)].copy_from_slice(&bin[..bin.len().min(16)]);
        b[..2].copy_from_slice(&(datalen as u16).to_le_bytes());
        let mut r = XorShift::from_bin(&b);
        for _ in 0..4 {
            r.next();
        }
        r
    }

    pub fn next(&mut self) -> u64 {
        let s1 = self.s0;
        let s0 = self.s1;
        self.s0 = s0;
        self.s1 = s0 ^ (s0 >> 26) ^ ((s1 ^ (s1 << 23)) >> 17) ^ s1 ^ (s1 << 23);
        self.s1.wrapping_add(s0)
    }
}

/// The process-wide generator `init_shift128plus` seeds lazily. Protocol
/// padding draws from a per-connection seeded copy only in auth_chain; every
/// other site uses this shared one, protected so `Send` streams can use it.
static SHARED_RNG: std::sync::Mutex<Option<XorShift>> = std::sync::Mutex::new(None);

/// `xorshift128plus()` against the shared, time-seeded state.
pub fn rand() -> u64 {
    let mut g = SHARED_RNG.lock().unwrap();
    g.get_or_insert_with(XorShift::seeded).next()
}

/// `getrandom` bytes — `arc4random_buf`.
pub fn rand_bytes(buf: &mut [u8]) {
    if getrandom::fill(buf).is_err() {
        for b in buf.iter_mut() {
            *b = rand() as u8;
        }
    }
}

pub fn rand_vec(n: usize) -> Vec<u8> {
    let mut v = vec![0u8; n];
    rand_bytes(&mut v);
    v
}

/// `time(0)` truncated to u32 — the auth timestamps.
pub fn now_secs32() -> u32 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs() as u32)
        .unwrap_or(0)
}

/// `obfs_init_crc32_table`: reflected CRC-32, poly `0xEDB88320`.
fn crc32_table() -> &'static [u32; 256] {
    static T: std::sync::OnceLock<[u32; 256]> = std::sync::OnceLock::new();
    T.get_or_init(|| {
        let mut t = [0u32; 256];
        for (i, e) in t.iter_mut().enumerate() {
            let mut c = i as u32;
            for _ in 0..8 {
                c = if c & 1 != 0 {
                    0xEDB8_8320 ^ (c >> 1)
                } else {
                    c >> 1
                };
            }
            *e = c;
        }
        t
    })
}

fn crc32_update(mut state: u32, data: &[u8]) -> u32 {
    let t = crc32_table();
    for &b in data {
        state = t[((state ^ b as u32) & 0xFF) as usize] ^ (state >> 8);
    }
    state
}

/// `obfs_crc32`: CRC-32 of `data`, returned complemented.
pub fn crc32(data: &[u8]) -> u32 {
    !crc32_update(0xFFFF_FFFF, data)
}

/// `obfs_fillcrc32`: write the complemented CRC of `buf[..len-4]` into the
/// last four bytes (little-endian, the raw state store).
pub fn fill_crc32(buf: &mut [u8]) {
    let n = buf.len();
    assert!(n >= 4);
    let c = crc32(&buf[..n - 4]);
    buf[n - 4..].copy_from_slice(&c.to_le_bytes());
}

/// Residue check used by every decoder: `crc32(buf[..len-4]) == LE last4`.
pub fn check_crc32(buf: &[u8]) -> bool {
    if buf.len() < 4 {
        return false;
    }
    let n = buf.len();
    let want = u32::from_le_bytes(buf[n - 4..].try_into().unwrap());
    crc32(&buf[..n - 4]) == want
}

/// `obfs_adler32` — modulus `0xFFF1`.
pub fn adler32(data: &[u8]) -> u32 {
    let mut s1: u32 = 1;
    let mut s2: u32 = 0;
    for &b in data {
        s1 = (s1 + b as u32) % 0xFFF1;
        s2 = (s2 + s1) % 0xFFF1;
    }
    s1 | (s2 << 16)
}

/// `obfs_filladler32` / `obfs_checkadler32`.
pub fn fill_adler32(buf: &mut [u8]) {
    let n = buf.len();
    assert!(n >= 4);
    let c = adler32(&buf[..n - 4]);
    buf[n - 4..].copy_from_slice(&c.to_le_bytes());
}

pub fn check_adler32(buf: &[u8]) -> bool {
    if buf.len() < 4 {
        return false;
    }
    let n = buf.len();
    let want = u32::from_le_bytes(buf[n - 4..].try_into().unwrap());
    adler32(&buf[..n - 4]) == want
}

/// `ss_md5_hmac_with_key`: HMAC-MD5.
pub fn hmac_md5(key: &[u8], data: &[u8]) -> [u8; 16] {
    const BLOCK: usize = 64;
    let mut ipad = [0x36u8; BLOCK];
    let mut opad = [0x5cu8; BLOCK];
    let mut k = key;
    let mut kh = [0u8; 16];
    if k.len() > BLOCK {
        kh.copy_from_slice(&Md5::digest(k));
        k = &kh;
    }
    for (i, &b) in k.iter().enumerate() {
        ipad[i] ^= b;
        opad[i] ^= b;
    }
    let inner = {
        let mut h = Md5::new();
        h.update(ipad);
        h.update(data);
        h.finalize()
    };
    let mut h = Md5::new();
    h.update(opad);
    h.update(inner);
    h.finalize().into()
}

/// HMAC-SHA1 (`hmac_sha1` / `ss_hmac` with hash_len 20).
pub fn hmac_sha1(key: &[u8], data: &[u8]) -> [u8; 20] {
    const BLOCK: usize = 64;
    let mut ipad = [0x36u8; BLOCK];
    let mut opad = [0x5cu8; BLOCK];
    let mut kh = [0u8; 20];
    let mut k = key;
    if k.len() > BLOCK {
        kh.copy_from_slice(&Sha1::digest(k));
        k = &kh;
    }
    for (i, &b) in k.iter().enumerate() {
        ipad[i] ^= b;
        opad[i] ^= b;
    }
    let inner = {
        let mut h = Sha1::new();
        h.update(ipad);
        h.update(data);
        h.finalize()
    };
    let mut h = Sha1::new();
    h.update(opad);
    h.update(inner);
    h.finalize().into()
}

/// `base64_encode_common` — standard alphabet with padding (`mode 0,1` both
/// produce the RFC 4648 form in the binary's usage; `no_newline` set).
pub fn base64_encode(data: &[u8]) -> String {
    const A: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::with_capacity(data.len().div_ceil(3) * 4);
    for chunk in data.chunks(3) {
        let b0 = chunk[0] as u32;
        let b1 = *chunk.get(1).unwrap_or(&0) as u32;
        let b2 = *chunk.get(2).unwrap_or(&0) as u32;
        let n = (b0 << 16) | (b1 << 8) | b2;
        out.push(A[(n >> 18) as usize & 63] as char);
        out.push(A[(n >> 12) as usize & 63] as char);
        out.push(if chunk.len() > 1 {
            A[(n >> 6) as usize & 63] as char
        } else {
            '='
        });
        out.push(if chunk.len() > 2 {
            A[n as usize & 63] as char
        } else {
            '='
        });
    }
    out
}

/// `base64_decode` helper for `param` user keys.
pub fn base64_decode(s: &str) -> Option<Vec<u8>> {
    fn val(b: u8) -> Option<u32> {
        match b {
            b'A'..=b'Z' => Some((b - b'A') as u32),
            b'a'..=b'z' => Some((b - b'a' + 26) as u32),
            b'0'..=b'9' => Some((b - b'0' + 52) as u32),
            b'+' => Some(62),
            b'/' => Some(63),
            _ => None,
        }
    }
    let bytes = s.as_bytes();
    let mut out = Vec::with_capacity(bytes.len() * 3 / 4);
    for chunk in bytes.chunks(4) {
        let pad = chunk.iter().rev().take_while(|&&b| b == b'=').count();
        let mut n = 0u32;
        for (i, &b) in chunk.iter().enumerate() {
            if b == b'=' {
                break;
            }
            n |= val(b)? << (18 - 6 * i);
        }
        match 3usize.saturating_sub(pad) {
            3 => out.extend_from_slice(&n.to_be_bytes()[1..]),
            2 => out.extend_from_slice(&n.to_be_bytes()[1..3]),
            1 => out.push(n.to_be_bytes()[1]),
            _ => {}
        }
    }
    Some(out)
}

/// `get_head_size`: the head's addr length decides how much of the first
/// payload goes inside the auth record. `type = head[0] & 7`.
pub fn get_head_size(head: &[u8], default: usize) -> usize {
    let t = head.first().map(|b| b & 7).unwrap_or(0);
    match t {
        1 => 7,
        3 => head.get(1).map(|&n| n as usize).unwrap_or(0) + 4,
        4 => 19,
        _ => default,
    }
}

/// `auth_server_param_parse`: `param` is `uid:key` (decimal uid, then the
/// rest is the base64/hex user key). Returns `(uid, key_part)`.
pub fn auth_server_param_parse(param: &str) -> Option<(u32, &str)> {
    let (u, k) = param.split_once(':')?;
    if u.is_empty() || !u.bytes().all(|b| b.is_ascii_digit()) || k.is_empty() {
        return None;
    }
    Some((u.parse().ok()?, k))
}
