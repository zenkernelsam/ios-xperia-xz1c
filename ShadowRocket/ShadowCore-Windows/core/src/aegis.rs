// AEGIS-128L and AEGIS-256 per draft-irtf-cfrg-aegis-aead / libsodium's
// soft implementations (the functions PacketTunnel's dispatch table points
// at, off_1007E8060/off_1007E8068). AEGIS-128L: 16B key, 16B nonce;
// AEGIS-256: 32B key, 32B nonce; both emit a 16-byte tag appended to the
// ciphertext.

use crate::deoxys::aes_round;

const C0: [u8; 16] = [
    0x00, 0x01, 0x01, 0x02, 0x03, 0x05, 0x08, 0x0d, 0x15, 0x22, 0x37, 0x59, 0x90, 0xe9, 0x79, 0x62,
];
const C1: [u8; 16] = [
    0xdb, 0x3d, 0x18, 0x55, 0x6d, 0xc2, 0x2f, 0xf1, 0x20, 0x11, 0x31, 0x42, 0x73, 0xb5, 0x28, 0xdd,
];

fn aesr(a: &[u8; 16], b: &[u8; 16]) -> [u8; 16] {
    let mut t = *a;
    aes_round(&mut t);
    for i in 0..16 {
        t[i] ^= b[i];
    }
    t
}

fn xor(a: &[u8; 16], b: &[u8; 16]) -> [u8; 16] {
    let mut t = *a;
    for i in 0..16 {
        t[i] ^= b[i];
    }
    t
}

fn and(a: &[u8; 16], b: &[u8; 16]) -> [u8; 16] {
    let mut t = *a;
    for i in 0..16 {
        t[i] &= b[i];
    }
    t
}

// ---------- AEGIS-128L ----------

pub struct Aegis128L {
    key: [u8; 16],
}

struct State128 {
    s: [[u8; 16]; 8],
}

impl State128 {
    fn init(key: &[u8; 16], nonce: &[u8; 16]) -> Self {
        let kn = xor(key, nonce);
        let mut st = State128 {
            s: [
                kn,
                C1,
                C0,
                C1,
                kn,
                xor(key, &C0),
                xor(key, &C1),
                xor(key, &C0),
            ],
        };
        for _ in 0..10 {
            st.update(nonce, key);
        }
        st
    }

    fn update(&mut self, m0: &[u8; 16], m1: &[u8; 16]) {
        let s = self.s;
        self.s = [
            aesr(&s[7], &xor(&s[0], m0)),
            aesr(&s[0], &s[1]),
            aesr(&s[1], &s[2]),
            aesr(&s[2], &s[3]),
            aesr(&s[3], &xor(&s[4], m1)),
            aesr(&s[4], &s[5]),
            aesr(&s[5], &s[6]),
            aesr(&s[6], &s[7]),
        ];
    }

    fn z(&self) -> ([u8; 16], [u8; 16]) {
        let s = &self.s;
        (
            xor(&xor(&s[1], &s[6]), &and(&s[2], &s[3])),
            xor(&xor(&s[2], &s[5]), &and(&s[6], &s[7])),
        )
    }

    fn enc(&mut self, xi: &[u8; 32]) -> [u8; 32] {
        let (z0, z1) = self.z();
        let (t0, t1) = xi.split_at(16);
        let mut ci = [0u8; 32];
        for i in 0..16 {
            ci[i] = t0[i] ^ z0[i];
            ci[16 + i] = t1[i] ^ z1[i];
        }
        let m0: &[u8; 16] = t0.try_into().unwrap();
        let m1: &[u8; 16] = t1.try_into().unwrap();
        self.update(m0, m1);
        ci
    }

    fn dec(&mut self, ci: &[u8; 32]) -> [u8; 32] {
        let (z0, z1) = self.z();
        let (c0, c1) = ci.split_at(16);
        let mut xi = [0u8; 32];
        for i in 0..16 {
            xi[i] = c0[i] ^ z0[i];
            xi[16 + i] = c1[i] ^ z1[i];
        }
        let m0: &[u8; 16] = xi[..16].try_into().unwrap();
        let m1: &[u8; 16] = xi[16..].try_into().unwrap();
        self.update(m0, m1);
        xi
    }

    /// DecPartial: decrypt a trailing partial block, absorbing the
    /// zero-padded *plaintext*.
    fn dec_partial(&mut self, cn: &[u8]) -> Vec<u8> {
        debug_assert!(cn.len() < 32);
        let (z0, z1) = self.z();
        let mut padded_ct = [0u8; 32];
        padded_ct[..cn.len()].copy_from_slice(cn);
        let mut xn = vec![0u8; cn.len()];
        for i in 0..cn.len() {
            let z = if i < 16 { z0[i] } else { z1[i - 16] };
            xn[i] = padded_ct[i] ^ z;
        }
        let mut padded_pt = [0u8; 32];
        padded_pt[..cn.len()].copy_from_slice(&xn);
        let (v0, v1) = padded_pt.split_at(16);
        self.update(v0.try_into().unwrap(), v1.try_into().unwrap());
        xn
    }

    fn absorb(&mut self, ad: &[u8]) {
        let mut it = ad.chunks_exact(32);
        for blk in &mut it {
            self.update(blk[..16].try_into().unwrap(), blk[16..].try_into().unwrap());
        }
        let rem = it.remainder();
        if !rem.is_empty() {
            let mut pad = [0u8; 32];
            pad[..rem.len()].copy_from_slice(rem);
            let (v0, v1) = pad.split_at(16);
            self.update(v0.try_into().unwrap(), v1.try_into().unwrap());
        }
    }

    fn finalize(&mut self, ad_bits: u64, msg_bits: u64) -> [u8; 16] {
        let mut t = [0u8; 16];
        t[..8].copy_from_slice(&ad_bits.to_le_bytes());
        t[8..].copy_from_slice(&msg_bits.to_le_bytes());
        for i in 0..16 {
            t[i] ^= self.s[2][i];
        }
        for _ in 0..7 {
            self.update(&t, &t);
        }
        let mut tag = [0u8; 16];
        for i in 0..16 {
            tag[i] = self.s[..7].iter().fold(0u8, |acc, s| acc ^ s[i]);
        }
        tag
    }
}

// ---------- AEGIS-256 ----------

pub struct Aegis256 {
    key: [u8; 32],
}

struct State256 {
    s: [[u8; 16]; 6],
}

impl State256 {
    fn init(key: &[u8; 32], nonce: &[u8; 32]) -> Self {
        let k0: &[u8; 16] = key[..16].try_into().unwrap();
        let k1: &[u8; 16] = key[16..].try_into().unwrap();
        let n0: &[u8; 16] = nonce[..16].try_into().unwrap();
        let n1: &[u8; 16] = nonce[16..].try_into().unwrap();
        let mut st = State256 {
            s: [xor(k0, n0), xor(k1, n1), C1, C0, xor(k0, &C0), xor(k1, &C1)],
        };
        let (k0n0, k1n1) = (xor(k0, n0), xor(k1, n1));
        for _ in 0..4 {
            st.update(k0);
            st.update(k1);
            st.update(&k0n0);
            st.update(&k1n1);
        }
        st
    }

    fn update(&mut self, m: &[u8; 16]) {
        let s = self.s;
        self.s = [
            aesr(&s[5], &xor(&s[0], m)),
            aesr(&s[0], &s[1]),
            aesr(&s[1], &s[2]),
            aesr(&s[2], &s[3]),
            aesr(&s[3], &s[4]),
            aesr(&s[4], &s[5]),
        ];
    }

    fn z(&self) -> [u8; 16] {
        let s = &self.s;
        xor(&xor(&s[1], &xor(&s[4], &s[5])), &and(&s[2], &s[3]))
    }

    fn enc(&mut self, xi: &[u8; 16]) -> [u8; 16] {
        let ci = xor(xi, &self.z());
        self.update(xi);
        ci
    }

    fn dec(&mut self, ci: &[u8; 16]) -> [u8; 16] {
        let xi = xor(ci, &self.z());
        self.update(&xi);
        xi
    }

    fn dec_partial(&mut self, cn: &[u8]) -> Vec<u8> {
        debug_assert!(cn.len() < 16);
        let z = self.z();
        let mut padded_ct = [0u8; 16];
        padded_ct[..cn.len()].copy_from_slice(cn);
        let xn: Vec<u8> = (0..cn.len()).map(|i| padded_ct[i] ^ z[i]).collect();
        let mut padded_pt = [0u8; 16];
        padded_pt[..cn.len()].copy_from_slice(&xn);
        self.update(&padded_pt);
        xn
    }

    fn absorb(&mut self, ad: &[u8]) {
        let mut it = ad.chunks_exact(16);
        for blk in &mut it {
            self.update(blk.try_into().unwrap());
        }
        let rem = it.remainder();
        if !rem.is_empty() {
            let mut pad = [0u8; 16];
            pad[..rem.len()].copy_from_slice(rem);
            self.update(&pad);
        }
    }

    fn finalize(&mut self, ad_bits: u64, msg_bits: u64) -> [u8; 16] {
        let mut t = [0u8; 16];
        t[..8].copy_from_slice(&ad_bits.to_le_bytes());
        t[8..].copy_from_slice(&msg_bits.to_le_bytes());
        for i in 0..16 {
            t[i] ^= self.s[3][i];
        }
        for _ in 0..7 {
            self.update(&t);
        }
        let mut tag = [0u8; 16];
        for i in 0..16 {
            tag[i] = self.s.iter().fold(0u8, |acc, s| acc ^ s[i]);
        }
        tag
    }
}

// ---------- Aead impls ----------

impl Aegis128L {
    pub fn new(key: &[u8]) -> Self {
        Aegis128L {
            key: key.try_into().expect("aegis-128l key is 16 bytes"),
        }
    }

    pub fn seal(&self, nonce: &[u8], ad: &[u8], pt: &[u8]) -> Vec<u8> {
        let n: &[u8; 16] = nonce.try_into().expect("aegis-128l nonce is 16 bytes");
        let mut st = State128::init(&self.key, n);
        st.absorb(ad);
        let mut out = Vec::with_capacity(pt.len() + 16);
        let mut it = pt.chunks_exact(32);
        for blk in &mut it {
            out.extend_from_slice(&st.enc(blk.try_into().unwrap()));
        }
        let rem = it.remainder();
        if !rem.is_empty() {
            let mut pad = [0u8; 32];
            pad[..rem.len()].copy_from_slice(rem);
            let ci = st.enc(&pad);
            out.extend_from_slice(&ci[..rem.len()]);
        }
        let tag = st.finalize(ad.len() as u64 * 8, pt.len() as u64 * 8);
        out.extend_from_slice(&tag);
        out
    }

    pub fn open(&self, nonce: &[u8], ad: &[u8], ct: &[u8]) -> Option<Vec<u8>> {
        if ct.len() < 16 {
            return None;
        }
        let n: &[u8; 16] = nonce.try_into().expect("aegis-128l nonce is 16 bytes");
        let (body, tag) = ct.split_at(ct.len() - 16);
        let mut st = State128::init(&self.key, n);
        st.absorb(ad);
        let mut pt = Vec::with_capacity(body.len());
        let mut it = body.chunks_exact(32);
        for blk in &mut it {
            pt.extend_from_slice(&st.dec(blk.try_into().unwrap()));
        }
        let rem = it.remainder();
        if !rem.is_empty() {
            pt.extend_from_slice(&st.dec_partial(rem));
        }
        let want = st.finalize(ad.len() as u64 * 8, body.len() as u64 * 8);
        let diff: u8 = want.iter().zip(tag).fold(0, |a, (x, y)| a | (x ^ y));
        (diff == 0).then_some(pt)
    }
}

impl Aegis256 {
    pub fn new(key: &[u8]) -> Self {
        Aegis256 {
            key: key.try_into().expect("aegis-256 key is 32 bytes"),
        }
    }

    pub fn seal(&self, nonce: &[u8], ad: &[u8], pt: &[u8]) -> Vec<u8> {
        let n: &[u8; 32] = nonce.try_into().expect("aegis-256 nonce is 32 bytes");
        let mut st = State256::init(&self.key, n);
        st.absorb(ad);
        let mut out = Vec::with_capacity(pt.len() + 16);
        let mut it = pt.chunks_exact(16);
        for blk in &mut it {
            out.extend_from_slice(&st.enc(blk.try_into().unwrap()));
        }
        let rem = it.remainder();
        if !rem.is_empty() {
            let mut pad = [0u8; 16];
            pad[..rem.len()].copy_from_slice(rem);
            let ci = st.enc(&pad);
            out.extend_from_slice(&ci[..rem.len()]);
        }
        let tag = st.finalize(ad.len() as u64 * 8, pt.len() as u64 * 8);
        out.extend_from_slice(&tag);
        out
    }

    pub fn open(&self, nonce: &[u8], ad: &[u8], ct: &[u8]) -> Option<Vec<u8>> {
        if ct.len() < 16 {
            return None;
        }
        let n: &[u8; 32] = nonce.try_into().expect("aegis-256 nonce is 32 bytes");
        let (body, tag) = ct.split_at(ct.len() - 16);
        let mut st = State256::init(&self.key, n);
        st.absorb(ad);
        let mut pt = Vec::with_capacity(body.len());
        let mut it = body.chunks_exact(16);
        for blk in &mut it {
            pt.extend_from_slice(&st.dec(blk.try_into().unwrap()));
        }
        let rem = it.remainder();
        if !rem.is_empty() {
            pt.extend_from_slice(&st.dec_partial(rem));
        }
        let want = st.finalize(ad.len() as u64 * 8, body.len() as u64 * 8);
        let diff: u8 = want.iter().zip(tag).fold(0, |a, (x, y)| a | (x ^ y));
        (diff == 0).then_some(pt)
    }
}

impl crate::cipher::Aead for Aegis128L {
    fn key_len(&self) -> usize {
        16
    }
    fn nonce_len(&self) -> usize {
        16
    }
    fn tag_len(&self) -> usize {
        16
    }
    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        if nonce.len() != 16 {
            return Err("aegis-128l needs a 16-byte nonce".into());
        }
        Ok(self.seal(nonce, aad, plaintext))
    }
    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        if nonce.len() != 16 {
            return Err("aegis-128l needs a 16-byte nonce".into());
        }
        Ok(self.open(nonce, aad, ciphertext))
    }
}

impl crate::cipher::Aead for Aegis256 {
    fn key_len(&self) -> usize {
        32
    }
    fn nonce_len(&self) -> usize {
        32
    }
    fn tag_len(&self) -> usize {
        16
    }
    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        if nonce.len() != 32 {
            return Err("aegis-256 needs a 32-byte nonce".into());
        }
        Ok(self.seal(nonce, aad, plaintext))
    }
    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        if nonce.len() != 32 {
            return Err("aegis-256 needs a 32-byte nonce".into());
        }
        Ok(self.open(nonce, aad, ciphertext))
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

    // draft-irtf-cfrg-aegis-aead Appendix A.2 — AEGIS-128L, tag128.
    #[test]
    fn aegis128l_matches_the_draft_vectors() {
        let key = unhex("10010000000000000000000000000000");
        let nonce = unhex("10000200000000000000000000000000");
        let c = Aegis128L::new(&key);
        let cases: &[(&str, &str, &str, &str)] = &[
            (
                "",
                "00000000000000000000000000000000",
                "c1c0e58bd913006feba00f4b3cc3594e",
                "abe0ece80c24868a226a35d16bdae37a",
            ),
            ("", "", "", "c2b879a67def9d74e6c14f708bbcc9b4"),
            (
                "0001020304050607",
                "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
                "79d94593d8c2119d7e8fd9b8fc77845c5c077a05b2528b6ac54b563aed8efe84",
                "cc6f3372f6aa1bb82388d695c3962d9a",
            ),
            (
                "0001020304050607",
                "000102030405060708090a0b0c0d",
                "79d94593d8c2119d7e8fd9b8fc77",
                "5c04b3dba849b2701effbe32c7f0fab7",
            ),
            (
                "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20212223242526272829",
                "101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f3031323334353637",
                "b31052ad1cca4e291abcf2df3502e6bdb1bfd6db36798be3607b1f94d34478aa7ede7f7a990fec10",
                "7542a745733014f9474417b337399507",
            ),
        ];
        for (i, (ad, msg, ct, tag)) in cases.iter().enumerate() {
            let (ad, msg) = (unhex(ad), unhex(msg));
            let mut want = unhex(ct);
            want.extend_from_slice(&unhex(tag));
            let got = c.seal(&nonce, &ad, &msg);
            assert_eq!(got, want, "aegis-128l seal vector {}", i + 1);
            assert_eq!(
                c.open(&nonce, &ad, &got).as_deref(),
                Some(&msg[..]),
                "aegis-128l open vector {}",
                i + 1
            );
            let mut bad = got.clone();
            *bad.last_mut().unwrap() ^= 1;
            assert!(c.open(&nonce, &ad, &bad).is_none(), "vector {}", i + 1);
        }
    }

    // Appendix A.3 — AEGIS-256, tag128.
    #[test]
    fn aegis256_matches_the_draft_vectors() {
        let mut key = unhex("10010000000000000000000000000000");
        key.resize(32, 0);
        let mut nonce = unhex("10000200000000000000000000000000");
        nonce.resize(32, 0);
        let c = Aegis256::new(&key);
        let cases: &[(&str, &str, &str, &str)] = &[
            (
                "",
                "00000000000000000000000000000000",
                "754fc3d8c973246dcc6d741412a4b236",
                "3fe91994768b332ed7f570a19ec5896e",
            ),
            ("", "", "", "e3def978a0f054afd1e761d7553afba3"),
            (
                "0001020304050607",
                "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
                "f373079ed84b2709faee373584585d60accd191db310ef5d8b11833df9dec711",
                "8d86f91ee606e9ff26a01b64ccbdd91d",
            ),
            (
                "0001020304050607",
                "000102030405060708090a0b0c0d",
                "f373079ed84b2709faee37358458",
                "c60b9c2d33ceb058f96e6dd03c215652",
            ),
        ];
        for (i, (ad, msg, ct, tag)) in cases.iter().enumerate() {
            let (ad, msg) = (unhex(ad), unhex(msg));
            let mut want = unhex(ct);
            want.extend_from_slice(&unhex(tag));
            let got = c.seal(&nonce, &ad, &msg);
            assert_eq!(got, want, "aegis-256 seal vector {}", i + 1);
            assert_eq!(
                c.open(&nonce, &ad, &got).as_deref(),
                Some(&msg[..]),
                "aegis-256 open vector {}",
                i + 1
            );
        }
    }
}
