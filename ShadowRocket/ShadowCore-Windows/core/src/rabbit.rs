//! `rabbit128-poly1305` — the binary's AEAD row built on the eSTREAM Rabbit
//! stream cipher (RFC 4503) plus a Poly1305 tag framed exactly like
//! chacha20-poly1305's MAC input.
//!
//! PacketTunnel evidence:
//! - `_rabbit128_poly1305_encrypt` (0x1004B6018) /
//!   `_rabbit128_poly1305_decrypt` (0x1004B6410): ciphertext = pt XOR
//!   keystream, then a 16-byte tag appended; decrypt checks the tag with a
//!   constant-time compare before releasing plaintext.
//! - `sub_1004B60CC`: Rabbit XOR; key state/counter init and extraction are
//!   textbook RFC 4503 (A constants at 0x100671DB0 confirmed). The tag helper
//!   `sub_1004B62B8` XORs a 32-byte zero buffer to obtain the Poly1305 key —
//!   i.e. `poly_key = keystream[0..32]` with a fresh init under the same
//!   key+IV, and the message keystream also starts at offset 0. Both share
//!   keystream byte 0; that is the binary's contract, faithfully ported.
//! - `sub_1004B6698`: `poly1305_update(m); if len%16 pad with zeros` — the
//!   RFC 8439 `update_padded`. Tag input is `ad ‖ pad ‖ ct ‖ pad ‖
//!   le64(adlen) ‖ le64(ctlen)`.
//! - Method id 0x2E; key 16 B, nonce (IV) 8 B, tag 16 B.

use poly1305::universal_hash::{KeyInit as _, UniversalHash};

use crate::cipher::Aead;

/// Counter constants `A[]` (data at 0x100671DB0).
const A: [u32; 8] = [
    0x4D34D34D, 0xD34D34D3, 0x34D34D34, 0x4D34D34D, 0xD34D34D3, 0x34D34D34, 0x4D34D34D, 0xD34D34D3,
];

/// RFC 4503 Rabbit state.
struct Rabbit {
    x: [u32; 8],
    c: [u32; 8],
    carry: u32,
}

/// g(u) = xor of the halves of the 64-bit square.
fn g(u: u32) -> u32 {
    let t = u as u64 * u as u64;
    t as u32 ^ (t >> 32) as u32
}

impl Rabbit {
    /// Key setup (RFC 4503 §2.3.2) then IV setup (§2.3.3). The binary always
    /// runs the IV step — a zero IV still costs the four extra iterations.
    fn new(key: &[u8; 16], iv: &[u8; 8]) -> Rabbit {
        let k = [
            u32::from_le_bytes(key[0..4].try_into().unwrap()),
            u32::from_le_bytes(key[4..8].try_into().unwrap()),
            u32::from_le_bytes(key[8..12].try_into().unwrap()),
            u32::from_le_bytes(key[12..16].try_into().unwrap()),
        ];
        let mut r = Rabbit {
            x: [
                k[0],
                (k[3] << 16) | (k[2] >> 16),
                k[1],
                (k[0] << 16) | (k[3] >> 16),
                k[2],
                (k[1] << 16) | (k[0] >> 16),
                k[3],
                (k[2] << 16) | (k[1] >> 16),
            ],
            c: [
                k[2].rotate_left(16),
                (k[0] & 0xFFFF0000) | (k[1] & 0xFFFF),
                k[3].rotate_left(16),
                (k[1] & 0xFFFF0000) | (k[2] & 0xFFFF),
                k[0].rotate_left(16),
                (k[2] & 0xFFFF0000) | (k[3] & 0xFFFF),
                k[1].rotate_left(16),
                (k[3] & 0xFFFF0000) | (k[0] & 0xFFFF),
            ],
            carry: 0,
        };
        for _ in 0..4 {
            r.next_state();
        }
        for i in 0..8 {
            r.c[i] ^= r.x[(i + 4) & 7];
        }

        // IV: c ^= {i0, i1, i2, i3} twice, then four more iterations.
        let i0 = u32::from_le_bytes(iv[0..4].try_into().unwrap());
        let i2 = u32::from_le_bytes(iv[4..8].try_into().unwrap());
        let i1 = (i0 >> 16) | (i2 & 0xFFFF0000);
        let i3 = (i2 << 16) | (i0 & 0xFFFF);
        let ivv = [i0, i1, i2, i3];
        for i in 0..8 {
            r.c[i] ^= ivv[i & 3];
        }
        for _ in 0..4 {
            r.next_state();
        }
        r
    }

    /// One counter-add + g-function + recombination iteration.
    fn next_state(&mut self) {
        for i in 0..8 {
            let s = self.c[i] as u64 + A[i] as u64 + self.carry as u64;
            self.c[i] = s as u32;
            self.carry = (s >> 32) as u32;
        }
        let g: [u32; 8] = core::array::from_fn(|i| g(self.x[i].wrapping_add(self.c[i])));
        self.x = [
            g[0].wrapping_add(g[7].rotate_left(16))
                .wrapping_add(g[6].rotate_left(16)),
            g[1].wrapping_add(g[0].rotate_left(8)).wrapping_add(g[7]),
            g[2].wrapping_add(g[1].rotate_left(16))
                .wrapping_add(g[0].rotate_left(16)),
            g[3].wrapping_add(g[2].rotate_left(8)).wrapping_add(g[1]),
            g[4].wrapping_add(g[3].rotate_left(16))
                .wrapping_add(g[2].rotate_left(16)),
            g[5].wrapping_add(g[4].rotate_left(8)).wrapping_add(g[3]),
            g[6].wrapping_add(g[5].rotate_left(16))
                .wrapping_add(g[4].rotate_left(16)),
            g[7].wrapping_add(g[6].rotate_left(8)).wrapping_add(g[5]),
        ];
    }

    /// The 16-byte extraction of one iteration (RFC 4503 §2.4).
    fn block(&mut self) -> [u8; 16] {
        self.next_state();
        let s = [
            self.x[0] ^ (self.x[5] >> 16) ^ (self.x[3] << 16),
            self.x[2] ^ (self.x[7] >> 16) ^ (self.x[5] << 16),
            self.x[4] ^ (self.x[1] >> 16) ^ (self.x[7] << 16),
            self.x[6] ^ (self.x[3] >> 16) ^ (self.x[1] << 16),
        ];
        let mut out = [0u8; 16];
        for i in 0..4 {
            out[4 * i..4 * i + 4].copy_from_slice(&s[i].to_le_bytes());
        }
        out
    }
}

/// `sub_1004B60CC`: XOR `data` with the keystream under `key`/`iv`.
fn xor(key: &[u8; 16], iv: &[u8; 8], data: &[u8], out: &mut [u8]) {
    let mut r = Rabbit::new(key, iv);
    for (src, dst) in data.chunks(16).zip(out.chunks_mut(16)) {
        let ks = r.block();
        for i in 0..src.len() {
            dst[i] = src[i] ^ ks[i];
        }
    }
}

/// `sub_1004B62B8`: Poly1305 over `ad ‖ pad ‖ ct ‖ pad ‖ le64(adlen) ‖
/// le64(ctlen)`, keyed by the first 32 keystream bytes.
fn tag(key: &[u8; 16], iv: &[u8; 8], aad: &[u8], ct: &[u8]) -> [u8; 16] {
    let mut poly_key = [0u8; 32];
    xor(key, iv, &[0u8; 32], &mut poly_key);
    let mut p = poly1305::Poly1305::new((&poly_key).into());
    p.update_padded(aad);
    p.update_padded(ct);
    p.update_padded(&(aad.len() as u64).to_le_bytes());
    p.update_padded(&(ct.len() as u64).to_le_bytes());
    p.finalize().into()
}

pub(crate) struct RabbitPoly {
    key: [u8; 16],
}

impl RabbitPoly {
    pub(crate) fn new(key: &[u8]) -> Result<RabbitPoly, String> {
        Ok(RabbitPoly {
            key: key
                .try_into()
                .map_err(|_| "rabbit128-poly1305 needs a 16-byte key".to_string())?,
        })
    }

    fn seal_inner(&self, nonce: &[u8], aad: &[u8], pt: &[u8], ct: &mut Vec<u8>) {
        let iv: &[u8; 8] = nonce.try_into().expect("nonce length checked by caller");
        ct.resize(pt.len(), 0);
        xor(&self.key, iv, pt, ct);
        ct.extend_from_slice(&tag(&self.key, iv, aad, ct));
    }

    fn open_inner(&self, nonce: &[u8], aad: &[u8], data: &[u8]) -> Option<Vec<u8>> {
        let iv: &[u8; 8] = nonce.try_into().expect("nonce length checked by caller");
        let body = data.len().checked_sub(16)?;
        let want = tag(&self.key, iv, aad, &data[..body]);
        // Constant-time compare, like the binary's sodium_memcmp.
        let mut diff = 0u8;
        for (a, b) in want.iter().zip(data[body..].iter()) {
            diff |= a ^ b;
        }
        if diff != 0 {
            return None;
        }
        let mut pt = vec![0u8; body];
        xor(&self.key, iv, &data[..body], &mut pt);
        Some(pt)
    }
}

impl Aead for RabbitPoly {
    fn key_len(&self) -> usize {
        16
    }
    fn nonce_len(&self) -> usize {
        8
    }
    fn tag_len(&self) -> usize {
        16
    }

    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        if nonce.len() != 8 {
            return Err("rabbit128-poly1305 needs an 8-byte nonce".into());
        }
        let mut ct = Vec::with_capacity(plaintext.len() + 16);
        self.seal_inner(nonce, aad, plaintext, &mut ct);
        Ok(ct)
    }

    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        if nonce.len() != 8 {
            return Err("rabbit128-poly1305 needs an 8-byte nonce".into());
        }
        Ok(self.open_inner(nonce, aad, ciphertext))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// RFC 4503 appendix A.2 octet vectors are I2OSP (whole 128-bit block
    /// big-endian); the wire stores each u32 little-endian, so the wire
    /// bytes are the printed bytes reversed.
    fn want(s: &str) -> [u8; 16] {
        let mut out = [0u8; 16];
        for i in 0..16 {
            out[i] = u8::from_str_radix(&s[30 - 2 * i..32 - 2 * i], 16).unwrap();
        }
        out
    }

    /// RFC 4503 §A.2: key = 0, IV = 0 and key = 0, IV = C373F575C1267E59.
    #[test]
    fn rfc4503_keystream() {
        let mut r = Rabbit::new(&[0; 16], &[0; 8]);
        assert_eq!(r.block(), want("c6a7275ef85495d87ccd5d376705b7ed"));
        assert_eq!(r.block(), want("5f29a6ac04f5efd47b8f293270dc4a8d"));
        assert_eq!(r.block(), want("2ade822b29de6c1ee52bdb8a47bf8f66"));

        // RFC iv [C3 73 F5 75 C1 26 7E 59] is the big-endian display of the
        // 64-bit IV; the binary (like the reference implementation) reads the
        // nonce bytes little-endian, so the memory image is reversed.
        let mut r = Rabbit::new(&[0; 16], &[0x59, 0x7E, 0x26, 0xC1, 0x75, 0xF5, 0x73, 0xC3]);
        assert_eq!(r.block(), want("1fcd4eb9580012e2e0dccc9222017d6d"));
    }

    #[test]
    fn roundtrip_and_tag() {
        let c = RabbitPoly::new(&[7u8; 16]).unwrap();
        let ct = c.seal_aad(&[1u8; 8], b"ad", b"hello world").unwrap();
        assert_eq!(ct.len(), 11 + 16);
        assert_eq!(
            c.open_aad(&[1u8; 8], b"ad", &ct).unwrap().unwrap(),
            b"hello world"
        );
        // Tampered tag rejects.
        let mut bad = ct.clone();
        *bad.last_mut().unwrap() ^= 1;
        assert_eq!(c.open_aad(&[1u8; 8], b"ad", &bad).unwrap(), None);
        // Wrong aad rejects.
        assert_eq!(c.open_aad(&[1u8; 8], b"ad!", &ct).unwrap(), None);
        // Wrong nonce rejects.
        assert_eq!(c.open_aad(&[2u8; 8], b"ad", &ct).unwrap(), None);
    }

    /// Empty message still produces a tag over the length block.
    #[test]
    fn empty_message() {
        let c = RabbitPoly::new(&[0u8; 16]).unwrap();
        let ct = c.seal_aad(&[0u8; 8], b"", b"").unwrap();
        assert_eq!(ct.len(), 16);
        assert!(c.open_aad(&[0u8; 8], b"", &ct).unwrap().is_some());
    }
}
