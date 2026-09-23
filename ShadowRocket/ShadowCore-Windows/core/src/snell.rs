//! Snell wire codec — `DLWSnellBackend`'s on-wire shapes, decompiled from
//! PacketTunnel rather than taken from the public spec where they differ.
//!
//! Client request head (`handshakeBuffer:`):
//!
//! ```text
//! [0x01][cmd][0x00]                      datagram: cmd = 6, nothing more
//! [0x01][cmd][0x00][hlen][host][port:2]  stream:   cmd = connectCommand
//! ```
//!
//! `connectCommand` is 5 when the session-crypto path applies (mux servers —
//! unsupported here) or `version == 2`, otherwise 1. The leading `0x01` is a
//! constant on the wire in this build; the negotiated dialect lives in the
//! crypto layer, not in the head.
//!
//! v4/v5 records (`sub_100157E34`/`sub_100158104`): the stream is a sequence of
//! records, each `[seal(hdr7)] [pad] [seal(payload)]` where `hdr = 04 00 00
//! padLen:2 len:2`. The AEAD is AES-128-GCM; the key is `argon2id(psk,
//! salt=iv16, ops=3, mem=8KiB, out=32)[:16]`, the nonce a 12-byte little-endian
//! counter incremented after every seal/open — so each record spends two
//! nonces. The client's first record is preceded by its 16-byte IV and is the
//! only padded record (`iv_sent` gates `padLen`, random 256..=511). Padding is
//! spliced: even-indexed ciphertext bytes are swapped into the pad block, so
//! `pad` bytes then `payload+tag` on the wire carry interleaved content. An
//! empty record (`padLen == 0 && len == 0`) is the FIN.
//!
//! UDP (`backendWriteData:` datagram branch): each packet's plaintext is
//! `[0x01][addr][payload]` where `addr` is `[00 04]ip4 | [00 06]ip6 |
//! [len]host` followed by `port:2` — one record per packet for v4/v5. Replies
//! strip `[4|6][addr][port]` (`dataFromUDPBuffer:`), 7 or 19 bytes; only IP
//! answers parse, hostname replies are `invalid udp response`.

use aes_gcm::aead::{Aead, KeyInit, Payload};
use aes_gcm::Aes128Gcm;
use std::io;

/// The constant head byte this build writes — not the negotiated `version`.
pub const WIRE_VERSION: u8 = 0x01;
/// `connectCommand`: plain CONNECT for v1/v3/v4/v6-non-session.
pub const CMD_CONNECT: u8 = 0x01;
/// `connectCommand`: v2, or any session-crypto (mux) connect.
pub const CMD_CONNECT_SESSION: u8 = 0x05;
/// Datagram handshake command (`isDatagram ? 6 : connectCommand`).
pub const CMD_UDP: u8 = 0x06;

/// One plaintext chunk per record (`v22 = 0x3FFF`); datagrams must fit one.
pub const MAX_RECORD: usize = 0x3FFF;
/// AEAD tag length (`*(v4+27) = 16`).
const TAG: usize = 16;
/// `04 00 00 padLen:2 len:2`, sealed to `7 + tag` on the wire.
const HEADER_LEN: usize = 7;
/// The 23-byte sealed record header (`*(v6+88) <= 0x16` means incomplete).
pub const HEADER_SEALED: usize = HEADER_LEN + TAG;
/// argon2id cost parameters (`crypto_pwhash(..., 3, 0x2000, 2)`).
const ARGON_OPS: u32 = 3;
const ARGON_MEM_KIB: u32 = 8; // 0x2000 bytes
const ARGON_OUT: usize = 32; // derive 32, keep [:16]

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

/// `handshakeBuffer:` for a stream: `[0x01][cmd][0x00][hlen][host][port:2]`.
/// `host` is written as raw UTF-8 bytes — a destination that does not fit a
/// byte is malformed, not truncated.
pub fn handshake(cmd: u8, host: &str, port: u16) -> io::Result<Vec<u8>> {
    let h = host.as_bytes();
    if h.is_empty() || h.len() > 0xFF {
        return Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            "snell host must be 1..=255 bytes",
        ));
    }
    let mut out = Vec::with_capacity(3 + 1 + h.len() + 2);
    out.push(WIRE_VERSION);
    out.push(cmd);
    out.push(0);
    out.push(h.len() as u8);
    out.extend_from_slice(h);
    out.extend_from_slice(&port.to_be_bytes());
    Ok(out)
}

/// The datagram head: `[0x01][0x06][0x00]`, no address — the destination
/// rides inside each packet's address block instead.
pub fn handshake_udp() -> [u8; 3] {
    [WIRE_VERSION, CMD_UDP, 0]
}

/// `appendUDPAddressToBuffer:` — `[00 04]ip4 | [00 06]ip6 | [len]host`,
/// then `port:2` big-endian. `atyp` uses the SOCKS numbering the address
/// struct carries (1 = v4, 4 = v6, anything else = hostname).
pub fn udp_addr(host: &str, port: u16, atyp: u8) -> io::Result<Vec<u8>> {
    let mut out = Vec::with_capacity(24);
    match atyp {
        1 => {
            let ip: std::net::Ipv4Addr = host.parse().map_err(|_| {
                io::Error::new(
                    io::ErrorKind::InvalidInput,
                    "snell: atyp v4 but host is not",
                )
            })?;
            out.extend_from_slice(&[0x00, 0x04]);
            out.extend_from_slice(&ip.octets());
        }
        4 => {
            let ip: std::net::Ipv6Addr = host.parse().map_err(|_| {
                io::Error::new(
                    io::ErrorKind::InvalidInput,
                    "snell: atyp v6 but host is not",
                )
            })?;
            out.extend_from_slice(&[0x00, 0x06]);
            out.extend_from_slice(&ip.octets());
        }
        _ => {
            let h = host.as_bytes();
            if h.is_empty() || h.len() > 0xFF {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidInput,
                    "snell host must be 1..=255 bytes",
                ));
            }
            out.push(h.len() as u8);
            out.extend_from_slice(h);
        }
    }
    out.extend_from_slice(&port.to_be_bytes());
    Ok(out)
}

/// One UDP packet's plaintext: a `[0x01]` tag byte, the address block, then
/// the payload — exactly what `backendWriteData:`'s datagram branch appends.
pub fn udp_frame(addr: &[u8], payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(1 + addr.len() + payload.len());
    out.push(0x01);
    out.extend_from_slice(addr);
    out.extend_from_slice(payload);
    out
}

/// `dataFromUDPBuffer:` — replies begin `[4|6][addr][port:2]`; strip the
/// 7- or 19-byte header and return the payload. Anything else is the
/// original's `invalid udp response`.
pub fn udp_response(buf: &[u8]) -> Option<&[u8]> {
    let head = match *buf.first()? {
        4 => 7,
        6 => 19,
        _ => return None,
    };
    (buf.len() >= head).then(|| &buf[head..])
}

/// Derive the record key: `crypto_pwhash(psk, salt=iv, ops=3, mem=8KiB,
/// ARGON2ID13)` producing 32 bytes, of which the context keeps 16.
pub fn v45_key(psk: &[u8], iv: &[u8; 16]) -> io::Result<[u8; 16]> {
    let params = argon2::Params::new(ARGON_MEM_KIB, ARGON_OPS, 1, Some(ARGON_OUT))
        .map_err(|e| invalid(format!("argon2 params: {e}")))?;
    let a2 = argon2::Argon2::new(argon2::Algorithm::Argon2id, argon2::Version::V0x13, params);
    let mut out = [0u8; ARGON_OUT];
    a2.hash_password_into(psk, iv, &mut out)
        .map_err(|e| invalid(format!("argon2: {e}")))?;
    let mut key = [0u8; 16];
    key.copy_from_slice(&out[..16]);
    Ok(key)
}

fn bump(nonce: &mut [u8; 12]) {
    for b in nonce.iter_mut() {
        *b = b.wrapping_add(1);
        if *b != 0 {
            break;
        }
    }
}

fn gcm(key: &[u8; 16]) -> Aes128Gcm {
    Aes128Gcm::new_from_slice(key).expect("aes-128-gcm takes a 16-byte key")
}

/// The write direction (`sub_100157D10` + `sub_100157E34`): whole buffers are
/// cut into ≤0x3FFF records; the first record is preceded by the IV and is
/// the only one padded.
pub struct V45Sealer {
    key: [u8; 16],
    iv: [u8; 16],
    nonce: [u8; 12],
    pad: u16,
    iv_sent: bool,
}

impl V45Sealer {
    /// Client side: random IV, random pad 256..=511, key derived now.
    pub fn client(psk: &[u8]) -> io::Result<Self> {
        let mut iv = [0u8; 16];
        getrandom::fill(&mut iv).map_err(|e| io::Error::other(e.to_string()))?;
        let mut prand = [0u8; 1];
        getrandom::fill(&mut prand).map_err(|e| io::Error::other(e.to_string()))?;
        Ok(Self::with_iv(psk, iv, prand[0] as u16 + 256)?)
    }

    /// v6 `unshaped`: the same record layer but the first record's pad field
    /// is zero (`v8 != 0` skips the seeded pad entirely) — a fresh random IV.
    pub fn client_unpadded(psk: &[u8]) -> io::Result<Self> {
        let mut iv = [0u8; 16];
        getrandom::fill(&mut iv).map_err(|e| io::Error::other(e.to_string()))?;
        Self::with_iv(psk, iv, 0)
    }

    /// Deterministic constructor for tests and the (hypothetical) server leg.
    pub fn with_iv(psk: &[u8], iv: [u8; 16], pad: u16) -> io::Result<Self> {
        Ok(V45Sealer {
            key: v45_key(psk, &iv)?,
            iv,
            nonce: [0; 12],
            pad,
            iv_sent: false,
        })
    }

    /// Append `data`'s records to `out`. `single` is the datagram contract:
    /// the payload must fit one record (`v5 >> 14` rejects it there).
    pub fn seal(&mut self, out: &mut Vec<u8>, data: &[u8], single: bool) -> io::Result<()> {
        if single && data.len() > MAX_RECORD {
            return Err(invalid("snell: datagram exceeds one record"));
        }
        if data.is_empty() {
            return self.seal_record(out, &[]);
        }
        for chunk in data.chunks(MAX_RECORD) {
            self.seal_record(out, chunk)?;
        }
        Ok(())
    }

    /// `sub_100157FEC`: the QUIC-proxy bind — exactly one record whose
    /// plaintext may run to the wire header's `u16` (the call site rejects
    /// `pt ≥ 0x10000`), not the stream layer's 0x3FFF chunk cap. The IV is
    /// prepended by `seal_record` on this first (and only) record.
    pub fn seal_once(&mut self, out: &mut Vec<u8>, pt: &[u8]) -> io::Result<()> {
        if pt.len() > 0xFFFF {
            return Err(invalid("snell: bind payload over 0xffff"));
        }
        self.seal_record(out, pt)
    }

    fn seal_record(&mut self, out: &mut Vec<u8>, data: &[u8]) -> io::Result<()> {
        let pad = if self.iv_sent { 0 } else { self.pad as usize };
        if !self.iv_sent {
            out.extend_from_slice(&self.iv);
            self.iv_sent = true;
        }
        let mut hdr = [0u8; HEADER_LEN];
        hdr[0] = 0x04;
        hdr[3..5].copy_from_slice(&(pad as u16).to_be_bytes());
        hdr[5..7].copy_from_slice(&(data.len() as u16).to_be_bytes());
        let sealed = gcm(&self.key)
            .encrypt((&self.nonce).into(), hdr.as_slice())
            .map_err(|_| invalid("snell: header seal failed"))?;
        bump(&mut self.nonce);
        out.extend_from_slice(&sealed);
        if data.is_empty() {
            return Ok(());
        }
        let mut ct = gcm(&self.key)
            .encrypt(
                (&self.nonce).into(),
                Payload {
                    msg: data,
                    aad: &[],
                },
            )
            .map_err(|_| invalid("snell: payload seal failed"))?;
        bump(&mut self.nonce);
        if pad == 0 {
            out.extend_from_slice(&ct);
        } else {
            let mut padbuf = vec![0u8; pad];
            getrandom::fill(&mut padbuf).map_err(|e| io::Error::other(e.to_string()))?;
            // Splice: even-indexed ciphertext bytes are swapped into the pad
            // block and the pad's random bytes take their place — the wire
            // carries `pad` then `ct`, interleaved.
            let n = pad.min(ct.len());
            let mut i = 0;
            while i < n {
                std::mem::swap(&mut padbuf[i], &mut ct[i]);
                i += 2;
            }
            out.extend_from_slice(&padbuf);
            out.extend_from_slice(&ct);
        }
        Ok(())
    }

    /// `backendWriteFinal`: an empty record — `padLen == 0 && len == 0`,
    /// written once the IV is long gone so the pad field is zero.
    pub fn seal_fin(&mut self, out: &mut Vec<u8>) -> io::Result<()> {
        self.seal_record(out, &[])
    }

    /// Whether the IV record has been emitted — the gate `shutdown_write`
    /// uses so a FIN never precedes the bytes that key it.
    pub(crate) fn iv_sent(&self) -> bool {
        self.iv_sent
    }
}

/// The read direction (`sub_100158104`): consume `feed`ed bytes record by
/// record. `next` returns `Ok(None)` while a record is incomplete, a data
/// record's plaintext, or the FIN marker.
pub struct V45Opener {
    psk: Vec<u8>,
    key: Option<[u8; 16]>,
    nonce: [u8; 12],
    wire: Vec<u8>,
}

pub enum V45Record {
    Data(Vec<u8>),
    Fin,
}

impl V45Opener {
    /// Client side: the peer's IV arrives as the first 16 bytes; the key can
    /// only be derived after it lands, exactly like the original's
    /// `*(v6+62)` keys-ready flag.
    pub fn client(psk: &[u8]) -> Self {
        V45Opener {
            psk: psk.to_vec(),
            key: None,
            nonce: [0; 12],
            wire: Vec::new(),
        }
    }

    pub fn feed(&mut self, data: &[u8]) {
        self.wire.extend_from_slice(data);
    }

    /// Buffered-but-incomplete byte count, for need-more accounting.
    pub fn pending(&self) -> usize {
        self.wire.len()
    }

    /// Open one sealed blob under `nonce` (bumped on success). The nonce is a
    /// parameter so a record is only committed — nonce spent — once all of
    /// its bytes are present; a short buffer retries under the same nonce.
    fn open_with(key: &[u8; 16], nonce: &mut [u8; 12], sealed: &[u8]) -> io::Result<Vec<u8>> {
        let pt = gcm(key)
            .decrypt(
                (&*nonce).into(),
                Payload {
                    msg: sealed,
                    aad: &[],
                },
            )
            .map_err(|_| invalid("snell: record authentication failed"))?;
        bump(nonce);
        Ok(pt)
    }

    /// Parse one record from the wire buffer. `Ok(None)` = need more bytes.
    pub fn next(&mut self) -> io::Result<Option<V45Record>> {
        if self.key.is_none() {
            if self.wire.len() < 16 {
                return Ok(None);
            }
            let mut iv = [0u8; 16];
            iv.copy_from_slice(&self.wire[..16]);
            self.wire.drain(..16);
            self.key = Some(v45_key(&self.psk, &iv)?);
        }
        if self.wire.len() < HEADER_SEALED {
            return Ok(None);
        }
        let key = *self.key.as_ref().expect("iv stage passed");
        let mut nonce = self.nonce;
        let hdr = Self::open_with(&key, &mut nonce, &self.wire[..HEADER_SEALED])?;
        if hdr.len() != HEADER_LEN || hdr[0] != 0x04 {
            return Err(invalid("snell: bad record header"));
        }
        let pad = u16::from_be_bytes([hdr[3], hdr[4]]) as usize;
        let len = u16::from_be_bytes([hdr[5], hdr[6]]) as usize;
        if len == 0 {
            if pad != 0 {
                return Err(invalid("snell: empty record with padding"));
            }
            self.wire.drain(..HEADER_SEALED);
            self.nonce = nonce;
            return Ok(Some(V45Record::Fin));
        }
        if len > MAX_RECORD || pad > MAX_RECORD {
            return Err(invalid("snell: record field over 0x3FFF"));
        }
        let body = pad + len + TAG;
        if self.wire.len() < HEADER_SEALED + body {
            return Ok(None);
        }
        let mut block = self.wire[HEADER_SEALED..HEADER_SEALED + body].to_vec();
        self.wire.drain(..HEADER_SEALED + body);
        // Unsplice: even positions between the pad block and the ciphertext.
        if pad > 0 {
            let n = pad.min(len + TAG);
            let mut i = 0;
            while i < n {
                block.swap(i, pad + i);
                i += 2;
            }
        }
        let data = Self::open_with(&key, &mut nonce, &block[pad..])?;
        self.nonce = nonce;
        Ok(Some(V45Record::Data(data)))
    }
}

// ==== v6 `shaped` (`v6Mode` = 0) ===========================================
// `sub_1001585CC`'s mode-0 branch: every distribution on the wire is psk-
// seeded, so both peers compute the same shape from `BLAKE2b(magic ‖ psk)`.
// The numeric helpers are the splitmix64 family the original inlines.

/// The 24-byte domain constant mixed into the seed hash (`unk_10055FB50`).
const V6_MAGIC24: [u8; 24] = [
    0x8d, 0x41, 0xa7, 0x13, 0x5c, 0xe2, 0x09, 0xbb, 0x70, 0x2f, 0xd6, 0x94, 0x33, 0x18, 0xc0, 0x6e,
    0x4a, 0x91, 0x25, 0xfd, 0xb8, 0x03, 0x77, 0xac,
];

/// Full splitmix64 finalizer (`sub_10015A34C`'s tail).
fn sm64(mut z: u64) -> u64 {
    z = (z ^ (z >> 30)).wrapping_mul(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)).wrapping_mul(0x94D049BB133111EB);
    z ^ (z >> 31)
}

/// The partial finalizer — stops before the last xor-shift, the form the
/// `sub_10015A1EC`/`sub_100159C6C` call sites feed to their own fold.
fn pm64(z: u64) -> u64 {
    let z = (z ^ (z >> 30)).wrapping_mul(0xBF58476D1CE4E5B9);
    (z ^ (z >> 27)).wrapping_mul(0x94D049BB133111EB)
}

/// `((v ^ v>>31) >> 32) ^ lo32(v) ^ lo32(v>>31)` — the three-term fold the
/// field/length helpers return.
fn fold32(v: u64) -> u64 {
    let w = v ^ (v >> 31);
    (w >> 32) ^ (v & 0xFFFF_FFFF) ^ ((v >> 31) & 0xFFFF_FFFF)
}

/// `hi32(v) ^ lo32(v)` — the two-term fold the shuffle/table picks use.
fn hilox(v: u64) -> u64 {
    (v >> 32) ^ (v & 0xFFFF_FFFF)
}

/// `s0 ^ (s1 - golden) ^ ror(s2,47) ^ ror(s3,11)` — the seed chain every
/// helper mixes its own constant into.
fn seed_chain(s: &[u64; 4]) -> u64 {
    s[0] ^ s[1].wrapping_sub(0x61C8864680B583EB) ^ s[2].rotate_right(47) ^ s[3].rotate_right(11)
}

/// `sub_10015A34C`: keyed splitmix64 over the seed, constant table by index.
fn v6_seed_key(s: &[u64; 4], k: u32) -> u64 {
    let c: u64 = match k {
        0 => 0xFE083524FCA3AEE8,
        2 => 0x479529B950F6D25A,
        3 => 0xDF00AF199FFE5AFC,
        5 => 0x54E24BE212D29D20,
        16 => 0x6A6A436FF5DBE789,
        21 => 0x346D3461507DC6E,
        28 => 0x31F159AD5F5F6A03,
        _ => 0xA0761D6478BD642F,
    };
    sm64(c ^ 0xD6E8FEB86659FD93u64.wrapping_mul(k as u64) ^ seed_chain(s))
}

/// `sub_10015A1EC`'s field-id → seed-index map.
fn h_idx(a2: u32) -> u32 {
    match a2 {
        0..=13 => 5,
        14 | 15 | 33 | 34 => 0,
        16..=20 => 16,
        21..=26 => 21,
        27 => 5,
        _ => 28,
    }
}

/// `sub_10015A1EC(seed, id, seq, sub)` — the per-field hash every shaped
/// decision flows through.
fn v6_h(s: &[u64; 4], a2: u32, a3: u32, a4: u32) -> u64 {
    let v = (0x589965CC75374CC3u64
        .wrapping_mul(a3 as u64)
        .wrapping_add(0x33A213EC50FFE2E9))
        ^ 0x9E3779B97F4A7C15u64.wrapping_mul(a2 as u64)
        ^ (0xE7037ED1A0B428DBu64
            .wrapping_mul(a4 as u64)
            .wrapping_sub(0x70C6F8084D47F3CB))
        ^ v6_seed_key(s, h_idx(a2));
    fold32(pm64(v))
}

/// The derived shaping context — every field the ctor's mode-0 branch
/// computes once from the psk.
pub struct V6Shape {
    /// IV blob size = permutation size (`v37+120`, 32..=144).
    n_perm: u16,
    /// Prefix-length floor/width (`v37+122`/`+124`) for `sub_100159C6C`.
    lo2: u16,
    range2: u16,
    /// Scatter positions for the 16 IV bytes inside the blob (`v37+126`).
    perm16: [u16; 16],
    /// XOR mask applied to each IV byte on the way in/out (`v37+158`).
    mask16: [u8; 16],
    /// Pad gate/range fields (`v37+174..186`, `+220`).
    f0: u16,
    f1: u16,
    f2: u16,
    f3: u16,
    f4: u16,
    f5: u16,
    f6: u16,
    f7: u16,
    /// Early-record and general pad-size tables (`v37+188`/`+204`).
    table_a: [u16; 8],
    table_b: [u16; 8],
    /// Pad-mix mode + parameters (`v37+222..227`) and the jitter key (`v37+112`).
    g0: u8,
    g1: u8,
    g2: u8,
    g3: u8,
    g4: u8,
    g5: u8,
    k16: u64,
    /// The jitter chain's seed term (`v86` in the ctor).
    k86: u64,
    seed: [u64; 4],
}

impl V6Shape {
    /// `sub_1001585CC`'s mode-0 branch, verbatim: seed hash → fields →
    /// Fisher-Yates permutation → IV mask → field tables.
    pub fn derive(psk: &[u8]) -> io::Result<V6Shape> {
        use blake2::digest::{Update, VariableOutput};
        use blake2::Blake2bVar;
        // crypto_generichash(magic ‖ psk, out=32), unkeyed BLAKE2b.
        let mut h = Blake2bVar::new(32).map_err(|e| invalid(format!("blake2b: {e}")))?;
        h.update(&V6_MAGIC24);
        h.update(psk);
        let mut h32 = [0u8; 32];
        h.finalize_variable(&mut h32)
            .map_err(|e| invalid(format!("blake2b: {e}")))?;
        let mut s = [0u64; 4];
        for (i, q) in s.iter_mut().enumerate() {
            *q = u64::from_le_bytes(h32[i * 8..i * 8 + 8].try_into().expect("8 bytes"));
        }
        let rounds = (v6_h(&s, 17, 20903, 0) & 3) + 1;
        let v47 = v6_h(&s, 18, 20903, 0) % 0xEB;
        let mut v48 = (v6_h(&s, 14, 28755, 0) % 0x51 + 16) as u16;
        let v50 = ((v6_h(&s, 15, 28755, 0) % 0x91 + v48 as u64 + 16).min(128)) as u16;
        if v48 >= v50 {
            v48 = v50;
        }
        let n_perm = v48 + (v6_h(&s, 33, 28755, 0) % (v50 - v48 + 1) as u64) as u16 + 16;
        let v52 = (v6_h(&s, 14, 0, 0) % 0x49 + 8) as u16;
        let v53 = ((v6_h(&s, 15, 0, 0) % 0x91 + v52 as u64 + 16).min(128)) as u16;
        let lo2 = v52.min(v53);
        let range2 = v53 - lo2 + 1;
        let k3 = v6_seed_key(&s, 3);
        let k16 = v6_seed_key(&s, 16);

        // Identity permutation, then `rounds` Fisher-Yates passes: index i
        // swaps with a seeded pick in [i, n_perm). Only the first 16 entries
        // are kept — the IV blob's scatter positions.
        let mut perm = vec![0u16; n_perm as usize];
        for (i, p) in perm.iter_mut().enumerate() {
            *p = i as u16;
        }
        for r in 0..rounds {
            let mut weyl = 0x33A213EC50FFE2E9u64;
            for i in 0..n_perm as usize {
                let x = (0x5DA11690892BFE12u64.wrapping_sub(0x18FC812E5F4BD725u64.wrapping_mul(r)))
                    ^ weyl
                    ^ k3
                    ^ 0xDAA66D2C7DDF743F;
                let j = ((hilox(sm64(x)) % (n_perm as u64 - i as u64)) + i as u64) as usize;
                perm.swap(i, j);
                weyl = weyl.wrapping_add(0x589965CC75374CC3);
            }
        }
        let mut perm16 = [0u16; 16];
        perm16.copy_from_slice(&perm[..16]);

        // The IV byte mask: splitmix64 over the perm key, advancing `v74` by
        // the seeded stride v47+17 each byte.
        let mut mask16 = [0u8; 16];
        let mut v74 = 0u64;
        let mut v77 = 0x33A213EC50FFE2E9u64;
        for m in mask16.iter_mut() {
            let v79 = sm64(k3 ^ v77 ^ 0x61CFE5E277BF0638);
            *m = (v74 ^ v79 ^ (v79 >> 32)) as u8;
            v74 = v74.wrapping_add(v47 + 17);
            v77 = v77.wrapping_add(0x589965CC75374CC3);
        }

        let v80 = v6_h(&s, 7, 0, 0) % 0x89;
        let f0 = (v80 + 24) as u16;
        let f1 = ((v80 + v6_h(&s, 8, 0, 0) % 0x321 + 184).min(730)) as u16;
        let f2 = (v6_h(&s, 9, 0, 0) % 7 + 2) as u16;
        let f3 = (v6_h(&s, 10, 0, 0) % 0xA + 2) as u16;
        let f4 = (v6_h(&s, 11, 0, 0) % 0x2A1 + 96) as u16;
        let f5 = (v6_h(&s, 29, 0, 0) % 5 + 4) as u16;
        let f6 = (v6_h(&s, 28, 20556, 0) % 0x29 + 8) as u16;
        let f7 = (v6_h(&s, 32, 0, 0) % 0x59 + 8) as u16;

        // The two pad-size tables share the v86 chain — a partial splitmix
        // of the seed — keyed per entry by a Weyl step.
        let k86 = pm64(seed_chain(&s) ^ 0xB08A85866E88D617);
        let mut table_a = [0u16; 8];
        let mut table_b = [0u16; 8];
        let mut v68 = 0x33A213EC50FFE2E9u64;
        for i in 0..8 {
            let v88 = (k86 >> 31) ^ v68 ^ k86;
            table_a[i] = (hilox(sm64(v88 ^ 0xA78EBA81D8BD0ABE)) % 0x44D + 360) as u16;
            table_b[i] = (hilox(sm64(v88 ^ 0x5B9444B58028643)) % 0x475 + 320) as u16;
            v68 = v68.wrapping_add(0x589965CC75374CC3);
        }

        Ok(V6Shape {
            n_perm,
            lo2,
            range2,
            perm16,
            mask16,
            f0,
            f1,
            f2,
            f3,
            f4,
            f5,
            f6,
            f7,
            table_a,
            table_b,
            g0: (v6_h(&s, 28, 0, 0) % 3) as u8,
            g1: (v6_h(&s, 16, 0, 0) % 3) as u8,
            g2: (v6_h(&s, 17, 0, 0) % 3 + 1) as u8,
            g3: (v6_h(&s, 20, 0, 0) % 0x39 + 8) as u8,
            g4: (v6_h(&s, 18, 0, 0) % 0xC + 2) as u8,
            g5: (v6_h(&s, 19, 0, 0) & 0xF) as u8,
            k16,
            k86,
            seed: s,
        })
    }

    /// `sub_100159C6C`: the per-record random-prefix length — deterministic
    /// given (seed, record index) so both sides skip the same bytes.
    fn prefix_len(&self, rec: u32) -> usize {
        let k = pm64(seed_chain(&self.seed) ^ 0xFE083524FCA3AEE8);
        let x = (0xE7037ED1A0B428DBu64
            .wrapping_mul(rec as u64)
            .wrapping_sub(0x70C6F8084D47F3CB))
            ^ (k >> 31)
            ^ k
            ^ 0x5684A30538661C5C;
        self.lo2 as usize + (fold32(pm64(x)) % self.range2 as u64) as usize
    }

    /// The encryptor's pad decision (`sub_1001591C4`): the header's padLen
    /// field, i.e. the random block emitted between header and payload.
    /// `iv_pending` adds the not-yet-sent IV blob into the size estimate.
    fn pad_len(&self, rec: u32, payload: usize, iv_pending: bool, v9: usize) -> usize {
        if payload == 0 {
            return 0;
        }
        let a4 = payload;
        let v14 = if rec < self.f2 as u32
            || (self.f3 != 0 && rec % self.f3 as u32 == 0)
            || self.f4 as usize >= a4
        {
            let mut x = self.f0 as u64;
            if self.f1 > self.f0 {
                x += v6_h(&self.seed, 0x22, a4 as u32, rec) % (self.f1 - self.f0 + 1) as u64;
            }
            x
        } else {
            0
        };
        let mut v16 = a4 + v9 + 39;
        if iv_pending {
            v16 += self.n_perm as usize;
        }
        let v17 = v16 + v14 as usize;
        let v18: i64 = if v17 <= 0x5B3 {
            let v19 = v17 * self.f6 as usize;
            let v48 = v19 / 0x64;
            let mut v22: i64 = if rec > 7 || rec >= self.f5 as u32 {
                self.table_b[(v6_h(&self.seed, 0x23, v17 as u32, rec) & 7) as usize] as i64
            } else {
                self.table_a[rec as usize] as i64
            };
            if self.g0 == 2 && self.f7 != 0 {
                let x = (0xE7037ED1A0B428DBu64
                    .wrapping_mul(rec as u64)
                    .wrapping_sub(0x70C6F8084D47F3CB))
                    ^ (self.k86 >> 31)
                    ^ self.k86
                    ^ 0xC6F0DF9B686901D;
                let j = (hilox(sm64(x)) % ((2 * self.f7 as u64) | 1)) as i64;
                let c = v22 - self.f7 as i64 + j;
                v22 = if c <= 1 { 1 } else { c };
            }
            let mut v28 = if v6_h(&self.seed, 0x23, v48 as u32, rec) & 1 != 0 {
                v22 - (v19 / 0xC8) as i64
            } else {
                v22 + v48 as i64
            };
            let mut v18 = if v28.max(0) >= v17 as i64 {
                v28
            } else {
                let mut v18 = 0i64;
                for _ in 0..300 {
                    v18 =
                        self.table_b[(v6_h(&self.seed, 0x25, v28 as u32, rec) & 7) as usize] as i64;
                    if v28 >= v18 {
                        v18 = v28 + self.f1 as i64;
                        if v18 > 0xFFFF {
                            break;
                        }
                    }
                    if v18 >= v17 as i64 {
                        break;
                    }
                    v28 = v18;
                }
                v18
            };
            if v18 <= 1 {
                v18 = 1;
            }
            v18
        } else {
            v17 as i64
        };
        let mut v31 = v18 - v17 as i64;
        if v31 >= 0x2DA {
            v31 = 730;
        }
        let v32 = if v18 > v17 as i64 { v31 } else { 0 };
        (v32 + v14 as i64) as usize
    }

    /// `sub_10015A02C`: swap bytes between the pad block and the sealed
    /// payload. Self-inverse — the decryptor runs the same call to restore
    /// both buffers before opening.
    fn mix(&self, rec: u32, pad: &mut [u8], sealed: &mut [u8]) {
        let v6 = pad.len().min(sealed.len());
        if v6 == 0 {
            return;
        }
        if self.g1 == 1 {
            // Strided block swap: pass v8 swaps g3-byte blocks every 2*g3,
            // offset by g3 on odd passes.
            let blk = self.g3 as usize;
            for v8 in 0..self.g2 as usize {
                if blk + blk * (v8 & 1) <= v6 {
                    let mut off = blk * (v8 & 1);
                    while off + blk <= v6 {
                        for j in 0..blk {
                            std::mem::swap(&mut pad[off + j], &mut sealed[off + j]);
                        }
                        off += 2 * blk;
                    }
                }
            }
        } else {
            // Scattered swap: pass v16 starts at (g5 [+ jitter]) % step and
            // swaps every `step` byte.
            for v16 in 0..self.g2 as u64 {
                let mut v18 = self.g5 as u64;
                if self.g1 == 2 {
                    let x = (0xE7037ED1A0B428DBu64
                        .wrapping_mul(rec as u64)
                        .wrapping_sub(0x70C6F8084D47F3CB))
                        ^ self.k16
                        ^ 0xDAA66D2C7DDF743F
                        ^ (0x589965CC75374CC3u64
                            .wrapping_mul(v16)
                            .wrapping_add(0x33A213EC50FFE2E9));
                    v18 = v18.wrapping_add(fold32(sm64(x)));
                }
                let step = (self.g4 as u64 + v16 % 3) as usize;
                let mut off = (v18 % step as u64) as usize;
                while off < v6 {
                    std::mem::swap(&mut pad[off], &mut sealed[off]);
                    off += step;
                }
            }
        }
    }
}

/// The v6-shaped write direction: `[iv-blob][prefix][seal(hdr,ad=prefix)]
/// [pad ↔ mixed][seal(payload,ad=pad)]`. Records track `rec` for shaping.
pub struct V60Sealer {
    key: [u8; 16],
    iv: [u8; 16],
    nonce: [u8; 12],
    shape: V6Shape,
    rec: u32,
    iv_sent: bool,
}

impl V60Sealer {
    /// Client side: random IV, derived key and shaping tables now.
    pub fn client(psk: &[u8]) -> io::Result<Self> {
        let mut iv = [0u8; 16];
        getrandom::fill(&mut iv).map_err(|e| io::Error::other(e.to_string()))?;
        Ok(V60Sealer {
            key: v45_key(psk, &iv)?,
            iv,
            nonce: [0; 12],
            shape: V6Shape::derive(psk)?,
            rec: 0,
            iv_sent: false,
        })
    }

    /// Deterministic constructor for tests and the (hypothetical) server leg.
    pub fn with_iv(psk: &[u8], iv: [u8; 16]) -> io::Result<Self> {
        Ok(V60Sealer {
            key: v45_key(psk, &iv)?,
            iv,
            nonce: [0; 12],
            shape: V6Shape::derive(psk)?,
            rec: 0,
            iv_sent: false,
        })
    }

    pub fn seal(&mut self, out: &mut Vec<u8>, data: &[u8], single: bool) -> io::Result<()> {
        if single && data.len() > MAX_RECORD {
            return Err(invalid("snell: datagram exceeds one record"));
        }
        if data.is_empty() {
            return self.seal_record(out, &[]);
        }
        for chunk in data.chunks(MAX_RECORD) {
            self.seal_record(out, chunk)?;
        }
        Ok(())
    }

    fn seal_record(&mut self, out: &mut Vec<u8>, data: &[u8]) -> io::Result<()> {
        let v9 = self.shape.prefix_len(self.rec);
        let v10 = self.shape.pad_len(self.rec, data.len(), !self.iv_sent, v9);
        if !self.iv_sent {
            // The IV blob: n_perm random bytes with each IV byte XOR-masked
            // and scattered at the seeded permutation positions.
            let mut blob = vec![0u8; self.shape.n_perm as usize];
            getrandom::fill(&mut blob).map_err(|e| io::Error::other(e.to_string()))?;
            for i in 0..16 {
                blob[self.shape.perm16[i] as usize] = self.shape.mask16[i] ^ self.iv[i];
            }
            out.extend_from_slice(&blob);
            self.iv_sent = true;
        }
        let mut prefix = vec![0u8; v9];
        if v9 > 0 {
            getrandom::fill(&mut prefix).map_err(|e| io::Error::other(e.to_string()))?;
        }
        out.extend_from_slice(&prefix);
        let mut hdr = [0u8; HEADER_LEN];
        hdr[0] = 0x04;
        hdr[3..5].copy_from_slice(&(v10 as u16).to_be_bytes());
        hdr[5..7].copy_from_slice(&(data.len() as u16).to_be_bytes());
        let sealed = gcm(&self.key)
            .encrypt(
                (&self.nonce).into(),
                Payload {
                    msg: hdr.as_slice(),
                    aad: &prefix,
                },
            )
            .map_err(|_| invalid("snell: header seal failed"))?;
        bump(&mut self.nonce);
        out.extend_from_slice(&sealed);
        if data.is_empty() {
            self.rec = self.rec.wrapping_add(1);
            return Ok(());
        }
        let mut pad = vec![0u8; v10];
        if v10 > 0 {
            getrandom::fill(&mut pad).map_err(|e| io::Error::other(e.to_string()))?;
        }
        let mut ct = gcm(&self.key)
            .encrypt(
                (&self.nonce).into(),
                Payload {
                    msg: data,
                    aad: &pad,
                },
            )
            .map_err(|_| invalid("snell: payload seal failed"))?;
        bump(&mut self.nonce);
        if v10 > 0 {
            self.shape.mix(self.rec, &mut pad, &mut ct);
        }
        out.extend_from_slice(&pad);
        out.extend_from_slice(&ct);
        self.rec = self.rec.wrapping_add(1);
        Ok(())
    }

    /// `backendWriteFinal`: the FIN record — still carries a shaped prefix,
    /// with padLen == 0 && len == 0 in the sealed header.
    pub fn seal_fin(&mut self, out: &mut Vec<u8>) -> io::Result<()> {
        self.seal_record(out, &[])
    }

    pub(crate) fn iv_sent(&self) -> bool {
        self.iv_sent
    }
}

/// The v6-shaped read direction (`sub_1001597C0`'s mode-0 branches): the
/// peer's IV is recovered from the blob via the same permutation/mask, then
/// records parse as prefix + sealed header + pad + sealed payload, with the
/// pad↔payload mix undone before the open — and retried unmixed when the
/// first open fails, exactly like the original.
pub struct V60Opener {
    psk: Vec<u8>,
    shape: V6Shape,
    key: Option<[u8; 16]>,
    nonce: [u8; 12],
    wire: Vec<u8>,
    rec: u32,
}

impl V60Opener {
    /// Client side: the peer's IV blob precedes its first record.
    pub fn client(psk: &[u8]) -> io::Result<Self> {
        Ok(V60Opener {
            psk: psk.to_vec(),
            shape: V6Shape::derive(psk)?,
            key: None,
            nonce: [0; 12],
            wire: Vec::new(),
            rec: 0,
        })
    }

    pub fn feed(&mut self, data: &[u8]) {
        self.wire.extend_from_slice(data);
    }

    pub fn pending(&self) -> usize {
        self.wire.len()
    }

    fn open_with(
        key: &[u8; 16],
        nonce: &mut [u8; 12],
        sealed: &[u8],
        aad: &[u8],
    ) -> io::Result<Vec<u8>> {
        let pt = gcm(key)
            .decrypt((&*nonce).into(), Payload { msg: sealed, aad })
            .map_err(|_| invalid("snell: record authentication failed"))?;
        bump(nonce);
        Ok(pt)
    }

    pub fn next(&mut self) -> io::Result<Option<V45Record>> {
        if self.key.is_none() {
            let n = self.shape.n_perm as usize;
            if self.wire.len() < n {
                return Ok(None);
            }
            let mut iv = [0u8; 16];
            for i in 0..16 {
                iv[i] = self.shape.mask16[i] ^ self.wire[self.shape.perm16[i] as usize];
            }
            self.wire.drain(..n);
            self.key = Some(v45_key(&self.psk, &iv)?);
        }
        let v9 = self.shape.prefix_len(self.rec);
        if self.wire.len() < v9 + HEADER_SEALED {
            return Ok(None);
        }
        let key = *self.key.as_ref().expect("iv stage passed");
        let mut nonce = self.nonce;
        let hdr = Self::open_with(
            &key,
            &mut nonce,
            &self.wire[v9..v9 + HEADER_SEALED],
            &self.wire[..v9],
        )?;
        if hdr.len() != HEADER_LEN || hdr[0] != 0x04 {
            return Err(invalid("snell: bad record header"));
        }
        let pad = u16::from_be_bytes([hdr[3], hdr[4]]) as usize;
        let len = u16::from_be_bytes([hdr[5], hdr[6]]) as usize;
        if len == 0 {
            if pad != 0 {
                return Err(invalid("snell: empty record with padding"));
            }
            self.wire.drain(..v9 + HEADER_SEALED);
            self.nonce = nonce;
            self.rec = self.rec.wrapping_add(1);
            return Ok(Some(V45Record::Fin));
        }
        if len > MAX_RECORD {
            return Err(invalid("snell: record field over 0x3FFF"));
        }
        let need = v9 + HEADER_SEALED + pad + len + TAG;
        if self.wire.len() < need {
            return Ok(None);
        }
        let mut padbuf = self.wire[v9 + HEADER_SEALED..v9 + HEADER_SEALED + pad].to_vec();
        let mut sealed = self.wire[v9 + HEADER_SEALED + pad..need].to_vec();
        self.wire.drain(..need);
        if pad > 0 {
            self.shape.mix(self.rec, &mut padbuf, &mut sealed);
        }
        let data = match Self::open_with(&key, &mut nonce, &sealed, &padbuf) {
            Ok(pt) => pt,
            Err(e) => {
                if pad == 0 {
                    return Err(e);
                }
                // The original retries the open on the wire-order buffers —
                // re-mixing restores them — accepting an unmixed peer.
                self.shape.mix(self.rec, &mut padbuf, &mut sealed);
                Self::open_with(&key, &mut nonce, &sealed, &padbuf)?
            }
        };
        if data.len() != len {
            return Err(invalid("snell: record length mismatch"));
        }
        self.nonce = nonce;
        self.rec = self.rec.wrapping_add(1);
        Ok(Some(V45Record::Data(data)))
    }
}

/// The record-layer writers this backend uses: the v4/v5 splice codec or the
/// v6-shaped codec — identical call shape, different wire.
pub enum RecSealer {
    V45(V45Sealer),
    V60(V60Sealer),
}

impl RecSealer {
    pub fn seal(&mut self, out: &mut Vec<u8>, data: &[u8], single: bool) -> io::Result<()> {
        match self {
            RecSealer::V45(s) => s.seal(out, data, single),
            RecSealer::V60(s) => s.seal(out, data, single),
        }
    }
    pub fn seal_fin(&mut self, out: &mut Vec<u8>) -> io::Result<()> {
        match self {
            RecSealer::V45(s) => s.seal_fin(out),
            RecSealer::V60(s) => s.seal_fin(out),
        }
    }
    pub fn iv_sent(&self) -> bool {
        match self {
            RecSealer::V45(s) => s.iv_sent(),
            RecSealer::V60(s) => s.iv_sent(),
        }
    }
}

/// The record-layer readers.
pub enum RecOpener {
    V45(V45Opener),
    V60(V60Opener),
}

impl RecOpener {
    pub fn feed(&mut self, data: &[u8]) {
        match self {
            RecOpener::V45(o) => o.feed(data),
            RecOpener::V60(o) => o.feed(data),
        }
    }
    pub fn pending(&self) -> usize {
        match self {
            RecOpener::V45(o) => o.pending(),
            RecOpener::V60(o) => o.pending(),
        }
    }
    pub fn next(&mut self) -> io::Result<Option<V45Record>> {
        match self {
            RecOpener::V45(o) => o.next(),
            RecOpener::V60(o) => o.next(),
        }
    }
}

/// v6 `unsafe-raw` (`v6Mode` = 2): the same `04 00 00 pad:2 len:2` record
/// framing with a plaintext body — the ctor marks keys-ready at birth, so no
/// IV and no AEAD ever touch the wire. `pad` is written as 0 by this build,
/// like the original's `v8 != 0` path; a peer may still pad (skipped on read).
pub fn seal_v6_raw(out: &mut Vec<u8>, data: &[u8], single: bool) -> io::Result<()> {
    if single && data.len() > MAX_RECORD {
        return Err(invalid("snell: datagram exceeds one record"));
    }
    if data.is_empty() {
        out.extend_from_slice(&[0x04, 0, 0, 0, 0, 0, 0]);
        return Ok(());
    }
    for chunk in data.chunks(MAX_RECORD) {
        out.extend_from_slice(&[0x04, 0, 0, 0, 0]);
        out.extend_from_slice(&(chunk.len() as u16).to_be_bytes());
        out.extend_from_slice(chunk);
    }
    Ok(())
}

/// The v6-raw read side: `sub_1001597C0`'s `v11 == 2` branch — a 7-byte
/// plaintext header, then `pad` skipped bytes and `len` payload bytes.
/// `len == 0` is the FIN (`pad` must be 0 there, like the sealed form).
pub struct V6RawOpener {
    wire: Vec<u8>,
}

impl V6RawOpener {
    pub fn new() -> Self {
        V6RawOpener { wire: Vec::new() }
    }

    pub fn feed(&mut self, data: &[u8]) {
        self.wire.extend_from_slice(data);
    }

    pub fn pending(&self) -> usize {
        self.wire.len()
    }

    pub fn next(&mut self) -> io::Result<Option<V45Record>> {
        if self.wire.len() < HEADER_LEN {
            return Ok(None);
        }
        if self.wire[0] != 0x04 {
            return Err(invalid("snell: bad raw record header"));
        }
        let pad = u16::from_be_bytes([self.wire[3], self.wire[4]]) as usize;
        let len = u16::from_be_bytes([self.wire[5], self.wire[6]]) as usize;
        if len == 0 {
            if pad != 0 {
                return Err(invalid("snell: empty record with padding"));
            }
            self.wire.drain(..HEADER_LEN);
            return Ok(Some(V45Record::Fin));
        }
        if len > MAX_RECORD || pad > MAX_RECORD {
            return Err(invalid("snell: record field over 0x3FFF"));
        }
        if self.wire.len() < HEADER_LEN + pad + len {
            return Ok(None);
        }
        let data = self.wire[HEADER_LEN + pad..HEADER_LEN + pad + len].to_vec();
        self.wire.drain(..HEADER_LEN + pad + len);
        Ok(Some(V45Record::Data(data)))
    }
}

/// `v6Mode` name → ctor `a3`: `unshaped` → 1, `unsafe-raw`/`unsafe_raw`/`raw`
/// → 2, everything else (including `shaped` and unset) → 0. Returns `None`
/// for names the original would reject outright — an empty/missing mode is
/// `Some(0)`, the shaped default.
pub fn v6_mode(name: &str) -> Option<u8> {
    match name {
        "unshaped" => Some(1),
        "unsafe-raw" | "unsafe_raw" | "raw" => Some(2),
        "" | "shaped" => Some(0),
        _ => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_stream_handshake_is_version_cmd_null_addr() {
        let h = handshake(CMD_CONNECT, "example.com", 443).expect("handshake");
        let mut want = vec![0x01, 0x01, 0x00, 0x0b];
        want.extend_from_slice(b"example.com");
        want.extend_from_slice(&[0x01, 0xbb]);
        assert_eq!(h, want);
        // Empty and oversized hosts are refused, not silently truncated.
        assert!(handshake(CMD_CONNECT, "", 443).is_err());
        assert!(handshake(CMD_CONNECT, &"x".repeat(256), 443).is_err());
    }

    #[test]
    fn the_datagram_handshake_is_three_bytes() {
        assert_eq!(handshake_udp(), [0x01, 0x06, 0x00]);
    }

    #[test]
    fn udp_addresses_use_the_backend_address_encoding() {
        let v4 = udp_addr("127.0.0.1", 4660, 1).expect("v4");
        assert_eq!(v4, [0x00, 0x04, 127, 0, 0, 1, 0x12, 0x34]);
        let v6 = udp_addr("::1", 4660, 4).expect("v6");
        assert_eq!(
            v6,
            [0x00, 0x06, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0x12, 0x34]
        );
        let host = udp_addr("example.com", 4660, 3).expect("host");
        assert_eq!(
            host,
            [0x0b, b'e', b'x', b'a', b'm', b'p', b'l', b'e', b'.', b'c', b'o', b'm', 0x12, 0x34]
        );
        // A v4 flag on a non-address host is refused, never reinterpreted.
        assert!(udp_addr("example.com", 4660, 1).is_err());
    }

    #[test]
    fn a_udp_packet_is_tagged_addressed_payload() {
        let addr = udp_addr("127.0.0.1", 53, 1).unwrap();
        let f = udp_frame(&addr, b"hi");
        assert_eq!(f[0], 0x01);
        assert_eq!(&f[1..9], &addr[..]);
        assert_eq!(&f[9..], b"hi");
    }

    #[test]
    fn udp_replies_strip_the_ip_header_only() {
        let mut r4 = vec![0x04, 1, 2, 3, 4, 0x12, 0x34];
        r4.extend_from_slice(b"payload");
        assert_eq!(udp_response(&r4).unwrap(), b"payload");
        let mut r6 = vec![0x06u8; 1];
        r6.extend_from_slice(&[0u8; 15]);
        r6.push(1);
        r6.extend_from_slice(&[0x12, 0x34]);
        r6.extend_from_slice(b"v6");
        assert_eq!(udp_response(&r6).unwrap(), b"v6");
        assert!(
            udp_response(&[0x03, 7]).is_none(),
            "hostname replies refuse"
        );
        assert!(udp_response(&[0x04, 1]).is_none(), "short headers refuse");
        assert!(udp_response(&[]).is_none());
    }

    /// The argon2id derivation pinned against Go's x/crypto, computed
    /// independently: `argon2.IDKey("snell-test-psk", 00..0f, 3, 8KiB, 1, 32)`
    /// keeps its first 16 bytes as the record key.
    #[test]
    fn the_v45_key_matches_an_independent_argon2id() {
        let iv: [u8; 16] = std::array::from_fn(|i| i as u8);
        let key = v45_key(b"snell-test-psk", &iv).expect("key");
        assert_eq!(
            key,
            [
                0x40, 0x60, 0x46, 0xe7, 0x57, 0x9c, 0xa3, 0x61, 0xd0, 0xd0, 0x5c, 0x64, 0x3d, 0x49,
                0x8e, 0x6e
            ]
        );
    }

    #[test]
    fn v6_mode_names_map_to_the_ctor_argument() {
        assert_eq!(v6_mode("unshaped"), Some(1));
        assert_eq!(v6_mode("unsafe-raw"), Some(2));
        assert_eq!(v6_mode("unsafe_raw"), Some(2));
        assert_eq!(v6_mode("raw"), Some(2));
        assert_eq!(v6_mode("shaped"), Some(0));
        assert_eq!(v6_mode(""), Some(0));
        assert_eq!(v6_mode("bogus"), None);
    }

    #[test]
    fn raw_records_carry_the_header_and_plaintext() {
        let mut wire = Vec::new();
        seal_v6_raw(&mut wire, b"hello", false).unwrap();
        assert_eq!(&wire[..7], &[0x04, 0, 0, 0, 0, 0, 5]);
        assert_eq!(&wire[7..], b"hello");
        // A padded peer record: pad is skipped, payload survives.
        let mut odd = vec![0x04, 0, 0, 0, 2, 0, 3, 0xaa, 0xbb];
        odd.extend_from_slice(b"abc");
        let mut opener = V6RawOpener::new();
        opener.feed(&odd);
        match opener.next().expect("record") {
            Some(V45Record::Data(d)) => assert_eq!(d, b"abc"),
            _ => panic!("expected data"),
        }
        // FIN: empty record; a padded empty record is malformed.
        let mut fin = Vec::new();
        seal_v6_raw(&mut fin, &[], false).unwrap();
        assert_eq!(fin, [0x04, 0, 0, 0, 0, 0, 0]);
        opener.feed(&fin);
        assert!(matches!(opener.next().unwrap(), Some(V45Record::Fin)));
        let mut bad = Vec::new();
        bad.extend_from_slice(&[0x04, 0, 0, 0, 1, 0, 0]);
        opener.feed(&bad);
        assert!(opener.next().is_err());
        // Partial records wait without consuming.
        let mut drip = V6RawOpener::new();
        drip.feed(&wire[..5]);
        assert!(drip.next().unwrap().is_none());
        drip.feed(&wire[5..]);
        assert!(matches!(
            drip.next().unwrap(),
            Some(V45Record::Data(d)) if d == b"hello"
        ));
    }

    #[test]
    fn raw_records_chunk_and_refuse_oversized_datagrams() {
        let data = vec![7u8; MAX_RECORD + 10];
        let mut wire = Vec::new();
        seal_v6_raw(&mut wire, &data, false).unwrap();
        let mut opener = V6RawOpener::new();
        opener.feed(&wire);
        let mut got = Vec::new();
        for _ in 0..2 {
            match opener.next().unwrap() {
                Some(V45Record::Data(d)) => got.extend_from_slice(&d),
                _ => panic!("expected data"),
            }
        }
        assert_eq!(got, data);
        assert!(seal_v6_raw(&mut Vec::new(), &data, true).is_err());
    }

    #[test]
    fn sealed_records_round_trip_with_the_iv_first() {
        let iv = [0xabu8; 16];
        let mut sealer = V45Sealer::with_iv(b"psk", iv, 300).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"hello snell", false).unwrap();
        // The wire opens with the IV, then a sealed 7-byte header.
        assert_eq!(&wire[..16], &iv);
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wire);
        match opener.next().expect("record") {
            Some(V45Record::Data(d)) => assert_eq!(d, b"hello snell"),
            _ => panic!("expected a data record"),
        }
    }

    #[test]
    fn big_writes_chunk_into_multiple_records() {
        let mut sealer = V45Sealer::with_iv(b"psk", [1u8; 16], 0).unwrap();
        let data = vec![0x55u8; MAX_RECORD + 100];
        let mut wire = Vec::new();
        sealer.seal(&mut wire, &data, false).unwrap();
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wire);
        let mut got = Vec::new();
        for _ in 0..2 {
            match opener.next().expect("record") {
                Some(V45Record::Data(d)) => got.extend_from_slice(&d),
                other => panic!("expected data, got {:?}", other.is_some()),
            }
        }
        assert_eq!(got, data);
    }

    #[test]
    fn a_partial_record_waits_without_spending_the_nonce() {
        let mut sealer = V45Sealer::with_iv(b"psk", [2u8; 16], 128).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"payload", false).unwrap();
        let mut opener = V45Opener::client(b"psk");
        // Drip-feed: IV, then the sealed header alone, then the body. Each
        // `next` while a record is short must be `None` and must not spend
        // the nonce — the retried header decrypts under the same counter.
        let mut prev = 0;
        for cut in [16, 16 + HEADER_SEALED, wire.len()] {
            let take = cut.min(wire.len());
            opener.feed(&wire[prev..take]);
            prev = take;
            match opener.next().expect("record parse") {
                Some(V45Record::Data(d)) => {
                    assert_eq!(take, wire.len());
                    assert_eq!(d, b"payload");
                }
                Some(V45Record::Fin) => panic!("unexpected fin"),
                None => assert!(take < wire.len()),
            }
        }
    }

    #[test]
    fn a_tampered_record_fails_authentication() {
        let mut sealer = V45Sealer::with_iv(b"psk", [3u8; 16], 0).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"integrity", false).unwrap();
        wire[20] ^= 1; // inside the first sealed header
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wire);
        assert!(opener.next().is_err());
    }

    #[test]
    fn the_fin_record_is_a_header_only_record() {
        let mut sealer = V45Sealer::with_iv(b"psk", [4u8; 16], 300).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"data", false).unwrap();
        let fin_start = wire.len();
        sealer.seal_fin(&mut wire).unwrap();
        // FIN after the IV record: header only, 23 bytes.
        assert_eq!(wire.len() - fin_start, HEADER_SEALED);
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wire);
        assert!(matches!(opener.next().unwrap(), Some(V45Record::Data(_))));
        assert!(matches!(opener.next().unwrap(), Some(V45Record::Fin)));
    }

    #[test]
    fn the_first_record_is_the_only_padded_one() {
        let mut sealer = V45Sealer::with_iv(b"psk", [5u8; 16], 300).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"one", false).unwrap();
        let mid = wire.len();
        sealer.seal(&mut wire, b"two", false).unwrap();
        // First record: iv(16) + hdr(23) + pad(300) + data(3+16). Second:
        // hdr(23) + data(3+16) — pad lives on the first record only.
        assert_eq!(mid, 16 + HEADER_SEALED + 300 + 3 + 16);
        assert_eq!(wire.len() - mid, HEADER_SEALED + 3 + 16);
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wire);
        for want in [b"one".as_slice(), b"two".as_slice()] {
            match opener.next().expect("record") {
                Some(V45Record::Data(d)) => assert_eq!(d, want),
                _ => panic!("expected data"),
            }
        }
    }

    #[test]
    fn a_datagram_refuses_to_span_records() {
        let mut sealer = V45Sealer::with_iv(b"psk", [6u8; 16], 0).unwrap();
        let mut wire = Vec::new();
        assert!(sealer
            .seal(&mut wire, &vec![0u8; MAX_RECORD + 1], true)
            .is_err());
    }

    /// `sub_100157FEC`: the QUIC-proxy bind is one unpadded record allowed
    /// up to the u16 wire bound — beyond refuses. The write cap (0xFFFF)
    /// is wider than the read cap (`len >> 14` in `sub_100158104`), the
    /// original's own asymmetry: an oversized bind seals but no peer can
    /// open it.
    #[test]
    fn the_quic_bind_record_is_one_u16_record() {
        let mut sealer = V45Sealer::with_iv(b"psk", [9u8; 16], 0).unwrap();
        assert!(sealer
            .seal_once(&mut Vec::new(), &vec![0u8; 0x10000])
            .is_err());

        let pt = vec![0xABu8; 4000];
        let mut wire = Vec::new();
        sealer.seal_once(&mut wire, &pt).unwrap();
        assert_eq!(wire.len(), 16 + HEADER_SEALED + pt.len() + TAG);
        assert_eq!(&wire[..16], &[9u8; 16]);
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wire);
        match opener.next().unwrap() {
            Some(V45Record::Data(got)) => assert_eq!(got, pt),
            _ => panic!("expected the bind record"),
        }
        assert!(opener.next().unwrap().is_none());

        // Past the reader's 0x3FFF gate the record still seals — the
        // write side's wider bound is faithfully wider.
        let mut wide = Vec::new();
        V45Sealer::with_iv(b"psk", [9u8; 16], 0)
            .unwrap()
            .seal_once(&mut wide, &vec![0u8; MAX_RECORD + 1])
            .unwrap();
        let mut opener = V45Opener::client(b"psk");
        opener.feed(&wide);
        assert!(opener.next().is_err());
    }

    // ==== v6 shaped ========================================================

    #[test]
    fn v6_shape_derivation_is_deterministic_and_psk_bound() {
        let a = V6Shape::derive(b"snell-psk").unwrap();
        let b = V6Shape::derive(b"snell-psk").unwrap();
        let c = V6Shape::derive(b"other-psk").unwrap();
        assert_eq!(a.n_perm, b.n_perm);
        assert_eq!(a.perm16, b.perm16);
        assert_eq!(a.mask16, b.mask16);
        assert_eq!(a.table_a, b.table_a);
        assert_eq!(a.table_b, b.table_b);
        assert_eq!(a.lo2, b.lo2);
        assert_eq!(a.range2, b.range2);
        assert!(
            a.n_perm != c.n_perm || a.perm16 != c.perm16 || a.mask16 != c.mask16,
            "different psks must not collide on the whole shape"
        );
        // Field bounds the ctor guarantees.
        assert!((32..=144).contains(&a.n_perm));
        assert!(a.lo2 >= 8);
        assert!(a.range2 >= 1);
        assert!(a.g2 >= 1 && a.g2 <= 3);
        assert!(a.g3 >= 8);
        assert!(a.g4 >= 2);
        // Perm positions must index inside the blob.
        for p in a.perm16 {
            assert!((p as usize) < a.n_perm as usize);
        }
    }

    #[test]
    fn v60_records_round_trip_through_the_shaped_layer() {
        let mut sealer = V60Sealer::with_iv(b"snell-psk", [0xabu8; 16]).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"first", false).unwrap();
        sealer
            .seal(&mut wire, b"second record, longer", false)
            .unwrap();
        sealer.seal_fin(&mut wire).unwrap();
        let mut opener = V60Opener::client(b"snell-psk").unwrap();
        opener.feed(&wire);
        match opener.next().unwrap() {
            Some(V45Record::Data(d)) => assert_eq!(d, b"first"),
            _ => panic!("expected data"),
        }
        match opener.next().unwrap() {
            Some(V45Record::Data(d)) => assert_eq!(d, b"second record, longer"),
            _ => panic!("expected data"),
        }
        assert!(matches!(opener.next().unwrap(), Some(V45Record::Fin)));
    }

    #[test]
    fn v60_the_iv_blob_scatters_masked_iv_bytes() {
        let iv = [0x5au8; 16];
        let mut sealer = V60Sealer::with_iv(b"snell-psk", iv).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"x", false).unwrap();
        let shape = V6Shape::derive(b"snell-psk").unwrap();
        let n = shape.n_perm as usize;
        assert!(wire.len() > n);
        // Every IV byte must sit at its permuted position XORed by its mask —
        // the same recovery the peer's opener performs.
        for i in 0..16 {
            assert_eq!(
                wire[shape.perm16[i] as usize],
                shape.mask16[i] ^ iv[i],
                "iv byte {i} not at its scattered position"
            );
        }
    }

    #[test]
    fn v60_partial_records_wait_without_consuming() {
        let mut sealer = V60Sealer::with_iv(b"snell-psk", [1u8; 16]).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"payload payload", false).unwrap();
        let mut opener = V60Opener::client(b"snell-psk").unwrap();
        // Drip one byte at a time across the whole record — every next()
        // before completion must be None and must not corrupt the parse.
        for (i, b) in wire.iter().enumerate() {
            opener.feed(&[*b]);
            match opener.next().unwrap() {
                None => assert!(i + 1 < wire.len()),
                Some(V45Record::Data(d)) => {
                    assert_eq!(d, b"payload payload");
                    assert_eq!(i + 1, wire.len());
                    return;
                }
                Some(V45Record::Fin) => panic!("unexpected fin"),
            }
        }
        panic!("record never completed");
    }

    #[test]
    fn v60_an_unmixed_peer_record_is_accepted_on_retry() {
        // A peer that seals payload with AD = pad but skips the pad↔payload
        // swap is what the original's retry path accepts: build that record
        // by hand through the same primitives.
        let shape = V6Shape::derive(b"snell-psk").unwrap();
        let iv = [0x77u8; 16];
        let key = v45_key(b"snell-psk", &iv).unwrap();
        let mut wire = Vec::new();
        // IV blob.
        let mut blob = vec![0u8; shape.n_perm as usize];
        getrandom::fill(&mut blob).unwrap();
        for i in 0..16 {
            blob[shape.perm16[i] as usize] = shape.mask16[i] ^ iv[i];
        }
        wire.extend_from_slice(&blob);
        // One record: prefix, hdr, pad, sealed(payload, ad=pad) — no mixing.
        let v9 = shape.prefix_len(0);
        let v10 = 40usize; // arbitrary pad so the retry path runs
        let mut prefix = vec![0u8; v9];
        getrandom::fill(&mut prefix).unwrap();
        let mut pad = vec![0u8; v10];
        getrandom::fill(&mut pad).unwrap();
        let mut nonce = [0u8; 12];
        let mut hdr = [0u8; HEADER_LEN];
        hdr[0] = 0x04;
        hdr[3..5].copy_from_slice(&(v10 as u16).to_be_bytes());
        hdr[5..7].copy_from_slice(&(5u16).to_be_bytes());
        let sh = gcm(&key)
            .encrypt(
                (&nonce).into(),
                Payload {
                    msg: hdr.as_slice(),
                    aad: &prefix,
                },
            )
            .unwrap();
        bump(&mut nonce);
        let sp = gcm(&key)
            .encrypt(
                (&nonce).into(),
                Payload {
                    msg: b"hello".as_slice(),
                    aad: &pad,
                },
            )
            .unwrap();
        wire.extend_from_slice(&prefix);
        wire.extend_from_slice(&sh);
        wire.extend_from_slice(&pad);
        wire.extend_from_slice(&sp);
        let mut opener = V60Opener::client(b"snell-psk").unwrap();
        opener.feed(&wire);
        match opener.next().unwrap() {
            Some(V45Record::Data(d)) => assert_eq!(d, b"hello"),
            _ => panic!("expected data via the unmixed retry"),
        }
    }

    #[test]
    fn v60_a_tampered_record_fails_both_opens() {
        let mut sealer = V60Sealer::with_iv(b"snell-psk", [2u8; 16]).unwrap();
        let mut wire = Vec::new();
        sealer.seal(&mut wire, b"integrity check", false).unwrap();
        // Flip a byte inside the sealed payload — after the IV blob, past
        // prefix and header and into the body region.
        let shape = V6Shape::derive(b"snell-psk").unwrap();
        let n = shape.n_perm as usize;
        let v9 = shape.prefix_len(0);
        wire[n + v9 + HEADER_SEALED + 3] ^= 1;
        let mut opener = V60Opener::client(b"snell-psk").unwrap();
        opener.feed(&wire);
        assert!(opener.next().is_err());
    }
}
