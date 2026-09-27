//! PKCS#12 (PFX) — `-[DLWCert parseOpenSSLData:password:]`'s decode for the
//! `cert` client-credential spec. `d2i_PKCS12` + `PKCS12_parse` yields the
//! identity the binary installs: `[leafX509-der, key-der, keyType]` →
//! `SSL_use_certificate_ASN1` + `SSL_use_PrivateKey_ASN1` — leaf cert and
//! its key only; extra CA bags in the PFX are dropped, never sent.
//!
//! Covered: `data` safe contents plus `encryptedData` under the legacy
//! PKCS#12 PBEs (SHA-1 × 3DES-EDE3/EDE2-CBC, SHA-1 × RC4-128) and PBES2
//! (PBKDF2 × HMAC-SHA{1,224,256,384,512} → AES-{128,192,256}-CBC /
//! DES-EDE3-CBC), with the `macData` HMAC check OpenSSL applies. RC2 bags
//! are unsupported — `PKCS12_parse` failing is what the binary surfaces,
//! so a parse failure simply yields no client auth.

use sha2::Digest;

/// The installed identity: leaf certificate DER + PKCS#8 `PrivateKeyInfo`.
pub struct ClientIdentity {
    pub cert_der: Vec<u8>,
    pub key_der: Vec<u8>,
}

// ---- minimal DER walker ---------------------------------------------------

/// One TLV: tag byte, content slice, and the whole TLV (`outer`) so a caller
/// needing the encoded form (PrivateKeyInfo → `PrivateKeyDer`) can take it
/// without re-serialising.
struct Tlv<'a> {
    tag: u8,
    inner: &'a [u8],
    outer: &'a [u8],
}

fn tlv(b: &[u8]) -> Option<(Tlv<'_>, &[u8])> {
    let (&tag, rest) = b.split_first()?;
    let (&l0, mut rest) = rest.split_first()?;
    let len = if l0 & 0x80 == 0 {
        l0 as usize
    } else {
        let n = (l0 & 0x7f) as usize;
        if n == 0 || n > 4 || rest.len() < n {
            return None;
        }
        let mut v = 0usize;
        for &d in &rest[..n] {
            v = (v << 8) | d as usize;
        }
        rest = &rest[n..];
        v
    };
    if rest.len() < len {
        return None;
    }
    let head = b.len() - rest.len();
    Some((
        Tlv {
            tag,
            inner: &rest[..len],
            outer: &b[..head + len],
        },
        &rest[len..],
    ))
}

fn expect(b: &[u8], tag: u8) -> Option<(Tlv<'_>, &[u8])> {
    let (t, rest) = tlv(b)?;
    (t.tag == tag).then_some((t, rest))
}

fn integer(i: &Tlv<'_>) -> Option<u64> {
    let mut v = 0u64;
    for &d in i.inner {
        v = v.checked_mul(256)?.checked_add(d as u64)?;
    }
    Some(v)
}

/// Iterator over the TLVs inside a SEQUENCE's content.
struct Tlvs<'a>(&'a [u8]);
impl<'a> Iterator for Tlvs<'a> {
    type Item = Tlv<'a>;
    fn next(&mut self) -> Option<Self::Item> {
        let (t, rest) = tlv(self.0)?;
        self.0 = rest;
        Some(t)
    }
}

// OID content bytes (no tag/len).
const OID_DATA: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x07\x01";
const OID_ENCRYPTED_DATA: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x07\x06";
const OID_KEY_BAG: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x0A\x01\x01";
const OID_SHROUDED_KEY: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x0A\x01\x02";
const OID_CERT_BAG: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x0A\x01\x03";
const OID_X509: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x09\x16\x01";
const OID_SHA1: &[u8] = b"\x2B\x0E\x03\x02\x1A";
const OID_SHA224: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x02\x04";
const OID_SHA256: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x02\x01";
const OID_SHA384: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x02\x02";
const OID_SHA512: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x02\x03";
const OID_PBE_SHA1_RC4_128: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x01\x01";
const OID_PBE_SHA1_RC4_40: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x01\x02";
const OID_PBE_SHA1_3DES: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x01\x03";
const OID_PBE_SHA1_2DES: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x01\x04";
const OID_PBE_SHA1_RC2_128: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x01\x05";
const OID_PBE_SHA1_RC2_40: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x0C\x01\x06";
const OID_PBES2: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x05\x0D";
const OID_PBKDF2: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x01\x05\x0C";
const OID_HMAC_SHA1: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x02\x07";
const OID_HMAC_SHA224: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x02\x08";
const OID_HMAC_SHA256: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x02\x09";
const OID_HMAC_SHA384: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x02\x0A";
const OID_HMAC_SHA512: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x02\x0B";
const OID_3DES_CBC: &[u8] = b"\x2A\x86\x48\x86\xF7\x0D\x03\x07";
const OID_AES128_CBC: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x01\x02";
const OID_AES192_CBC: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x01\x16";
const OID_AES256_CBC: &[u8] = b"\x60\x86\x48\x01\x65\x03\x04\x01\x2A";

// ---- password / KDF --------------------------------------------------------

/// BMPString — the PKCS#12 password convention (UTF-16BE + NUL terminator).
fn bmp(pass: &str) -> Vec<u8> {
    let mut v = Vec::with_capacity(pass.len() * 2 + 2);
    for u in pass.encode_utf16() {
        v.extend_from_slice(&u.to_be_bytes());
    }
    v.extend_from_slice(&[0, 0]);
    v
}

/// RFC 7292 B.2 — PKCS#12 key derivation. `v` is the hash's block size
/// (64 for SHA-1/224/256/384, 128 for SHA-512); `id` is the diversifier
/// (1 = key, 2 = IV, 3 = MAC).
fn pkcs12_kdf<D: Digest + sha2::digest::FixedOutputReset>(
    id: u8,
    bmp_pass: &[u8],
    salt: &[u8],
    iters: u32,
    n: usize,
    v: usize,
) -> Vec<u8> {
    let u = <D as sha2::digest::OutputSizeUser>::output_size();
    let d = vec![id; v];
    let mut i = Vec::with_capacity(v * 3);
    let s_len = v * salt.len().div_ceil(v).max(1);
    let p_len = v * bmp_pass.len().div_ceil(v).max(1);
    for k in 0..s_len {
        i.push(salt[k % salt.len().max(1)]);
    }
    for k in 0..p_len {
        i.push(*bmp_pass.get(k % bmp_pass.len().max(1)).unwrap_or(&0));
    }
    let mut out = Vec::new();
    let mut h = D::new();
    while out.len() < n {
        sha2::digest::Update::update(&mut h, &d);
        sha2::digest::Update::update(&mut h, &i);
        let mut a = h.finalize_reset().to_vec();
        for _ in 1..iters.max(1) {
            sha2::digest::Update::update(&mut h, &a);
            a = h.finalize_reset().to_vec();
        }
        out.extend_from_slice(&a[..u]);
        // I = (I + B + 1) mod 2^(v*8), applied limb-wise.
        let mut b = Vec::with_capacity(v);
        while b.len() < v {
            b.extend_from_slice(&a);
        }
        b.truncate(v);
        for limb in i.chunks_mut(v) {
            let mut carry = 1u16;
            for (d, &bd) in limb.iter_mut().rev().zip(b.iter().rev()) {
                let t = *d as u16 + bd as u16 + carry;
                *d = t as u8;
                carry = t >> 8;
            }
        }
    }
    out.truncate(n);
    out
}

// ---- ciphers ---------------------------------------------------------------

/// CBC-decrypt + PKCS#7 unpad over a raw block cipher. `des` rides the
/// cipher-0.4 API while `aes` is on cipher-0.5, so CBC is spelled out once
/// here rather than pulling a second `cbc` crate generation.
fn cbc_unpad(bs: usize, iv: &[u8], data: &[u8], mut dec: impl FnMut(&mut [u8])) -> Option<Vec<u8>> {
    if data.is_empty() || data.len() % bs != 0 || iv.len() != bs {
        return None;
    }
    let mut out = data.to_vec();
    let mut prev = iv.to_vec();
    for blk in out.chunks_mut(bs) {
        let saved = blk.to_vec();
        dec(blk);
        for (b, p) in blk.iter_mut().zip(prev.iter()) {
            *b ^= p;
        }
        prev = saved;
    }
    let pad = *out.last()? as usize;
    if pad == 0 || pad > bs || pad > out.len() {
        return None;
    }
    let n = out.len() - pad;
    if out[n..].iter().any(|&b| b as usize != pad) {
        return None;
    }
    out.truncate(n);
    Some(out)
}

fn des3_cbc_decrypt(key: &[u8], iv: &[u8], data: &[u8], two_key: bool) -> Option<Vec<u8>> {
    use cipher04::{BlockDecrypt, KeyInit};
    macro_rules! go {
        ($t:ty, $k:expr) => {{
            let c = <$t>::new_from_slice($k).ok()?;
            cbc_unpad(8, iv, data, |blk| {
                let mut b = cipher04::Block::<$t>::default();
                b.copy_from_slice(blk);
                c.decrypt_block(&mut b);
                blk.copy_from_slice(&b);
            })
        }};
    }
    if two_key {
        go!(des::TdesEde2, &key[..16])
    } else {
        go!(des::TdesEde3, &key[..24])
    }
}

fn aes_cbc_decrypt(alg: &[u8], key: &[u8], iv: &[u8], data: &[u8]) -> Option<Vec<u8>> {
    use cipher05::{BlockCipherDecrypt, KeyInit};
    macro_rules! go {
        ($t:ty, $k:expr) => {{
            let c = <$t>::new_from_slice($k).ok()?;
            cbc_unpad(16, iv, data, |blk| {
                let mut b = cipher05::Block::<$t>::default();
                b.copy_from_slice(blk);
                c.decrypt_block(&mut b);
                blk.copy_from_slice(&b);
            })
        }};
    }
    match alg {
        OID_AES128_CBC => go!(aes::Aes128, &key[..16]),
        OID_AES192_CBC => go!(aes::Aes192, &key[..24]),
        OID_AES256_CBC => go!(aes::Aes256, &key[..32]),
        _ => None,
    }
}

/// RC4 — thirty lines beats a dependency for `pbeWithSHA1And128BitRC4`,
/// which is what OpenSSL emits under `-legacy`.
fn rc4(key: &[u8], data: &[u8]) -> Vec<u8> {
    let mut s = [0u8; 256];
    for (i, b) in s.iter_mut().enumerate() {
        *b = i as u8;
    }
    let mut j = 0usize;
    for i in 0..256 {
        j = (j + s[i] as usize + key[i % key.len()] as usize) & 0xff;
        s.swap(i, j);
    }
    let (mut x, mut y) = (0usize, 0usize);
    data.iter()
        .map(|&b| {
            x = (x + 1) & 0xff;
            y = (y + s[x] as usize) & 0xff;
            s.swap(x, y);
            b ^ s[(s[x] as usize + s[y] as usize) & 0xff]
        })
        .collect()
}

/// RC2 (RFC 2268) — `pbeWithSHAAnd128BitRC2CBC`/`40BitRC2CBC`, the alg
/// OpenSSL's `-legacy` export picks for cert bags. Port of the RustCrypto
/// `rc2` crate's primitive.
const RC2_PI: [u8; 256] = [
    217, 120, 249, 196, 25, 221, 181, 237, 40, 233, 253, 121, 74, 160, 216, 157, 198, 126, 55, 131,
    43, 118, 83, 142, 98, 76, 100, 136, 68, 139, 251, 162, 23, 154, 89, 245, 135, 179, 79, 19, 97,
    69, 109, 141, 9, 129, 125, 50, 189, 143, 64, 235, 134, 183, 123, 11, 240, 149, 33, 34, 92, 107,
    78, 130, 84, 214, 101, 147, 206, 96, 178, 28, 115, 86, 192, 20, 167, 140, 241, 220, 18, 117,
    202, 31, 59, 190, 228, 209, 66, 61, 212, 48, 163, 60, 182, 38, 111, 191, 14, 218, 70, 105, 7,
    87, 39, 242, 29, 155, 188, 148, 67, 3, 248, 17, 199, 246, 144, 239, 62, 231, 6, 195, 213, 47,
    200, 102, 30, 215, 8, 232, 234, 222, 128, 82, 238, 247, 132, 170, 114, 172, 53, 77, 106, 42,
    150, 26, 210, 113, 90, 21, 73, 116, 75, 159, 208, 94, 4, 24, 164, 236, 194, 224, 65, 110, 15,
    81, 203, 204, 36, 145, 175, 80, 161, 244, 112, 57, 153, 124, 58, 133, 35, 184, 180, 122, 252,
    2, 54, 91, 37, 85, 151, 49, 45, 93, 250, 152, 227, 138, 146, 174, 5, 223, 41, 16, 103, 108,
    186, 201, 211, 0, 230, 207, 225, 158, 168, 44, 99, 22, 1, 63, 88, 226, 137, 169, 13, 56, 52,
    27, 171, 51, 255, 176, 187, 72, 12, 95, 185, 177, 205, 46, 197, 243, 219, 71, 229, 165, 156,
    119, 10, 166, 32, 104, 254, 127, 193, 173,
];

fn rc2_expand(key: &[u8], ebits: usize) -> [u16; 64] {
    let t8 = ebits.div_ceil(8);
    let tm = 255u16 % (1u32 << (8 + ebits - 8 * t8)) as u16;
    let mut t = [0u8; 128];
    let n = key.len().min(128);
    t[..n].copy_from_slice(&key[..n]);
    for i in n..128 {
        t[i] = RC2_PI[(t[i - 1].wrapping_add(t[i - n])) as usize];
    }
    t[128 - t8] = RC2_PI[(t[128 - t8] as u16 & tm) as usize];
    for i in (0..128 - t8).rev() {
        t[i] = RC2_PI[(t[i + 1] ^ t[i + t8]) as usize];
    }
    let mut k = [0u16; 64];
    for i in 0..64 {
        k[i] = t[2 * i] as u16 | ((t[2 * i + 1] as u16) << 8);
    }
    k
}

fn rc2_decrypt_block(k: &[u16; 64], blk: &[u8]) -> [u8; 8] {
    let mut r = [
        u16::from_le_bytes([blk[0], blk[1]]),
        u16::from_le_bytes([blk[2], blk[3]]),
        u16::from_le_bytes([blk[4], blk[5]]),
        u16::from_le_bytes([blk[6], blk[7]]),
    ];
    let rmix = |r: &mut [u16; 4], i: usize| {
        r[3] = r[3].rotate_right(5);
        r[3] = r[3]
            .wrapping_sub(k[4 * i + 3])
            .wrapping_sub(r[2] & r[1])
            .wrapping_sub(!r[2] & r[0]);
        r[2] = r[2].rotate_right(3);
        r[2] = r[2]
            .wrapping_sub(k[4 * i + 2])
            .wrapping_sub(r[1] & r[0])
            .wrapping_sub(!r[1] & r[3]);
        r[1] = r[1].rotate_right(2);
        r[1] = r[1]
            .wrapping_sub(k[4 * i + 1])
            .wrapping_sub(r[0] & r[3])
            .wrapping_sub(!r[0] & r[2]);
        r[0] = r[0].rotate_right(1);
        r[0] = r[0]
            .wrapping_sub(k[4 * i])
            .wrapping_sub(r[3] & r[2])
            .wrapping_sub(!r[3] & r[1]);
    };
    let rmash = |r: &mut [u16; 4]| {
        r[3] = r[3].wrapping_sub(k[(r[2] & 63) as usize]);
        r[2] = r[2].wrapping_sub(k[(r[1] & 63) as usize]);
        r[1] = r[1].wrapping_sub(k[(r[0] & 63) as usize]);
        r[0] = r[0].wrapping_sub(k[(r[3] & 63) as usize]);
    };
    // 16 reverse-mix rounds over keys 63..0, reverse-mash after the 5th
    // (i == 4) and 11th (i == 10) — the RustCrypto decrypt_block shape.
    for i in (0..16).rev() {
        rmix(&mut r, i);
        if i == 11 || i == 5 {
            rmash(&mut r);
        }
    }
    let mut out = [0u8; 8];
    for (o, w) in out.chunks_mut(2).zip(r.iter()) {
        o.copy_from_slice(&w.to_le_bytes());
    }
    out
}

/// RC2-CBC decrypt + PKCS#7 unpad.
fn rc2_cbc_decrypt(key: &[u8], iv: &[u8], data: &[u8], ebits: usize) -> Option<Vec<u8>> {
    if data.is_empty() || data.len() % 8 != 0 || iv.len() != 8 {
        return None;
    }
    let k = rc2_expand(key, ebits.min(key.len() * 8));
    let mut out = Vec::with_capacity(data.len());
    let mut prev = iv.to_vec();
    for blk in data.chunks(8) {
        let mut d = rc2_decrypt_block(&k, blk);
        for (b, p) in d.iter_mut().zip(prev.iter()) {
            *b ^= p;
        }
        prev = blk.to_vec();
        out.extend_from_slice(&d);
    }
    let pad = *out.last()? as usize;
    if pad == 0 || pad > 8 || pad > out.len() {
        return None;
    }
    let n = out.len() - pad;
    if out[n..].iter().any(|&b| b as usize != pad) {
        return None;
    }
    out.truncate(n);
    Some(out)
}

fn pbkdf2_key<D: hmac::EagerHash>(pw: &[u8], salt: &[u8], iters: u32, n: usize) -> Vec<u8> {
    let mut k = vec![0u8; n];
    pbkdf2::pbkdf2_hmac::<D>(pw, salt, iters, &mut k);
    k
}

/// `{algOID, params}` → plaintext of `data`, or `None` (unsupported is a
/// parse failure, same as `PKCS12_parse` rejecting).
fn pbe_decrypt(alg: &[u8], params: &[u8], password: &str, data: &[u8]) -> Option<Vec<u8>> {
    if alg == OID_PBES2 {
        // PBES2-params ::= SEQ { kdf AlgoId, cipher AlgoId }
        let (seq, _) = expect(params, 0x30)?;
        let (kdf, rest) = expect(seq.inner, 0x30)?;
        let (kdf_oid, kdf_rest) = expect(kdf.inner, 0x06)?;
        if kdf_oid.inner != OID_PBKDF2 {
            return None;
        }
        let (kdf_p, _) = expect(kdf_rest, 0x30)?;
        // PBKDF2-params ::= SEQ { salt OCTETS, iter INT, [keylen], [prf AlgoId] }
        let (salt, r1) = expect(kdf_p.inner, 0x04)?;
        let (it, r2) = expect(r1, 0x02)?;
        let iters = integer(&it)? as u32;
        let (mut key_len, mut prf) = (None, OID_HMAC_SHA1);
        for t in Tlvs(r2) {
            match t.tag {
                0x02 => key_len = integer(&t).map(|v| v as usize),
                0x30 => {
                    if let Some((o, _)) = expect(t.inner, 0x06) {
                        prf = o.inner;
                    }
                }
                _ => {}
            }
        }
        let (enc, _) = expect(rest, 0x30)?;
        let (enc_oid, r9) = expect(enc.inner, 0x06)?;
        let (iv_t, _) = expect(r9, 0x04)?;
        let keylen_needed = match enc_oid.inner {
            OID_AES128_CBC => 16,
            OID_AES192_CBC => 24,
            OID_3DES_CBC => 24,
            _ => 32,
        };
        let klen = key_len.unwrap_or(keylen_needed).max(keylen_needed);
        let pw = password.as_bytes(); // PBKDF2 takes the raw password, not BMPString
        let key = match prf {
            OID_HMAC_SHA1 => pbkdf2_key::<sha1::Sha1>(pw, salt.inner, iters, klen),
            OID_HMAC_SHA224 => pbkdf2_key::<sha2::Sha224>(pw, salt.inner, iters, klen),
            OID_HMAC_SHA256 => pbkdf2_key::<sha2::Sha256>(pw, salt.inner, iters, klen),
            OID_HMAC_SHA384 => pbkdf2_key::<sha2::Sha384>(pw, salt.inner, iters, klen),
            OID_HMAC_SHA512 => pbkdf2_key::<sha2::Sha512>(pw, salt.inner, iters, klen),
            _ => return None,
        };
        return match enc_oid.inner {
            OID_3DES_CBC => des3_cbc_decrypt(&key[..24], iv_t.inner, data, false),
            OID_AES128_CBC | OID_AES192_CBC | OID_AES256_CBC => {
                aes_cbc_decrypt(enc_oid.inner, &key[..keylen_needed], iv_t.inner, data)
            }
            _ => None,
        };
    }
    // Legacy PKCS#12 PBE: params = SEQ{salt OCTETS, iter INT}, KDF over the
    // BMPString password.
    let (p, _) = expect(params, 0x30)?;
    let (salt, r) = expect(p.inner, 0x04)?;
    let (it, _) = expect(r, 0x02)?;
    let iters = integer(&it)? as u32;
    let pass = bmp(password);
    let key_iv = |klen: usize, vlen: usize| {
        (
            pkcs12_kdf::<sha1::Sha1>(1, &pass, salt.inner, iters, klen, 64),
            pkcs12_kdf::<sha1::Sha1>(2, &pass, salt.inner, iters, vlen, 64),
        )
    };
    match alg {
        OID_PBE_SHA1_3DES => {
            let (k, v) = key_iv(24, 8);
            des3_cbc_decrypt(&k, &v, data, false)
        }
        OID_PBE_SHA1_2DES => {
            let (k, v) = key_iv(16, 8);
            des3_cbc_decrypt(&k, &v, data, true)
        }
        OID_PBE_SHA1_RC4_128 => {
            let (k, _v) = key_iv(16, 0);
            Some(rc4(&k, data))
        }
        OID_PBE_SHA1_RC4_40 => {
            let (k, _v) = key_iv(5, 0);
            Some(rc4(&k, data))
        }
        OID_PBE_SHA1_RC2_128 => {
            let (k, v) = key_iv(16, 8);
            rc2_cbc_decrypt(&k, &v, data, 128)
        }
        OID_PBE_SHA1_RC2_40 => {
            let (k, v) = key_iv(5, 8);
            rc2_cbc_decrypt(&k, &v, data, 40)
        }
        _ => None,
    }
}

// ---- PFX walk --------------------------------------------------------------

/// `d2i_PKCS12` + `PKCS12_parse`: verifies `macData` when present, walks
/// `AuthenticatedSafe`, and returns the first cert/key bag pair — the leaf
/// identity `OpenSSLSetCertificates` installs.
pub fn parse_pfx(der: &[u8], password: &str) -> Option<ClientIdentity> {
    let (pfx, _) = expect(der, 0x30)?;
    let (ver, r1) = expect(pfx.inner, 0x02)?;
    if integer(&ver)? != 3 {
        return None;
    }
    let (authsafe_ci, rest) = expect(r1, 0x30)?;
    let (ct, r2) = expect(authsafe_ci.inner, 0x06)?;
    if ct.inner != OID_DATA {
        return None;
    }
    let (c0, _) = expect(r2, 0xA0)?;
    let (octets, _) = expect(c0.inner, 0x04)?;
    let authsafe = octets.inner;

    // macData ::= SEQ { DigestInfo{alg,digest}, salt OCTETS, iter INT } —
    // OpenSSL verifies when present; a wrong password dies here.
    if let Some((mac, _)) = expect(rest, 0x30) {
        let (di, r3) = expect(mac.inner, 0x30)?;
        let (alg, r4) = expect(di.inner, 0x30)?;
        let (alg_oid, _) = expect(alg.inner, 0x06)?;
        let (want, _) = expect(r4, 0x04)?;
        let (salt, r5) = expect(r3, 0x04)?;
        let (it, _) = expect(r5, 0x02)?;
        let iters = integer(&it)? as u32;
        let pass = bmp(password);
        let (key_len, v) = match alg_oid.inner {
            OID_SHA1 => (20, 64),
            OID_SHA224 => (28, 64),
            OID_SHA256 => (32, 64),
            OID_SHA384 => (48, 64),
            OID_SHA512 => (64, 128),
            _ => return None,
        };
        let key = match alg_oid.inner {
            OID_SHA1 => pkcs12_kdf::<sha1::Sha1>(3, &pass, salt.inner, iters, key_len, v),
            OID_SHA224 => pkcs12_kdf::<sha2::Sha224>(3, &pass, salt.inner, iters, key_len, v),
            OID_SHA256 => pkcs12_kdf::<sha2::Sha256>(3, &pass, salt.inner, iters, key_len, v),
            OID_SHA384 => pkcs12_kdf::<sha2::Sha384>(3, &pass, salt.inner, iters, key_len, v),
            _ => pkcs12_kdf::<sha2::Sha512>(3, &pass, salt.inner, iters, key_len, v),
        };
        let got = hmac(alg_oid.inner, &key, authsafe)?;
        if !constant_eq(&got, want.inner) {
            return None;
        }
    }

    let (safe_seq, _) = expect(authsafe, 0x30)?;
    let (mut cert, mut key) = (None, None);
    for ci in Tlvs(safe_seq.inner) {
        let Some((oid, r)) = expect(ci.inner, 0x06) else {
            continue;
        };
        let Some((val, _)) = expect(r, 0xA0) else {
            continue;
        };
        if oid.inner == OID_DATA {
            if let Some((d, _)) = expect(val.inner, 0x04) {
                bags(d.inner, password, &mut cert, &mut key);
            }
        } else if oid.inner == OID_ENCRYPTED_DATA {
            // EncryptedData ::= SEQ { version, EncryptedContentInfo }
            if let Some((ed, _)) = expect(val.inner, 0x30) {
                if let Some((_v, r6)) = expect(ed.inner, 0x02) {
                    if let Some((eci, _)) = expect(r6, 0x30) {
                        if let Some((_dt, r7)) = expect(eci.inner, 0x06) {
                            if let Some((alg_id, r8)) = expect(r7, 0x30) {
                                if let Some((alg_oid, r9)) = expect(alg_id.inner, 0x06) {
                                    if let Some((enc, _)) = expect(r8, 0x80) {
                                        if let Some(pt) =
                                            pbe_decrypt(alg_oid.inner, r9, password, enc.inner)
                                        {
                                            bags(&pt, password, &mut cert, &mut key);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if cert.is_some() && key.is_some() {
            break;
        }
    }
    Some(ClientIdentity {
        cert_der: cert?,
        key_der: key?,
    })
}

/// One SafeContents: SEQUENCE OF SafeBag — the first certBag's X.509 DER
/// and the first key bag's PrivateKeyInfo (shrouded bags decrypt first).
fn bags(der: &[u8], password: &str, cert: &mut Option<Vec<u8>>, key: &mut Option<Vec<u8>>) {
    let Some((sc, _)) = expect(der, 0x30) else {
        return;
    };
    for bag in Tlvs(sc.inner) {
        let Some((bid, r2)) = expect(bag.inner, 0x06) else {
            continue;
        };
        let Some((val, _)) = expect(r2, 0xA0) else {
            continue;
        };
        match bid.inner {
            OID_CERT_BAG if cert.is_none() => {
                // CertBag ::= SEQ { certId OID, certValue [0] OCTET STRING }
                let Some((cbag, _)) = expect(val.inner, 0x30) else {
                    continue;
                };
                let Some((cid, r3)) = expect(cbag.inner, 0x06) else {
                    continue;
                };
                if cid.inner != OID_X509 {
                    continue;
                }
                let Some((v0, _)) = expect(r3, 0xA0) else {
                    continue;
                };
                let Some((os, _)) = expect(v0.inner, 0x04) else {
                    continue;
                };
                *cert = Some(os.inner.to_vec());
            }
            OID_KEY_BAG if key.is_none() => {
                if let Some((pkcs8, _)) = expect(val.inner, 0x30) {
                    *key = Some(pkcs8.outer.to_vec());
                }
            }
            OID_SHROUDED_KEY if key.is_none() => {
                let Some((epki, _)) = expect(val.inner, 0x30) else {
                    continue;
                };
                let Some((alg_id, r4)) = expect(epki.inner, 0x30) else {
                    continue;
                };
                let Some((alg_oid, r5)) = expect(alg_id.inner, 0x06) else {
                    continue;
                };
                let Some((enc, _)) = expect(r4, 0x04) else {
                    continue;
                };
                if let Some(pt) = pbe_decrypt(alg_oid.inner, r5, password, enc.inner) {
                    *key = Some(pt);
                }
            }
            _ => {}
        }
    }
}

fn hmac(alg: &[u8], key: &[u8], data: &[u8]) -> Option<Vec<u8>> {
    use hmac::{Hmac, KeyInit, Mac};
    macro_rules! go {
        ($t:ty) => {{
            let mut m = <Hmac<$t> as KeyInit>::new_from_slice(key).ok()?;
            sha2::digest::Update::update(&mut m, data);
            m.finalize().into_bytes().to_vec()
        }};
    }
    Some(match alg {
        OID_SHA1 => go!(sha1::Sha1),
        OID_SHA224 => go!(sha2::Sha224),
        OID_SHA256 => go!(sha2::Sha256),
        OID_SHA384 => go!(sha2::Sha384),
        OID_SHA512 => go!(sha2::Sha512),
        _ => return None,
    })
}

fn constant_eq(a: &[u8], b: &[u8]) -> bool {
    a.len() == b.len() && a.iter().zip(b).fold(0u8, |x, (u, v)| x | (u ^ v)) == 0
}

#[cfg(test)]
mod tests {
    use super::*;

    /// openssl 3.5.6 fixtures: `pfx_pbes2_aes256` is the modern export
    /// (PBES2 + PBKDF2-SHA256 → AES-256-CBC, macData present);
    /// `pfx_legacy_rc2` is `-legacy` (pbeWithSHAAnd40BitRC2CBC cert bag,
    /// pbeWithSHAAnd3KeyTripleDESCBC shrouded key, HMAC-SHA1 macData).
    const B64_AES: &str = include_str!("testdata/pfx_pbes2_aes256.b64");
    const B64_RC2: &str = include_str!("testdata/pfx_legacy_rc2.b64");
    const LEAF: &[u8] = include_bytes!("testdata/pfx_leaf.der");
    const KEY: &[u8] = include_bytes!("testdata/pfx_key.der");

    fn unpack(b64: &str) -> Vec<u8> {
        let clean: String = b64
            .chars()
            .filter(|c| c.is_ascii_alphanumeric() || *c == '+' || *c == '/' || *c == '=')
            .collect();
        crate::ssr::base64_decode(&clean).unwrap()
    }

    #[test]
    fn pbes2_aes256_yields_leaf_and_key() {
        let id = parse_pfx(&unpack(B64_AES), "secret").expect("PBES2 PFX parses");
        assert_eq!(id.cert_der, LEAF);
        assert_eq!(id.key_der, KEY);
    }

    #[test]
    fn legacy_rc2_bag_yields_same_identity() {
        let id = parse_pfx(&unpack(B64_RC2), "secret2").expect("legacy PFX parses");
        assert_eq!(id.cert_der, LEAF);
        assert_eq!(id.key_der, KEY);
    }

    #[test]
    fn wrong_password_fails_both_formats() {
        assert!(parse_pfx(&unpack(B64_AES), "wrong").is_none());
        assert!(parse_pfx(&unpack(B64_RC2), "wrong").is_none());
    }

    #[test]
    fn garbage_and_truncated_fail() {
        assert!(parse_pfx(b"not der", "x").is_none());
        let mut pfx = unpack(B64_AES);
        pfx.truncate(40);
        assert!(parse_pfx(&pfx, "secret").is_none());
    }

    #[test]
    fn macdata_tamper_fails() {
        // Flip a byte inside the MAC digest (last ~40 bytes hold macData).
        let mut pfx = unpack(B64_AES);
        let n = pfx.len();
        pfx[n - 45] ^= 0x01;
        assert!(parse_pfx(&pfx, "secret").is_none());
    }
}
