//! `lea-{128,192,256}-gcm` — PacketTunnel method ids 0x2B..0x2D.
//!
//! The binary is textbook LEA inside textbook GCM:
//! - `_lea_set_key` (0x1003FC048): the standard key schedule — 24/28/32
//!   rounds, delta table `dword_100659C80` = the official constants,
//!   rotations 1/3/6/11 (128-bit) resp. 1/3/6/11/13/17 (192/256-bit),
//!   round keys `[T0,T1,T2,T1,T3,T1]` for 128-bit and `T[0..6]` /
//!   `T[(6i+j)%8]` otherwise.
//! - `_lea_encrypt_block` (0x1003FC3D0): `x0' = rol9((x0^rk0)+(x1^rk1))`,
//!   `x1' = ror5((x1^rk2)+(x2^rk3))`, `x2' = ror3((x2^rk4)+(x3^rk5))`,
//!   `x3' = x0`.
//! - `_lea_gcm_encrypt` (0x1003FC4B4): `H = E(0)`, `J0 = nonce ‖ 1`, CTR
//!   with big-endian `inc32` on the last four bytes (`sub_1003FC618`), tag
//!   = `E(J0) ^ GHASH(ad ‖ pad ‖ ct ‖ pad ‖ be64(|ad|*8) ‖ be64(|ct|*8))`
//!   (`sub_1003FC7AC`) — exactly `aes_gcm`'s Ctr32BE+GHash construction,
//!   so LEA plugs in as a `BlockCipherEncrypt`.
//!
//! Key 16/24/32 B, nonce 12 B, tag 16 B.

use aes_gcm::aead::consts::U12;
#[allow(deprecated)]
use aes_gcm::aead::AeadInPlace;
use aes_gcm::aead::{Aead, Key, KeyInit, KeySizeUser, Payload, Tag};
use aes_gcm::AesGcm;
use cipher05::{BlockCipherEncrypt, BlockSizeUser};

/// The official LEA delta constants (`dword_100659C80`).
const DELTA: [u32; 8] = [
    0xC3EFE9DB, 0x44626B02, 0x79E27C8A, 0x78DF30EC, 0x715EA49E, 0xC785DA0A, 0xE04EF22A, 0xE5C40957,
];

/// Round-function update rotations (`_lea_set_key` shift counts 31/29/26/21/19/15).
const ROT: [u32; 6] = [1, 3, 6, 11, 13, 17];

/// `_lea_set_key` + `_lea_encrypt_block` for one key size.
struct Lea {
    rk: Vec<[u32; 6]>,
}

impl Lea {
    fn new(key: &[u8]) -> Result<Lea, String> {
        let mut t: Vec<u32> = key
            .chunks_exact(4)
            .map(|c| u32::from_le_bytes(c.try_into().unwrap()))
            .collect();
        // LEA round count: 24/28/32 for 128/192/256-bit keys (the binary
        // stores it at ctx+768).
        let rounds = match t.len() {
            4 => 24,
            6 => 28,
            8 => 32,
            _ => 0,
        };
        if rounds == 0 {
            return Err(format!("lea needs a 16/24/32-byte key, got {}", key.len()));
        }
        let mut rk = Vec::with_capacity(rounds);
        for i in 0..rounds {
            let d = DELTA[i % t.len()];
            match t.len() {
                4 | 6 => {
                    // 128/192-bit: every T word rotates each round.
                    for j in 0..t.len() {
                        t[j] = t[j]
                            .wrapping_add(d.rotate_left((i + j) as u32))
                            .rotate_left(ROT[j]);
                    }
                    rk.push(match t.len() {
                        4 => [t[0], t[1], t[2], t[1], t[3], t[1]],
                        _ => [t[0], t[1], t[2], t[3], t[4], t[5]],
                    });
                }
                _ => {
                    // 256-bit: a sliding six-word window over T[0..8].
                    for j in 0..6 {
                        let idx = (6 * i + j) & 7;
                        t[idx] = t[idx]
                            .wrapping_add(d.rotate_left((i + j) as u32))
                            .rotate_left(ROT[j]);
                    }
                    rk.push(core::array::from_fn(|j| t[(6 * i + j) & 7]));
                }
            }
        }
        Ok(Lea { rk })
    }

    /// `_lea_encrypt_block`.
    fn encrypt(&self, block: &[u8; 16]) -> [u8; 16] {
        let mut x: [u32; 4] = core::array::from_fn(|i| {
            u32::from_le_bytes(block[4 * i..4 * i + 4].try_into().unwrap())
        });
        for rk in &self.rk {
            x = [
                (x[0] ^ rk[0]).wrapping_add(x[1] ^ rk[1]).rotate_left(9),
                (x[1] ^ rk[2]).wrapping_add(x[2] ^ rk[3]).rotate_right(5),
                (x[2] ^ rk[4]).wrapping_add(x[3] ^ rk[5]).rotate_right(3),
                x[0],
            ];
        }
        let mut out = [0u8; 16];
        for i in 0..4 {
            out[4 * i..4 * i + 4].copy_from_slice(&x[i].to_le_bytes());
        }
        out
    }
}

macro_rules! lea {
    ($name:ident, $keysize:ty, $gcm:ident) => {
        /// The block cipher; `new` in `LeaGcm` gates the size.
        pub(crate) struct $name(Lea);

        impl BlockSizeUser for $name {
            type BlockSize = aes_gcm::aead::consts::U16;
        }
        impl KeySizeUser for $name {
            type KeySize = $keysize;
        }
        impl cipher05::KeyInit for $name {
            fn new(key: &Key<Self>) -> Self {
                $name(Lea::new(key).expect("lea key length"))
            }
        }
        impl BlockCipherEncrypt for $name {
            fn encrypt_with_backend(
                &self,
                f: impl cipher05::block::BlockCipherEncClosure<
                    BlockSize = aes_gcm::aead::consts::U16,
                >,
            ) {
                struct B<'a>(&'a Lea);
                impl BlockSizeUser for B<'_> {
                    type BlockSize = aes_gcm::aead::consts::U16;
                }
                impl cipher05::common::ParBlocksSizeUser for B<'_> {
                    type ParBlocksSize = cipher05::consts::U1;
                }
                impl cipher05::block::BlockCipherEncBackend for B<'_> {
                    fn encrypt_block(
                        &self,
                        mut block: cipher05::InOut<'_, '_, cipher05::Block<Self>>,
                    ) {
                        let out = self.0.encrypt(block.get_in().as_ref());
                        *block.get_out() = out.into();
                    }
                }
                f.call(&B(&self.0))
            }
        }

        type $gcm = AesGcm<$name, U12>;
    };
}

lea!(Lea128, aes_gcm::aead::consts::U16, Lea128Gcm);
lea!(Lea192, aes_gcm::aead::consts::U24, Lea192Gcm);
lea!(Lea256, aes_gcm::aead::consts::U32, Lea256Gcm);

enum LeaGcmInner {
    L128(Lea128Gcm),
    L192(Lea192Gcm),
    L256(Lea256Gcm),
}

pub(crate) struct LeaGcm(LeaGcmInner);

macro_rules! dispatch {
    ($self:expr, $f:ident, $($arg:expr),*) => {
        match &$self.0 {
            LeaGcmInner::L128(c) => c.$f($($arg),*),
            LeaGcmInner::L192(c) => c.$f($($arg),*),
            LeaGcmInner::L256(c) => c.$f($($arg),*),
        }
    };
}

impl crate::cipher::Aead for LeaGcm {
    fn key_len(&self) -> usize {
        match &self.0 {
            LeaGcmInner::L128(_) => 16,
            LeaGcmInner::L192(_) => 24,
            LeaGcmInner::L256(_) => 32,
        }
    }
    fn nonce_len(&self) -> usize {
        12
    }
    fn tag_len(&self) -> usize {
        16
    }

    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        let n = <&[u8; 12]>::try_from(nonce).map_err(|_| "lea-gcm needs a 12-byte nonce")?;
        dispatch!(
            self,
            encrypt,
            n.into(),
            Payload {
                msg: plaintext,
                aad
            }
        )
        .map_err(|e| e.to_string())
    }

    #[allow(deprecated)]
    fn seal_detached(
        &self,
        nonce: &[u8],
        aad: &[u8],
        buf: &mut [u8],
        tag: &mut [u8],
    ) -> Result<(), String> {
        let n = <&[u8; 12]>::try_from(nonce).map_err(|_| "lea-gcm needs a 12-byte nonce")?;
        let out = dispatch!(self, encrypt_in_place_detached, n.into(), aad, buf)
            .map_err(|e| e.to_string())?;
        if tag.len() != out.len() {
            return Err("lea-gcm tag buffer is not 16 bytes".into());
        }
        tag.copy_from_slice(&out);
        Ok(())
    }

    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        if ciphertext.len() < 16 {
            return Err("ciphertext is shorter than its tag".into());
        }
        let n = <&[u8; 12]>::try_from(nonce).map_err(|_| "lea-gcm needs a 12-byte nonce")?;
        Ok(dispatch!(
            self,
            decrypt,
            n.into(),
            Payload {
                msg: ciphertext,
                aad
            }
        )
        .ok())
    }

    #[allow(deprecated)]
    fn open_detached(
        &self,
        nonce: &[u8],
        aad: &[u8],
        buf: &mut [u8],
        tag: &[u8],
    ) -> Result<bool, String> {
        let n = <&[u8; 12]>::try_from(nonce).map_err(|_| "lea-gcm needs a 12-byte nonce")?;
        let t = <&Tag<AesGcm<Lea128, U12>>>::try_from(tag)
            .map_err(|_| "lea-gcm tag is not 16 bytes".to_string())?;
        Ok(dispatch!(self, decrypt_in_place_detached, n.into(), aad, buf, t).is_ok())
    }
}

pub(crate) fn new(key: &[u8]) -> Result<Box<dyn crate::cipher::Aead>, String> {
    Ok(Box::new(LeaGcm(match key.len() {
        16 => LeaGcmInner::L128(Lea128Gcm::new_from_slice(key).map_err(|_| "key")?),
        24 => LeaGcmInner::L192(Lea192Gcm::new_from_slice(key).map_err(|_| "key")?),
        32 => LeaGcmInner::L256(Lea256Gcm::new_from_slice(key).map_err(|_| "key")?),
        _ => return Err(format!("lea needs a 16/24/32-byte key, got {}", key.len())),
    })))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn h(s: &str) -> Vec<u8> {
        (0..s.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
            .collect()
    }

    /// LEA spec test vectors (key size → pt/ct) — Wikipedia's reproduction of
    /// the reference paper's vectors.
    #[test]
    fn block_kats() {
        let cases: &[(&str, &str, &str)] = &[
            (
                "0f1e2d3c4b5a69788796a5b4c3d2e1f0",
                "101112131415161718191a1b1c1d1e1f",
                "9fc84e3528c6c6185532c7a704648bfd",
            ),
            (
                "0f1e2d3c4b5a69788796a5b4c3d2e1f0f0e1d2c3b4a59687",
                "202122232425262728292a2b2c2d2e2f",
                "6fb95e325aad1b878cdcf5357674c6f2",
            ),
            (
                "0f1e2d3c4b5a69788796a5b4c3d2e1f0f0e1d2c3b4a5968778695a4b3c2d1e0f",
                "303132333435363738393a3b3c3d3e3f",
                "d651aff647b189c13a8900ca27f9e197",
            ),
        ];
        for (k, p, c) in cases {
            let got = Lea::new(&h(k)).unwrap().encrypt(&h(p).try_into().unwrap());
            assert_eq!(got.as_slice(), h(c).as_slice(), "key {k}");
        }
    }

    #[test]
    fn roundtrip_all_sizes() {
        for klen in [16usize, 24, 32] {
            let c = new(&vec![7u8; klen]).unwrap();
            let ct = c.seal(&[3u8; 12], b"payload").unwrap();
            assert_eq!(ct.len(), 7 + 16);
            assert_eq!(c.open(&[3u8; 12], &ct).unwrap().unwrap(), b"payload");
            let mut bad = ct.clone();
            bad[0] ^= 1;
            assert!(c.open(&[3u8; 12], &bad).unwrap().is_none());
        }
    }
}
