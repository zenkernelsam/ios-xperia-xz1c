//! The `DLWKcpBlockCrypt` family — `+[DLWKcpSession blockWithCryptor:]`'s
//! twelve-name dispatch (`xor`, `aes`, `aes-128`, `aes-192`, `aes-256`,
//! `aes-128gcm`, `aes-192gcm`, `aes-256gcm`, `blowfish`, `salsa20`,
//! `twofish`, `3des`, `cast5`, `xtea`, `tea`) — a faithful kcp-go
//! `crypt.go` port:
//!
//!   - PBKDF2-HMAC-SHA1(password, salt="kcp-go", 4096, 32B) derives the key.
//!   - Non-AEAD ciphers run a hand-rolled CFB over the *whole* packet —
//!     `nonce ‖ crc32 ‖ fec-hdr ‖ kcp` — chained from the fixed 16-byte
//!     `initialVector`. The nonce is inside the encrypted region.
//!   - Salsa20 XORKeyStreams bytes 8.. with nonce = bytes 0..8.
//!   - `xor` XORs a PBKDF2-derived table (salt `sH3CIVoF#rWLtJo6`, 1 round,
//!     2048 bytes — the corpus's constants, pre-v5 kcp-go).
//!   - `aes-*gcm` seals `nonce(12) ‖ ct ‖ tag(16)` with no CRC and no
//!     additional data.
//!   - `none` copies through untouched (kcptun's `crypt=none` arm — the
//!     session then applies no crypt header at all).

use aes_gcm::aead::{Aead as _, KeyInit};
use aes_gcm::{Aes128Gcm, Aes256Gcm, Key, Nonce};

/// aes-gcm has no `Aes192Gcm` alias — `AesGcm<Aes192, U12>` it is.
type Aes192Gcm = aes_gcm::AesGcm<aes_gcm::aes::Aes192, aes_gcm::aead::consts::U12>;

/// cipher-0.4's `GenericArray` (the `Key<B>`/`Block<B>` backing type).
use cipher04::generic_array::GenericArray as GArr04;
use pbkdf2::pbkdf2_hmac;
use sha1::Sha1;

/// kcp-go's `initialVector` — byte-exact from `crypt.go` / the corpus blob.
const IV: [u8; 16] = [
    167, 115, 79, 156, 18, 172, 27, 1, 164, 21, 242, 193, 252, 120, 230, 107,
];
const XOR_SALT: &[u8] = b"sH3CIVoF#rWLtJo6";
const KDF_SALT: &[u8] = b"kcp-go";
const XOR_TABLE_LEN: usize = 2048;

/// `pbkdf2_hmac::<Sha1>(password, "kcp-go", 4096)` → 32 bytes.
pub(crate) fn derive_key(password: &[u8]) -> [u8; 32] {
    let mut key = [0u8; 32];
    pbkdf2_hmac::<Sha1>(password, KDF_SALT, 4096, &mut key);
    key
}

/// The crypt contract — `nonceSize` covers the random head; for non-AEAD
/// the caller additionally prepends a CRC32 (the binary's `cryptHeaderSize`
/// split: nonce + crc).
pub(crate) trait Crypt: Send + Sync {
    /// Random bytes the caller writes at the head before encryption.
    fn nonce_size(&self) -> usize;
    /// AEAD tag tail (0 for CFB/XOR ciphers).
    fn tag_size(&self) -> usize;
    /// True for the AEAD family — the CRC32 is skipped for these.
    fn is_aead(&self) -> bool {
        false
    }
    /// Encrypt `src` in place into `dst` (same length for non-AEAD).
    fn encrypt(&self, dst: &mut [u8], src: &[u8]);
    /// Returns `None` on AEAD auth failure; non-AEAD ciphers cannot fail.
    fn decrypt(&self, dst: &mut [u8], src: &[u8]) -> Result<(), ()>;
}

// ── Single-block ECB helper over both cipher trait generations ─────────────
//
// The crypts only ever need "encrypt one block" — CFB feedback and decrypt
// both reuse it.

/// cipher-0.4 ciphers (blowfish/cast5/des; tea/xtea/twofish/aes are
/// cipher-0.5 or hand-rolled below).
fn enc04<B>(cipher: &B, buf: &mut [u8])
where
    B: cipher04::BlockCipher + cipher04::BlockEncrypt,
{
    let n = cipher04::Block::<B>::default().len();
    let mut t = cipher04::Block::<B>::clone_from_slice(&buf[..n]);
    cipher.encrypt_block(&mut t);
    buf[..n].copy_from_slice(&t);
}

/// cipher-0.5 ciphers (aes 0.9 family).
fn enc05<B>(cipher: &B, buf: &mut [u8])
where
    B: cipher05::BlockSizeUser + cipher05::BlockCipherEncrypt,
{
    let n = cipher05::Block::<B>::default().len();
    let mut t = cipher05::Block::<B>::default();
    t.copy_from_slice(&buf[..n]);
    cipher.encrypt_block(&mut t);
    buf[..n].copy_from_slice(t.as_slice());
}

/// The hand-rolled CFB: `tbl = E(IV[0..bs])`, then per block
/// `out = in ^ tbl; tbl = E(out)` — encrypt; decrypt keeps the ciphertext
/// as the next pad (`tmp = in; out = in ^ tbl; tbl = E(tmp)`).
struct Cfb<F>
where
    F: Fn(&mut [u8]),
{
    bs: usize,
    enc: F,
}

impl<F: Fn(&mut [u8])> Cfb<F> {
    fn apply(&self, buf: &mut [u8]) {
        let bs = self.bs;
        let mut tbl = IV[..bs].to_vec();
        (self.enc)(&mut tbl);
        for chunk in buf.chunks_mut(bs) {
            let n = chunk.len();
            for i in 0..n {
                chunk[i] ^= tbl[i];
            }
            if n == bs {
                tbl.copy_from_slice(chunk);
                (self.enc)(&mut tbl);
            }
        }
    }
    fn apply_decrypt(&self, buf: &mut [u8]) {
        let bs = self.bs;
        let mut tbl = IV[..bs].to_vec();
        (self.enc)(&mut tbl);
        for chunk in buf.chunks_mut(bs) {
            let n = chunk.len();
            if n == bs {
                let mut next = tbl.clone();
                next.copy_from_slice(chunk); // ciphertext feeds the next pad
                for i in 0..n {
                    chunk[i] ^= tbl[i];
                }
                tbl = next;
                (self.enc)(&mut tbl);
            } else {
                for i in 0..n {
                    chunk[i] ^= tbl[i];
                }
            }
        }
    }
}

/// Non-AEAD crypt: nonce 16, tag 0; encrypts/decrypts the whole buffer.
struct CfbCrypt {
    cfb: Cfb<Box<dyn Fn(&mut [u8]) + Send + Sync>>,
}

impl Crypt for CfbCrypt {
    fn nonce_size(&self) -> usize {
        16
    }
    fn tag_size(&self) -> usize {
        0
    }
    fn encrypt(&self, dst: &mut [u8], src: &[u8]) {
        dst.copy_from_slice(src);
        self.cfb.apply(dst);
    }
    fn decrypt(&self, dst: &mut [u8], src: &[u8]) -> Result<(), ()> {
        dst.copy_from_slice(src);
        self.cfb.apply_decrypt(dst);
        Ok(())
    }
}

fn cfb<F>(bs: usize, enc: F) -> Box<dyn Crypt>
where
    F: Fn(&mut [u8]) + Send + Sync + 'static,
{
    Box::new(CfbCrypt {
        cfb: Cfb {
            bs,
            enc: Box::new(enc),
        },
    })
}

// ── cipher builders ────────────────────────────────────────────────────────

fn enc_aes128(c: &aes::Aes128, b: &mut [u8]) {
    enc05(c, b)
}
fn enc_aes192(c: &aes::Aes192, b: &mut [u8]) {
    enc05(c, b)
}
fn enc_aes256(c: &aes::Aes256, b: &mut [u8]) {
    enc05(c, b)
}
fn enc_twofish(c: &twofish::Twofish, b: &mut [u8]) {
    enc05(c, b)
}
fn enc_3des(c: &des::TdesEde3, b: &mut [u8]) {
    enc04(c, b)
}
fn enc_blowfish(c: &blowfish::Blowfish, b: &mut [u8]) {
    enc04(c, b)
}
fn enc_cast5(c: &cast5::Cast5, b: &mut [u8]) {
    enc04(c, b)
}
/// `DLWKcpTeaBlockCrypt` — kcp-go calls `tea.NewCipherWithRounds(key, 16)`:
/// x/crypto's TEA layout (v0 mixes the *old* sum, v1 the incremented one).
struct Tea([u32; 4]);

impl Tea {
    fn new(key: &[u8]) -> Tea {
        Tea([
            u32::from_be_bytes(key[0..4].try_into().unwrap()),
            u32::from_be_bytes(key[4..8].try_into().unwrap()),
            u32::from_be_bytes(key[8..12].try_into().unwrap()),
            u32::from_be_bytes(key[12..16].try_into().unwrap()),
        ])
    }
    fn enc_block(&self, b: &mut [u8]) {
        let [k0, k1, k2, k3] = self.0;
        let mut v0 = u32::from_be_bytes(b[0..4].try_into().unwrap());
        let mut v1 = u32::from_be_bytes(b[4..8].try_into().unwrap());
        // Binary: `sum` seeds at delta and feeds *both* halves before the
        // end-of-body `sum += delta`; the loop runs `rounds >> 1` = 8 times.
        let mut sum = 0x9e37_79b9u32;
        for _ in 0..8 {
            v0 = v0.wrapping_add(
                k0.wrapping_add(v1 << 4) ^ v1.wrapping_add(sum) ^ k1.wrapping_add(v1 >> 5),
            );
            v1 = v1.wrapping_add(
                k2.wrapping_add(v0 << 4) ^ sum.wrapping_add(v0) ^ k3.wrapping_add(v0 >> 5),
            );
            sum = sum.wrapping_add(0x9e37_79b9);
        }
        b[0..4].copy_from_slice(&v0.to_be_bytes());
        b[4..8].copy_from_slice(&v1.to_be_bytes());
    }
}

fn enc_tea(c: &Tea, b: &mut [u8]) {
    c.enc_block(b)
}

/// `DLWKcpXTeaBlockCrypt` — the RustCrypto `xtea` crate is little-endian
/// (key, block in/out all `from_le_bytes`), which is a *different cipher* on
/// the wire than the binary's big-endian XTEA. The binary precomputes
/// `table[64]` exactly like x/crypto's `initCipher`:
/// `table[i] = sum+k[sum&3]; sum+=delta; table[i+1] = sum+k[(sum>>11)&3]`.
struct Xtea([u32; 64]);

impl Xtea {
    fn new(key: &[u8]) -> Xtea {
        let k = [
            u32::from_be_bytes(key[0..4].try_into().unwrap()),
            u32::from_be_bytes(key[4..8].try_into().unwrap()),
            u32::from_be_bytes(key[8..12].try_into().unwrap()),
            u32::from_be_bytes(key[12..16].try_into().unwrap()),
        ];
        let mut table = [0u32; 64];
        let mut sum = 0u32;
        let mut i = 0;
        while i < 64 {
            table[i] = sum.wrapping_add(k[(sum & 3) as usize]);
            i += 1;
            sum = sum.wrapping_add(0x9e37_79b9);
            table[i] = sum.wrapping_add(k[((sum >> 11) & 3) as usize]);
            i += 1;
        }
        Xtea(table)
    }
    fn enc_block(&self, b: &mut [u8]) {
        let mut v0 = u32::from_be_bytes(b[0..4].try_into().unwrap());
        let mut v1 = u32::from_be_bytes(b[4..8].try_into().unwrap());
        let mut i = 0;
        while i < 64 {
            v0 = v0.wrapping_add(((v1 << 4) ^ (v1 >> 5)).wrapping_add(v1) ^ self.0[i]);
            i += 1;
            v1 = v1.wrapping_add(((v0 << 4) ^ (v0 >> 5)).wrapping_add(v0) ^ self.0[i]);
            i += 1;
        }
        b[0..4].copy_from_slice(&v0.to_be_bytes());
        b[4..8].copy_from_slice(&v1.to_be_bytes());
    }
}

fn enc_xtea(c: &Xtea, b: &mut [u8]) {
    c.enc_block(b)
}

fn aes_cfb(key: &[u8]) -> Box<dyn Crypt> {
    use cipher05::KeyInit;
    match key.len() {
        16 => {
            let c = aes::Aes128::new(key[..16].try_into().unwrap());
            cfb(16, move |b: &mut [u8]| enc_aes128(&c, b))
        }
        24 => {
            let c = aes::Aes192::new(key[..24].try_into().unwrap());
            cfb(16, move |b: &mut [u8]| enc_aes192(&c, b))
        }
        _ => {
            let c = aes::Aes256::new(key[..32].try_into().unwrap());
            cfb(16, move |b: &mut [u8]| enc_aes256(&c, b))
        }
    }
}

// ── AEAD ────────────────────────────────────────────────────────────────────

struct GcmCrypt {
    key: Vec<u8>,
    bits: u32,
}

impl Crypt for GcmCrypt {
    fn nonce_size(&self) -> usize {
        12
    }
    fn tag_size(&self) -> usize {
        16
    }
    fn is_aead(&self) -> bool {
        true
    }
    fn encrypt(&self, dst: &mut [u8], src: &[u8]) {
        // dst = src + 16-byte tag tail; nonce is src[..12].
        let nonce = Nonce::from_slice(&src[..12]);
        dst[..12].copy_from_slice(&src[..12]);
        let ct = match self.bits {
            128 => Aes128Gcm::new(Key::<Aes128Gcm>::from_slice(&self.key))
                .encrypt(nonce, &src[12..])
                .expect("gcm seal"),
            192 => Aes192Gcm::new(Key::<Aes192Gcm>::from_slice(&self.key))
                .encrypt(nonce, &src[12..])
                .expect("gcm seal"),
            _ => Aes256Gcm::new(Key::<Aes256Gcm>::from_slice(&self.key))
                .encrypt(nonce, &src[12..])
                .expect("gcm seal"),
        };
        dst[12..12 + ct.len()].copy_from_slice(&ct);
    }
    fn decrypt(&self, dst: &mut [u8], src: &[u8]) -> Result<(), ()> {
        if src.len() < 12 + 16 {
            return Err(());
        }
        let nonce = Nonce::from_slice(&src[..12]);
        let pt = match self.bits {
            128 => {
                Aes128Gcm::new(Key::<Aes128Gcm>::from_slice(&self.key)).decrypt(nonce, &src[12..])
            }
            192 => {
                Aes192Gcm::new(Key::<Aes192Gcm>::from_slice(&self.key)).decrypt(nonce, &src[12..])
            }
            _ => Aes256Gcm::new(Key::<Aes256Gcm>::from_slice(&self.key)).decrypt(nonce, &src[12..]),
        };
        let pt = pt.map_err(|_| ())?;
        dst[..pt.len()].copy_from_slice(&pt);
        Ok(())
    }
}

// ── Salsa20 ────────────────────────────────────────────────────────────────

struct SalsaCrypt {
    key: [u8; 32],
}

impl Crypt for SalsaCrypt {
    fn nonce_size(&self) -> usize {
        // occupies the cryptHeaderSize slot (16) but only the first 8 bytes
        // are the real salsa nonce — the rest just gets XORed.
        16
    }
    fn tag_size(&self) -> usize {
        0
    }
    fn encrypt(&self, dst: &mut [u8], src: &[u8]) {
        use cipher04::{KeyIvInit, StreamCipher};
        dst[..8].copy_from_slice(&src[..8]);
        let mut c = salsa20::Salsa20::new(&self.key.into(), src[..8].into());
        dst[8..].copy_from_slice(&src[8..]);
        c.apply_keystream(&mut dst[8..]);
    }
    fn decrypt(&self, dst: &mut [u8], src: &[u8]) -> Result<(), ()> {
        self.encrypt(dst, src); // XOR keystream is symmetric
        Ok(())
    }
}

// ── XOR table ──────────────────────────────────────────────────────────────

struct XorCrypt {
    table: Vec<u8>,
}

impl Crypt for XorCrypt {
    fn nonce_size(&self) -> usize {
        16
    }
    fn tag_size(&self) -> usize {
        0
    }
    fn encrypt(&self, dst: &mut [u8], src: &[u8]) {
        for (i, d) in dst.iter_mut().enumerate() {
            *d = src[i] ^ self.table[i % self.table.len()];
        }
    }
    fn decrypt(&self, dst: &mut [u8], src: &[u8]) -> Result<(), ()> {
        self.encrypt(dst, src);
        Ok(())
    }
}

// ── none ────────────────────────────────────────────────────────────────────

struct NoneCrypt;
impl Crypt for NoneCrypt {
    fn nonce_size(&self) -> usize {
        // nil-block sessions still emit `nonce16‖crc4` (setupKcp always
        // sets noceSize=16 / overheadSize=20 for non-AEAD) — `none` is an
        // identity cipher under the full crypt header.
        16
    }
    fn tag_size(&self) -> usize {
        0
    }
    fn encrypt(&self, dst: &mut [u8], src: &[u8]) {
        dst.copy_from_slice(src);
    }
    fn decrypt(&self, dst: &mut [u8], src: &[u8]) -> Result<(), ()> {
        dst.copy_from_slice(src);
        Ok(())
    }
}

/// `+[DLWKcpSession blockWithCryptor:]` — the name → crypt dispatch.
/// `key` is the already-derived 32-byte key. Unknown names return `None`.
pub(crate) fn block_with_cryptor(name: &str, key: &[u8; 32]) -> Option<Box<dyn Crypt>> {
    let k = key.as_slice();
    Some(match name {
        "xor" => {
            // PBKDF2-HMAC-SHA1(derivedKey, "sH3CIVoF#rWLtJo6", 32 rounds,
            // 2048B) — DLWKcpXorBlockCrypt init (0x1003f31bc).
            let mut table = vec![0u8; XOR_TABLE_LEN];
            pbkdf2_hmac::<Sha1>(k, XOR_SALT, 32, &mut table);
            Box::new(XorCrypt { table })
        }
        "aes" => aes_cfb(&k[..32]),
        "aes-128" => aes_cfb(&k[..16]),
        "aes-192" => aes_cfb(&k[..24]),
        "aes-256" => aes_cfb(&k[..32]),
        "aes-128gcm" => Box::new(GcmCrypt {
            key: k[..16].to_vec(),
            bits: 128,
        }),
        "aes-192gcm" => Box::new(GcmCrypt {
            key: k[..24].to_vec(),
            bits: 192,
        }),
        "aes-256gcm" | "aes-gcm" => Box::new(GcmCrypt {
            key: k[..32].to_vec(),
            bits: 256,
        }),
        "salsa20" => {
            let mut key = [0u8; 32];
            key.copy_from_slice(&k[..32]);
            Box::new(SalsaCrypt { key })
        }
        "twofish" => {
            use cipher05::KeyInit;
            let c = twofish::Twofish::new(k[..32].try_into().unwrap());
            Box::new(CfbCrypt {
                cfb: Cfb {
                    bs: 16,
                    enc: Box::new(move |b: &mut [u8]| enc_twofish(&c, b)),
                },
            })
        }
        "3des" => {
            use cipher04::KeyInit;
            let c = des::TdesEde3::new(GArr04::from_slice(&k[..24]));
            Box::new(CfbCrypt {
                cfb: Cfb {
                    bs: 8,
                    enc: Box::new(move |b: &mut [u8]| enc_3des(&c, b)),
                },
            })
        }
        "blowfish" => {
            use cipher04::KeyInit;
            let c = blowfish::Blowfish::new_from_slice(&k[..32]).unwrap();
            Box::new(CfbCrypt {
                cfb: Cfb {
                    bs: 8,
                    enc: Box::new(move |b: &mut [u8]| enc_blowfish(&c, b)),
                },
            })
        }
        "cast5" => {
            use cipher04::KeyInit;
            let c = cast5::Cast5::new(GArr04::from_slice(&k[..16]));
            Box::new(CfbCrypt {
                cfb: Cfb {
                    bs: 8,
                    enc: Box::new(move |b: &mut [u8]| enc_cast5(&c, b)),
                },
            })
        }
        "tea" => {
            // kcp-go `NewTEABlockCrypt` → `tea.NewCipherWithRounds(key, 16)`
            // — 16-round TEA, hand-rolled above.
            let c = Tea::new(&k[..16]);
            Box::new(CfbCrypt {
                cfb: Cfb {
                    bs: 8,
                    enc: Box::new(move |b: &mut [u8]| enc_tea(&c, b)),
                },
            })
        }
        "xtea" => {
            let c = Xtea::new(&k[..16]);
            Box::new(CfbCrypt {
                cfb: Cfb {
                    bs: 8,
                    enc: Box::new(move |b: &mut [u8]| enc_xtea(&c, b)),
                },
            })
        }
        // `none` and every unknown name → nil block in the binary: the
        // packet still carries `nonce16‖crc4`, only the cipher is identity.
        _ => Box::new(NoneCrypt),
    })
}

/// Fill a buffer with random bytes — the binary's per-packet
/// `arc4random_buf`/CCRandom nonce.
pub(crate) fn fill_rand(buf: &mut [u8]) {
    let _ = getrandom::fill(buf);
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Golden bytes from x/crypto (what kcp-go and the binary's
    /// `encryptBlock:length:` implement): key `00112233…eeff` over block
    /// `0123456789abcdef`. Guards against endian/round-count drift — the
    /// RustCrypto `xtea` crate is little-endian and a different wire cipher.
    #[test]
    fn tea_xtea_match_xcrypto() {
        let key = [
            0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD,
            0xEE, 0xFF,
        ];
        let blk = [0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF];

        let mut b = blk;
        Tea::new(&key).enc_block(&mut b);
        assert_eq!(b, [0xd6, 0x54, 0x61, 0x58, 0xb8, 0xf8, 0x02, 0x0c]);

        let mut b = blk;
        Xtea::new(&key).enc_block(&mut b);
        assert_eq!(b, [0xb8, 0xbf, 0x28, 0x21, 0x62, 0x2b, 0x5b, 0x30]);
    }
}
