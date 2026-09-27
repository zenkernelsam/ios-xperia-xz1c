//! deoxys-ii-256-128 (method 0x2F) — PacketTunnel `deoxysii_encrypt/decrypt`
//! contract decoded at 0x1003AE628:
//!   rks[0] = k0^k1 ^ RC0; per round: TK2=h(lfsr2(TK2)), TK3=h(lfsr3(TK3)),
//!   rks[i]=TK2^TK3^RC_i; TBC: st=pt^rtk0; 16x st=MC(SR(SB(st)))^rtk_i,
//!   rtk_i=rks[i]^h^i(tweak).  tag = XOR absorbs (ad dom 2/6, msg dom 0/4)
//!   then E_[0x10|nonce](acc); ctr_i = E_[tag|0x80@b0 ^ i_be64@b8]([0|nonce]).

use crate::cipher::Aead;

const H: [usize; 16] = [1, 6, 11, 12, 5, 10, 15, 0, 9, 14, 3, 4, 13, 2, 7, 8];
const RC: [u8; 17] = [
    0x2f, 0x5e, 0xbc, 0x63, 0xc6, 0x97, 0x35, 0x6a, 0xd4, 0xb3, 0x7d, 0xfa, 0xef, 0xc5, 0x91, 0x39,
    0x72,
];

const SBOX: [u8; 256] = [
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16,
];

fn xt(x: u8) -> u8 {
    (x << 1) ^ if x & 0x80 != 0 { 0x1b } else { 0 }
}

/// SubBytes+ShiftRows+MixColumns, no key add (also used by aez.rs).
pub(crate) fn aes_round(s: &mut [u8; 16]) {
    let mut t = [0u8; 16];
    for i in 0..16 {
        t[i] = SBOX[s[4 * ((i / 4 + i % 4) % 4) + (i % 4)] as usize];
    }
    for c in 0..4 {
        let (a0, a1, a2, a3) = (t[4 * c], t[4 * c + 1], t[4 * c + 2], t[4 * c + 3]);
        s[4 * c] = xt(a0) ^ (xt(a1) ^ a1) ^ a2 ^ a3;
        s[4 * c + 1] = a0 ^ xt(a1) ^ (xt(a2) ^ a2) ^ a3;
        s[4 * c + 2] = a0 ^ a1 ^ xt(a2) ^ (xt(a3) ^ a3);
        s[4 * c + 3] = (xt(a0) ^ a0) ^ a1 ^ a2 ^ xt(a3);
    }
}

fn hperm(t: &[u8; 16]) -> [u8; 16] {
    let mut o = [0u8; 16];
    for i in 0..16 {
        o[i] = t[H[i]];
    }
    o
}

fn lfsr2(t: &[u8; 16]) -> [u8; 16] {
    let mut o = [0u8; 16];
    for i in 0..16 {
        o[i] = (t[i] << 1) | ((t[i] >> 7) ^ ((t[i] >> 5) & 1));
    }
    o
}

fn lfsr3(t: &[u8; 16]) -> [u8; 16] {
    let mut o = [0u8; 16];
    for i in 0..16 {
        o[i] = (t[i] >> 1) | ((t[i] ^ (t[i] >> 6)) << 7);
    }
    o
}

/// 272-byte round-tweakey context (`sub_1003AE734`): rks[i] = TK2_i^TK3_i^RC_i.
fn key_sched(key: &[u8; 32]) -> [[u8; 16]; 17] {
    let mut rk = [[0u8; 16]; 17];
    // Binary order (0x1003AE778): key[0..16] evolves under the right-shift
    // LFSR, key[16..32] under the left-shift one.
    let mut tk2: [u8; 16] = key[..16].try_into().unwrap();
    let mut tk3: [u8; 16] = key[16..].try_into().unwrap();
    let rc = |i: usize, r: &mut [u8; 16]| {
        r[0] ^= 1;
        r[1] ^= 2;
        r[2] ^= 4;
        r[3] ^= 8;
        for b in &mut r[4..8] {
            *b ^= RC[i];
        }
    };
    for i in 0..16 {
        rk[0][i] = tk2[i] ^ tk3[i];
    }
    rc(0, &mut rk[0]);
    for i in 1..17 {
        tk2 = hperm(&lfsr3(&tk2));
        tk3 = hperm(&lfsr2(&tk3));
        for j in 0..16 {
            rk[i][j] = tk2[j] ^ tk3[j];
        }
        rc(i, &mut rk[i]);
    }
    rk
}

/// Deoxys-BC-384 TBC (`sub_1003AEE10`): out = E_{key,tweak}(in).
fn tbc(rk: &[[u8; 16]; 17], tweak: &[u8; 16], inp: &[u8; 16]) -> [u8; 16] {
    let mut tw = *tweak;
    let mut st = [0u8; 16];
    for i in 0..16 {
        st[i] = inp[i] ^ rk[0][i] ^ tw[i];
    }
    for i in 1..17 {
        tw = hperm(&tw);
        aes_round(&mut st);
        for j in 0..16 {
            st[j] ^= rk[i][j] ^ tw[j];
        }
    }
    st
}

/// Absorb blocks into the tag accumulator (`sub_1003AEBEC`): full blocks use
/// tweak domain `full<<4`; a partial tail is 0x80-padded under `pad<<4`.
fn absorb(acc: &mut [u8; 16], rk: &[[u8; 16]; 17], data: &[u8], full: u8, pad: u8) {
    let mut tw = [0u8; 16];
    let n = data.len() / 16;
    let rem = data.len() % 16;
    for i in 0..n {
        tw[0] = full << 4;
        tw[8..16].copy_from_slice(&(i as u64).to_be_bytes());
        let blk: &[u8; 16] = data[16 * i..16 * i + 16].try_into().unwrap();
        let e = tbc(rk, &tw, blk);
        for j in 0..16 {
            acc[j] ^= e[j];
        }
    }
    if rem != 0 {
        let mut blk = [0u8; 16];
        blk[..rem].copy_from_slice(&data[16 * n..]);
        blk[rem] = 0x80;
        tw[0] = pad << 4;
        tw[8..16].copy_from_slice(&(n as u64).to_be_bytes());
        let e = tbc(rk, &tw, &blk);
        for j in 0..16 {
            acc[j] ^= e[j];
        }
    }
}

/// Authentication pass (`sub_1003AE7F0`): tag = E_[0x10|nonce](Σad ⊕ Σmsg).
fn tag_of(rk: &[[u8; 16]; 17], nonce: &[u8; 15], ad: &[u8], msg: &[u8]) -> [u8; 16] {
    let mut acc = [0u8; 16];
    absorb(&mut acc, rk, ad, 2, 6);
    absorb(&mut acc, rk, msg, 0, 4);
    let mut tw = [0u8; 16];
    tw[0] = 0x10;
    tw[1..16].copy_from_slice(nonce);
    tbc(rk, &tw, &acc)
}

/// CTR pass (`sub_1003AE8D8`): ct_i = pt_i ^ E_[tag.b0|0x80, tag.b8..^i]([0|nonce]).
fn ctr_xor(out: &mut [u8], rk: &[[u8; 16]; 17], nonce: &[u8; 15], tag: &[u8; 16], inp: &[u8]) {
    let mut pt = [0u8; 16];
    pt[1..16].copy_from_slice(nonce);
    for (i, chunk) in inp.chunks(16).enumerate() {
        let mut tw = *tag;
        tw[0] |= 0x80;
        for j in 0..8 {
            tw[8 + j] ^= (i as u64).to_be_bytes()[j];
        }
        let ks = tbc(rk, &tw, &pt);
        for (j, &b) in chunk.iter().enumerate() {
            out[16 * i + j] = b ^ ks[j];
        }
    }
}

pub struct DeoxysAead {
    key: [u8; 32],
}

impl DeoxysAead {
    pub fn new(key: &[u8]) -> Result<Self, String> {
        Ok(Self {
            key: key
                .try_into()
                .map_err(|_| "deoxys-ii-256-128 needs a 32-byte key")?,
        })
    }
}

impl Aead for DeoxysAead {
    fn key_len(&self) -> usize {
        32
    }
    fn nonce_len(&self) -> usize {
        15
    }
    fn tag_len(&self) -> usize {
        16
    }

    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        let nonce: &[u8; 15] = nonce
            .try_into()
            .map_err(|_| "deoxys-ii-256-128 needs a 15-byte nonce")?;
        let rk = key_sched(&self.key);
        let tag = tag_of(&rk, nonce, aad, plaintext);
        let mut ct = vec![0u8; plaintext.len() + 16];
        ctr_xor(&mut ct[..plaintext.len()], &rk, nonce, &tag, plaintext);
        ct[plaintext.len()..].copy_from_slice(&tag);
        Ok(ct)
    }

    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        let nonce: &[u8; 15] = nonce
            .try_into()
            .map_err(|_| "deoxys-ii-256-128 needs a 15-byte nonce")?;
        if ciphertext.len() < 16 {
            return Ok(None);
        }
        let (c, t) = ciphertext.split_at(ciphertext.len() - 16);
        let tag: [u8; 16] = t.try_into().unwrap();
        let rk = key_sched(&self.key);
        // Same order as the binary: CTR-decrypt, then tag-check the plaintext;
        // a failed tag discards the plaintext (theirs memzeroes it).
        let mut pt = vec![0u8; c.len()];
        ctr_xor(&mut pt, &rk, nonce, &tag, c);
        let want = tag_of(&rk, nonce, aad, &pt);
        let mut diff = 0u8;
        for (a, b) in want.iter().zip(tag.iter()) {
            diff |= a ^ b;
        }
        if diff != 0 {
            return Ok(None);
        }
        Ok(Some(pt))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn roundtrip_and_tag() {
        let c = DeoxysAead::new(&[0x55u8; 32]).unwrap();
        let n = [9u8; 15];
        let ct = c.seal_aad(&n, b"aad", b"hello world").unwrap();
        assert_eq!(ct.len(), 11 + 16);
        assert_eq!(
            c.open_aad(&n, b"aad", &ct).unwrap().unwrap(),
            b"hello world"
        );
        let mut bad = ct.clone();
        bad[0] ^= 1;
        assert!(c.open_aad(&n, b"aad", &bad).unwrap().is_none());
        let mut bad = ct.clone();
        *bad.last_mut().unwrap() ^= 1;
        assert!(c.open_aad(&n, b"aad", &bad).unwrap().is_none());
    }

    #[test]
    fn empty_and_edge_lengths() {
        for len in [0usize, 1, 15, 16, 17, 47] {
            let c = DeoxysAead::new(&[7u8; 32]).unwrap();
            let msg = vec![0xabu8; len];
            let ad = vec![0xcdu8; len % 19];
            let n = [3u8; 15];
            let ct = c.seal_aad(&n, &ad, &msg).unwrap();
            assert_eq!(c.open_aad(&n, &ad, &ct).unwrap().unwrap(), msg);
        }
    }

    /// Official Deoxys-II-256-128 vectors (CAESAR submission, via
    /// oasisprotocol/deoxysii testdata). Sealed = ciphertext || tag.
    #[test]
    fn official_kats() {
        fn unhex(s: &str) -> Vec<u8> {
            (0..s.len())
                .step_by(2)
                .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
                .collect()
        }
        let key = unhex("101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f");
        let nonce = unhex("202122232425262728292a2b2c2d2e");
        let c = DeoxysAead::new(&key).unwrap();
        let cases: [(&str, &str, &str); 7] = [
            ("", "", "2b97bd77712f0cde975309959dfe1d7c"),
            (
                "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
                "",
                "54708ae5565a71f147bdb94d7ba3aed7",
            ),
            (
                "",
                "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
                "9da20db1c2781f6669257d87e2a4d9be1970f7581bef2c995e1149331e5e8cc192ce3aec3a4b72ff9eab71c2a93492fa",
            ),
            (
                "",
                "15cd77732f9d0c4c6e581ef400876ad9188c5b8850ebd38224da95d7cdc99f7acc",
                "e5ffd2abc5b459a73667756eda6443ede86c0883fc51dd75d22bb14992c684618c5fa78d57308f19d0252072ee39df5ecc",
            ),
            (
                "000102030405060708090a0b0c0d0e0f",
                "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
                "109f8a168b36dfade02628a9e129d5257f03cc7912aefa79729b67b186a2b08f6549f9bf10acba0a451dbb2484a60d90",
            ),
            (
                "000102030405060708090a0b0c0d0e0f10",
                "422857fb165af0a35c03199fb895604dca9cea6d788954962c419e0d5c225c0327",
                "7d772203fa38be296d8d20d805163130c69aba8cb16ed845c2296c61a8f34b394e0b3f10e3933c78190b24b33008bf80e9",
            ),
            (
                "f495c9c03d29989695d98ff5d430650125805c1e0576d06f26cbda42b1f82238b8",
                "",
                "3277689dc4208cc1ff59d15434a1baf1",
            ),
        ];
        for (ad, pt, want) in cases {
            let (ad, pt, want) = (unhex(ad), unhex(pt), unhex(want));
            let got = c.seal_aad(&nonce, &ad, &pt).unwrap();
            assert_eq!(got, want, "seal mismatch ad={ad:02x?}");
            assert_eq!(
                c.open_aad(&nonce, &ad, &got).unwrap().as_deref(),
                Some(&pt[..])
            );
        }
    }

    /// Wrong AAD must fail authentication.
    #[test]
    fn aad_is_bound() {
        let c = DeoxysAead::new(&[0x11u8; 32]).unwrap();
        let n = [0u8; 15];
        let ct = c.seal_aad(&n, b"a", b"payload").unwrap();
        assert!(c.open_aad(&n, b"b", &ct).unwrap().is_none());
        // Wrong nonce fails too.
        let mut n2 = n;
        n2[0] = 1;
        assert!(c.open_aad(&n2, b"a", &ct).unwrap().is_none());
    }
}
