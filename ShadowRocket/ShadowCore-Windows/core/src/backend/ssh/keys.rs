//! Host keys, signature verification, and private-key loading.
//!
//! Wire shapes per RFC 4253/5656/8709/8332:
//!
//! - host-key blob `ssh-rsa`: `string "ssh-rsa" ‖ mpint e ‖ mpint n`
//! - `ecdsa-sha2-nistpX`: `string algo ‖ string "nistpX" ‖ string point`
//! - `ssh-ed25519`: `string algo ‖ string key32`
//! - signature: `string sig-alg ‖ string sig`, where `sig` is raw bytes for
//!   RSA/Ed25519 and `mpint r ‖ mpint s` for ECDSA.
//!
//! The hpkp pin check follows the binary's callback: a configured value whose
//! base64 decodes to exactly 32 bytes is compared against the session's
//! host-key fingerprint — SHA-256 of the wire blob. Shorter/invalid config
//! strings are ignored (the `< 33` gate means non-base64 or wrong-size values
//! simply don't pin).

use std::io;

use num_bigint::BigUint;
use sha2::Digest;

use super::wire::{bad, R, W};

// ---------------------------------------------------------------------------
// Host keys + signatures
// ---------------------------------------------------------------------------

pub(crate) enum HostKey {
    Rsa { e: BigUint, n: BigUint },
    Ecdsa { curve: &'static super::ec::Curve, q: super::ec::Point },
    Ed25519 { key: [u8; 32] },
}

/// Parse the server's host-key blob (the `K_S` string).
pub(crate) fn parse_hostkey_blob(blob: &[u8]) -> io::Result<(String, HostKey)> {
    let mut r = R::new(blob);
    let alg = r
        .str()
        .and_then(|s| String::from_utf8(s.to_vec()).ok())
        .ok_or_else(|| bad("hostkey alg"))?;
    let key = match alg.as_str() {
        "ssh-rsa" | "rsa-sha2-256" | "rsa-sha2-512" => {
            let e = r.mpint().ok_or_else(|| bad("rsa e"))?;
            let n = r.mpint().ok_or_else(|| bad("rsa n"))?;
            HostKey::Rsa { e, n }
        }
        "ecdsa-sha2-nistp256" | "ecdsa-sha2-nistp384" | "ecdsa-sha2-nistp521" => {
            let curve_name = r.str().ok_or_else(|| bad("ecdsa curve"))?;
            let curve_name = std::str::from_utf8(curve_name).map_err(|_| bad("curve utf8"))?;
            let c = super::ec::by_name(curve_name).ok_or_else(|| bad("bad curve"))?;
            let pt = r.str().ok_or_else(|| bad("ecdsa point"))?;
            let q = super::ec::decode_point(c, pt).ok_or_else(|| bad("bad point"))?;
            HostKey::Ecdsa { curve: c, q }
        }
        "ssh-ed25519" => {
            let k = r.str().ok_or_else(|| bad("ed25519 key"))?;
            if k.len() != 32 {
                return Err(bad("ed25519 key len"));
            }
            HostKey::Ed25519 {
                key: k.try_into().unwrap(),
            }
        }
        _ => return Err(bad("unsupported hostkey alg")),
    };
    Ok((alg, key))
}

/// SHA-256 fingerprint of the wire host-key blob — the quantity `hpkp`
/// compares against.
pub(crate) fn hostkey_fingerprint(blob: &[u8]) -> [u8; 32] {
    sha2::Sha256::digest(blob).into()
}

/// The binary's gate: only pins when the configured string is ≥33 chars,
/// base64-decodes, and yields exactly 32 bytes.
pub(crate) fn check_hpkp(configured: &str, fingerprint: &[u8; 32]) -> bool {
    if configured.len() < 33 {
        return true;
    }
    let dec = match base64_decode(configured.trim()) {
        Some(d) => d,
        None => return true,
    };
    if dec.len() != 32 {
        return true;
    }
    dec == fingerprint
}

// --- DER prefixes for RSA PKCS#1 v1.5 --------------------------------------

const DER_SHA1: &[u8] = &[
    0x30, 0x21, 0x30, 0x09, 0x06, 0x05, 0x2b, 0x0e, 0x03, 0x02, 0x1a, 0x05, 0x00, 0x04, 0x14,
];
const DER_SHA256: &[u8] = &[
    0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01,
    0x05, 0x00, 0x04, 0x20,
];
const DER_SHA512: &[u8] = &[
    0x30, 0x51, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x03,
    0x05, 0x00, 0x04, 0x40,
];

pub(crate) fn rsa_emsa(hash_name: &str, digest: &[u8], em_len: usize) -> Option<Vec<u8>> {
    let prefix = match hash_name {
        "sha1" => DER_SHA1,
        "sha256" => DER_SHA256,
        "sha512" => DER_SHA512,
        _ => return None,
    };
    let t_len = prefix.len() + digest.len();
    if em_len < t_len + 11 {
        return None;
    }
    let mut em = vec![0x00, 0x01];
    em.resize(em.len() + em_len - t_len - 3, 0xff);
    em.push(0x00);
    em.extend_from_slice(prefix);
    em.extend_from_slice(digest);
    Some(em)
}

pub(crate) fn rsa_crypt(e: &BigUint, n: &BigUint, block: &[u8]) -> Vec<u8> {
    let m = BigUint::from_bytes_be(block);
    let c = m.modpow(e, n);
    let em_len = ((n.bits() + 7) / 8) as usize;
    let mut out = vec![0u8; em_len];
    let b = c.to_bytes_be();
    let off = out.len() - b.len();
    out[off..].copy_from_slice(&b);
    out
}

/// Verify `sig_blob` over `data` (the exchange hash) with `hostkey`.
pub(crate) fn verify_signature(
    alg_hint: &str,
    hostkey: &HostKey,
    data: &[u8],
    sig_blob: &[u8],
) -> bool {
    let mut r = R::new(sig_blob);
    let sig_alg = match r.str() {
        Some(s) => String::from_utf8_lossy(s).to_string(),
        None => return false,
    };
    let sig = match r.str() {
        Some(s) => s,
        None => return false,
    };
    let _ = alg_hint;
    match (hostkey, sig_alg.as_str()) {
        (HostKey::Ed25519 { key }, "ssh-ed25519") => {
            if sig.len() != 64 {
                return false;
            }
            ring::signature::UnparsedPublicKey::new(&ring::signature::ED25519, &key[..])
                .verify(data, sig)
                .is_ok()
        }
        (HostKey::Rsa { e, n }, a @ ("ssh-rsa" | "rsa-sha2-256" | "rsa-sha2-512")) => {
            let (hash_name, digest) = match a {
                "ssh-rsa" => ("sha1", sha1::Sha1::digest(data).to_vec()),
                "rsa-sha2-256" => ("sha256", sha2::Sha256::digest(data).to_vec()),
                _ => ("sha512", sha2::Sha512::digest(data).to_vec()),
            };
            let em_len = ((n.bits() + 7) / 8) as usize;
            let want = match rsa_emsa(hash_name, &digest, em_len) {
                Some(e) => e,
                None => return false,
            };
            let got = rsa_crypt(e, n, sig);
            got == want
        }
        (
            HostKey::Ecdsa { curve, q },
            a @ ("ecdsa-sha2-nistp256" | "ecdsa-sha2-nistp384" | "ecdsa-sha2-nistp521"),
        ) => {
            let expect = format!("ecdsa-sha2-{}", curve.name);
            if a != expect {
                return false;
            }
            let mut sr = R::new(sig);
            let (r_, s_) = match (sr.mpint(), sr.mpint()) {
                (Some(r), Some(s)) => (r, s),
                _ => return false,
            };
            let digest: Vec<u8> = match curve.name {
                "nistp256" => sha2::Sha256::digest(data).to_vec(),
                "nistp384" => sha2::Sha384::digest(data).to_vec(),
                _ => sha2::Sha512::digest(data).to_vec(),
            };
            super::ec::ecdsa_verify(curve, q, &digest, &r_, &s_)
        }
        _ => false,
    }
}

// ---------------------------------------------------------------------------
// Private keys
// ---------------------------------------------------------------------------

pub(crate) enum PrivKey {
    Ed25519 { seed: [u8; 32], pub_: [u8; 32] },
    Ecdsa {
        curve: &'static super::ec::Curve,
        d: BigUint,
        q: super::ec::Point,
    },
    Rsa { n: BigUint, e: BigUint, d: BigUint },
}

impl PrivKey {
    /// The public-key blob sent in SSH_MSG_USERAUTH_REQUEST.
    pub fn blob(&self) -> Vec<u8> {
        let mut w = W::new();
        match self {
            PrivKey::Ed25519 { pub_, .. } => {
                w.str(b"ssh-ed25519").str(&pub_[..]);
            }
            PrivKey::Ecdsa { curve, q, .. } => {
                w.str(curve.algo.as_bytes())
                    .str(curve.name.as_bytes())
                    .str(&super::ec::encode_point(curve, q));
            }
            PrivKey::Rsa { n, e, .. } => {
                w.str(b"ssh-rsa").mpint(e).mpint(n);
            }
        }
        w.0
    }

    /// Preferred signature algorithm for the `publickey` request.
    pub fn sig_alg(&self) -> &'static str {
        match self {
            PrivKey::Ed25519 { .. } => "ssh-ed25519",
            PrivKey::Ecdsa { curve, .. } => curve.algo,
            PrivKey::Rsa { .. } => "rsa-sha2-512",
        }
    }

    /// The blob name — for RSA the wire name is `ssh-rsa` even when signing
    /// with rsa-sha2-*.
    pub fn blob_alg(&self) -> &'static str {
        match self {
            PrivKey::Rsa { .. } => "ssh-rsa",
            _ => self.sig_alg(),
        }
    }

    /// Sign `data` (the userauth signed string).
    pub fn sign(&self, data: &[u8]) -> io::Result<Vec<u8>> {
        match self {
            PrivKey::Ed25519 { seed, .. } => {
                let kp = ring::signature::Ed25519KeyPair::from_seed_unchecked(seed)
                    .map_err(|_| bad("ed25519 key"))?;
                let raw = kp.sign(data);
                let mut w = W::new();
                w.str(b"ssh-ed25519").str(raw.as_ref());
                Ok(w.0)
            }
            PrivKey::Ecdsa { curve, d, .. } => {
                let digest: Vec<u8> = match curve.name {
                    "nistp256" => sha2::Sha256::digest(data).to_vec(),
                    "nistp384" => sha2::Sha384::digest(data).to_vec(),
                    _ => sha2::Sha512::digest(data).to_vec(),
                };
                let (r, s) = super::ec::ecdsa_sign(curve, d, &digest)
                    .ok_or_else(|| bad("ecdsa sign"))?;
                let mut inner = W::new();
                inner.mpint(&r).mpint(&s);
                let mut sig = W::new();
                sig.str(curve.algo.as_bytes()).str(&inner.0);
                Ok(sig.0)
            }
            PrivKey::Rsa { n, d, .. } => {
                let digest = sha2::Sha512::digest(data);
                let em_len = ((n.bits() + 7) / 8) as usize;
                let em = rsa_emsa("sha512", &digest, em_len).ok_or_else(|| bad("rsa pad"))?;
                let sig = rsa_crypt(d, n, &em);
                let mut w = W::new();
                w.str(b"rsa-sha2-512").str(&sig);
                Ok(w.0)
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Key loading — OpenSSH "openssh-key-v1" + classic PEM
// ---------------------------------------------------------------------------

fn base64_decode(s: &str) -> Option<Vec<u8>> {
    // Compact decoder — whitespace-tolerant, no padding requirement.
    let mut out = Vec::new();
    let mut acc = 0u32;
    let mut nbits = 0u32;
    for c in s.chars() {
        let v = match c {
            'A'..='Z' => c as u32 - 'A' as u32,
            'a'..='z' => c as u32 - 'a' as u32 + 26,
            '0'..='9' => c as u32 - '0' as u32 + 52,
            '+' | '-' => 62,
            '/' | '_' => 63,
            '=' => break,
            _ => continue,
        };
        acc = (acc << 6) | v;
        nbits += 6;
        if nbits >= 8 {
            nbits -= 8;
            out.push((acc >> nbits) as u8);
        }
    }
    Some(out)
}

fn pem_blocks(text: &str) -> Vec<(String, Vec<u8>)> {
    let mut out = Vec::new();
    let mut name: Option<String> = None;
    let mut body = String::new();
    for line in text.lines() {
        let line = line.trim();
        if let Some(n) = line.strip_prefix("-----BEGIN ") {
            name = n.strip_suffix("-----").map(|s| s.to_string());
            body.clear();
        } else if line.starts_with("-----END ") {
            if let Some(n) = name.take() {
                if let Some(b) = base64_decode(&body) {
                    out.push((n, b));
                }
            }
            body.clear();
        } else if name.is_some() && !line.contains(':') {
            body.push_str(line);
        }
    }
    out
}

/// Parse identity material — `Server.path` contents or a file read earlier.
/// Returns (password, key) split for the two-item identity format: if the
/// data isn't a key at all it is treated as a password blob by the caller.
pub(crate) fn parse_private_key(data: &[u8], passphrase: &[u8]) -> io::Result<PrivKey> {
    let text = String::from_utf8_lossy(data);
    for (name, der) in pem_blocks(&text) {
        match name.as_str() {
            "OPENSSH PRIVATE KEY" => return parse_openssh(&der, passphrase),
            "RSA PRIVATE KEY" => {
                if let Some(k) = parse_rsa_pkcs1(&der) {
                    return Ok(k);
                }
            }
            "EC PRIVATE KEY" => {
                if let Some(k) = parse_ec_sec1(&der) {
                    return Ok(k);
                }
            }
            "PRIVATE KEY" => {
                if let Some(k) = parse_pkcs8(&der) {
                    return Ok(k);
                }
            }
            _ => {}
        }
    }
    Err(bad("no private key found"))
}

/// Raw DER private key (MASQUE's base64-decoded key — sniff the
/// container: PKCS8 wraps an AlgorithmIdentifier SEQ, SEC1 follows the
/// version INTEGER with an OCTET STRING, PKCS1 with the modulus INTEGER.
pub(crate) fn parse_private_key_der(der: &[u8]) -> Option<PrivKey> {
    parse_pkcs8(der)
        .or_else(|| parse_ec_sec1(der))
        .or_else(|| parse_rsa_pkcs1(der))
}

/// openssh-key-v1 container.
fn parse_openssh(blob: &[u8], passphrase: &[u8]) -> io::Result<PrivKey> {
    if blob.len() < 15 || &blob[..15] != b"openssh-key-v1\0" {
        return Err(bad("not openssh-key-v1"));
    }
    let mut r = R::new(&blob[15..]);
    let cipher = r.str_utf8().ok_or_else(|| bad("kex cipher"))?;
    let kdf = r.str_utf8().ok_or_else(|| bad("kdf"))?;
    let kdfopts = r.str().ok_or_else(|| bad("kdf opts"))?.to_vec();
    let nkeys = r.u32().ok_or_else(|| bad("nkeys"))?;
    if nkeys != 1 {
        return Err(bad("multi-key file"));
    }
    r.str().ok_or_else(|| bad("pubkey"))?; // public blob, ignored
    let mut priv_section = r
        .str()
        .ok_or_else(|| bad("priv section"))?
        .to_vec();

    if cipher != "none" {
        if kdf != "bcrypt" {
            return Err(bad("unsupported kdf"));
        }
        let mut kr = R::new(&kdfopts);
        let salt = kr.str().ok_or_else(|| bad("kdf salt"))?.to_vec();
        let rounds = kr.u32().ok_or_else(|| bad("kdf rounds"))?;
        let (klen, ivlen) = match cipher.as_str() {
            "aes256-ctr" | "aes256-cbc" => (32, 16),
            "aes128-ctr" | "aes128-cbc" => (16, 16),
            "aes192-ctr" | "aes192-cbc" => (24, 16),
            _ => return Err(bad("unsupported key cipher")),
        };
        let mut keyiv = vec![0u8; klen + ivlen];
        bcrypt_pbkdf::bcrypt_pbkdf(passphrase, &salt, rounds, &mut keyiv)
            .map_err(|_| bad("bcrypt"))?;
        let (key, iv) = keyiv.split_at(klen);
        let mut buf = priv_section.clone();
        match cipher.as_str() {
            "aes256-ctr" | "aes192-ctr" | "aes128-ctr" => {
                let mut c = ctr04(key, iv)?;
                c(&mut buf);
            }
            _ => {
                let mut c = cbc_dec(key, iv)?;
                c(&mut buf);
            }
        }
        priv_section = buf;
    }

    let mut r = R::new(&priv_section);
    let c1 = r.u32().ok_or_else(|| bad("checkint"))?;
    let c2 = r.u32().ok_or_else(|| bad("checkint"))?;
    if c1 != c2 {
        return Err(bad("bad passphrase"));
    }
    let keytype = r.str_utf8().ok_or_else(|| bad("keytype"))?;
    match keytype.as_str() {
        "ssh-ed25519" => {
            let pub_ = r.str().ok_or_else(|| bad("ed25519 pub"))?;
            let priv_ = r.str().ok_or_else(|| bad("ed25519 priv"))?;
            if pub_.len() != 32 || priv_.len() != 64 {
                return Err(bad("ed25519 len"));
            }
            let mut seed = [0u8; 32];
            seed.copy_from_slice(&priv_[..32]);
            let mut p = [0u8; 32];
            p.copy_from_slice(pub_);
            Ok(PrivKey::Ed25519 { seed, pub_: p })
        }
        "ecdsa-sha2-nistp256" | "ecdsa-sha2-nistp384" | "ecdsa-sha2-nistp521" => {
            let curve_name = r.str_utf8().ok_or_else(|| bad("curve"))?;
            let c = super::ec::by_name(&curve_name).ok_or_else(|| bad("curve"))?;
            let pt = r.str().ok_or_else(|| bad("point"))?;
            let d = r.mpint().ok_or_else(|| bad("d"))?;
            let q = super::ec::decode_point(c, pt).ok_or_else(|| bad("point"))?;
            Ok(PrivKey::Ecdsa { curve: c, d, q })
        }
        "ssh-rsa" => {
            let n = r.mpint().ok_or_else(|| bad("n"))?;
            let e = r.mpint().ok_or_else(|| bad("e"))?;
            let d = r.mpint().ok_or_else(|| bad("d"))?;
            Ok(PrivKey::Rsa { n, e, d })
        }
        _ => Err(bad("unsupported keytype")),
    }
}

// --- minimal DER walker ------------------------------------------------------

struct Der<'a> {
    b: &'a [u8],
    i: usize,
}

impl<'a> Der<'a> {
    fn new(b: &'a [u8]) -> Self {
        Der { b, i: 0 }
    }
    fn tlv(&mut self) -> Option<(u8, &'a [u8])> {
        if self.i + 2 > self.b.len() {
            return None;
        }
        let tag = self.b[self.i];
        self.i += 1;
        let mut len = self.b[self.i] as usize;
        self.i += 1;
        if len & 0x80 != 0 {
            let n = len & 0x7f;
            if self.i + n > self.b.len() || n > 4 {
                return None;
            }
            len = 0;
            for _ in 0..n {
                len = (len << 8) | self.b[self.i] as usize;
                self.i += 1;
            }
        }
        if self.i + len > self.b.len() {
            return None;
        }
        let v = &self.b[self.i..self.i + len];
        self.i += len;
        Some((tag, v))
    }
}

fn der_int(v: &[u8]) -> BigUint {
    BigUint::from_bytes_be(v)
}

fn parse_rsa_pkcs1(der: &[u8]) -> Option<PrivKey> {
    let (t, seq) = Der::new(der).tlv()?;
    if t != 0x30 {
        return None;
    }
    let mut r = Der::new(seq);
    r.tlv()?; // version
    let n = der_int(r.tlv()?.1);
    let e = der_int(r.tlv()?.1);
    let d = der_int(r.tlv()?.1);
    Some(PrivKey::Rsa { n, e, d })
}

fn parse_ec_sec1(der: &[u8]) -> Option<PrivKey> {
    let (t, seq) = Der::new(der).tlv()?;
    if t != 0x30 {
        return None;
    }
    let mut r = Der::new(seq);
    r.tlv()?; // version
    let (t2, d) = r.tlv()?;
    if t2 != 0x04 {
        return None;
    }
    // [0] parameters OID, [1] public key BIT STRING
    let mut curve: Option<&'static super::ec::Curve> = None;
    let mut q: Option<super::ec::Point> = None;
    while let Some((tag, v)) = r.tlv() {
        if tag == 0xa0 {
            let mut inner = Der::new(v);
            if let Some((0x06, oid)) = inner.tlv() {
                curve = oid_curve(oid);
            }
        } else if tag == 0xa1 {
            let mut inner = Der::new(v);
            if let Some((0x03, bits)) = inner.tlv() {
                if !bits.is_empty() && bits[0] == 0 {
                    if let Some(c) = curve {
                        q = super::ec::decode_point(c, &bits[1..]);
                    }
                }
            }
        }
    }
    let c = curve?;
    let q = q?;
    Some(PrivKey::Ecdsa {
        curve: c,
        d: BigUint::from_bytes_be(d),
        q,
    })
}

fn oid_curve(oid: &[u8]) -> Option<&'static super::ec::Curve> {
    // P-256: 1.2.840.10045.3.1.7, P-384: 1.3.132.0.34, P-521: 1.3.132.0.35
    match oid {
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07] => Some(super::ec::p256c()),
        [0x2b, 0x81, 0x04, 0x00, 0x22] => Some(super::ec::p384c()),
        [0x2b, 0x81, 0x04, 0x00, 0x23] => Some(super::ec::p521c()),
        _ => None,
    }
}

fn parse_pkcs8(der: &[u8]) -> Option<PrivKey> {
    let (t, seq) = Der::new(der).tlv()?;
    if t != 0x30 {
        return None;
    }
    let mut r = Der::new(seq);
    r.tlv()?; // version
    let (_, algseq) = r.tlv()?;
    let mut ar = Der::new(algseq);
    let (_, oid) = ar.tlv()?;
    // Algorithm OID decides the inner structure.
    let (_, key) = r.tlv()?;
    let key = if !key.is_empty() && key[0] == 0 {
        &key[1..]
    } else {
        key
    };
    match oid {
        // rsaEncryption 1.2.840.113549.1.1.1
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01] => parse_rsa_pkcs1(key),
        // id-ecPublicKey 1.2.840.10045.2.1 — inner is SEC1
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01] => parse_ec_sec1(key),
        // Ed25519 1.3.101.112 — inner is OCTET STRING wrapping the 32B seed
        [0x2b, 0x65, 0x70] => {
            let (_, seed) = Der::new(key).tlv()?;
            if seed.len() != 32 {
                return None;
            }
            let mut s = [0u8; 32];
            s.copy_from_slice(seed);
            let kp = ring::signature::Ed25519KeyPair::from_seed_unchecked(&s).ok()?;
            use ring::signature::KeyPair as _;
            let mut p = [0u8; 32];
            p.copy_from_slice(kp.public_key().as_ref());
            Some(PrivKey::Ed25519 { seed: s, pub_: p })
        }
        _ => None,
    }
}

// --- tiny cipher helpers for encrypted key files ----------------------------

/// CTR over AES (cipher-0.4 path shared with the packet codec).
fn ctr04(key: &[u8], iv: &[u8]) -> io::Result<Box<dyn FnMut(&mut [u8]) + Send>> {
    let kind = match key.len() {
        16 => super::cipher::CipherKind::Aes128Ctr,
        24 => super::cipher::CipherKind::Aes192Ctr,
        _ => super::cipher::CipherKind::Aes256Ctr,
    };
    let mut dir = super::cipher::Dir::new(
        kind,
        super::cipher::MacKind::None,
        key,
        iv,
        &[],
        true,
    )?;
    Ok(Box::new(move |b: &mut [u8]| dir.apply_raw(b)))
}

fn cbc_dec(key: &[u8], iv: &[u8]) -> io::Result<Box<dyn FnMut(&mut [u8]) + Send>> {
    let kind = match key.len() {
        16 => super::cipher::CipherKind::Aes128Cbc,
        24 => super::cipher::CipherKind::Aes192Cbc,
        _ => super::cipher::CipherKind::Aes256Cbc,
    };
    let mut dir = super::cipher::Dir::new(
        kind,
        super::cipher::MacKind::None,
        key,
        iv,
        &[],
        false,
    )?;
    Ok(Box::new(move |b: &mut [u8]| dir.apply_raw(b)))
}
