//! Key exchange — `ssh_session_handshake`'s KEXINIT block and the three KEX
//! families the vendored stack implements (curve25519, ECDH, modp DH).
//!
//! The KEXINIT payload is byte-identical to the binary's 1237-byte buffer:
//! compression "none"/"none", empty language lists, first_kex_follows=0.
//! Negotiation is client-preference (`sub_100406240` membership scan of the
//! server list for each client name, in order).

use std::io;

use num_bigint::BigUint;
use num_traits::One;
use sha2::Digest;

use super::cipher::{CipherKind, Dir, MacKind};
use super::wire::{bad, R, W};

pub(crate) const BANNER: &[u8] = b"SSH-2.0-ssh_session_1.0\r\n";

pub(crate) const KEX_NAMES: &[&str] = &[
    "curve25519-sha256",
    "curve25519-sha256@libssh.org",
    "ecdh-sha2-nistp256",
    "ecdh-sha2-nistp384",
    "ecdh-sha2-nistp521",
    "diffie-hellman-group16-sha512",
    "diffie-hellman-group14-sha256",
    "diffie-hellman-group14-sha1",
    "kex-strict-c-v00@openssh.com",
];

pub(crate) const HOSTKEY_NAMES: &[&str] = &[
    "ssh-ed25519",
    "ecdsa-sha2-nistp256",
    "ecdsa-sha2-nistp384",
    "ecdsa-sha2-nistp521",
    "rsa-sha2-512",
    "rsa-sha2-256",
    "ssh-rsa",
];

/// The exact payload `ssh_session_handshake` builds (1237 bytes).
pub(crate) fn kexinit_payload() -> Vec<u8> {
    let mut w = W::new();
    w.u8(20);
    let mut cookie = [0u8; 16];
    let _ = getrandom::fill(&mut cookie);
    w.raw(&cookie);
    w.name_list(KEX_NAMES);
    w.name_list(HOSTKEY_NAMES);
    w.name_list(CipherKind::NAMES);
    w.name_list(CipherKind::NAMES);
    w.name_list(MacKind::NAMES);
    w.name_list(MacKind::NAMES);
    w.name_list(&["none"]);
    w.name_list(&["none"]);
    w.name_list(&[]);
    w.name_list(&[]);
    w.u8(0).u32(0);
    w.0
}

pub(crate) struct PeerKex {
    pub raw: Vec<u8>,
    pub kex: Vec<String>,
    pub hostkey: Vec<String>,
    pub enc_c2s: Vec<String>,
    pub enc_s2c: Vec<String>,
    pub mac_c2s: Vec<String>,
    pub mac_s2c: Vec<String>,
    pub strict_s: bool,
}

pub(crate) fn parse_kexinit(payload: &[u8]) -> io::Result<PeerKex> {
    let mut r = R::new(payload);
    if r.u8() != Some(20) {
        return Err(bad("not a KEXINIT"));
    }
    r.take(16).ok_or_else(|| bad("short kexinit"))?;
    let mut lists = Vec::with_capacity(10);
    for _ in 0..10 {
        let s = r.str().ok_or_else(|| bad("short kexinit list"))?;
        lists.push(
            std::str::from_utf8(s)
                .map_err(|_| bad("namelist utf8"))?
                .split(',')
                .map(|x| x.to_string())
                .filter(|x| !x.is_empty())
                .collect::<Vec<_>>(),
        );
    }
    Ok(PeerKex {
        raw: payload.to_vec(),
        kex: lists[0].clone(),
        hostkey: lists[1].clone(),
        enc_c2s: lists[2].clone(),
        enc_s2c: lists[3].clone(),
        mac_c2s: lists[4].clone(),
        mac_s2c: lists[5].clone(),
        strict_s: lists[0].iter().any(|n| n == "kex-strict-s-v00@openssh.com"),
    })
}

/// `sub_100406240`: first client name present in the server's list.
fn pick<'a>(client: &[&'a str], server: &[String]) -> Option<&'a str> {
    client
        .iter()
        .copied()
        .find(|c| server.iter().any(|s| s == c))
}

pub(crate) struct Algos {
    pub kex: &'static str,
    pub hostkey: String,
    pub c_out: CipherKind,
    pub c_in: CipherKind,
    pub m_out: MacKind,
    pub m_in: MacKind,
    pub strict: bool,
}

pub(crate) fn negotiate(p: &PeerKex) -> io::Result<Algos> {
    let kex = pick(KEX_NAMES, &p.kex)
        .filter(|k| !k.starts_with("kex-strict"))
        .ok_or_else(|| bad("no common kex"))?;
    // First name of OUR list present in the server's. The blob the server
    // actually sends carries its own algorithm name, which is what the
    // verifier keys off — this pick is just the capability intersection.
    let hostkey = pick(HOSTKEY_NAMES, &p.hostkey)
        .ok_or_else(|| bad("no common hostkey"))?
        .to_string();
    let c_out = pick(CipherKind::NAMES, &p.enc_c2s)
        .and_then(CipherKind::from_name)
        .ok_or_else(|| bad("no common c2s cipher"))?;
    let c_in = pick(CipherKind::NAMES, &p.enc_s2c)
        .and_then(CipherKind::from_name)
        .ok_or_else(|| bad("no common s2c cipher"))?;
    let m_out = pick(MacKind::NAMES, &p.mac_c2s)
        .and_then(MacKind::from_name)
        .ok_or_else(|| bad("no common c2s mac"))?;
    let m_in = pick(MacKind::NAMES, &p.mac_s2c)
        .and_then(MacKind::from_name)
        .ok_or_else(|| bad("no common s2c mac"))?;
    Ok(Algos {
        kex,
        hostkey,
        c_out,
        c_in,
        m_out,
        m_in,
        strict: p.strict_s,
    })
}

// ---------------------------------------------------------------------------
// Hash + key derivation (RFC 4253 §7.2 — `sub_1004069F0`)
// ---------------------------------------------------------------------------

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) enum HashId {
    Sha1,
    Sha256,
    Sha384,
    Sha512,
}

impl HashId {
    fn hash(self, data: &[u8]) -> Vec<u8> {
        match self {
            HashId::Sha1 => sha1::Sha1::digest(data).to_vec(),
            HashId::Sha256 => sha2::Sha256::digest(data).to_vec(),
            HashId::Sha384 => sha2::Sha384::digest(data).to_vec(),
            HashId::Sha512 => sha2::Sha512::digest(data).to_vec(),
        }
    }
}

/// K = mpint-encoded shared secret; H = exchange hash; letter = 'A'..'F';
/// session_id = the first H. Output extends by rehashing K‖H‖so-far.
pub(crate) fn derive_key(
    k: &BigUint,
    h: &[u8],
    letter: u8,
    session_id: &[u8],
    hash: HashId,
    len: usize,
) -> Vec<u8> {
    let mut out = Vec::new();
    let mut base = W::new();
    base.mpint(k).raw(h);
    let mut w = base.0.clone();
    w.push(letter);
    w.extend_from_slice(session_id);
    out.extend_from_slice(&hash.hash(&w));
    while out.len() < len {
        let mut w = base.0.clone();
        w.extend_from_slice(&out);
        out.extend_from_slice(&hash.hash(&w));
    }
    out.truncate(len);
    out
}

/// Derive all six quantities and build both directions.
pub(crate) fn install_keys(
    k: &BigUint,
    h: &[u8],
    session_id: &[u8],
    algos: &Algos,
    out_seq: u32,
    in_seq: u32,
) -> io::Result<(Dir, Dir)> {
    let dk = |letter: u8, len: usize| derive_key(k, h, letter, session_id, algos.hash_id(), len);
    let iv_c = dk(b'A', algos.c_out.iv_len());
    let iv_s = dk(b'B', algos.c_in.iv_len());
    let k_c = dk(b'C', algos.c_out.key_len());
    let k_s = dk(b'D', algos.c_in.key_len());
    let m_c = dk(b'E', algos.m_out.key_len());
    let m_s = dk(b'F', algos.m_in.key_len());
    let mut out = Dir::new(algos.c_out, algos.m_out, &k_c, &iv_c, &m_c, true)?;
    let mut in_ = Dir::new(algos.c_in, algos.m_in, &k_s, &iv_s, &m_s, false)?;
    if algos.strict {
        out.seq = 0;
        in_.seq = 0;
    } else {
        out.seq = out_seq;
        in_.seq = in_seq;
    }
    Ok((out, in_))
}

impl Algos {
    pub(crate) fn hash_id(&self) -> HashId {
        match self.kex {
            "diffie-hellman-group14-sha1" => HashId::Sha1,
            "diffie-hellman-group16-sha512" | "ecdh-sha2-nistp521" => HashId::Sha512,
            "ecdh-sha2-nistp384" => HashId::Sha384,
            _ => HashId::Sha256,
        }
    }
}

// ---------------------------------------------------------------------------
// KEX engines — produce e, consume f, yield K
// ---------------------------------------------------------------------------

pub(crate) enum Kex {
    X25519 {
        priv_: ring::agreement::EphemeralPrivateKey,
        pub_: [u8; 32],
    },
    EcdhP256 {
        priv_: ring::agreement::EphemeralPrivateKey,
        pub_: Vec<u8>,
    },
    EcdhP384 {
        priv_: ring::agreement::EphemeralPrivateKey,
        pub_: Vec<u8>,
    },
    EcdhP521 {
        priv_: BigUint,
        pub_: Vec<u8>,
    },
    Dh {
        p: BigUint,
        g: BigUint,
        x: BigUint,
        e: BigUint,
    },
}

/// RFC 4253 mpint read of an SSH string's contents as a positive integer.
fn random_scalar(bits: usize) -> BigUint {
    let mut b = vec![0u8; bits / 8];
    let _ = getrandom::fill(&mut b);
    BigUint::from_bytes_be(&b)
}

pub(crate) fn kex_new(name: &str) -> io::Result<(Kex, Vec<u8>)> {
    match name {
        "curve25519-sha256" | "curve25519-sha256@libssh.org" => {
            let rng = ring::rand::SystemRandom::new();
            let priv_ =
                ring::agreement::EphemeralPrivateKey::generate(&ring::agreement::X25519, &rng)
                    .map_err(|_| bad("x25519 keygen"))?;
            let pub_ = priv_.compute_public_key().map_err(|_| bad("x25519 pub"))?;
            let mut e = [0u8; 32];
            e.copy_from_slice(pub_.as_ref());
            Ok((Kex::X25519 { priv_, pub_: e }, e.to_vec()))
        }
        "ecdh-sha2-nistp256" | "ecdh-sha2-nistp384" => {
            let (alg, p521) = if name.ends_with("p256") {
                (&ring::agreement::ECDH_P256, false)
            } else {
                (&ring::agreement::ECDH_P384, false)
            };
            let _ = p521;
            let rng = ring::rand::SystemRandom::new();
            let priv_ = ring::agreement::EphemeralPrivateKey::generate(alg, &rng)
                .map_err(|_| bad("ecdh keygen"))?;
            let pub_ = priv_.compute_public_key().map_err(|_| bad("ecdh pub"))?;
            let e = pub_.as_ref().to_vec();
            let kx = if name.ends_with("p256") {
                Kex::EcdhP256 {
                    priv_,
                    pub_: e.clone(),
                }
            } else {
                Kex::EcdhP384 {
                    priv_,
                    pub_: e.clone(),
                }
            };
            Ok((kx, e))
        }
        "ecdh-sha2-nistp521" => {
            let c = super::ec::p521c();
            let d = random_scalar(528) % &c.n;
            let q = super::ec::scalar_mul(c, &d, &c.g()).ok_or_else(|| bad("p521 pubkey"))?;
            let e = super::ec::encode_point(c, &q);
            Ok((
                Kex::EcdhP521 {
                    priv_: d,
                    pub_: e.clone(),
                },
                e,
            ))
        }
        "diffie-hellman-group16-sha512"
        | "diffie-hellman-group14-sha256"
        | "diffie-hellman-group14-sha1" => {
            let (p, g) = if name.contains("group16") {
                (group16(), BigUint::from(2u32))
            } else {
                (group14(), BigUint::from(2u32))
            };
            let x = random_scalar(256);
            let e = g.modpow(&x, &p);
            Ok((
                Kex::Dh {
                    p,
                    g,
                    x,
                    e: e.clone(),
                },
                e.to_bytes_be(),
            ))
        }
        _ => Err(bad("unsupported kex")),
    }
}

/// Consume the server's reply value `f` (point bytes or mpint contents) → K.
pub(crate) fn kex_finish(kx: Kex, f: &[u8]) -> io::Result<BigUint> {
    match kx {
        Kex::X25519 { priv_, .. } => {
            if f.len() != 32 {
                return Err(bad("x25519 reply len"));
            }
            let peer =
                ring::agreement::UnparsedPublicKey::new(&ring::agreement::X25519, f.to_vec());
            let secret: Vec<u8> = ring::agreement::agree_ephemeral(priv_, &peer, |k| k.to_vec())
                .map_err(|_| bad("x25519 agree"))?;
            Ok(BigUint::from_bytes_be(&secret))
        }
        Kex::EcdhP256 { priv_, .. } | Kex::EcdhP384 { priv_, .. } => {
            let is256 = f.len() == 65;
            let alg = if is256 {
                &ring::agreement::ECDH_P256
            } else {
                &ring::agreement::ECDH_P384
            };
            let peer = ring::agreement::UnparsedPublicKey::new(alg, f.to_vec());
            let secret: Vec<u8> = ring::agreement::agree_ephemeral(priv_, &peer, |k| k.to_vec())
                .map_err(|_| bad("ecdh agree"))?;
            Ok(BigUint::from_bytes_be(&secret))
        }
        Kex::EcdhP521 { priv_, .. } => {
            let c = super::ec::p521c();
            let q = super::ec::decode_point(c, f).ok_or_else(|| bad("p521 peer point"))?;
            let s = super::ec::scalar_mul(c, &priv_, &q).ok_or_else(|| bad("p521 mul"))?;
            if s.inf {
                return Err(bad("p521 infinity"));
            }
            Ok(s.x)
        }
        Kex::Dh { p, g: _, x, .. } => {
            let f = BigUint::from_bytes_be(f);
            if f <= BigUint::one() || f >= &p - BigUint::one() {
                return Err(bad("dh peer value out of range"));
            }
            Ok(f.modpow(&x, &p))
        }
    }
}

/// The `e` value this kex puts in SSH_MSG_KEXDH_INIT / KEX_ECDH_INIT (msg 30).
/// DH writes an mpint; ECDH/X25519 write a string — same bytes since both are
/// length-prefixed.
pub(crate) fn kex_e_field(w: &mut W, e: &[u8], is_dh: bool) {
    if is_dh {
        w.mpint(&BigUint::from_bytes_be(e));
    } else {
        w.str(e);
    }
}

// ---------------------------------------------------------------------------
// MODP groups
// ---------------------------------------------------------------------------

fn group14() -> BigUint {
    BigUint::from_bytes_be(&hex("FFFFFFFFFFFFFFFFC90FDAA22168C234C4C6628B80DC1CD1\
         29024E088A67CC74020BBEA63B139B22514A08798E3404DD\
         EF9519B3CD3A431B302B0A6DF25F14374FE1356D6D51C2\
         45E485B576625E7EC6F44C42E9A637ED6B0BFF5CB6F406\
         B7EDEE386BFB5A899FA5AE9F24117C4B1FE649286651EC\
         E45B3DC2007CB8A163BF0598DA48361C55D39A69163FA8\
         FD24CF5F83655D23DCA3AD961C62F356208552BB9ED529\
         077096966D670C354E4ABC9804F1746C08CA18217C3290\
         5E462E36CE3BE39E772C180E86039B2783A2EC07A28FB5\
         C55DF06F4C52C9DE2BCBF6955817183995497CEA956AE5\
         15D2261898FA051015728E5A8AACAA68FFFFFFFFFFFFFFFF"))
}

fn group16() -> BigUint {
    BigUint::from_bytes_be(&hex("FFFFFFFFFFFFFFFFC90FDAA22168C234C4C6628B80DC1CD1\
         29024E088A67CC74020BBEA63B139B22514A08798E3404DD\
         EF9519B3CD3A431B302B0A6DF25F14374FE1356D6D51C2\
         45E485B576625E7EC6F44C42E9A637ED6B0BFF5CB6F406\
         B7EDEE386BFB5A899FA5AE9F24117C4B1FE649286651EC\
         E45B3DC2007CB8A163BF0598DA48361C55D39A69163FA8\
         FD24CF5F83655D23DCA3AD961C62F356208552BB9ED529\
         077096966D670C354E4ABC9804F1746C08CA18217C3290\
         5E462E36CE3BE39E772C180E86039B2783A2EC07A28FB5\
         C55DF06F4C52C9DE2BCBF6955817183995497CEA956AE5\
         15D2261898FA051015728E5A8AAAC42DAD33170D04507A\
         33A85521ABDF1CBA64ECFB850458DBEF0A8AEA71575D06\
         0C7DB3970F85A6E1E4C7ABF5AE8CDB0933D71E8C94E04A\
         25619DCEE3D2261AD2EE6BF12FFA06D98A0864D8760273\
         3EC86A64521F2B18177B200CBBE117577A615D6C770988\
         C0BAD946E208E24FA074E5AB3143DB5BFCE0FD108E4B82\
         D120A92108011A723C12A787E6D788719A10BDBA5B2699\
         C327186AF4E23C1A946834B6150BDA2583E9CA2AD44CE8\
         DBBBC2DB04DE8EF92E8EFC141FBECAA6287C59474E6BC0\
         5D99B2964FA090C3A2233BA186515BE7ED1F612970CEE2\
         D7AFB81BDD762170481CD0069127D5B05AA993B4EA988D\
         8FDDC186FFB7DC90A6C08F4DF435C934063199FFFFFFFF\
         FFFFFFFF"))
}

#[cfg(test)]
pub(crate) fn group14_for_test() -> BigUint {
    group14()
}

#[cfg(test)]
pub(crate) fn group16_for_test() -> BigUint {
    group16()
}

fn hex(s: &str) -> Vec<u8> {
    let s: String = s.chars().filter(|c| !c.is_whitespace()).collect();
    (0..s.len())
        .step_by(2)
        .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
        .collect()
}
