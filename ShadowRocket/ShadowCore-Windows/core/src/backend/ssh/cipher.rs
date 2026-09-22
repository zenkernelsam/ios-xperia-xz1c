//! Cipher and MAC plumbing for the vendored `ssh_session` stack.
//!
//! The packet codec mirrors `sub_100404A94` (seal) and `sub_1004035F8` (open):
//!
//! - non-AEAD, non-EtM: `[len ‖ padlen ‖ payload ‖ pad]` encrypted as a unit,
//!   `MAC(seq ‖ plaintext-packet)` appended.
//! - EtM: `[len]` stays clear, `[padlen ‖ payload ‖ pad]` encrypted,
//!   `MAC(seq ‖ len ‖ ciphertext)` appended.
//! - aes-gcm@openssh.com (RFC 5647): `[len]` clear, GCM over
//!   `[padlen ‖ payload ‖ pad]` with `aad = len`, 16-byte tag appended. The
//!   12-byte derived IV counts packets in its last 8 bytes.
//! - chacha20-poly1305@openssh.com: the 4-byte length is encrypted by the
//!   header cipher (key[32:64]); `[padlen ‖ payload ‖ pad]` by the main cipher
//!   (key[0:32]) whose block-0 keystream is the Poly1305 key; the nonce is the
//!   8-byte big-endian sequence number (`ssh_chachapoly_crypt_raw`).
//!
//! chachapoly padding (`sub_100404A94`): `m = (len+1) & 7`; `pad = 8 - m` when
//! `m <= 4` else `16 - m`. Everything else: pad to `max(8, block)` multiple of
//! `len+5`, minimum 4 — the EtM/AEAD path subtracts the length field first,
//! which is equivalent since `4 | unit`.

use std::io;

use aes_gcm::aead::{AeadInOut, KeyInit};
use cipher04::{BlockCipher, BlockDecryptMut, BlockEncryptMut};
use hmac::{Hmac, Mac};

use super::wire::bad;

fn random(buf: &mut [u8]) {
    let _ = getrandom::fill(buf);
}

// ---------------------------------------------------------------------------
// Algorithm tables
// ---------------------------------------------------------------------------

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub(crate) enum CipherKind {
    None,
    Aes128Gcm,
    Aes256Gcm,
    ChachaPoly,
    Aes256Ctr,
    Aes192Ctr,
    Aes128Ctr,
    Aes256Cbc,
    Aes192Cbc,
    Aes128Cbc,
    BlowfishCbc,
    Arcfour128,
    Arcfour,
    Cast128Cbc,
    TdesCbc,
}

impl CipherKind {
    /// The order PacketTunnel advertises (the handshake KEXINIT block).
    pub(crate) const NAMES: &'static [&'static str] = &[
        "aes128-gcm@openssh.com",
        "aes256-gcm@openssh.com",
        "chacha20-poly1305@openssh.com",
        "aes256-ctr",
        "aes192-ctr",
        "aes128-ctr",
        "aes256-cbc",
        "rijndael-cbc@lysator.liu.se",
        "aes192-cbc",
        "aes128-cbc",
        "blowfish-cbc",
        "arcfour128",
        "arcfour",
        "cast128-cbc",
        "3des-cbc",
    ];

    pub(crate) fn from_name(n: &str) -> Option<CipherKind> {
        Some(match n {
            "aes128-gcm@openssh.com" => CipherKind::Aes128Gcm,
            "aes256-gcm@openssh.com" => CipherKind::Aes256Gcm,
            "chacha20-poly1305@openssh.com" => CipherKind::ChachaPoly,
            "aes256-ctr" => CipherKind::Aes256Ctr,
            "aes192-ctr" => CipherKind::Aes192Ctr,
            "aes128-ctr" => CipherKind::Aes128Ctr,
            // rijndael-cbc is the pre-standardisation name for aes256-cbc.
            "aes256-cbc" | "rijndael-cbc@lysator.liu.se" => CipherKind::Aes256Cbc,
            "aes192-cbc" => CipherKind::Aes192Cbc,
            "aes128-cbc" => CipherKind::Aes128Cbc,
            "blowfish-cbc" => CipherKind::BlowfishCbc,
            "arcfour128" => CipherKind::Arcfour128,
            "arcfour" => CipherKind::Arcfour,
            "cast128-cbc" => CipherKind::Cast128Cbc,
            "3des-cbc" => CipherKind::TdesCbc,
            _ => return None,
        })
    }

    pub(crate) fn key_len(self) -> usize {
        match self {
            CipherKind::None => 0,
            CipherKind::Aes128Gcm => 16,
            CipherKind::Aes256Gcm => 32,
            CipherKind::ChachaPoly => 64,
            CipherKind::Aes128Ctr | CipherKind::Aes128Cbc => 16,
            CipherKind::Aes192Ctr | CipherKind::Aes192Cbc => 24,
            CipherKind::Aes256Ctr | CipherKind::Aes256Cbc => 32,
            CipherKind::BlowfishCbc | CipherKind::Cast128Cbc => 16,
            CipherKind::Arcfour128 | CipherKind::Arcfour => 16,
            CipherKind::TdesCbc => 24,
        }
    }

    pub(crate) fn iv_len(self) -> usize {
        match self {
            CipherKind::Aes128Gcm | CipherKind::Aes256Gcm => 12,
            CipherKind::Aes128Ctr | CipherKind::Aes192Ctr | CipherKind::Aes256Ctr => 16,
            CipherKind::Aes128Cbc | CipherKind::Aes192Cbc | CipherKind::Aes256Cbc => 16,
            CipherKind::BlowfishCbc | CipherKind::Cast128Cbc | CipherKind::TdesCbc => 8,
            _ => 0,
        }
    }

    /// Cipher block size; the packet padding unit is `max(8, this)`.
    pub(crate) fn block_size(self) -> usize {
        match self {
            CipherKind::Aes128Cbc | CipherKind::Aes192Cbc | CipherKind::Aes256Cbc => 16,
            _ => 8,
        }
    }

    pub(crate) fn is_aead(self) -> bool {
        matches!(
            self,
            CipherKind::Aes128Gcm | CipherKind::Aes256Gcm | CipherKind::ChachaPoly
        )
    }
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub(crate) enum MacKind {
    None,
    Sha256,
    Sha256Etm,
    Sha512,
    Sha512Etm,
    Sha1,
    Sha1Etm,
    Sha1_96,
    Md5,
    Md5_96,
    Ripemd160,
    Ripemd160Openssh,
}

impl MacKind {
    /// The order PacketTunnel advertises.
    pub(crate) const NAMES: &'static [&'static str] = &[
        "hmac-sha2-256",
        "hmac-sha2-256-etm@openssh.com",
        "hmac-sha2-512",
        "hmac-sha2-512-etm@openssh.com",
        "hmac-sha1",
        "hmac-sha1-etm@openssh.com",
        "hmac-sha1-96",
        "hmac-md5",
        "hmac-md5-96",
        "hmac-ripemd160",
        "hmac-ripemd160@openssh.com",
    ];

    pub(crate) fn from_name(n: &str) -> Option<MacKind> {
        Some(match n {
            "hmac-sha2-256" => MacKind::Sha256,
            "hmac-sha2-256-etm@openssh.com" => MacKind::Sha256Etm,
            "hmac-sha2-512" => MacKind::Sha512,
            "hmac-sha2-512-etm@openssh.com" => MacKind::Sha512Etm,
            "hmac-sha1" => MacKind::Sha1,
            "hmac-sha1-etm@openssh.com" => MacKind::Sha1Etm,
            "hmac-sha1-96" => MacKind::Sha1_96,
            "hmac-md5" => MacKind::Md5,
            "hmac-md5-96" => MacKind::Md5_96,
            "hmac-ripemd160" => MacKind::Ripemd160,
            "hmac-ripemd160@openssh.com" => MacKind::Ripemd160Openssh,
            _ => return None,
        })
    }

    /// HMAC key length — the full hash width.
    pub(crate) fn key_len(self) -> usize {
        match self {
            MacKind::None => 0,
            MacKind::Sha256 | MacKind::Sha256Etm => 32,
            MacKind::Sha512 | MacKind::Sha512Etm => 64,
            MacKind::Sha1 | MacKind::Sha1Etm | MacKind::Sha1_96 => 20,
            MacKind::Md5 | MacKind::Md5_96 => 16,
            MacKind::Ripemd160 | MacKind::Ripemd160Openssh => 20,
        }
    }

    /// Tag length (`qword_10065B228`): -96 variants truncate to 12.
    pub(crate) fn tag_len(self) -> usize {
        match self {
            MacKind::None => 0,
            MacKind::Sha1_96 | MacKind::Md5_96 => 12,
            MacKind::Md5 => 16,
            MacKind::Sha1 | MacKind::Sha1Etm => 20,
            MacKind::Sha256 | MacKind::Sha256Etm => 32,
            MacKind::Sha512 | MacKind::Sha512Etm => 64,
            MacKind::Ripemd160 | MacKind::Ripemd160Openssh => 20,
        }
    }

    /// Internal ids {1,4,6} in the binary — the EtM variants.
    pub(crate) fn is_etm(self) -> bool {
        matches!(
            self,
            MacKind::Sha256Etm | MacKind::Sha512Etm | MacKind::Sha1Etm
        )
    }
}

// ---------------------------------------------------------------------------
// MAC
// ---------------------------------------------------------------------------

enum MacCore {
    Sha1(Hmac<sha1::Sha1>),
    Sha256(Hmac<sha2::Sha256>),
    Sha512(Hmac<sha2::Sha512>),
    Md5(Hmac<md5::Md5>),
    Ripemd160(Hmac<ripemd::Ripemd160>),
}

pub(crate) struct SshMac {
    core: Option<MacCore>,
    tag_len: usize,
}

impl SshMac {
    pub fn new(kind: MacKind, key: &[u8]) -> SshMac {
        let core = match kind {
            MacKind::None => None,
            MacKind::Sha256 | MacKind::Sha256Etm => Some(MacCore::Sha256(
                Hmac::<sha2::Sha256>::new_from_slice(key).expect("hmac"),
            )),
            MacKind::Sha512 | MacKind::Sha512Etm => Some(MacCore::Sha512(
                Hmac::<sha2::Sha512>::new_from_slice(key).expect("hmac"),
            )),
            MacKind::Sha1 | MacKind::Sha1Etm | MacKind::Sha1_96 => Some(MacCore::Sha1(
                Hmac::<sha1::Sha1>::new_from_slice(key).expect("hmac"),
            )),
            MacKind::Md5 | MacKind::Md5_96 => Some(MacCore::Md5(
                Hmac::<md5::Md5>::new_from_slice(key).expect("hmac"),
            )),
            MacKind::Ripemd160 | MacKind::Ripemd160Openssh => Some(MacCore::Ripemd160(
                Hmac::<ripemd::Ripemd160>::new_from_slice(key).expect("hmac"),
            )),
        };
        SshMac {
            core,
            tag_len: kind.tag_len(),
        }
    }

    /// MAC(seq ‖ data), truncated to the algorithm's tag length.
    fn compute(&self, seq: u32, data: &[u8]) -> Vec<u8> {
        let mut msg = Vec::with_capacity(4 + data.len());
        msg.extend_from_slice(&seq.to_be_bytes());
        msg.extend_from_slice(data);
        let tag = match &self.core {
            None => return Vec::new(),
            Some(MacCore::Sha1(h)) => h.clone().chain_update(msg).finalize().into_bytes().to_vec(),
            Some(MacCore::Sha256(h)) => {
                h.clone().chain_update(msg).finalize().into_bytes().to_vec()
            }
            Some(MacCore::Sha512(h)) => {
                h.clone().chain_update(msg).finalize().into_bytes().to_vec()
            }
            Some(MacCore::Md5(h)) => h.clone().chain_update(msg).finalize().into_bytes().to_vec(),
            Some(MacCore::Ripemd160(h)) => {
                h.clone().chain_update(msg).finalize().into_bytes().to_vec()
            }
        };
        tag[..self.tag_len].to_vec()
    }
}

// ---------------------------------------------------------------------------
// Bulk payload transforms
// ---------------------------------------------------------------------------

/// Directional payload transform. `apply` XORs/rewrites `data` in place; the
/// packet codec calls it on exactly the bytes the cipher covers.
trait Bulk: Send {
    fn apply(&mut self, data: &mut [u8]);
}

/// CBC over any cipher-0.4 block cipher; `enc` picks the direction.
struct Cbc<C>
where
    C: BlockCipher + BlockEncryptMut + BlockDecryptMut + cipher04::KeyInit + Send,
{
    c: C,
    iv: Vec<u8>,
    enc: bool,
}

impl<C> Cbc<C>
where
    C: BlockCipher + BlockEncryptMut + BlockDecryptMut + cipher04::KeyInit + Send,
{
    fn new(key: &[u8], iv: &[u8], enc: bool) -> io::Result<Self> {
        Ok(Cbc {
            c: <C as cipher04::KeyInit>::new_from_slice(key).map_err(|_| bad("cbc key"))?,
            iv: iv.to_vec(),
            enc,
        })
    }
}

impl<C> Bulk for Cbc<C>
where
    C: BlockCipher + BlockEncryptMut + BlockDecryptMut + cipher04::KeyInit + Send,
{
    fn apply(&mut self, data: &mut [u8]) {
        let bs = self.iv.len();
        for chunk in data.chunks_mut(bs) {
            debug_assert_eq!(chunk.len(), bs, "cbc input is a block multiple");
            let blk = cipher04::Block::<C>::from_mut_slice(chunk);
            if self.enc {
                for (b, p) in blk.iter_mut().zip(&self.iv) {
                    *b ^= *p;
                }
                self.c.encrypt_block_mut(blk);
                self.iv.copy_from_slice(blk);
            } else {
                let mut prev = cipher04::Block::<C>::default();
                prev.copy_from_slice(blk);
                self.c.decrypt_block_mut(blk);
                for (b, p) in blk.iter_mut().zip(&self.iv) {
                    *b ^= *p;
                }
                self.iv.copy_from_slice(&prev);
            }
        }
    }
}

/// CTR over a cipher-0.4 block cipher; big-endian counter (RFC 4344).
/// The keystream is continuous across packets (SSH pads to 8, not the
/// cipher block), so `ks_off` tracks the position inside the live block.
struct Ctr<C>
where
    C: BlockCipher + BlockEncryptMut + cipher04::KeyInit + Send,
{
    c: C,
    ctr: Vec<u8>,
    ks: Vec<u8>,
    ks_off: usize,
}

impl<C> Ctr<C>
where
    C: BlockCipher + BlockEncryptMut + cipher04::KeyInit + Send,
{
    fn new(key: &[u8], iv: &[u8]) -> io::Result<Self> {
        Ok(Ctr {
            c: cipher04::KeyInit::new_from_slice(key).map_err(|_| bad("ctr key"))?,
            ctr: iv.to_vec(),
            ks: Vec::new(),
            ks_off: 0,
        })
    }

    fn next_block(&mut self) {
        self.ks = self.ctr.clone();
        let blk = cipher04::Block::<C>::from_mut_slice(&mut self.ks);
        self.c.encrypt_block_mut(blk);
        let bs = self.ctr.len();
        for i in (0..bs).rev() {
            self.ctr[i] = self.ctr[i].wrapping_add(1);
            if self.ctr[i] != 0 {
                break;
            }
        }
        self.ks_off = 0;
    }
}

impl<C> Bulk for Ctr<C>
where
    C: BlockCipher + BlockEncryptMut + cipher04::KeyInit + Send,
{
    fn apply(&mut self, data: &mut [u8]) {
        let bs = self.ctr.len();
        let mut off = 0;
        while off < data.len() {
            if self.ks_off >= self.ks.len() {
                self.next_block();
            }
            let n = (bs - self.ks_off).min(data.len() - off);
            for (b, k) in data[off..off + n]
                .iter_mut()
                .zip(&self.ks[self.ks_off..self.ks_off + n])
            {
                *b ^= *k;
            }
            off += n;
            self.ks_off += n;
        }
    }
}

/// RC4 — `arcfour`/`arcfour128` (plain keystream, no drop).
struct Rc4 {
    s: [u8; 256],
    i: u8,
    j: u8,
}

impl Rc4 {
    fn new(key: &[u8]) -> Self {
        let mut s = [0u8; 256];
        for (i, b) in s.iter_mut().enumerate() {
            *b = i as u8;
        }
        let mut j = 0u8;
        for i in 0..256 {
            j = j.wrapping_add(s[i]).wrapping_add(key[i % key.len()]);
            s.swap(i, j as usize);
        }
        Rc4 { s, i: 0, j: 0 }
    }
}

impl Bulk for Rc4 {
    fn apply(&mut self, data: &mut [u8]) {
        for b in data.iter_mut() {
            self.i = self.i.wrapping_add(1);
            self.j = self.j.wrapping_add(self.s[self.i as usize]);
            self.s.swap(self.i as usize, self.j as usize);
            *b ^= self.s[(self.s[self.i as usize].wrapping_add(self.s[self.j as usize])) as usize];
        }
    }
}

/// DJB ChaCha20, 64-bit block counter + 64-bit nonce — `ssh_chacha_*`.
struct Chacha {
    st: [u32; 16],
}

impl Chacha {
    fn new(key: &[u8]) -> Self {
        let mut st = [0u32; 16];
        st[0] = 0x61707865;
        st[1] = 0x3320646e;
        st[2] = 0x79622d32;
        st[3] = 0x6b206574;
        for (i, c) in key[..32].chunks(4).enumerate() {
            st[4 + i] = u32::from_le_bytes(c.try_into().unwrap());
        }
        Chacha { st }
    }

    /// `ssh_chacha_ivsetup`: the nonce is the sequence number as 8 big-endian
    /// bytes, loaded as two little-endian words.
    fn set_seq(&mut self, seq: u32) {
        let be = (seq as u64).to_be_bytes();
        self.st[14] = u32::from_le_bytes(be[0..4].try_into().unwrap());
        self.st[15] = u32::from_le_bytes(be[4..8].try_into().unwrap());
    }

    fn block(&self, counter: u64, out: &mut [u8; 64]) {
        let mut x = self.st;
        x[12] = counter as u32;
        x[13] = (counter >> 32) as u32;
        for _ in 0..10 {
            for (a, b, c, d) in [
                (0, 4, 8, 12),
                (1, 5, 9, 13),
                (2, 6, 10, 14),
                (3, 7, 11, 15),
                (0, 5, 10, 15),
                (1, 6, 11, 12),
                (2, 7, 8, 13),
                (3, 4, 9, 14),
            ] {
                qr(&mut x, a, b, c, d);
            }
        }
        for (o, (w, s)) in out.chunks_mut(4).zip(x.iter().zip(self.st.iter())) {
            o.copy_from_slice(&(w.wrapping_add(*s)).to_le_bytes());
        }
    }

    fn apply(&mut self, counter: u64, data: &mut [u8]) {
        let mut ks = [0u8; 64];
        let mut off = 0;
        let mut ctr = counter;
        while off < data.len() {
            self.block(ctr, &mut ks);
            let n = (data.len() - off).min(64);
            for (b, k) in data[off..off + n].iter_mut().zip(&ks[..n]) {
                *b ^= *k;
            }
            off += n;
            ctr = ctr.wrapping_add(1);
        }
    }
}

fn qr(x: &mut [u32; 16], a: usize, b: usize, c: usize, d: usize) {
    x[a] = x[a].wrapping_add(x[b]);
    x[d] ^= x[a];
    x[d] = x[d].rotate_left(16);
    x[c] = x[c].wrapping_add(x[d]);
    x[b] ^= x[c];
    x[b] = x[b].rotate_left(12);
    x[a] = x[a].wrapping_add(x[b]);
    x[d] ^= x[a];
    x[d] = x[d].rotate_left(8);
    x[c] = x[c].wrapping_add(x[d]);
    x[b] ^= x[c];
    x[b] = x[b].rotate_left(7);
}

/// chacha20-poly1305@openssh.com — `ssh_chachapoly_*`: two contexts keyed
/// from one 64-byte key.
struct ChachaPoly {
    main: Chacha,
    hdr: Chacha,
}

impl ChachaPoly {
    fn new(key: &[u8]) -> Self {
        ChachaPoly {
            main: Chacha::new(&key[..32]),
            hdr: Chacha::new(&key[32..64]),
        }
    }

    fn poly_key(&mut self, seq: u32) -> [u8; 32] {
        self.main.set_seq(seq);
        let mut ks = [0u8; 64];
        self.main.block(0, &mut ks);
        ks[..32].try_into().unwrap()
    }

    fn poly(msg: &[u8], key: &[u8; 32]) -> [u8; 16] {
        use poly1305::universal_hash::{KeyInit as UHKeyInit, UniversalHash};
        let mut p = poly1305::Poly1305::new(key.into());
        p.update_padded(msg);
        p.finalize().into()
    }
}

enum Gcm {
    G128(aes_gcm::Aes128Gcm),
    G256(aes_gcm::Aes256Gcm),
}

// ---------------------------------------------------------------------------
// Packet codec — one direction per `Dir`
// ---------------------------------------------------------------------------

/// One direction of the transport. For a sealing Dir, `bulk` encrypts; for an
/// opening Dir it decrypts. `seq` counts packets in this direction.
pub(crate) struct Dir {
    kind: CipherKind,
    mac_kind: MacKind,
    bulk: Option<Box<dyn Bulk>>,
    mac: SshMac,
    gcm: Option<Gcm>,
    gcm_iv: [u8; 12],
    cp: Option<ChachaPoly>,
    pub seq: u32,
}

impl Dir {
    /// The clear "none/none" state before NEWKEYS.
    pub fn clear() -> Dir {
        Dir {
            kind: CipherKind::None,
            mac_kind: MacKind::None,
            bulk: None,
            mac: SshMac::new(MacKind::None, &[]),
            gcm: None,
            gcm_iv: [0; 12],
            cp: None,
            seq: 0,
        }
    }

    /// Build a direction from negotiated algorithms + derived material.
    /// `encrypt` picks CBC direction; stream ciphers are symmetric.
    pub fn new(
        kind: CipherKind,
        mac_kind: MacKind,
        key: &[u8],
        iv: &[u8],
        mac_key: &[u8],
        encrypt: bool,
    ) -> io::Result<Dir> {
        let mut gcm_iv = [0u8; 12];
        if iv.len() >= 12 {
            gcm_iv.copy_from_slice(&iv[..12]);
        }
        let (bulk, gcm, cp) = match kind {
            CipherKind::None => (None, None, None),
            CipherKind::Aes128Gcm => (
                None,
                Some(Gcm::G128(
                    aes_gcm::Aes128Gcm::new_from_slice(key).map_err(|_| bad("gcm key"))?,
                )),
                None,
            ),
            CipherKind::Aes256Gcm => (
                None,
                Some(Gcm::G256(
                    aes_gcm::Aes256Gcm::new_from_slice(key).map_err(|_| bad("gcm key"))?,
                )),
                None,
            ),
            CipherKind::ChachaPoly => (None, None, Some(ChachaPoly::new(key))),
            CipherKind::Aes128Ctr | CipherKind::Aes192Ctr | CipherKind::Aes256Ctr => {
                macro_rules! mk {
                    ($t:ty) => {
                        Box::new(Ctr::<$t>::new(key, iv)?) as Box<dyn Bulk>
                    };
                }
                let c = match kind {
                    CipherKind::Aes128Ctr => mk!(aes04::Aes128),
                    CipherKind::Aes192Ctr => mk!(aes04::Aes192),
                    _ => mk!(aes04::Aes256),
                };
                (Some(c), None, None)
            }
            CipherKind::Aes128Cbc
            | CipherKind::Aes192Cbc
            | CipherKind::Aes256Cbc
            | CipherKind::BlowfishCbc
            | CipherKind::Cast128Cbc
            | CipherKind::TdesCbc => {
                macro_rules! mk {
                    ($t:ty) => {
                        Box::new(Cbc::<$t>::new(key, iv, encrypt)?) as Box<dyn Bulk>
                    };
                }
                let c: Box<dyn Bulk> = match kind {
                    CipherKind::Aes128Cbc => mk!(aes04::Aes128),
                    CipherKind::Aes192Cbc => mk!(aes04::Aes192),
                    CipherKind::Aes256Cbc => mk!(aes04::Aes256),
                    CipherKind::BlowfishCbc => mk!(blowfish::Blowfish),
                    CipherKind::Cast128Cbc => mk!(cast5::Cast5),
                    _ => mk!(des::TdesEde3),
                };
                (Some(c), None, None)
            }
            CipherKind::Arcfour128 | CipherKind::Arcfour => {
                (Some(Box::new(Rc4::new(key)) as Box<dyn Bulk>), None, None)
            }
        };
        Ok(Dir {
            kind,
            mac_kind,
            bulk,
            mac: SshMac::new(mac_kind, mac_key),
            gcm,
            gcm_iv,
            cp,
            seq: 0,
        })
    }

    fn unit(&self) -> usize {
        self.kind.block_size().max(8)
    }

    /// `sub_100404A94`: assemble + seal one packet onto `out`.
    pub fn seal(&mut self, payload: &[u8], out: &mut Vec<u8>) -> io::Result<()> {
        let seq = self.seq;
        self.seq = self.seq.wrapping_add(1);
        match self.kind {
            CipherKind::ChachaPoly => {
                let m = (payload.len() + 1) & 7;
                let pad = if m > 4 { 16 - m } else { 8 - m };
                let pkt_len = 1 + payload.len() + pad;
                let base = out.len();
                out.extend_from_slice(&(pkt_len as u32).to_be_bytes());
                out.push(pad as u8);
                out.extend_from_slice(payload);
                let mut p = vec![0u8; pad];
                random(&mut p);
                out.extend_from_slice(&p);
                let buf = &mut out[base..];
                let cp = self.cp.as_mut().expect("cp");
                cp.hdr.set_seq(seq);
                cp.hdr.apply(0, &mut buf[..4]);
                let poly_key = cp.poly_key(seq);
                cp.main.apply(1, &mut buf[4..]);
                let tag = ChachaPoly::poly(buf, &poly_key);
                out.extend_from_slice(&tag);
                Ok(())
            }
            CipherKind::Aes128Gcm | CipherKind::Aes256Gcm => {
                // AEAD: pad so pkt_len itself is a multiple of 8 (the −4
                // offset in the binary's pad computation).
                let pad = {
                    let mut p = 8 - ((payload.len() + 1) % 8);
                    if p < 4 {
                        p += 8;
                    }
                    p
                };
                let pkt_len = 1 + payload.len() + pad;
                let mut buf = Vec::with_capacity(4 + pkt_len + 16);
                buf.extend_from_slice(&(pkt_len as u32).to_be_bytes());
                buf.push(pad as u8);
                buf.extend_from_slice(payload);
                let mut p = vec![0u8; pad];
                random(&mut p);
                buf.extend_from_slice(&p);
                let aad = buf[..4].to_vec();
                let mut body = buf.split_off(4);
                let tag = match self.gcm.as_mut().expect("gcm") {
                    Gcm::G128(c) => c.encrypt_inout_detached(
                        (&self.gcm_iv).into(),
                        &aad,
                        body.as_mut_slice().into(),
                    ),
                    Gcm::G256(c) => c.encrypt_inout_detached(
                        (&self.gcm_iv).into(),
                        &aad,
                        body.as_mut_slice().into(),
                    ),
                }
                .map_err(|_| bad("gcm seal"))?;
                self.gcm_iv_inc();
                out.extend_from_slice(&aad);
                out.extend_from_slice(&body);
                out.extend_from_slice(&tag);
                Ok(())
            }
            _ => {
                let etm = self.mac_kind.is_etm();
                let unit = self.unit();
                // Non-EtM pads the whole packet (len included) to a unit
                // multiple; EtM pads just the encrypted body (pkt_len).
                let base = if etm { 1usize } else { 5usize };
                let mut pad = unit - ((payload.len() + base) % unit);
                if pad < 4 {
                    pad += unit;
                }
                let pkt_len = 1 + payload.len() + pad;
                let mut buf = Vec::with_capacity(4 + pkt_len + 64);
                buf.extend_from_slice(&(pkt_len as u32).to_be_bytes());
                buf.push(pad as u8);
                buf.extend_from_slice(payload);
                let mut p = vec![0u8; pad];
                random(&mut p);
                buf.extend_from_slice(&p);
                if etm {
                    // EtM: MAC over seq ‖ packet_length ‖ ciphertext body.
                    if let Some(c) = self.bulk.as_mut() {
                        c.apply(&mut buf[4..]);
                    }
                    let tag = self.mac.compute(seq, &buf);
                    buf.extend_from_slice(&tag);
                } else {
                    let tag = self.mac.compute(seq, &buf);
                    if let Some(c) = self.bulk.as_mut() {
                        c.apply(&mut buf[..]);
                    }
                    buf.extend_from_slice(&tag);
                }
                out.extend_from_slice(&buf);
                Ok(())
            }
        }
    }

    fn gcm_iv_inc(&mut self) {
        for i in (4..12).rev() {
            self.gcm_iv[i] = self.gcm_iv[i].wrapping_add(1);
            if self.gcm_iv[i] != 0 {
                break;
            }
        }
    }

    /// Ciphertext bytes needed before the packet length can be read
    /// (`sub_1004035F8`'s first `sub_100405C78` call).
    pub fn probe_len(&self) -> usize {
        if self.kind.is_aead() || self.mac_kind.is_etm() {
            4
        } else {
            self.unit()
        }
    }

    /// Recover the packet length from `buf` (≥ probe_len ciphertext bytes).
    /// Returns (total wire size, decrypted-head) — the head is non-empty only
    /// for non-EtM/non-AEAD ciphers, where reading the length consumed the
    /// first unit of the cipher stream and must be reused by `open`.
    pub fn packet_len(&mut self, buf: &[u8]) -> io::Result<(usize, Option<Vec<u8>>)> {
        match self.kind {
            CipherKind::ChachaPoly => {
                let cp = self.cp.as_mut().expect("cp");
                cp.hdr.set_seq(self.seq);
                let mut len4 = buf[..4].to_vec();
                cp.hdr.apply(0, &mut len4);
                Ok((
                    u32::from_be_bytes(len4.try_into().unwrap()) as usize + 4 + 16,
                    None,
                ))
            }
            CipherKind::Aes128Gcm | CipherKind::Aes256Gcm => Ok((
                u32::from_be_bytes(buf[..4].try_into().unwrap()) as usize + 4 + 16,
                None,
            )),
            _ => {
                if self.mac_kind.is_etm() {
                    let l = u32::from_be_bytes(buf[..4].try_into().unwrap()) as usize;
                    Ok((l + 4 + self.mac_kind.tag_len(), None))
                } else {
                    let mut head = buf[..self.unit()].to_vec();
                    if let Some(c) = self.bulk.as_mut() {
                        c.apply(&mut head);
                    }
                    let l = u32::from_be_bytes(head[..4].try_into().unwrap()) as usize;
                    Ok((l + 4 + self.mac_kind.tag_len(), Some(head)))
                }
            }
        }
    }

    /// Open a complete wire packet (all `packet_len` bytes). `head` is what
    /// `packet_len` returned.
    pub fn open(&mut self, buf: &[u8], head: Option<Vec<u8>>) -> io::Result<Vec<u8>> {
        let seq = self.seq;
        self.seq = self.seq.wrapping_add(1);
        match self.kind {
            CipherKind::ChachaPoly => {
                let (ct, tag) = buf.split_at(buf.len() - 16);
                let cp = self.cp.as_mut().expect("cp");
                let poly_key = cp.poly_key(seq);
                if ChachaPoly::poly(ct, &poly_key) != tag {
                    return Err(bad("chachapoly tag mismatch"));
                }
                let mut plain = ct.to_vec();
                cp.main.apply(1, &mut plain[4..]);
                cp.hdr.set_seq(seq);
                cp.hdr.apply(0, &mut plain[..4]);
                Self::strip_pad(&plain)
            }
            CipherKind::Aes128Gcm | CipherKind::Aes256Gcm => {
                let (ct, tag) = buf.split_at(buf.len() - 16);
                let aad = &ct[..4];
                let mut body = ct[4..].to_vec();
                let t: [u8; 16] = tag.try_into().map_err(|_| bad("gcm tag"))?;
                match self.gcm.as_mut().expect("gcm") {
                    Gcm::G128(c) => c.decrypt_inout_detached(
                        (&self.gcm_iv).into(),
                        aad,
                        body.as_mut_slice().into(),
                        (&t).into(),
                    ),
                    Gcm::G256(c) => c.decrypt_inout_detached(
                        (&self.gcm_iv).into(),
                        aad,
                        body.as_mut_slice().into(),
                        (&t).into(),
                    ),
                }
                .map_err(|_| bad("gcm open"))?;
                self.gcm_iv_inc();
                let mut plain = Vec::with_capacity(body.len() + 4);
                plain.extend_from_slice(aad);
                plain.extend_from_slice(&body);
                Self::strip_pad(&plain)
            }
            _ => {
                let maclen = self.mac_kind.tag_len();
                let (ct, tag) = buf.split_at(buf.len() - maclen);
                if self.mac_kind.is_etm() {
                    if self.mac.compute(seq, ct) != tag {
                        return Err(bad("mac mismatch"));
                    }
                    let mut plain = ct.to_vec();
                    if let Some(c) = self.bulk.as_mut() {
                        c.apply(&mut plain[4..]);
                    }
                    Self::strip_pad(&plain)
                } else {
                    let mut plain =
                        head.unwrap_or_else(|| ct[..ct.len().min(self.unit())].to_vec());
                    let mut rest = ct[plain.len()..].to_vec();
                    if let Some(c) = self.bulk.as_mut() {
                        c.apply(&mut rest);
                    }
                    plain.extend_from_slice(&rest);
                    if self.mac.compute(seq, &plain) != tag {
                        return Err(bad("mac mismatch"));
                    }
                    Self::strip_pad(&plain)
                }
            }
        }
    }

    /// Raw cipher application — used by the private-key decrypter, which
    /// encrypts/decrypts a bare blob with no packet framing.
    pub fn apply_raw(&mut self, data: &mut [u8]) {
        if let Some(c) = self.bulk.as_mut() {
            c.apply(data);
        }
    }

    fn strip_pad(plain: &[u8]) -> io::Result<Vec<u8>> {
        if plain.len() < 5 {
            return Err(bad("short packet"));
        }
        let pad = plain[4] as usize;
        let pkt = u32::from_be_bytes(plain[..4].try_into().unwrap()) as usize;
        if pkt + 4 != plain.len() || pad + 1 > pkt {
            return Err(bad("bad packet framing"));
        }
        Ok(plain[5..plain.len() - pad].to_vec())
    }
}
