//! The SSR cipher layer: `sub_10017B274`/`sub_10017B63C`/`sub_10017B7B0`.
//!
//! Method ids follow `off_1007E7A60` (the 48-entry name table) with the
//! `2022-blake3-*` aliases remapped (`21→20`, `22→18`, `36→35`). Classes from
//! `settings+100`: 0 none, 1 table, 2 EVP stream, 3 sodium-native — stream
//! methods use iv-once framing (`iv ‖ ciphertext`, iv emitted on the first
//! write only, consumed once on the first read), AEAD ids
//! (`dword_10055F6C0`) use the shared `cipher::ss` salt+subkey+record layer.

use crate::cipher::ss;
use md5::{Digest, Md5};

/// `off_1007E7A60` cipher ids.
pub mod id {
    pub const NONE: u8 = 0;
    pub const TABLE: u8 = 1;
    pub const ZERO: u8 = 2;
    pub const RC4: u8 = 3;
    pub const RC4_MD5: u8 = 4;
    pub const RC4_MD5_6: u8 = 5;
    pub const AES_256_CFB: u8 = 6;
    pub const AES_192_CFB: u8 = 7;
    pub const AES_128_CFB: u8 = 8;
    pub const AES_256_CFB1: u8 = 9;
    pub const AES_192_CFB1: u8 = 10;
    pub const AES_128_CFB1: u8 = 11;
    pub const AES_256_CFB8: u8 = 12;
    pub const AES_192_CFB8: u8 = 13;
    pub const AES_128_CFB8: u8 = 14;
    pub const AES_256_CTR: u8 = 15;
    pub const AES_192_CTR: u8 = 16;
    pub const AES_128_CTR: u8 = 17;
    pub const AES_256_GCM: u8 = 18;
    pub const AES_192_GCM: u8 = 19;
    pub const AES_128_GCM: u8 = 20;
    pub const SALSA20: u8 = 32;
    pub const CHACHA20: u8 = 33;
    pub const CHACHA20_IETF: u8 = 34;
    pub const CHACHA20_IETF_POLY1305: u8 = 35;
    pub const CHACHA20_POLY1305: u8 = 37;
    pub const XCHACHA20_IETF_POLY1305: u8 = 38;
}

/// `(name, id)` in `off_1007E7A60` order.
static NAMES: &[(&str, u8)] = &[
    ("none", 0),
    ("table", 1),
    ("zero", 2),
    ("rc4", 3),
    ("rc4-md5", 4),
    ("rc4-md5-6", 5),
    ("aes-256-cfb", 6),
    ("aes-192-cfb", 7),
    ("aes-128-cfb", 8),
    ("aes-256-cfb1", 9),
    ("aes-192-cfb1", 10),
    ("aes-128-cfb1", 11),
    ("aes-256-cfb8", 12),
    ("aes-192-cfb8", 13),
    ("aes-128-cfb8", 14),
    ("aes-256-ctr", 15),
    ("aes-192-ctr", 16),
    ("aes-128-ctr", 17),
    ("aes-256-gcm", 18),
    ("aes-192-gcm", 19),
    ("aes-128-gcm", 20),
    ("2022-blake3-aes-128-gcm", 21),
    ("2022-blake3-aes-256-gcm", 22),
    ("camellia-256-cfb", 23),
    ("camellia-192-cfb", 24),
    ("camellia-128-cfb", 25),
    ("bf-cfb", 26),
    ("cast5-cfb", 27),
    ("des-cfb", 28),
    ("idea-cfb", 29),
    ("rc2-cfb", 30),
    ("seed-cfb", 31),
    ("salsa20", 32),
    ("chacha20", 33),
    ("chacha20-ietf", 34),
    ("chacha20-ietf-poly1305", 35),
    ("2022-blake3-chacha20-poly1305", 36),
    ("chacha20-poly1305", 37),
    ("xchacha20-ietf-poly1305", 38),
    ("sodium-aes-256-gcm", 39),
    ("aegis-128l", 40),
    ("aegis-256", 41),
    ("aez-384", 42),
    ("lea-128-gcm", 43),
    ("lea-192-gcm", 44),
    ("lea-256-gcm", 45),
    ("rabbit128-poly1305", 46),
    ("deoxys-ii-256-128", 47),
];

/// `dword_10055F540`: iv (or AEAD salt) length per id.
static IV_LEN: &[u8] = &[
    0, 0, 0, 0, 16, 6, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 32, 24, 16, 16, 32, 16, 16,
    16, 8, 8, 8, 8, 8, 16, 8, 8, 12, 32, 32, 32, 32, 16, 16, 32, 48, 16, 24, 32, 16, 32,
];

/// `dword_10055F600`: key length per id (ids 1/2 fall back to 16 like the
/// ctor's `v7==1` arm).
static KEY_LEN: &[u8] = &[
    16, 16, 16, 16, 16, 16, 32, 24, 16, 32, 24, 16, 32, 24, 16, 32, 24, 16, 32, 24, 16, 16, 32, 32,
    24, 16, 16, 16, 8, 16, 16, 16, 32, 32, 32, 32, 32, 32, 32, 32, 16, 32, 48, 16, 24, 32, 16, 32,
];

/// `sub_1000EAC88`: method name -> id, with the `2022-blake3-*` remap.
pub fn method_id(name: &str) -> Option<u8> {
    let n = name.to_ascii_lowercase();
    let id = NAMES.iter().find(|(s, _)| *s == n)?.1;
    Some(match id {
        21 => 20,
        22 => 18,
        36 => 35,
        _ => id,
    })
}

/// `dword_10055F6C0`: AEAD flag (ids 18-22 and 35-47).
pub fn is_aead(id: u8) -> bool {
    matches!(id, 18..=22 | 35..=47)
}

pub fn key_len(id: u8) -> usize {
    KEY_LEN.get(id as usize).copied().unwrap_or(0) as usize
}

pub fn iv_len(id: u8) -> usize {
    IV_LEN.get(id as usize).copied().unwrap_or(0) as usize
}

pub fn name_of(id: u8) -> &'static str {
    NAMES
        .iter()
        .find(|(_, i)| *i == id)
        .map(|(n, _)| *n)
        .unwrap_or("?")
}

/// `bytes_to_key_with_size` — OpenSSL `EVP_BytesToKey(MD5)` over the password.
pub fn bytes_to_key(password: &[u8], key_len: usize) -> Vec<u8> {
    ss::evp_bytes_to_key(password, key_len)
}

// ---------------------------------------------------------------------------
// stream primitives
// ---------------------------------------------------------------------------

/// RC4 KSA/PRGA (raw `rc4`; `rc4-md5*` derives its session key first).
struct Rc4 {
    s: [u8; 256],
    i: u8,
    j: u8,
}

impl Rc4 {
    fn new(key: &[u8]) -> Rc4 {
        let mut s = [0u8; 256];
        for (i, e) in s.iter_mut().enumerate() {
            *e = i as u8;
        }
        let mut j = 0u8;
        for i in 0..256 {
            j = j.wrapping_add(s[i]).wrapping_add(key[i % key.len()]);
            s.swap(i, j as usize);
        }
        Rc4 { s, i: 0, j: 0 }
    }

    fn apply(&mut self, data: &mut [u8]) {
        for b in data.iter_mut() {
            self.i = self.i.wrapping_add(1);
            self.j = self.j.wrapping_add(self.s[self.i as usize]);
            self.s.swap(self.i as usize, self.j as usize);
            *b ^= self.s[self.s[self.i as usize].wrapping_add(self.s[self.j as usize]) as usize];
        }
    }
}

/// `sub_1001D9EDC` — the `table` substitution cipher: 1023 stable merge-sort
/// passes ordering bytes by `md5(key)[0..8] % (byte + pass)`, then the
/// inverse table for decrypt.
struct Table {
    enc: [u8; 256],
    dec: [u8; 256],
}

impl Table {
    fn new(key: &[u8]) -> Table {
        let d = Md5::digest(key);
        let salt = u64::from_le_bytes(d[..8].try_into().unwrap());
        let mut enc: Vec<u8> = (0..=255).collect();
        for i in 1u64..1024 {
            // Stable ascending sort on `salt % (elem + i)`; the binary's
            // mergesort keeps the left element on ties, which a stable sort
            // reproduces exactly.
            enc.sort_by_key(|&e| salt % (e as u64 + i));
        }
        let mut e = [0u8; 256];
        e.copy_from_slice(&enc);
        let mut dec = [0u8; 256];
        for (i, &v) in enc.iter().enumerate() {
            dec[v as usize] = i as u8;
        }
        Table { enc: e, dec }
    }
}

/// AES CFB-1 (bit feedback) — no RustCrypto mode crate ships it. Per bit:
/// `k = E(shiftreg)`, `out = in ^ k.bit7`, `shiftreg = shiftreg<<1 | out_bit`
/// (encrypt appends the ciphertext bit, decrypt the input bit).
struct Cfb1<C> {
    cipher: C,
    reg: [u8; 16],
    enc: bool,
}

impl<C: cipher05::BlockCipherEncrypt + cipher05::KeyInit> Cfb1<C> {
    fn new(key: &[u8], iv: &[u8], enc: bool) -> Self {
        let mut reg = [0u8; 16];
        reg.copy_from_slice(&iv[..16]);
        Cfb1 {
            cipher: C::new_from_slice(key).unwrap(),
            reg,
            enc,
        }
    }

    fn bit(&mut self, bit: u8) -> u8 {
        let mut ks = cipher05::Block::<C>::try_from(self.reg.as_slice()).unwrap();
        self.cipher.encrypt_block(&mut ks);
        let out = bit ^ (ks[0] >> 7);
        self.reg.copy_within(1.., 0);
        self.reg[15] = if self.enc { out } else { bit };
        out
    }
}

/// Incremental `apply` shim — the cipher-0.4 mode crates expose
/// `BufEncryptor::encrypt(&mut self, &mut [u8])` (cfb-mode) and per-byte
/// `encrypt_block_mut` (cfb8) rather than a shared streaming trait.
trait Apply: Send {
    fn apply(&mut self, data: &mut [u8]);
}

impl<C> Apply for cfb_mode::BufEncryptor<C>
where
    C: cipher04::BlockEncryptMut + cipher04::BlockCipher + Send,
{
    fn apply(&mut self, data: &mut [u8]) {
        self.encrypt(data)
    }
}

impl<C> Apply for cfb_mode::BufDecryptor<C>
where
    C: cipher04::BlockEncryptMut + cipher04::BlockCipher + Send,
{
    fn apply(&mut self, data: &mut [u8]) {
        self.decrypt(data)
    }
}

impl<C> Apply for cfb8::Encryptor<C>
where
    C: cipher04::BlockEncryptMut + cipher04::BlockCipher + Send,
{
    fn apply(&mut self, data: &mut [u8]) {
        use cipher04::BlockEncryptMut;
        for b in data.iter_mut() {
            let mut blk = cipher04::Block::<Self>::default();
            blk[0] = *b;
            self.encrypt_block_mut(&mut blk);
            *b = blk[0];
        }
    }
}

impl<C> Apply for cfb8::Decryptor<C>
where
    C: cipher04::BlockEncryptMut + cipher04::BlockCipher + Send,
{
    fn apply(&mut self, data: &mut [u8]) {
        use cipher04::BlockDecryptMut;
        for b in data.iter_mut() {
            let mut blk = cipher04::Block::<Self>::default();
            blk[0] = *b;
            self.decrypt_block_mut(&mut blk);
            *b = blk[0];
        }
    }
}

enum Stream {
    None,
    Table(Box<Table>),
    Rc4(Box<Rc4>),
    Cfb(Box<dyn Apply>),
    Cfb8(Box<dyn Apply>),
    Cfb1(Box<dyn Cfb1Dyn + Send>),
    Ctr(Box<dyn cipher05::StreamCipher + Send>),
    Salsa(salsa20::Salsa20),
    ChaCha(Box<dyn cipher05::StreamCipher + Send>),
}

trait Cfb1Dyn {
    fn byte(&mut self, b: u8) -> u8;
}

impl<C: cipher05::BlockCipherEncrypt + cipher05::KeyInit + Send> Cfb1Dyn for Cfb1<C> {
    fn byte(&mut self, b: u8) -> u8 {
        let mut out = 0u8;
        for i in 0..8 {
            out |= self.bit((b >> (7 - i)) & 1) << (7 - i);
        }
        out
    }
}

impl Stream {
    fn apply(&mut self, data: &mut [u8]) {
        match self {
            Stream::None => {}
            Stream::Table(_) => {}
            Stream::Rc4(r) => r.apply(data),
            Stream::Cfb(c) => c.apply(data),
            Stream::Cfb8(c) => c.apply(data),
            Stream::Cfb1(c) => {
                for b in data.iter_mut() {
                    *b = c.byte(*b);
                }
            }
            Stream::Ctr(c) => c.apply_keystream(data),
            Stream::Salsa(c) => {
                use cipher04::StreamCipher;
                c.apply_keystream(data)
            }
            Stream::ChaCha(c) => c.apply_keystream(data),
        }
    }
}

use cipher04::KeyIvInit as KeyIvInit04;
use cipher05::KeyIvInit as KeyIvInit05;

/// The stream-cipher half of `sub_10017B63C`: key+iv bound, `apply` ==
/// `EVP_CipherUpdate`. All these modes are self-inverse XOR streams except
/// `table`, which keeps enc/dec halves (`sub_1001D9E60`/`sub_1001D9E9C`).
pub struct StreamCipher {
    s: Stream,
    enc: bool,
}

impl StreamCipher {
    /// `2660C0(ctx, cipher, 0, key, iv, dir)` — `sub_10017A8E4` binds key+iv
    /// for one direction. `rc4-md5*` derives `md5(key ‖ iv)` first
    /// (`sub_1002D9D78`), then schedules raw rc4.
    pub fn new(id: u8, key: &[u8], iv: &[u8], enc: bool) -> Result<StreamCipher, String> {
        let need_iv = |n: usize| -> Result<(), String> {
            if iv.len() < n {
                return Err(format!("ssr method {id}: iv {} < {n}", iv.len()));
            }
            Ok(())
        };
        let s = match id {
            id::NONE | id::ZERO => Stream::None,
            id::TABLE => Stream::Table(Box::new(Table::new(key))),
            id::RC4 => Stream::Rc4(Box::new(Rc4::new(key))),
            id::RC4_MD5 | id::RC4_MD5_6 => {
                let mut h = Md5::new();
                h.update(key);
                h.update(iv);
                Stream::Rc4(Box::new(Rc4::new(&h.finalize())))
            }
            id::AES_256_CFB | id::AES_192_CFB | id::AES_128_CFB => {
                need_iv(16)?;
                macro_rules! cfb {
                    ($a:ty) => {
                        if enc {
                            Box::new(
                                cfb_mode::BufEncryptor::<$a>::new_from_slices(key, &iv[..16])
                                    .map_err(|e| e.to_string())?,
                            ) as Box<dyn Apply>
                        } else {
                            Box::new(
                                cfb_mode::BufDecryptor::<$a>::new_from_slices(key, &iv[..16])
                                    .map_err(|e| e.to_string())?,
                            ) as Box<dyn Apply>
                        }
                    };
                }
                let c = match key.len() {
                    32 => cfb!(aes04::Aes256),
                    24 => cfb!(aes04::Aes192),
                    _ => cfb!(aes04::Aes128),
                };
                Stream::Cfb(c)
            }
            id::AES_256_CFB8 | id::AES_192_CFB8 | id::AES_128_CFB8 => {
                need_iv(16)?;
                macro_rules! cfb8 {
                    ($a:ty) => {
                        if enc {
                            Box::new(
                                cfb8::Encryptor::<$a>::new_from_slices(key, &iv[..16])
                                    .map_err(|e| e.to_string())?,
                            ) as Box<dyn Apply>
                        } else {
                            Box::new(
                                cfb8::Decryptor::<$a>::new_from_slices(key, &iv[..16])
                                    .map_err(|e| e.to_string())?,
                            ) as Box<dyn Apply>
                        }
                    };
                }
                let c = match key.len() {
                    32 => cfb8!(aes04::Aes256),
                    24 => cfb8!(aes04::Aes192),
                    _ => cfb8!(aes04::Aes128),
                };
                Stream::Cfb8(c)
            }
            id::AES_256_CFB1 | id::AES_192_CFB1 | id::AES_128_CFB1 => {
                need_iv(16)?;
                let c: Box<dyn Cfb1Dyn + Send> = match key.len() {
                    32 => Box::new(Cfb1::<aes::Aes256>::new(key, &iv[..16], enc)),
                    24 => Box::new(Cfb1::<aes::Aes192>::new(key, &iv[..16], enc)),
                    _ => Box::new(Cfb1::<aes::Aes128>::new(key, &iv[..16], enc)),
                };
                Stream::Cfb1(c)
            }
            id::AES_256_CTR | id::AES_192_CTR | id::AES_128_CTR => {
                need_iv(16)?;
                let c: Box<dyn cipher05::StreamCipher + Send> = match key.len() {
                    32 => Box::new(
                        ctr::Ctr128BE::<aes::Aes256>::new_from_slices(key, &iv[..16])
                            .map_err(|e| e.to_string())?,
                    ),
                    24 => Box::new(
                        ctr::Ctr128BE::<aes::Aes192>::new_from_slices(key, &iv[..16])
                            .map_err(|e| e.to_string())?,
                    ),
                    _ => Box::new(
                        ctr::Ctr128BE::<aes::Aes128>::new_from_slices(key, &iv[..16])
                            .map_err(|e| e.to_string())?,
                    ),
                };
                Stream::Ctr(c)
            }
            id::SALSA20 => {
                need_iv(8)?;
                Stream::Salsa(
                    KeyIvInit04::new_from_slices(key, &iv[..8]).map_err(|e| e.to_string())?,
                )
            }
            id::CHACHA20 => {
                need_iv(8)?;
                Stream::ChaCha(Box::new(
                    <chacha20::ChaCha20Legacy as KeyIvInit05>::new_from_slices(key, &iv[..8])
                        .map_err(|e| e.to_string())?,
                ))
            }
            id::CHACHA20_IETF => {
                need_iv(12)?;
                Stream::ChaCha(Box::new(
                    <chacha20::ChaCha20 as KeyIvInit05>::new_from_slices(key, &iv[..12])
                        .map_err(|e| e.to_string())?,
                ))
            }
            _ => return Err(format!("ssr method {} ({}) unsupported", id, name_of(id))),
        };
        Ok(StreamCipher { s, enc })
    }

    /// `EVP_CipherUpdate` for streams; `table` picks the enc/dec table.
    pub fn apply(&mut self, data: &mut [u8]) {
        if let Stream::Table(t) = &mut self.s {
            let table = if self.enc { &t.enc } else { &t.dec };
            for b in data.iter_mut() {
                *b = table[*b as usize];
            }
            return;
        }
        self.s.apply(data)
    }
}

// ---------------------------------------------------------------------------
// iv-once framing (sub_10017B63C encrypt / sub_10017B7B0 decrypt)
// ---------------------------------------------------------------------------

/// The encrypting direction: first write emits `iv‖ct` (or the AEAD salt
/// then records), subsequent writes are pure ciphertext (`byte24` flips).
pub struct Encryptor {
    id: u8,
    master: Vec<u8>,
    iv: Vec<u8>,
    stream: Option<StreamCipher>,
    sealer: Option<ss::Sealer>,
    sent_iv: bool,
}

impl Encryptor {
    /// `sub_10017B274(settings, 1)`: derive the master key and pick a random
    /// iv/salt (`arc4random_buf`).
    pub fn new(method: &str, password: &[u8]) -> Result<Encryptor, String> {
        let id = method_id(method).ok_or_else(|| format!("unknown ssr method {method:?}"))?;
        let master = bytes_to_key(password, key_len(id));
        let mut iv = vec![0u8; iv_len(id)];
        crate::ssr::rand_bytes(&mut iv);
        Self::with_iv(id, master, iv)
    }

    /// Deterministic constructor for tests.
    pub fn with_iv(id: u8, master: Vec<u8>, iv: Vec<u8>) -> Result<Encryptor, String> {
        if is_aead(id) {
            let key = ss::subkey(&master, &iv, master.len())?;
            let dispatch = crate::cipher::Dispatch::by_name(aead_name(id)?, &key)?;
            Ok(Encryptor {
                id,
                master,
                iv,
                stream: None,
                sealer: Some(ss::Sealer::new(dispatch, Vec::new())),
                sent_iv: false,
            })
        } else {
            Ok(Encryptor {
                id,
                master,
                iv,
                stream: None,
                sealer: None,
                sent_iv: false,
            })
        }
    }

    /// `sub_10017B63C` encrypt: prepend iv once then stream; AEAD emits the
    /// salt once then `[enc(len)+tag][enc(data)+tag]` records.
    pub fn encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if let Some(sealer) = &mut self.sealer {
            let mut out = Vec::new();
            if !self.sent_iv {
                out.extend_from_slice(&self.iv);
                self.sent_iv = true;
            }
            sealer.seal_record_into(data, &mut out)?;
            return Ok(out);
        }
        if self.stream.is_none() {
            self.stream = Some(StreamCipher::new(self.id, &self.master, &self.iv, true)?);
        }
        let mut out = Vec::with_capacity(data.len() + self.iv.len());
        if !self.sent_iv {
            out.extend_from_slice(&self.iv);
            self.sent_iv = true;
        }
        out.extend_from_slice(data);
        let at = out.len() - data.len();
        self.stream.as_mut().unwrap().apply(&mut out[at..]);
        Ok(out)
    }

    /// `crypto+25 == 1` (the `sub_10017B380` UDP crypto): every datagram
    /// carries a fresh random iv/salt — `iv‖ct` for streams, `salt‖record`
    /// for AEAD (the record is one whole-packet seal, no length prefix).
    pub fn encrypt_udp(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut iv = vec![0u8; iv_len(self.id)];
        crate::ssr::rand_bytes(&mut iv);
        if is_aead(self.id) {
            let key = ss::subkey(&self.master, &iv, self.master.len())?;
            let mut dispatch = crate::cipher::Dispatch::by_name(aead_name(self.id)?, &key)?;
            let mut out = Vec::with_capacity(iv.len() + data.len() + 16);
            out.extend_from_slice(&iv);
            out.extend_from_slice(&dispatch.seal(data)?);
            return Ok(out);
        }
        let mut s = StreamCipher::new(self.id, &self.master, &iv, true)?;
        let mut out = Vec::with_capacity(iv.len() + data.len());
        out.extend_from_slice(&iv);
        out.extend_from_slice(data);
        s.apply(&mut out[iv.len()..]);
        Ok(out)
    }

    /// The send iv — `server_info+24` in the handshake's proto/obfs ctx init.
    pub fn iv(&self) -> &[u8] {
        &self.iv
    }
}

/// The decrypting direction: buffers partial iv until `iv_len` bytes arrive
/// (the `a1+30` accumulation), inits the cipher, then streams.
pub struct Decryptor {
    id: u8,
    master: Vec<u8>,
    iv_len: usize,
    iv: Vec<u8>,
    stream: Option<StreamCipher>,
    opener: Option<ss::Opener>,
    /// AEAD read state: buffered wire + pending payload length.
    buf: Vec<u8>,
    awaiting: Option<usize>,
}

impl Decryptor {
    pub fn new(method: &str, password: &[u8]) -> Result<Decryptor, String> {
        let id = method_id(method).ok_or_else(|| format!("unknown ssr method {method:?}"))?;
        let master = bytes_to_key(password, key_len(id));
        Ok(Decryptor {
            id,
            master,
            iv_len: iv_len(id),
            iv: Vec::new(),
            stream: None,
            opener: None,
            buf: Vec::new(),
            awaiting: None,
        })
    }

    /// `crypto+25` UDP decrypt: read this packet's iv/salt from its head,
    /// key the cipher with it, open the rest — then reset so the next
    /// datagram re-keys (`a1+30` returns to 0).
    pub fn decrypt_udp(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if is_aead(self.id) {
            let salt_len = iv_len(self.id);
            if data.len() <= salt_len {
                return Err("ssr udp packet shorter than salt".into());
            }
            let key = ss::subkey(&self.master, &data[..salt_len], self.master.len())?;
            let mut dispatch = crate::cipher::Dispatch::by_name(aead_name(self.id)?, &key)?;
            return dispatch
                .open(&data[salt_len..])?
                .ok_or_else(|| "ssr udp aead tag mismatch".into());
        }
        if data.len() < self.iv_len {
            return Err("ssr udp packet shorter than iv".into());
        }
        let (iv, ct) = data.split_at(self.iv_len);
        let mut s = StreamCipher::new(self.id, &self.master, iv, false)?;
        let mut out = ct.to_vec();
        s.apply(&mut out);
        Ok(out)
    }

    /// `sub_10017B7B0` decrypt. Partial input buffers internally.
    pub fn decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if is_aead(self.id) {
            return self.decrypt_aead(data);
        }
        let mut off = 0usize;
        if self.stream.is_none() {
            let need = self.iv_len - self.iv.len();
            let take = need.min(data.len());
            self.iv.extend_from_slice(&data[..take]);
            off += take;
            if self.iv.len() < self.iv_len {
                return Ok(Vec::new());
            }
            self.stream = Some(StreamCipher::new(
                self.id,
                &self.master,
                &self.iv.clone(),
                false,
            )?);
        }
        let mut out = data[off..].to_vec();
        if let Some(s) = &mut self.stream {
            s.apply(&mut out);
        }
        Ok(out)
    }

    fn decrypt_aead(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.buf.extend_from_slice(data);
        let salt_len = iv_len(self.id);
        if self.opener.is_none() {
            if self.buf.len() < salt_len {
                return Ok(Vec::new());
            }
            let salt: Vec<u8> = self.buf.drain(..salt_len).collect();
            let key = ss::subkey(&self.master, &salt, self.master.len())?;
            let dispatch = crate::cipher::Dispatch::by_name(aead_name(self.id)?, &key)?;
            self.opener = Some(ss::Opener::new(dispatch));
        }
        let opener = self.opener.as_mut().unwrap();
        let lrl = opener.length_record_len();
        let mut out = Vec::new();
        loop {
            let n = match self.awaiting {
                Some(n) => n,
                None => {
                    if self.buf.len() < lrl {
                        return Ok(out);
                    }
                    match opener.payload_len(&self.buf[..lrl])? {
                        ss::Record::Eof => return Ok(out),
                        ss::Record::Payload(n) => {
                            self.awaiting = Some(n);
                            n
                        }
                    }
                }
            };
            let rec_len = lrl + opener.payload_record_len(n);
            if self.buf.len() < rec_len {
                return Ok(out);
            }
            let mut rec: Vec<u8> = self.buf.drain(lrl..rec_len).collect();
            self.buf.drain(..lrl);
            match opener.payload_in_place(&mut rec)? {
                true => out.extend_from_slice(&rec[..n]),
                false => return Err("ssr aead record tag mismatch".into()),
            }
            self.awaiting = None;
        }
    }
}

/// `ss` AEAD method names by id — the subset the shared `cipher::ss` layer
/// covers.
fn aead_name(id: u8) -> Result<&'static str, String> {
    match id {
        id::AES_128_GCM => Ok("aes-128-gcm"),
        id::AES_192_GCM => Ok("aes-192-gcm"),
        id::AES_256_GCM => Ok("aes-256-gcm"),
        id::CHACHA20_IETF_POLY1305 => Ok("chacha20-ietf-poly1305"),
        id::CHACHA20_POLY1305 => Ok("chacha20-poly1305"),
        id::XCHACHA20_IETF_POLY1305 => Ok("xchacha20-ietf-poly1305"),
        39 => Ok("sodium-aes-256-gcm"),
        40 => Ok("aegis-128l"),
        41 => Ok("aegis-256"),
        42 => Ok("aez-384"),
        43 => Ok("lea-128-gcm"),
        44 => Ok("lea-192-gcm"),
        45 => Ok("lea-256-gcm"),
        46 => Ok("rabbit128-poly1305"),
        47 => Ok("deoxys-ii-256-128"),
        _ => Err(format!(
            "ssr aead method {} ({}) unsupported",
            id,
            name_of(id)
        )),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const METHODS: &[&str] = &[
        "none",
        "table",
        "rc4",
        "rc4-md5",
        "rc4-md5-6",
        "aes-256-cfb",
        "aes-192-cfb",
        "aes-128-cfb",
        "aes-256-cfb1",
        "aes-192-cfb1",
        "aes-128-cfb1",
        "aes-256-cfb8",
        "aes-192-cfb8",
        "aes-128-cfb8",
        "aes-256-ctr",
        "aes-192-ctr",
        "aes-128-ctr",
        "salsa20",
        "chacha20",
        "chacha20-ietf",
    ];

    /// TCP stream roundtrip: `iv‖ct` once, then pure ciphertext; the
    /// decryptor re-keys from the first `iv_len` bytes.
    #[test]
    fn stream_methods_roundtrip() {
        for m in METHODS {
            let mut e = Encryptor::new(m, b"test-password").unwrap();
            let mut d = Decryptor::new(m, b"test-password").unwrap();
            let p1 = b"address-head-bytes";
            let p2 =
                b"the first chunk of payload, long enough to span a block boundary...............";
            let mut wire = e.encrypt(p1).unwrap();
            wire.extend_from_slice(&e.encrypt(p2).unwrap());
            let mut plain = d.decrypt(&wire).unwrap();
            plain.extend_from_slice(&d.decrypt(&[]).unwrap());
            let mut expect = Vec::new();
            expect.extend_from_slice(p1);
            expect.extend_from_slice(p2);
            assert_eq!(plain, expect, "{m} roundtrip");
        }
    }

    /// The decryptor buffers a partial iv — feed it byte by byte.
    #[test]
    fn partial_iv_reassembles() {
        let mut e = Encryptor::new("aes-128-cfb", b"k").unwrap();
        let mut d = Decryptor::new("aes-128-cfb", b"k").unwrap();
        let wire = e.encrypt(b"hello stream").unwrap();
        let mut plain = Vec::new();
        for b in &wire {
            plain.extend_from_slice(&d.decrypt(&[*b]).unwrap());
        }
        assert_eq!(plain, b"hello stream");
    }

    /// UDP mode: every packet carries a fresh iv and stands alone.
    #[test]
    fn udp_packets_have_own_iv() {
        for m in ["aes-128-cfb", "rc4-md5", "chacha20", "table"] {
            let mut e = Encryptor::new(m, b"pw").unwrap();
            let mut d = Decryptor::new(m, b"pw").unwrap();
            let a = e.encrypt_udp(b"first").unwrap();
            let b = e.encrypt_udp(b"second").unwrap();
            let ivl = iv_len(method_id(m).unwrap());
            assert!(ivl == 0 || &a[..ivl] != &b[..ivl], "{m}: iv must rotate");
            assert_eq!(d.decrypt_udp(&a).unwrap(), b"first", "{m}");
            assert_eq!(d.decrypt_udp(&b).unwrap(), b"second", "{m}");
        }
    }

    /// Every AEAD name the binary dispatches (ids 18-22, 35-47).
    const AEAD_METHODS: &[&str] = &[
        "aes-128-gcm",
        "aes-192-gcm",
        "aes-256-gcm",
        "2022-blake3-aes-128-gcm",
        "2022-blake3-aes-256-gcm",
        "chacha20-ietf-poly1305",
        "2022-blake3-chacha20-poly1305",
        "chacha20-poly1305",
        "xchacha20-ietf-poly1305",
        "sodium-aes-256-gcm",
        "aegis-128l",
        "aegis-256",
        "aez-384",
        "lea-128-gcm",
        "lea-192-gcm",
        "lea-256-gcm",
        "rabbit128-poly1305",
        "deoxys-ii-256-128",
    ];

    /// AEAD stream roundtrip incl. a record split mid-way.
    #[test]
    fn aead_tcp_roundtrip() {
        for m in AEAD_METHODS {
            let mut e = Encryptor::new(m, b"pw").unwrap();
            let mut d = Decryptor::new(m, b"pw").unwrap();
            let mut wire = e.encrypt(b"part-one").unwrap();
            wire.extend_from_slice(&e.encrypt(b"part-two-longer-payload").unwrap());
            // Feed in two slices to prove partial-record buffering.
            let cut = wire.len() / 2;
            let mut plain = d.decrypt(&wire[..cut]).unwrap();
            plain.extend_from_slice(&d.decrypt(&wire[cut..]).unwrap());
            assert_eq!(plain, b"part-onepart-two-longer-payload", "{m}");
        }
    }

    #[test]
    fn aead_udp_roundtrip() {
        for m in AEAD_METHODS {
            let mut e = Encryptor::new(m, b"pw").unwrap();
            let mut d = Decryptor::new(m, b"pw").unwrap();
            let pkt = e.encrypt_udp(b"udp-payload").unwrap();
            assert_eq!(d.decrypt_udp(&pkt).unwrap(), b"udp-payload", "{m}");
        }
    }

    /// Method table: `2022-blake3-*` aliases remap onto their base ids.
    #[test]
    fn method_table_remaps() {
        assert_eq!(method_id("2022-blake3-aes-128-gcm"), Some(20));
        assert_eq!(method_id("2022-blake3-aes-256-gcm"), Some(18));
        assert_eq!(method_id("2022-blake3-chacha20-poly1305"), Some(35));
        assert_eq!(method_id("aes-128-cfb"), Some(8));
        assert_eq!(method_id("bogus"), None);
    }
}
