//! Crypto layer — `wa_sudoku_client_aead_seed` / `wa_sudoku_user_hash_from_key`
//! / `wa_sudoku_derive_{psk,session}_directional_bases` / the epoch-key
//! expansion / `wa_sudoku_obfs_table_hint` / `wa_sudoku_generate_x25519` /
//! `wa_sudoku_x25519_shared`.
//!
//! The binary's `aead_seed` is trim-only — no EC-point canonicalization (the
//! Go implementation added that later; PacketTunnel predates it).

use boringtun::x25519::{PublicKey, StaticSecret};
use hmac::digest::KeyInit;
use hmac::{Hmac, Mac};
use sha2::{Digest, Sha256};

pub(crate) fn sha256(d: &[u8]) -> [u8; 32] {
    let mut h = Sha256::new();
    h.update(d);
    h.finalize().into()
}

pub(crate) fn hmac_sha256(key: &[u8], data: &[u8]) -> [u8; 32] {
    let mut m = <Hmac<Sha256> as KeyInit>::new_from_slice(key).unwrap();
    m.update(data);
    m.finalize().into_bytes().into()
}

/// `wa_sudoku_client_aead_seed` — whitespace-trimmed key, nothing else.
pub(crate) fn aead_seed(key: &str) -> String {
    key.trim().to_string()
}

/// `wa_sudoku_user_hash_from_key` — if the trimmed key hex-decodes, hash the
/// decoded bytes; else hash the raw trimmed key. First 8 bytes of SHA-256.
pub(crate) fn user_hash(key: &str) -> Option<[u8; 8]> {
    let k = key.trim();
    if k.is_empty() {
        return None;
    }
    let material = hex_decode(k).map_or_else(|| k.as_bytes().to_vec(), |v| v);
    let h = sha256(&material);
    Some(h[..8].try_into().unwrap())
}

fn hex_decode(s: &str) -> Option<Vec<u8>> {
    if s.len() % 2 != 0 || s.is_empty() {
        return None;
    }
    let nib = |c: u8| -> Option<u8> {
        match c {
            b'0'..=b'9' => Some(c - b'0'),
            b'a'..=b'f' => Some(c - b'a' + 10),
            b'A'..=b'F' => Some(c - b'A' + 10),
            _ => None,
        }
    };
    let mut out = Vec::with_capacity(s.len() / 2);
    for pair in s.as_bytes().chunks(2) {
        out.push((nib(pair[0])? << 4) | nib(pair[1])?);
    }
    Some(out)
}

/// `sub_1004B98B4` — HKDF-expand single block: `HMAC(key, info ‖ 0x01)`.
fn hkdf_expand1(prk: &[u8; 32], info: &str) -> [u8; 32] {
    let mut d = Vec::with_capacity(info.len() + 1);
    d.extend_from_slice(info.as_bytes());
    d.push(1);
    hmac_sha256(prk, &d)
}

/// `wa_sudoku_derive_psk_directional_bases` — HMAC key = SHA256(seed);
/// expand `sudoku-psk-c2s` / `sudoku-psk-s2c`.
pub(crate) fn psk_bases(seed: &str) -> ([u8; 32], [u8; 32]) {
    let prk = sha256(seed.as_bytes());
    (
        hkdf_expand1(&prk, "sudoku-psk-c2s"),
        hkdf_expand1(&prk, "sudoku-psk-s2c"),
    )
}

/// `wa_sudoku_derive_session_directional_bases` — HMAC key = SHA256(seed);
/// PRK = HMAC(that, shared ‖ client_nonce); expand `sudoku-session-c2s`/`s2c`.
pub(crate) fn session_bases(
    seed: &str,
    shared: &[u8; 32],
    nonce: &[u8; 16],
) -> ([u8; 32], [u8; 32]) {
    let hmac_key = sha256(seed.as_bytes());
    let mut d = Vec::with_capacity(48);
    d.extend_from_slice(shared);
    d.extend_from_slice(nonce);
    let prk = hmac_sha256(&hmac_key, &d);
    (
        hkdf_expand1(&prk, "sudoku-session-c2s"),
        hkdf_expand1(&prk, "sudoku-session-s2c"),
    )
}

/// `sub_1004BA5D8` — epoch key:
/// `HMAC-SHA256(direction_base, "sudoku-record:" ‖ method_str ‖ BE32(epoch))`.
pub(crate) fn epoch_key(base: &[u8; 32], method: &str, epoch: u32) -> [u8; 32] {
    let mut d = Vec::with_capacity(14 + method.len() + 4);
    d.extend_from_slice(b"sudoku-record:");
    d.extend_from_slice(method.as_bytes());
    d.extend_from_slice(&epoch.to_be_bytes());
    hmac_sha256(base, &d)
}

/// `wa_sudoku_generate_x25519` — fresh ephemeral pair.
pub(crate) fn x25519_keypair() -> (StaticSecret, [u8; 32]) {
    let mut raw = [0u8; 32];
    crate::ssr::rand_bytes(&mut raw);
    let sk = StaticSecret::from(raw);
    let pk = PublicKey::from(&sk);
    (sk, *pk.as_bytes())
}

/// `wa_sudoku_x25519_shared` — DH(priv, peer_pub).
pub(crate) fn x25519_shared(sk: &StaticSecret, peer: &[u8; 32]) -> [u8; 32] {
    let pk = PublicKey::from(*peer);
    sk.diffie_hellman(&pk).to_bytes()
}

/// `wa_sudoku_obfs_table_hint` — `BE32(SHA256("sudoku-table-hint" ‖ 0 ‖ seed
/// ‖ 0 ‖ canon_mode ‖ 0 ‖ up_custom ‖ 0 ‖ down_custom)[:4])` where the custom
/// pattern lands in the slot(s) whose layout is entropy:
/// prefer_entropy → both, up_entropy_down_ascii → up only,
/// up_ascii_down_entropy → down only, prefer_ascii → neither.
pub(crate) fn table_hint(seed: &str, canonical_mode: &str, custom: Option<&str>) -> u32 {
    let c = custom.filter(|s| !s.is_empty()).unwrap_or("");
    let (up, down) = match canonical_mode {
        "prefer_entropy" => (c, c),
        "up_entropy_down_ascii" => (c, ""),
        "up_ascii_down_entropy" => ("", c),
        _ => ("", ""),
    };
    let mut d = Vec::new();
    d.extend_from_slice(b"sudoku-table-hint");
    d.push(0);
    d.extend_from_slice(seed.as_bytes());
    d.push(0);
    d.extend_from_slice(canonical_mode.as_bytes());
    d.push(0);
    d.extend_from_slice(up.as_bytes());
    d.push(0);
    d.extend_from_slice(down.as_bytes());
    u32::from_be_bytes(sha256(&d)[..4].try_into().unwrap())
}

/// `wa_sudoku_table_mode_name` — canonical mode string used by the hint.
pub(crate) fn canonical_mode(mode: &str) -> &'static str {
    match mode.trim() {
        "ascii" | "prefer_ascii" => "prefer_ascii",
        "up_ascii_down_entropy" | "up_prefer_ascii_down_prefer_entropy" => "up_ascii_down_entropy",
        "up_entropy_down_ascii" | "up_prefer_entropy_down_prefer_ascii" => "up_entropy_down_ascii",
        _ => "prefer_entropy",
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sha256_vector() {
        // sha256("hello") — FIPS-180 known answer.
        assert_eq!(
            sha256(b"hello")[..8],
            [0x2c, 0xf2, 0x4d, 0xba, 0x5f, 0xb0, 0xa3, 0x0e]
        );
    }

    #[test]
    fn aead_seed_trims_only() {
        assert_eq!(aead_seed("  key \t\n"), "key");
        assert_eq!(aead_seed("in ner"), "in ner");
    }

    #[test]
    fn user_hash_hex_vs_raw() {
        // "deadbeef" hex-decodes → hash of the 4 decoded bytes.
        let h1 = user_hash("deadbeef").unwrap();
        let want = sha256(&[0xde, 0xad, 0xbe, 0xef]);
        assert_eq!(h1, want[..8]);
        // "zz" is not hex → hash of the raw trimmed string.
        let h2 = user_hash("  zz ").unwrap();
        let want2 = sha256(b"zz");
        assert_eq!(h2, want2[..8]);
        // Odd-length hex-looking string fails decode → raw.
        let h3 = user_hash("abc").unwrap();
        assert_eq!(h3, sha256(b"abc")[..8]);
        assert!(user_hash("   ").is_none());
    }

    #[test]
    fn psk_and_session_are_directional() {
        let (c1, s1) = psk_bases("seed");
        let (c2, s2) = psk_bases("seed");
        assert_eq!((c1, s1), (c2, s2));
        assert_ne!(c1, s1);
        let (c3, _) = psk_bases("seed2");
        assert_ne!(c1, c3);
        let (a1, b1) = session_bases("seed", &[9u8; 32], &[5u8; 16]);
        let (a2, b2) = session_bases("seed", &[9u8; 32], &[5u8; 16]);
        assert_eq!((a1, b1), (a2, b2));
        assert_ne!(a1, b1);
        let (a3, _) = session_bases("seed", &[9u8; 32], &[6u8; 16]);
        assert_ne!(a1, a3);
        // Session bases differ from PSK bases.
        assert_ne!(a1, c1);
    }

    #[test]
    fn epoch_key_varies() {
        let base = [1u8; 32];
        let k0 = epoch_key(&base, "chacha20-poly1305", 0);
        assert_eq!(k0, epoch_key(&base, "chacha20-poly1305", 0));
        assert_ne!(k0, epoch_key(&base, "chacha20-poly1305", 1));
        assert_ne!(k0, epoch_key(&base, "aes-128-gcm", 0));
        assert_ne!(k0, epoch_key(&[2u8; 32], "chacha20-poly1305", 0));
    }

    #[test]
    fn x25519_agrees() {
        let (sk_a, pk_a) = x25519_keypair();
        let (sk_b, pk_b) = x25519_keypair();
        assert_eq!(x25519_shared(&sk_a, &pk_b), x25519_shared(&sk_b, &pk_a));
    }

    #[test]
    fn table_hint_custom_directions() {
        // prefer_entropy puts the pattern in both slots; mixed modes in one.
        let a = table_hint("seed", "prefer_entropy", Some("pat"));
        let b = table_hint("seed", "prefer_entropy", Some("pat"));
        assert_eq!(a, b);
        assert_ne!(a, table_hint("seed", "prefer_entropy", Some("other")));
        assert_ne!(a, table_hint("seed", "up_entropy_down_ascii", Some("pat")));
        // prefer_ascii has no entropy slot — custom is ignored entirely.
        assert_eq!(
            table_hint("seed", "prefer_ascii", Some("pat")),
            table_hint("seed", "prefer_ascii", None)
        );
        assert_ne!(
            table_hint("s", "prefer_entropy", None),
            table_hint("s2", "prefer_entropy", None)
        );
    }

    #[test]
    fn canonical_mode_aliases() {
        assert_eq!(canonical_mode("ascii"), "prefer_ascii");
        assert_eq!(canonical_mode("prefer_entropy"), "prefer_entropy");
        assert_eq!(canonical_mode(""), "prefer_entropy");
        assert_eq!(
            canonical_mode("up_prefer_ascii_down_prefer_entropy"),
            "up_ascii_down_entropy"
        );
        assert_eq!(
            canonical_mode("up_entropy_down_ascii"),
            "up_entropy_down_ascii"
        );
        assert_eq!(canonical_mode("bogus"), "prefer_entropy");
    }
}
