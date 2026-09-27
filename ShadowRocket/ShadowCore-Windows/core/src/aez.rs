//! aez-384 (method 0x2A) — PacketTunnel `aez384_encrypt/decrypt` at
//! 0x1002460C4 wraps the AEZ v5 reference `Encrypt/Decrypt` with keybytes=48
//! (Extract returns the key directly, no BLAKE2b), noncebytes=16, veclen=0
//! (no AD), abytes=16. Ported line-for-line from the v5 `ref/encrypt.c`
//! (Krovetz/Rogaway) that the binary embeds (`aez_ref_*`, `aez_rijndael
//! EncryptRound`). E's tweak: delta = j·J ^ (i%8)·L ^ 2^ceil(i/8)·I for AES4
//! (rks J,I,L,0), or delta = i·L for AES10 (rks I,J,L×3,I); all rounds keep MC.

use crate::cipher::Aead;
use crate::deoxys::aes_round;

fn xor16(a: &[u8; 16], b: &[u8; 16], d: &mut [u8; 16]) {
    for i in 0..16 {
        d[i] = a[i] ^ b[i];
    }
}

/// Big-endian field doubling (poly 0x87), as `double_block`.
fn double_block(p: &mut [u8; 16]) {
    let msb = p[0];
    for i in 0..15 {
        p[i] = (p[i] << 1) | (p[i + 1] >> 7);
    }
    p[15] = (p[15] << 1) ^ if msb & 0x80 != 0 { 135 } else { 0 };
}

/// x·src in GF(2^128) via shift-and-xor, as `mult_block`.
fn mult_block(mut x: u32, src: &[u8; 16]) -> [u8; 16] {
    let mut t = *src;
    let mut r = [0u8; 16];
    while x != 0 {
        if x & 1 != 0 {
            for i in 0..16 {
                r[i] ^= t[i];
            }
        }
        double_block(&mut t);
        x >>= 1;
    }
    r
}

/// AES-round chain, final round keeps MixColumns: st = MC(SR(SB(st))) ^ k_i.
fn aesn(src: &[u8; 16], keys: &[[u8; 16]]) -> [u8; 16] {
    let mut st = *src;
    for k in keys {
        aes_round(&mut st);
        for i in 0..16 {
            st[i] ^= k[i];
        }
    }
    st
}

/// The AEZ block function E_K(j,i,X): j=-1 → AES10, j>=0 → AES4.
fn e(key: &[u8; 48], j: i64, i: u32, src: &[u8; 16]) -> [u8; 16] {
    let i_k: [u8; 16] = key[..16].try_into().unwrap();
    let j_k: [u8; 16] = key[16..32].try_into().unwrap();
    let l_k: [u8; 16] = key[32..].try_into().unwrap();
    if j < 0 {
        // rk = [I,J,L,I,J,L,I,J,L,I]  (rk[0]=0 init-add is a no-op)
        let delta = mult_block(i, &l_k);
        let mut buf = [0u8; 16];
        xor16(&delta, src, &mut buf);
        aesn(&buf, &[i_k, j_k, l_k, i_k, j_k, l_k, i_k, j_k, l_k, i_k])
    } else {
        let mut delta = mult_block(j as u32, &j_k);
        let b = mult_block(i % 8, &l_k);
        for k in 0..16 {
            delta[k] ^= b[k];
        }
        let mut ii = i_k;
        for _ in 0..i.div_ceil(8) {
            double_block(&mut ii);
        }
        for k in 0..16 {
            delta[k] ^= ii[k];
        }
        let mut buf = [0u8; 16];
        xor16(&delta, src, &mut buf);
        aesn(&buf, &[j_k, i_k, l_k, [0u8; 16]])
    }
}

/// AEZhash: delta = E(3,1,tau) ^ ΣE(4,i,nonce_i) ^ Σ_k Σ_i E(5+k,i,ad_k_i).
/// The SS wrapper passes veclen=0, but tests drive the full vector form.
fn aez_hash(key: &[u8; 48], nonce: &[u8], ads: &[&[u8]], tau: u32) -> [u8; 16] {
    let mut buf = [0u8; 16];
    buf[12..16].copy_from_slice(&tau.to_be_bytes());
    let mut sum = e(key, 3, 1, &buf);
    let absorb = |sum: &mut [u8; 16], j: i64, p: &[u8]| {
        let mut i = 1u32;
        let mut left = p;
        while left.len() >= 16 {
            let blk: &[u8; 16] = left[..16].try_into().unwrap();
            let t = e(key, j, i, blk);
            for k in 0..16 {
                sum[k] ^= t[k];
            }
            i += 1;
            left = &left[16..];
        }
        if !left.is_empty() || p.is_empty() {
            let mut buf = [0u8; 16];
            buf[..left.len()].copy_from_slice(left);
            buf[left.len()] = 0x80;
            let t = e(key, j, 0, &buf);
            for k in 0..16 {
                sum[k] ^= t[k];
            }
        }
    };
    absorb(&mut sum, 4, nonce);
    for (k, a) in ads.iter().enumerate() {
        absorb(&mut sum, 5 + k as i64, a);
    }
    sum
}

/// AEZprf: out[i] = E(-1,3, delta ^ ctr_be); used when the message is empty.
fn aez_prf(key: &[u8; 48], delta: &[u8; 16], out: &mut [u8]) {
    let mut ctr = [0u8; 16];
    let mut left = out.len();
    let mut off = 0;
    while left >= 16 {
        let mut buf = [0u8; 16];
        xor16(delta, &ctr, &mut buf);
        let r = e(key, -1, 3, &buf);
        out[off..off + 16].copy_from_slice(&r);
        for i in (0..16).rev() {
            ctr[i] = ctr[i].wrapping_add(1);
            if ctr[i] != 0 {
                break;
            }
        }
        left -= 16;
        off += 16;
    }
    if left > 0 {
        let mut buf = [0u8; 16];
        xor16(delta, &ctr, &mut buf);
        let r = e(key, -1, 3, &buf);
        out[off..off + left].copy_from_slice(&r[..left]);
    }
}

fn pad10(src: &[u8]) -> [u8; 16] {
    let mut t = [0u8; 16];
    t[..src.len()].copy_from_slice(src);
    t[src.len()] = 0x80;
    t
}

/// AEZcore (EME mode), in==out allowed: operates on `x` in place, len>=32.
fn aez_core(key: &[u8; 48], delta: &[u8; 16], x: &mut [u8], d: u32) {
    let mut xx = [0u8; 16];
    let mut yy = [0u8; 16];
    let mut i = 1u32;
    let mut off = 0usize;
    let mut left = x.len();
    // Pass 1 over x[0..len-32]
    while left >= 64 {
        let b16: [u8; 16] = x[off + 16..off + 32].try_into().unwrap();
        let tmp = e(key, 1, i, &b16);
        for k in 0..16 {
            x[off + k] ^= tmp[k];
        }
        let o16: [u8; 16] = x[off..off + 16].try_into().unwrap();
        let tmp = e(key, 0, 0, &o16);
        for k in 0..16 {
            x[off + 16 + k] ^= tmp[k];
            xx[k] ^= x[off + 16 + k];
        }
        i += 1;
        left -= 32;
        off += 32;
    }
    // Finish X over the 0..31-byte fragment
    left -= 32;
    let mut off = off;
    if left >= 16 {
        let b16: [u8; 16] = x[off..off + 16].try_into().unwrap();
        let tmp = e(key, 0, 4, &b16);
        for k in 0..16 {
            xx[k] ^= tmp[k];
        }
        off += 16;
        let rem = left - 16;
        let tmp = e(key, 0, 5, &pad10(&x[off..off + rem]));
        for k in 0..16 {
            xx[k] ^= tmp[k];
        }
    } else if left > 0 {
        let tmp = e(key, 0, 4, &pad10(&x[off..off + left]));
        for k in 0..16 {
            xx[k] ^= tmp[k];
        }
    }
    // S = (in[-32..-16] masked) construction at the last 32 bytes
    let last = x.len() - 32;
    let b16: [u8; 16] = x[last + 16..last + 32].try_into().unwrap();
    let tmp = e(key, 0, 1 + d, &b16);
    let mut s = [0u8; 16];
    for k in 0..16 {
        x[last + k] ^= xx[k] ^ delta[k] ^ tmp[k];
    }
    let o16: [u8; 16] = x[last..last + 16].try_into().unwrap();
    let tmp = e(key, -1, 1 + d, &o16);
    for k in 0..16 {
        x[last + 16 + k] ^= tmp[k];
        s[k] = x[last + k] ^ x[last + 16 + k];
    }
    // Pass 2 over x[0..len-32]
    let mut i = 1u32;
    let mut off = 0usize;
    let mut left = x.len();
    while left >= 64 {
        let tmp = e(key, 2, i, &s);
        for k in 0..16 {
            x[off + k] ^= tmp[k];
            x[off + 16 + k] ^= tmp[k];
            yy[k] ^= x[off + k];
        }
        let b16: [u8; 16] = x[off + 16..off + 32].try_into().unwrap();
        let tmp = e(key, 0, 0, &b16);
        for k in 0..16 {
            x[off + k] ^= tmp[k];
        }
        let b16: [u8; 16] = x[off..off + 16].try_into().unwrap();
        let tmp = e(key, 1, i, &b16);
        for k in 0..16 {
            x[off + 16 + k] ^= tmp[k];
        }
        x[off..off + 32].rotate_left(16);
        i += 1;
        left -= 32;
        off += 32;
    }
    // Finish Y + fragment encryption
    left -= 32;
    if left >= 16 {
        let tmp = e(key, -1, 4, &s);
        for k in 0..16 {
            x[off + k] ^= tmp[k];
        }
        let b16: [u8; 16] = x[off..off + 16].try_into().unwrap();
        let tmp = e(key, 0, 4, &b16);
        for k in 0..16 {
            yy[k] ^= tmp[k];
        }
        off += 16;
        let rem = left - 16;
        let tmp = e(key, -1, 5, &s);
        for k in 0..rem {
            x[off + k] ^= tmp[k];
        }
        let tmp = e(key, 0, 5, &pad10(&x[off..off + rem]));
        for k in 0..16 {
            yy[k] ^= tmp[k];
        }
    } else if left > 0 {
        let tmp = e(key, -1, 4, &s);
        for k in 0..left {
            x[off + k] ^= tmp[k];
        }
        let tmp = e(key, 0, 4, &pad10(&x[off..off + left]));
        for k in 0..16 {
            yy[k] ^= tmp[k];
        }
    }
    // Last two blocks
    let last = x.len() - 32;
    let b16: [u8; 16] = x[last + 16..last + 32].try_into().unwrap();
    let tmp = e(key, -1, 2 - d, &b16);
    for k in 0..16 {
        x[last + k] ^= tmp[k];
    }
    let b16: [u8; 16] = x[last..last + 16].try_into().unwrap();
    let tmp = e(key, 0, 2 - d, &b16);
    for k in 0..16 {
        x[last + 16 + k] ^= tmp[k] ^ delta[k] ^ yy[k];
    }
    x[last..last + 32].rotate_left(16);
}

/// AEZtiny (Feistel) for 1..32-byte inputs. d=0 encipher, d=1 decipher.
fn aez_tiny(key: &[u8; 48], delta: &[u8; 16], input: &[u8], d: u32, out: &mut [u8]) {
    let n = input.len();
    let (i, rounds) = if n == 1 {
        (7u32, 24u32)
    } else if n == 2 {
        (7, 16)
    } else if n < 16 {
        (7, 10)
    } else {
        (6, 8)
    };
    let mut mask = 0u8;
    let mut pad = 0x80u8;
    let mut l = [0u8; 16];
    let mut r = [0u8; 16];
    l[..(n + 1) / 2].copy_from_slice(&input[..(n + 1) / 2]);
    r[..(n + 1) / 2].copy_from_slice(&input[n / 2..n / 2 + (n + 1) / 2]);
    if n & 1 == 1 {
        // R is shifted left half a byte: low nibble comes from next byte
        for k in 0..n / 2 {
            r[k] = (r[k] << 4) | (r[k + 1] >> 4);
        }
        r[n / 2] <<= 4;
        pad = 0x08;
        mask = 0xf0;
    }
    let mut j: i64;
    let step: i64;
    if d == 1 {
        if n < 16 {
            let mut buf = [0u8; 16];
            buf[..n].copy_from_slice(input);
            buf[0] |= 0x80;
            let mut b2 = [0u8; 16];
            xor16(delta, &buf, &mut b2);
            let t = e(key, 0, 3, &b2);
            l[0] ^= t[0] & 0x80;
        }
        j = rounds as i64 - 1;
        step = -1;
    } else {
        j = 0;
        step = 1;
    }
    for _ in 0..rounds / 2 {
        let mut buf = [0u8; 16];
        buf[..(n + 1) / 2].copy_from_slice(&r[..(n + 1) / 2]);
        buf[n / 2] = (buf[n / 2] & mask) | pad;
        for k in 0..16 {
            buf[k] ^= delta[k];
        }
        buf[15] ^= j as u8;
        let t = e(key, 0, i, &buf);
        for k in 0..16 {
            l[k] ^= t[k];
        }
        let mut buf = [0u8; 16];
        buf[..(n + 1) / 2].copy_from_slice(&l[..(n + 1) / 2]);
        buf[n / 2] = (buf[n / 2] & mask) | pad;
        for k in 0..16 {
            buf[k] ^= delta[k];
        }
        buf[15] ^= (j + step) as u8;
        let t = e(key, 0, i, &buf);
        for k in 0..16 {
            r[k] ^= t[k];
        }
        j += 2 * step;
    }
    let mut buf = [0u8; 32];
    buf[..n / 2].copy_from_slice(&r[..n / 2]);
    buf[n / 2..n / 2 + (n + 1) / 2].copy_from_slice(&l[..(n + 1) / 2]);
    if n & 1 == 1 {
        for k in (n / 2 + 1..n).rev() {
            buf[k] = (buf[k] >> 4) | (buf[k - 1] << 4);
        }
        buf[n / 2] = (l[0] >> 4) | (r[n / 2] & 0xf0);
    }
    out[..n].copy_from_slice(&buf[..n]);
    if n < 16 && d == 0 {
        let mut b = [0u8; 16];
        b[..n].copy_from_slice(&buf[..n]);
        b[0] |= 0x80;
        let mut b2 = [0u8; 16];
        xor16(delta, &b, &mut b2);
        let t = e(key, 0, 3, &b2);
        out[0] ^= t[0] & 0x80;
    }
}

pub struct Aez384 {
    key: [u8; 48],
}

impl Aez384 {
    pub fn new(key: &[u8]) -> Result<Self, String> {
        Ok(Self {
            key: key.try_into().map_err(|_| "aez-384 needs a 48-byte key")?,
        })
    }

    fn hash(&self, nonce: &[u8]) -> [u8; 16] {
        aez_hash(&self.key, nonce, &[], 128) // tau = abytes*8 = 128
    }

    /// Vector-AD form for KAT vectors (`Encrypt`/`Decrypt` verbatim).
    #[cfg(test)]
    fn seal_vec(&self, nonce: &[u8], ads: &[&[u8]], pt: &[u8]) -> Vec<u8> {
        let delta = aez_hash(&self.key, nonce, ads, 128);
        if pt.is_empty() {
            let mut tag = vec![0u8; 16];
            aez_prf(&self.key, &delta, &mut tag);
            return tag;
        }
        let mut x = Vec::with_capacity(pt.len() + 16);
        x.extend_from_slice(pt);
        x.resize(pt.len() + 16, 0);
        if x.len() < 32 {
            let mut out = vec![0u8; x.len()];
            aez_tiny(&self.key, &delta, &x, 0, &mut out);
            return out;
        }
        aez_core(&self.key, &delta, &mut x, 0);
        x
    }

    #[cfg(test)]
    fn open_vec(&self, nonce: &[u8], ads: &[&[u8]], ct: &[u8]) -> Option<Vec<u8>> {
        if ct.len() < 16 {
            return None;
        }
        let delta = aez_hash(&self.key, nonce, ads, 128);
        if ct.len() == 16 {
            let mut want = [0u8; 16];
            aez_prf(&self.key, &delta, &mut want);
            return (want == ct).then(Vec::new);
        }
        let mut x = ct.to_vec();
        if x.len() < 32 {
            let mut out = vec![0u8; x.len()];
            aez_tiny(&self.key, &delta, &x, 1, &mut out);
            x = out;
        } else {
            aez_core(&self.key, &delta, &mut x, 1);
        }
        let body = x.len() - 16;
        if x[body..].iter().any(|&b| b != 0) {
            return None;
        }
        x.truncate(body);
        Some(x)
    }
}

impl Aead for Aez384 {
    fn key_len(&self) -> usize {
        48
    }
    fn nonce_len(&self) -> usize {
        16
    }
    fn tag_len(&self) -> usize {
        16
    }

    fn seal_aad(&self, nonce: &[u8], _aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        if nonce.len() != 16 {
            return Err("aez-384 needs a 16-byte nonce".into());
        }
        let delta = self.hash(nonce);
        if plaintext.is_empty() {
            let mut tag = vec![0u8; 16];
            aez_prf(&self.key, &delta, &mut tag);
            return Ok(tag);
        }
        let mut x = Vec::with_capacity(plaintext.len() + 16);
        x.extend_from_slice(plaintext);
        x.resize(plaintext.len() + 16, 0);
        if x.len() < 32 {
            let mut out = vec![0u8; x.len()];
            aez_tiny(&self.key, &delta, &x, 0, &mut out);
            return Ok(out);
        }
        aez_core(&self.key, &delta, &mut x, 0);
        Ok(x)
    }

    fn open_aad(
        &self,
        nonce: &[u8],
        _aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        if nonce.len() != 16 {
            return Err("aez-384 needs a 16-byte nonce".into());
        }
        if ciphertext.len() < 16 {
            return Ok(None);
        }
        let delta = self.hash(nonce);
        if ciphertext.len() == 16 {
            let mut want = [0u8; 16];
            aez_prf(&self.key, &delta, &mut want);
            if want == ciphertext {
                return Ok(Some(Vec::new()));
            }
            return Ok(None);
        }
        let mut x = ciphertext.to_vec();
        if x.len() < 32 {
            let mut out = vec![0u8; x.len()];
            aez_tiny(&self.key, &delta, &x, 1, &mut out);
            x = out;
        } else {
            aez_core(&self.key, &delta, &mut x, 1);
        }
        // Verification: last abytes must be zero.
        let body = x.len() - 16;
        if x[body..].iter().any(|&b| b != 0) {
            return Ok(None);
        }
        x.truncate(body);
        Ok(Some(x))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn unhex(s: &str) -> Vec<u8> {
        (0..s.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
            .collect()
    }

    /// sphinx-cryptography/aez `tests/aez.json` vectors (tau=16, 16B nonce,
    /// 48B key) covering PRF, tiny (even/odd nibble), and core (fragment and
    /// pair-loop) paths.
    #[test]
    fn official_kats() {
        let cases: [(&str, &str, &[&str], &str, &str); 7] = [
            (
                "bca303d3e03bc59a7bfea4b82594ffb8aaada3587695d3511701ca682d697fcf6a31aadce27bcf5af3c0116f9c6e0074",
                "23e61b1c45414be99cff481871b7bb02",
                &["e0b6dcb20178e0c00a3e", "", "c4e211e8f4f43f2f25e4a05add78b7"],
                "",
                "e78dfde6449ae4016a19cf4b25289b55",
            ),
            (
                "420d7549b6bbf92df91b8d0664ce03dbedb5e7322011b2bceac84162784c4a714206e9c2a1e7983c83ad86c49648d2d1",
                "79b07244a372982474d5f82ecb330f96",
                &["bcbbedf421852f3ee92b", "", "bb15643863e4daf1ce80e0f7240edb"],
                "40ed",
                "1da2d050a3da862f19b8bb8dc7d6519a1b8b",
            ),
            (
                "7b5a656d32ee5ee3e66acd9cb74972b169b9fc63d37a66eede6745c3ec058d7ed77d6c56ac1b2e0b338782524bd7344e",
                "d2868d6b3c45bfcc5d05517afb9fc6d7",
                &["621840e652489c3f7c8c", "", "63509bb127e160d003a9103996a8be"],
                "ff1057",
                "550786de688f833a5ae4251c1122f52ef40425",
            ),
            (
                "cd57a8dab118d8c7f2e4a9970114ccbea108d61594ec6005e33e6f614dc5d83c8ebb50acb3eee28d7925ee6656af68b5",
                "cdc9e98f877beeb6a543a13d6fcbf598",
                &["754cc82e3d00fcb30a6b", "", "328d1a0876a75e3115b61d5c9f95b5"],
                "78f0d2da7b9fce761b16a1e8613e20d9",
                "d790fd542e3223f3888408ded2d14b8fe118a3224e222a3d3714cf90622abcd8",
            ),
            (
                "a2a40098df6380bdd78c6160aa11da223cded8c88834a0dbcc6ba1bac9979adba2fe15ce44968b53d246832dbc0efd7d",
                "a9c7e338072a1b5a9a8a2ad8ec1f6ae3",
                &["3c7d01e61e15be3d0b98", "", "60f8a5e645b848ae3b3675d341d157"],
                "615204ab51205e3f142fa29497a8b03a1b",
                "907e15b198727d910bb4d88422653ad2619d0c4c15c9168c6fc24509c09d8e694d",
            ),
            (
                "f4173151ab84386a76555fdd2cd4393571732785e2e516f9f02ec09629143b20b34cd8a6cf86ff4d171f32b4579b272e",
                "d92ccc28fbfcf8305119761644bef23e",
                &["5bbf23b57ecbf7555101", "", "76aa26b99ac9f3d0920ada146e0d48"],
                "3d394fa9bfa5cf0fbe88c6bceb43376194fb191c112667d62ba4cc58e61469ae996adee2b51e2fe9e79217eafdce7a36fa",
                "9a6b456a08f75d2c7373342d0cea6cbc1e429127d3c9ec35ec306f774632d1f1c6632f719465514cef9653b70d1bec7f6cd39e8fad011e9758bb513c5dd11fa409",
            ),
            (
                "746fd3e8f5a5e752038f4578639e40c0a3e5191030408fd3bfe8b471a749bbe1c676d690f0162520640311e2ad88f6a9",
                "cb5c99a9564aa486ff3fba7eab1a3f02",
                &["320b10381f4f791af5de", "", "bbcb6bbaff6a22548616b656829b32"],
                "9cd964524e8670a4d2def78b11ffc35d44b3d16cfe8d438a9e4ce757c93e50d5fa8f60f39bd706b6548d7d1d37863398da637937acd6fcaacf7900951adc392222ea657d48d0f124d82b3ad52bb166c9fa",
                "471900f8db2d991c84660f57d6186f67f8a9e0901795ce8c1eb0392bdc13c471bbe21bc11e255192969e07a0f386fce2d191155bff2540198a3d4cfccaa642cc68a35b3d6437e0c1c4238aa6509c67d2e3ae6bb4ed77c47c64c8bbbfbb3384ee61",
            ),
        ];
        for (k, n, ads, m, c) in cases {
            let cipher = Aez384::new(&unhex(k)).unwrap();
            let (nonce, msg, want) = (unhex(n), unhex(m), unhex(c));
            let advec: Vec<Vec<u8>> = ads.iter().map(|a| unhex(a)).collect();
            let adref: Vec<&[u8]> = advec.iter().map(Vec::as_slice).collect();
            let got = cipher.seal_vec(&nonce, &adref, &msg);
            assert_eq!(got, want, "seal mismatch mlen={}", msg.len());
            assert_eq!(
                cipher.open_vec(&nonce, &adref, &got).as_deref(),
                Some(&msg[..])
            );
        }
    }

    /// The SS path always uses veclen=0 and a 16-byte nonce.
    #[test]
    fn dispatch_roundtrip() {
        let c = Aez384::new(&[0x5au8; 48]).unwrap();
        let n = [7u8; 16];
        for len in [0usize, 1, 15, 16, 17, 33, 64, 200] {
            let msg = vec![0xa5u8; len];
            let ct = c.seal_aad(&n, b"", &msg).unwrap();
            assert_eq!(ct.len(), len + 16);
            assert_eq!(c.open_aad(&n, b"", &ct).unwrap().unwrap(), msg);
            // Tag/body tamper rejects.
            let mut bad = ct.clone();
            let idx = len.min(1);
            if !bad.is_empty() {
                bad[idx] ^= 1;
                assert!(c.open_aad(&n, b"", &bad).unwrap().is_none());
            }
        }
    }
}
