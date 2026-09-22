//! SSH unit tests — wire codec, packet crypto, KEX math, key loading, and the
//! udpgw dialects. Interop against `golang.org/x/crypto/ssh` lives in the
//! `ssh_interop_*` tests gated on the Go peer (`SHADOWCORE_SSH_*` env).

use num_bigint::BigUint;

use super::cipher::{CipherKind, Dir, MacKind};
use super::kex;
use super::keys;
use super::udpgw::{self, Addr, Dialect, GwParser};
use super::wire::{R, W};

// ---------------------------------------------------------------------------
// wire.rs
// ---------------------------------------------------------------------------

#[test]
fn wire_roundtrip() {
    let mut w = W::new();
    w.u8(0x2a).u32(0xdeadbeef).u64(0x1122334455667788);
    w.str(b"hello").str(b"");
    w.name_list(&["a", "b", "z"]);
    w.mpint(&BigUint::from(0u32));
    w.mpint(&BigUint::from(0x80u32));
    w.mpint(&BigUint::from(0xff01u32));
    let buf = w.0.clone();

    let mut r = R::new(&buf);
    assert_eq!(r.u8(), Some(0x2a));
    assert_eq!(r.u32(), Some(0xdeadbeef));
    assert_eq!(
        r.take(8),
        Some(&[0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88][..])
    );
    assert_eq!(r.str(), Some(&b"hello"[..]));
    assert_eq!(r.str(), Some(&b""[..]));
    assert_eq!(r.str(), Some(&b"a,b,z"[..]));
    assert_eq!(r.mpint(), Some(BigUint::from(0u32)));
    assert_eq!(r.mpint(), Some(BigUint::from(0x80u32)));
    assert_eq!(r.mpint(), Some(BigUint::from(0xff01u32)));
    assert_eq!(r.left(), 0);
}

#[test]
fn wire_mpint_encoding() {
    // 0 → empty; high-bit set → leading zero pad.
    let mut w = W::new();
    w.mpint(&BigUint::from(0u32));
    assert_eq!(w.0, vec![0, 0, 0, 0]);
    let mut w = W::new();
    w.mpint(&BigUint::from(0x80u32));
    assert_eq!(w.0, vec![0, 0, 0, 2, 0, 0x80]);
}

// ---------------------------------------------------------------------------
// kex.rs — KEXINIT shape + negotiation + key derivation
// ---------------------------------------------------------------------------

#[test]
fn kexinit_is_the_binarys_payload() {
    let p = kex::kexinit_payload();
    // The binary's buffer is exactly 1237 bytes.
    assert_eq!(p.len(), 1237);
    assert_eq!(p[0], 20);
    let mut r = R::new(&p[1..]);
    r.take(16).unwrap();
    let kex_list = std::str::from_utf8(r.str().unwrap()).unwrap();
    assert!(kex_list.starts_with("curve25519-sha256,"));
    assert!(kex_list.ends_with("kex-strict-c-v00@openssh.com"));
    let hostkey = std::str::from_utf8(r.str().unwrap()).unwrap();
    assert_eq!(hostkey, kex::HOSTKEY_NAMES.join(","));
    // Cipher/mac lists both directions, then compression none/none, empty
    // languages, first_kex_follows=0, reserved=0 — reparsed tail cleanly.
    let mut r2 = R::new(&p[1 + 16..]);
    for _ in 0..6 {
        r2.str().unwrap();
    }
    assert_eq!(r2.str().unwrap(), b"none");
    assert_eq!(r2.str().unwrap(), b"none");
    assert_eq!(r2.str().unwrap(), b"");
    assert_eq!(r2.str().unwrap(), b"");
    assert_eq!(r2.u8(), Some(0));
    assert_eq!(r2.u32(), Some(0));
    assert_eq!(r2.left(), 0);
}

fn peer_kexinit(lists: &[&[&str]]) -> kex::PeerKex {
    let mut w = W::new();
    w.u8(20);
    w.raw(&[7u8; 16]);
    for l in lists {
        w.name_list(l);
    }
    w.u8(0).u32(0);
    kex::parse_kexinit(&w.0).unwrap()
}

#[test]
fn negotiate_is_client_preference() {
    // Server offers everything but reordered — our first match wins.
    let all: &[&[&str]] = &[
        &["diffie-hellman-group14-sha1", "curve25519-sha256"], // kex (reversed)
        &["ssh-rsa", "ssh-ed25519"],
        &["aes128-ctr", "aes256-ctr"],
        &["aes256-ctr", "aes128-ctr"],
        &["hmac-sha1", "hmac-sha2-256"],
        &["hmac-sha2-256", "hmac-sha1"],
        &["none"],
        &["none"],
        &[],
        &[],
    ];
    let peer = peer_kexinit(all);
    let a = kex::negotiate(&peer).unwrap();
    assert_eq!(a.kex, "curve25519-sha256"); // our order wins
    assert_eq!(a.hostkey, "ssh-ed25519");
    assert_eq!(a.c_out, CipherKind::Aes256Ctr); // our order, not theirs
    assert_eq!(a.c_in, CipherKind::Aes256Ctr);
    assert_eq!(a.m_out, MacKind::Sha256);
    assert_eq!(a.m_in, MacKind::Sha256);
}

#[test]
fn negotiate_fails_on_no_overlap() {
    let lists: &[&[&str]] = &[
        &["sntrup-only-kex"],
        &["ssh-ed25519"],
        &["aes256-ctr"],
        &["aes256-ctr"],
        &["hmac-sha2-256"],
        &["hmac-sha2-256"],
        &["none"],
        &["none"],
        &[],
        &[],
    ];
    assert!(kex::negotiate(&peer_kexinit(lists)).is_err());
}

#[test]
fn derive_key_letters_differ_and_extend() {
    let k = BigUint::from(0x12345678u32);
    let h = &[9u8; 32];
    let sid = &[5u8; 32];
    let a = kex::derive_key(&k, h, b'A', sid, kex::HashId::Sha256, 16);
    let b = kex::derive_key(&k, h, b'B', sid, kex::HashId::Sha256, 16);
    assert_ne!(a, b);
    assert_eq!(a.len(), 16);
    // Expansion beyond one hash block.
    let long = kex::derive_key(&k, h, b'C', sid, kex::HashId::Sha256, 80);
    assert_eq!(long.len(), 80);
    // Prefix property: K1 sits at the head of the expanded stream.
    assert_eq!(
        &long[..32],
        &kex::derive_key(&k, h, b'C', sid, kex::HashId::Sha256, 32)[..]
    );
}

// ---------------------------------------------------------------------------
// cipher.rs — packet seal/open roundtrips across the full matrix
// ---------------------------------------------------------------------------

fn key_material(n: usize, seed: u8) -> Vec<u8> {
    (0..n)
        .map(|i| seed.wrapping_add(i as u8).wrapping_mul(37))
        .collect()
}

fn roundtrip(cipher: CipherKind, mac: MacKind) {
    let key = key_material(cipher.key_len(), 0x11);
    // GCM wants a 12-byte IV; other kinds take exactly their iv_len.
    let iv = key_material(
        if cipher.is_aead() {
            12
        } else {
            cipher.iv_len()
        },
        0x22,
    );
    let mk = key_material(mac.key_len(), 0x33);
    let mut enc = Dir::new(cipher, mac, &key, &iv, &mk, true).unwrap();
    let mut dec = Dir::new(cipher, mac, &key, &iv, &mk, false).unwrap();
    for payload in [
        vec![20u8; 37],
        vec![94u8; 1],
        vec![0xabu8; 1234],
        b"\x5a\x00\x00\x00\x0ccancel".to_vec(),
    ] {
        let mut wire = Vec::new();
        enc.seal(&payload, &mut wire).unwrap();
        let probe = dec.probe_len();
        assert!(wire.len() >= probe);
        let (total, head) = dec.packet_len(&wire[..probe]).unwrap();
        assert_eq!(total, wire.len(), "cipher {cipher:?} mac {mac:?}");
        let got = dec.open(&wire[..total], head).unwrap();
        assert_eq!(got, payload, "cipher {cipher:?} mac {mac:?}");
    }
}

#[test]
fn packet_roundtrip_all_ciphers() {
    for mac in [
        MacKind::None,
        MacKind::Sha1,
        MacKind::Sha256Etm,
        MacKind::Sha1_96,
    ] {
        for &name in CipherKind::NAMES {
            let c = CipherKind::from_name(name).unwrap();
            roundtrip(c, mac);
        }
        roundtrip(CipherKind::None, mac);
    }
}

#[test]
fn packet_tamper_detected() {
    for (cipher, mac) in [
        (CipherKind::Aes256Gcm, MacKind::None),
        (CipherKind::ChachaPoly, MacKind::None),
        (CipherKind::Aes256Ctr, MacKind::Sha256Etm),
        (CipherKind::Aes128Cbc, MacKind::Sha1),
    ] {
        let key = key_material(cipher.key_len(), 7);
        let iv = key_material(
            if cipher.is_aead() {
                12
            } else {
                cipher.iv_len()
            },
            8,
        );
        let mk = key_material(mac.key_len(), 9);
        let mut enc = Dir::new(cipher, mac, &key, &iv, &mk, true).unwrap();
        let mut dec = Dir::new(cipher, mac, &key, &iv, &mk, false).unwrap();
        let mut wire = Vec::new();
        enc.seal(b"payload!", &mut wire).unwrap();
        let (total, head) = dec.packet_len(&wire[..dec.probe_len()]).unwrap();
        let mut bad = wire.clone();
        let n = bad.len();
        bad[n - mac.tag_len().max(1) - 1] ^= 0x40;
        assert!(dec.open(&bad[..total], head).is_err(), "{cipher:?} {mac:?}");
    }
}

#[test]
fn packet_len_streaming() {
    // packet_len on a prefix, open on the full wire — the real split.
    let key = key_material(16, 3);
    let iv = key_material(16, 4); // aes128-ctr: 16-byte IV
    let mut enc = Dir::new(
        CipherKind::Aes128Ctr,
        MacKind::Sha256,
        &key,
        &iv,
        &key,
        true,
    )
    .unwrap();
    let mut dec = Dir::new(
        CipherKind::Aes128Ctr,
        MacKind::Sha256,
        &key,
        &iv,
        &key,
        false,
    )
    .unwrap();
    let mut wire = Vec::new();
    enc.seal(&vec![0x5eu8; 400], &mut wire).unwrap();
    let probe = dec.probe_len();
    let (total, head) = dec.packet_len(&wire[..probe]).unwrap();
    assert_eq!(total, wire.len());
    assert_eq!(dec.open(&wire, head).unwrap(), vec![0x5eu8; 400]);
}

// ---------------------------------------------------------------------------
// kex.rs — each KEX family agrees with a simulated peer
// ---------------------------------------------------------------------------

fn server_dh(kx_name: &str, e: &[u8]) -> (Vec<u8>, BigUint) {
    // A "server" half: pick y, send f = g^y, K = e^y.
    let (p, g) = if kx_name.contains("group16") {
        (super::kex::group16_for_test(), BigUint::from(2u32))
    } else {
        (super::kex::group14_for_test(), BigUint::from(2u32))
    };
    let y = BigUint::from_bytes_be(&[0xabu8; 64]) % &p;
    let e_n = BigUint::from_bytes_be(e);
    let f = g.modpow(&y, &p);
    let k = e_n.modpow(&y, &p);
    (f.to_bytes_be(), k)
}

#[test]
fn kex_all_families_agree() {
    for name in [
        "curve25519-sha256",
        "ecdh-sha2-nistp256",
        "ecdh-sha2-nistp384",
        "ecdh-sha2-nistp521",
        "diffie-hellman-group14-sha1",
        "diffie-hellman-group14-sha256",
        "diffie-hellman-group16-sha512",
    ] {
        let (kx, e) = kex::kex_new(name).unwrap();
        let (f, k_srv) = if name.starts_with("diffie") {
            server_dh(name, &e)
        } else {
            server_ecdh(name, &e)
        };
        let k_cli = kex::kex_finish(kx, &f).unwrap();
        assert_eq!(k_cli, k_srv, "kex {name} disagree");
    }
}

fn server_ecdh(name: &str, e: &[u8]) -> (Vec<u8>, BigUint) {
    use ring::agreement::{EphemeralPrivateKey, UnparsedPublicKey};
    let rng = ring::rand::SystemRandom::new();
    match name {
        "curve25519-sha256" | "curve25519-sha256@libssh.org" => {
            let spriv = EphemeralPrivateKey::generate(&ring::agreement::X25519, &rng).unwrap();
            let spub = spriv.compute_public_key().unwrap();
            let peer = UnparsedPublicKey::new(&ring::agreement::X25519, e.to_vec());
            let k: Vec<u8> =
                ring::agreement::agree_ephemeral(spriv, &peer, |k| k.to_vec()).unwrap();
            (spub.as_ref().to_vec(), BigUint::from_bytes_be(&k))
        }
        "ecdh-sha2-nistp256" | "ecdh-sha2-nistp384" => {
            let alg = if name.ends_with("p256") {
                &ring::agreement::ECDH_P256
            } else {
                &ring::agreement::ECDH_P384
            };
            let spriv = EphemeralPrivateKey::generate(alg, &rng).unwrap();
            let spub = spriv.compute_public_key().unwrap();
            let peer = UnparsedPublicKey::new(alg, e.to_vec());
            let k: Vec<u8> =
                ring::agreement::agree_ephemeral(spriv, &peer, |k| k.to_vec()).unwrap();
            (spub.as_ref().to_vec(), BigUint::from_bytes_be(&k))
        }
        "ecdh-sha2-nistp521" => {
            // Server half via our own EC module.
            let c = super::ec::p521c();
            let d2 = BigUint::from_bytes_be(&[0x55u8; 66]) % &c.n;
            let q = super::ec::scalar_mul(c, &d2, &c.g()).unwrap();
            let f = super::ec::encode_point(c, &q);
            let qc = super::ec::decode_point(c, e).unwrap();
            let s = super::ec::scalar_mul(c, &d2, &qc).unwrap();
            (f, s.x)
        }
        _ => panic!("{name}"),
    }
}

// ---------------------------------------------------------------------------
// keys.rs — parse the generated fixtures, sign, verify
// ---------------------------------------------------------------------------

const TESTKEYS_PEM: &str = include_str!("testdata/testkeys.pem");

#[test]
fn parse_rsa_pkcs1_pem() {
    let k = keys::parse_private_key(TESTKEYS_PEM.as_bytes(), b"").unwrap();
    match &k {
        keys::PrivKey::Rsa { n, e, .. } => {
            assert!(n.bits() >= 2047);
            assert_eq!(*e, BigUint::from(65537u32));
        }
        _ => panic!("expected RSA"),
    }
    // blob round-trips through the hostkey parser
    let blob = k.blob();
    let (alg, hk) = keys::parse_hostkey_blob(&blob).unwrap();
    assert_eq!(alg, "ssh-rsa");
    // sign + verify
    let data = b"exchange-hash-material";
    let sig = k.sign(data).unwrap();
    assert!(keys::verify_signature("rsa-sha2-512", &hk, data, &sig));
    assert!(!keys::verify_signature("rsa-sha2-512", &hk, b"other", &sig));
}

#[test]
fn parse_ed25519_openssh() {
    // The fixture file holds two PEM blocks; slice to the OpenSSH one.
    let start = TESTKEYS_PEM
        .find("-----BEGIN OPENSSH PRIVATE KEY-----")
        .unwrap();
    let k = keys::parse_private_key(TESTKEYS_PEM[start..].as_bytes(), b"").unwrap();
    match &k {
        keys::PrivKey::Ed25519 { pub_, .. } => {
            let blob = k.blob();
            let (alg, hk) = keys::parse_hostkey_blob(&blob).unwrap();
            assert_eq!(alg, "ssh-ed25519");
            let data = b"signed-data";
            let sig = k.sign(data).unwrap();
            assert!(keys::verify_signature("ssh-ed25519", &hk, data, &sig));
            let _ = pub_;
        }
        _ => panic!("expected ed25519"),
    }
}

#[test]
fn ecdsa_p521_sign_verify() {
    // Build a P-521 key directly and run the auth signature round-trip.
    let c = super::ec::p521c();
    let d = BigUint::from_bytes_be(&[0x42u8; 66]) % &c.n;
    let q = super::ec::scalar_mul(c, &d, &c.g()).unwrap();
    let k = keys::PrivKey::Ecdsa { curve: c, d, q };
    let blob = k.blob();
    let (alg, hk) = keys::parse_hostkey_blob(&blob).unwrap();
    assert_eq!(alg, "ecdsa-sha2-nistp521");
    let data = b"userauth-payload";
    let sig = k.sign(data).unwrap();
    assert!(keys::verify_signature(
        "ecdsa-sha2-nistp521",
        &hk,
        data,
        &sig
    ));
}

#[test]
fn hpkp_gate() {
    let fp = [7u8; 32];
    // <33 chars → not a pin at all.
    assert!(keys::check_hpkp("short", &fp));
    assert!(keys::check_hpkp("", &fp));
    // Valid base64 of the fingerprint → match.
    let good = base64(&fp);
    assert!(good.len() >= 33 || !good.is_empty()); // 32B → 43 chars + pad
    assert!(keys::check_hpkp(&good, &fp));
    // Different 32-byte value → pin fails.
    let bad = base64(&[8u8; 32]);
    assert!(!keys::check_hpkp(&bad, &fp));
    // Non-32-byte decode → ignored (not a pin).
    let small = base64(&[1u8; 8]);
    assert!(keys::check_hpkp(&small, &fp));
    // Garbage that doesn't decode → ignored.
    assert!(keys::check_hpkp(&"!".repeat(40), &fp));
}

fn base64(b: &[u8]) -> String {
    const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut s = String::new();
    for c in b.chunks(3) {
        let v = ((c[0] as u32) << 16)
            | ((*c.get(1).unwrap_or(&0) as u32) << 8)
            | *c.get(2).unwrap_or(&0) as u32;
        s.push(T[(v >> 18) as usize & 63] as char);
        s.push(T[(v >> 12) as usize & 63] as char);
        s.push(if c.len() > 1 {
            T[(v >> 6) as usize & 63] as char
        } else {
            '='
        });
        s.push(if c.len() > 2 {
            T[v as usize & 63] as char
        } else {
            '='
        });
    }
    s
}

// ---------------------------------------------------------------------------
// udpgw.rs — both dialects, incremental parse, skip, DNS
// ---------------------------------------------------------------------------

#[test]
fn udpgw_v1_roundtrip() {
    let addr = Addr::V4([10, 0, 0, 7]);
    let f = udpgw::frame(Dialect::V1, 0x1234, &addr, 53, b"hello").unwrap();
    // [len:2 LE][flags=0][connid:2 LE][v4][port:2BE][payload]
    assert_eq!(&f[..2], &[9u8 + 5, 0]);
    assert_eq!(f[2], 0);
    assert_eq!(&f[3..5], &0x1234u16.to_le_bytes());
    assert_eq!(&f[5..9], &[10, 0, 0, 7]);
    assert_eq!(&f[9..11], &53u16.to_be_bytes());
    assert_eq!(&f[11..], b"hello");

    let mut p = GwParser::new(Dialect::V1);
    // Feed byte-by-byte — the incremental state machine must reassemble.
    for b in &f {
        p.feed(&[*b]);
    }
    assert_eq!(p.next_packet(), Some(b"hello".to_vec()));
    assert_eq!(p.last_connid(), 0x1234);
}

#[test]
fn udpgw_v1_v6_and_skip() {
    let addr = Addr::V6([0x20; 16]);
    let f = udpgw::frame(Dialect::V1, 1, &addr, 9, b"v6pkt").unwrap();
    assert_eq!(f[2] & 8, 8); // v6 flag
    let mut p = GwParser::new(Dialect::V1);
    p.feed(&f);
    assert_eq!(p.next_packet(), Some(b"v6pkt".to_vec()));

    // A skip-flagged packet (flags&1): the binary jumps back to the length
    // state right after connid — the remaining frame bytes are consumed as a
    // fresh (garbage) header. No packet is emitted and no panic occurs.
    let mut skip = f.clone();
    skip[2] |= 1;
    let mut p2 = GwParser::new(Dialect::V1);
    p2.feed(&skip);
    assert_eq!(p2.next_packet(), None);
}

#[test]
fn udpgw_v2_roundtrip_domain() {
    let addr = Addr::Domain("example.com".into());
    let f = udpgw::frame(Dialect::V2, 7, &addr, 443, b"payload").unwrap();
    // [len:2 BE][flags=2][connid:2 LE][atyp=3][len][host][port:2BE][payload]
    assert_eq!(f[0], 0);
    let len = u16::from_be_bytes([f[0], f[1]]) as usize;
    assert_eq!(len + 2, f.len());
    assert_eq!(f[2], 2);
    assert_eq!(&f[3..5], &7u16.to_le_bytes());
    assert_eq!(f[5], 3);
    assert_eq!(f[6] as usize, "example.com".len());
    let mut p = GwParser::new(Dialect::V2);
    for b in &f {
        p.feed(&[*b]);
    }
    // Literal binary behavior: state 6 sets headerLength = domlen + 1 — one
    // byte short of domain+port — so the port's low byte lands at payload[0]
    // and the payload's last byte is left for the next header. 443 = 0x01BB.
    let mut want = vec![0xBBu8];
    want.extend_from_slice(&b"payload"[..6]);
    assert_eq!(p.next_packet(), Some(want));
}

#[test]
fn udpgw_v2_v4_v6() {
    for addr in [Addr::V4([8, 8, 8, 8]), Addr::V6([0x60; 16])] {
        let f = udpgw::frame(Dialect::V2, 2, &addr, 53, b"x").unwrap();
        assert_eq!(f[2], 2);
        let mut p = GwParser::new(Dialect::V2);
        p.feed(&f);
        assert_eq!(p.next_packet(), Some(b"x".to_vec()));
    }
    // v1 domain → None (the binary takes the DNS path instead).
    assert!(udpgw::frame(Dialect::V1, 0, &Addr::Domain("x".into()), 1, b"z").is_none());
}

#[test]
fn udpgw_dns_fallback() {
    let q = udpgw::build_dns_query("example.com", 0x55aa);
    // v1 frame to 8.8.8.8:53, flags=4, connid=0 LE.
    assert_eq!(q[2], 4);
    assert_eq!(&q[3..5], &[0, 0]);
    assert_eq!(&q[5..9], &[8, 8, 8, 8]);
    assert_eq!(&q[9..11], &53u16.to_be_bytes());
    // DNS payload: txid=connid BE, flags RD, qd=1.
    let dns = &q[11..];
    assert_eq!(&dns[..2], &0x55aau16.to_be_bytes());
    assert_eq!(&dns[2..4], &[0x01, 0x00]);
    assert_eq!(&dns[4..6], &[0, 1]);

    // Craft a response: question echo + one A answer (name pointer).
    let mut resp = Vec::new();
    resp.extend_from_slice(&0x55aau16.to_be_bytes()); // id
    resp.extend_from_slice(&[0x81, 0x80, 0, 1, 0, 1, 0, 0, 0, 0]);
    resp.extend_from_slice(&dns[12..]); // question section verbatim
    resp.extend_from_slice(&[0xc0, 0x0c]); // name ptr
    resp.extend_from_slice(&[0, 1, 0, 1]); // A, IN
    resp.extend_from_slice(&[0, 0, 0, 60]); // ttl
    resp.extend_from_slice(&[0, 4]); // rdlen
    resp.extend_from_slice(&[93, 184, 216, 34]); // example.com
    let a = udpgw::parse_dns_response(&resp).unwrap();
    match a {
        Addr::V4(v) => assert_eq!(v, [93, 184, 216, 34]),
        _ => panic!("expected v4"),
    }
}

// ---------------------------------------------------------------------------
// Banner
// ---------------------------------------------------------------------------

#[test]
fn banner_is_exact() {
    assert_eq!(kex::BANNER, b"SSH-2.0-ssh_session_1.0\r\n");
}

// ---------------------------------------------------------------------------
// Live interop — driven by scripts/interop.sh against the Go peer, which is
// golang.org/x/crypto/ssh: a genuinely independent SSH-2.0 implementation.
// ---------------------------------------------------------------------------

mod interop {
    use super::super::super::Server;
    use super::super::new;
    use std::io::{self, Read, Write};
    use std::time::{Duration, Instant as StdInstant};

    fn srv(udp: u8) -> Server {
        let ep = std::env::var("SHADOWCORE_SSH_ENDPOINT")
            .expect("set SHADOWCORE_SSH_ENDPOINT=host:port (scripts/interop.sh does)");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.user = std::env::var("SHADOWCORE_SSH_USER").unwrap_or_else(|_| "alice".into());
        s.password = std::env::var("SHADOWCORE_SSH_PASSWORD").unwrap_or_else(|_| "secret".into());
        s.path = std::env::var("SHADOWCORE_SSH_KEYFILE").unwrap_or_default();
        s.udp = udp;
        s
    }

    fn read_to_marker<S: Read>(mut s: S, marker: &[u8]) -> Vec<u8> {
        let deadline = StdInstant::now() + Duration::from_secs(20);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        while StdInstant::now() < deadline {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(marker.len()).any(|w| w == marker) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5))
                }
                Err(e) => panic!("ssh interop read: {e}"),
            }
        }
        got
    }

    /// Password auth + direct-tcpip to the origin.
    #[test]
    #[ignore = "needs the Go ssh peer: run scripts/interop.sh"]
    fn ssh_interop_tcp_password() {
        let s = srv(0);
        let target =
            std::env::var("SHADOWCORE_SSH_TARGET").expect("set SHADOWCORE_SSH_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: ssh.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// Publickey auth — the OpenSSH ed25519 fixture as the identity file.
    #[test]
    #[ignore = "needs the Go ssh peer: run scripts/interop.sh"]
    fn ssh_interop_tcp_pubkey() {
        let mut s = srv(0);
        s.password = String::new();
        if s.path.is_empty() {
            panic!("set SHADOWCORE_SSH_KEYFILE to an OpenSSH private key");
        }
        let target =
            std::env::var("SHADOWCORE_SSH_TARGET").expect("set SHADOWCORE_SSH_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: ssh.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// UDP through the in-band gateway — numeric target (v1) or atyp (v2).
    #[test]
    #[ignore = "needs the Go ssh peer: run scripts/interop.sh"]
    fn ssh_interop_udp_echo() {
        let udp: u8 = std::env::var("SHADOWCORE_SSH_UDP")
            .unwrap_or_else(|_| "1".into())
            .parse()
            .expect("udp dialect");
        let s = srv(udp);
        let target = std::env::var("SHADOWCORE_SSH_UDP_TARGET")
            .expect("set SHADOWCORE_SSH_UDP_TARGET=host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable());
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-SSH-DGRAM";
        chan.send(MSG).expect("send");
        let deadline = StdInstant::now() + Duration::from_secs(20);
        let mut resend = StdInstant::now() + Duration::from_millis(500);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(StdInstant::now() < deadline, "no datagram by deadline");
                    if StdInstant::now() > resend {
                        chan.send(MSG).ok();
                        resend = StdInstant::now() + Duration::from_millis(500);
                    }
                    std::thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("ssh udp recv: {e}"),
            }
        }
    }

    /// UDP to a *domain* target — v1 exercises the DNS fallback through the
    /// gateway (8.8.8.8 synthetic answer -> loopback echo); v2 sends atyp=3.
    #[test]
    #[ignore = "needs the Go ssh peer: run scripts/interop.sh"]
    fn ssh_interop_udp_domain() {
        let udp: u8 = std::env::var("SHADOWCORE_SSH_UDP")
            .unwrap_or_else(|_| "1".into())
            .parse()
            .expect("udp dialect");
        let s = srv(udp);
        let target = std::env::var("SHADOWCORE_SSH_UDP_TARGET")
            .expect("set SHADOWCORE_SSH_UDP_TARGET=host:port");
        let tport: u16 = target.rsplit_once(':').unwrap().1.parse().unwrap();
        let backend = new(&s).expect("backend");
        let mut chan = backend
            .dial_udp("localhost", tport, 3, false)
            .expect("dial_udp domain");
        const MSG: &[u8] = b"SHADOWCORE-SSH-DGRAM-DOM";
        let deadline = StdInstant::now() + Duration::from_secs(20);
        let mut resend = StdInstant::now() + Duration::from_millis(500);
        let mut buf = [0u8; 2048];
        let _ = chan.send(MSG);
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG);
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(StdInstant::now() < deadline, "no datagram by deadline");
                    if StdInstant::now() > resend {
                        let _ = chan.send(MSG);
                        resend = StdInstant::now() + Duration::from_millis(500);
                    }
                    std::thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("ssh udp domain recv: {e}"),
            }
        }
    }

    /// Throughput probe: 8 MiB ramp through a direct-tcpip channel.
    #[test]
    #[ignore = "needs the Go ssh peer: run scripts/interop.sh"]
    fn ssh_interop_perf() {
        let s = srv(0);
        let target =
            std::env::var("SHADOWCORE_SSH_TARGET").expect("set SHADOWCORE_SSH_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let t0 = StdInstant::now();
        let mut conn = backend.dial(&target).expect("dial");
        let dial_ms = t0.elapsed().as_secs_f64() * 1000.0;
        conn.write_all(
            b"GET /big?n=8388608 HTTP/1.1\r\nHost: ssh.test\r\nConnection: close\r\n\r\n",
        )
        .expect("write");
        conn.flush().expect("flush");
        let deadline = StdInstant::now() + Duration::from_secs(120);
        let mut got = Vec::with_capacity(8 << 20);
        let mut ttfb = None;
        let mut buf = [0u8; 65536];
        while StdInstant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    if ttfb.is_none() {
                        ttfb = Some(t0.elapsed());
                    }
                    got.extend_from_slice(&buf[..n]);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(e) => panic!("ssh perf read: {e}"),
            }
        }
        let secs = t0.elapsed().as_secs_f64();
        let body_at = got
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .map(|i| i + 4)
            .unwrap_or(0);
        let body = &got[body_at..];
        let ok = body.iter().enumerate().all(|(i, b)| *b == (i % 251) as u8);
        eprintln!(
            "ssh perf: {} bytes body in {:.2}s = {:.2} MB/s, dial={:.1}ms, ttfb={:?}, ramp_ok={}",
            body.len(),
            secs,
            body.len() as f64 / secs / 1e6,
            dial_ms,
            ttfb,
            ok
        );
        assert_eq!(body.len(), 8 << 20, "short body: {} bytes", body.len());
        assert!(ok, "ramp content mismatch");
    }

    /// hpkp pinning: the printed pin must pass, a different valid pin must
    /// fail at the handshake (the binary's pin_gate returns false).
    #[test]
    #[ignore = "needs the Go ssh peer: run scripts/interop.sh"]
    fn ssh_interop_hpkp() {
        let pin = std::env::var("SHADOWCORE_SSH_HPKP")
            .expect("set SHADOWCORE_SSH_HPKP to the peer's printed pin");
        let mut s = srv(0);
        s.hpkp = pin;
        let target =
            std::env::var("SHADOWCORE_SSH_TARGET").expect("set SHADOWCORE_SSH_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial with correct pin");
        conn.write_all(
            b"GET / HTTP/1.1
Host: ssh.test
Connection: close

",
        )
        .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );

        // A different well-formed 32-byte pin must fail.
        let mut bad_pin = srv(0);
        bad_pin.hpkp = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=".to_string();
        let backend = new(&bad_pin).expect("backend");
        let err = backend.dial(&target);
        assert!(err.is_err(), "wrong hpkp must refuse the handshake");

        // Garbage pins are ignored, matching the binary's >=33-char + 32-byte
        // decode gate — the handshake proceeds unpinned.
        let mut ignored = srv(0);
        ignored.hpkp = "!!!not-base64!!!".to_string();
        let backend = new(&ignored).expect("backend");
        backend.dial(&target).expect("dial with ignored pin");
    }
}
