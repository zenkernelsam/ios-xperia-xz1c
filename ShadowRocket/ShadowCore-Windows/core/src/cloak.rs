//! Cloak (ck-client) — `plugin=cloak`'s `DLWCloakSession`/`DLWCloakObfs`/
//! `DLWCloakTLS` port, from PacketTunnel decompilation.
//!
//! Wire contract (evidence: `-_DLWCloakObfs_initWithOptions__.1000171cc.c`,
//! `-_DLWCloakTLS_*`, `-_DLWCloakObfs_*`, `-_DLWCloakSession_*`):
//!
//! * ClientHello auth blob — X25519 ephemeral; `fullRaw = pub(32)‖ct(48)‖tag(16)`
//!   where `ct‖tag = AES-256-GCM(sharedSecret, nonce=pub[0:12], clientInfo48)`.
//!   `clientInfo = uid(16)‖proxyMethod[0:12]‖aeadMethod‖unixTime:8BE‖rand:4BE‖zeros`.
//!   The blob rides `ClientHello.random`(=pub), `.session_id`(=ct[0:32]),
//!   `.key_share`(=ct[32:64]) — chrome vs firefox fingerprints are exact.
//! * Transports (`pluginParam.transport`):
//!   - `direct` (default): fake TLS record layer — `hasRecordLayer`.
//!   - `websocket`: WS upgrade, `Hidden: <fullRaw-as-NSData-description>`;
//!     frames are WS-binary masked.
//!   - `cdn`: real TLS first, then the same WS upgrade.
//! * Server reply key derivation — `sessionKey = salsaKey = 32B` AES-256-GCM
//!   opened with key `sharedSecret`:
//!   - TLS mode: nonce = resp[11:23]; open-input 48B = resp[23:43]‖resp[89:117]
//!     (ct 32B + tag 16B); handshake complete when exactly 3 TLS records.
//!   - WS mode: 62B trailer `[0x82][0x3C][nonce:12][ct:32][tag:16]` right
//!     after `\r\n\r\n`.
//! * Frame — inner `[sid:4BE][seq:8BE][closing:1][tagpad:1][payload…]` (14B
//!   header) salsa20-encrypted in place; the salsa nonce is the **last 8
//!   bytes of the payload region** (for AEAD that's the tag tail; for
//!   `plain`, random padding grows short frames to ≥8 so the nonce exists).
//!   aeadMethod 1 = AES-256-GCM (tag 16B appended), 2 = ChaCha20-Poly1305,
//!   else `plain` (payload clear + `tagpad` random bytes, `8-len` when len<8).
//!   AEAD nonce = the frame's first 12 bytes (unencrypted header).
//! * Outer — `direct`: TLS appdata record `[17 03 03 len:2BE]`;
//!   WS: `[0x82][0x80|len|(0xFE,len:2BE)][mask:4]` then the whole inner frame
//!   XOR-masked. Server→client frames arrive unmasked inside WS binaries.

use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex};

use aes_gcm::aead::{Aead as _, KeyInit as _};
use aes_gcm::{Aes256Gcm, Key as GcmKey, Nonce as GcmNonce};
use chacha20poly1305::{ChaCha20Poly1305, Nonce as ChNonce};
use salsa20::cipher::{KeyIvInit as _, StreamCipher as _};
use salsa20::{Key as SalsaKey, Salsa20};

use crate::backend::Server;
use crate::io_util::Stream;

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// `deletionMethod` choices (`initWithOptions:` isEqualToString arms).
const AEAD_PLAIN: u8 = 0;
const AEAD_AES_GCM: u8 = 1;
const AEAD_CHACHA: u8 = 2;

/// `transport` arms — `direct` is the TLS-record disguise.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
enum Transport {
    /// `hasRecordLayer=1` — fake TLS records on raw TCP.
    Direct,
    /// `hasRecordLayer=0, hasTLSLayer=0` — plain WebSocket.
    Websocket,
    /// `hasRecordLayer=0, hasTLSLayer=1` — WS over real TLS (CDN).
    Cdn,
}

/// `initWithOptions:` — the `pluginParam` dict decoded.
#[derive(Clone)]
pub struct Cfg {
    /// `streamTimeout` — session idle reaping (default 300s).
    pub stream_timeout: std::time::Duration,
    /// `uid` (base64) — the first 16 bytes go into clientInfo.
    uid: Vec<u8>,
    /// `publicKey` (base64) — the server's static X25519 public key.
    server_pub: [u8; 32],
    /// `serverName` or a uniform-random `alternativeNames[i]` (≥2 entries).
    server_name: String,
    /// `proxyMethod` — first 12 bytes into clientInfo (e.g. "shadowsocks").
    proxy_method: String,
    /// `decryptionMethod` → aeadMethod.
    aead: u8,
    /// `browser == "firefox"` picks the firefox fingerprint.
    firefox: bool,
    transport: Transport,
    /// The client's `decryptionMethod`-independent handshake cipher is
    /// always AES-256-GCM (the binary seals clientInfo with AES-GCM
    /// regardless of aeadMethod — `sub_100016F34` is the EVP aes-gcm call).
    _handshake_gcm: (),
}

impl Cfg {
    /// `initWithOptions:`'s `objectForKeyedSubscript:` reads.
    pub fn from_plugin_params(m: &serde_json::Map<String, serde_json::Value>) -> io::Result<Cfg> {
        let get = |k: &str| m.get(k);
        let s = |k: &str| get(k).and_then(|v| v.as_str()).unwrap_or("");
        // `streamTimeout` — floatValue, <=0 → 300.
        let st = get("streamTimeout").and_then(|v| v.as_f64()).unwrap_or(0.0);
        let stream_timeout = std::time::Duration::from_secs_f64(if st > 0.0 { st } else { 300.0 });
        // `uid`/`publicKey` are `dataWithBase64String:` decodes.
        let uid = b64_decode(s("uid")).unwrap_or_default();
        let pubv = b64_decode(s("publicKey")).unwrap_or_default();
        let mut server_pub = [0u8; 32];
        if pubv.len() != 32 {
            return Err(invalid(format!(
                "cloak: publicKey must decode to 32 bytes (got {})",
                pubv.len()
            )));
        }
        server_pub.copy_from_slice(&pubv);
        // `alternativeNames` NSArray ≥2 replaces serverName with a uniform pick.
        let mut server_name = s("serverName").to_string();
        if let Some(arr) = get("alternativeNames").and_then(|v| v.as_array()) {
            if arr.len() >= 2 {
                let idx = rand_u32(arr.len() as u32) as usize;
                if let Some(name) = arr[idx].as_str() {
                    server_name = name.to_string();
                }
            }
        }
        let aead = match s("decryptionMethod") {
            "aes-gcm" => AEAD_AES_GCM,
            "chacha20-poly1305" => AEAD_CHACHA,
            _ => AEAD_PLAIN,
        };
        let firefox = s("browser") == "firefox";
        let transport = match s("transport") {
            "websocket" => Transport::Websocket,
            "cdn" => Transport::Cdn,
            _ => Transport::Direct,
        };
        Ok(Cfg {
            stream_timeout,
            uid,
            server_pub,
            server_name,
            proxy_method: s("proxyMethod").to_string(),
            aead,
            firefox,
            transport,
            _handshake_gcm: (),
        })
    }
}

/// Minimal base64 (stdlib-free) — `+[NSData dataWithBase64String:]` accepts
/// standard alphabet with optional padding; unknown bytes fail the decode.
fn b64_decode(s: &str) -> Option<Vec<u8>> {
    fn val(b: u8) -> Option<u8> {
        match b {
            b'A'..=b'Z' => Some(b - b'A'),
            b'a'..=b'z' => Some(b - b'a' + 26),
            b'0'..=b'9' => Some(b - b'0' + 52),
            b'+' => Some(62),
            b'/' => Some(63),
            _ => None,
        }
    }
    let mut out = Vec::with_capacity(s.len() * 3 / 4);
    let mut acc = 0u32;
    let mut nbits = 0u32;
    for &b in s.as_bytes() {
        if b == b'=' || b == b'\n' || b == b'\r' || b == b' ' {
            continue;
        }
        let v = val(b)?;
        acc = (acc << 6) | v as u32;
        nbits += 6;
        if nbits >= 8 {
            nbits -= 8;
            out.push((acc >> nbits) as u8);
        }
    }
    Some(out)
}

fn b64_encode(d: &[u8]) -> String {
    const TBL: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut s = String::with_capacity(d.len().div_ceil(3) * 4);
    for c in d.chunks(3) {
        let n = (c[0] as u32) << 16
            | (c.get(1).copied().unwrap_or(0) as u32) << 8
            | c.get(2).copied().unwrap_or(0) as u32;
        s.push(TBL[(n >> 18) as usize & 63] as char);
        s.push(TBL[(n >> 12) as usize & 63] as char);
        s.push(if c.len() > 1 {
            TBL[(n >> 6) as usize & 63] as char
        } else {
            '='
        });
        s.push(if c.len() > 2 {
            TBL[n as usize & 63] as char
        } else {
            '='
        });
    }
    s
}

/// `arc4random_buf`/`arc4random_uniform` — `getrandom` bytes.
fn rand_bytes(n: usize) -> Vec<u8> {
    let mut v = vec![0u8; n];
    let _ = getrandom::fill(&mut v);
    v
}

fn rand_u32(bound: u32) -> u32 {
    if bound == 0 {
        return 0;
    }
    getrandom::u32().unwrap_or(0) % bound
}

/// The GREASE byte pair — `arc4random_buf(1)`; `b0 &= 0xF`;
/// `b1 = (16*orig)|0xA`. Wire order `[b0, b1]` — `0x0X 0xXA` exactly as the
/// binary writes it (NOT standard `?A?A` GREASE).
fn grease_pair() -> [u8; 2] {
    let r = rand_bytes(1)[0];
    [r & 0x0f, r.wrapping_mul(16) | 0x0a]
}

/// The ephemeral key material — `initWithOptions:`'s crypto block.
struct Keys {
    /// `random` — the ephemeral X25519 public key (32B).
    random: [u8; 32],
    /// `sharedSecret` — X25519(priv, server_pub).
    shared: [u8; 32],
    /// `sessionId` — ct[0:32].
    session_id: [u8; 32],
    /// `x25519KeyShare` — ct[32:48]‖tag[0:16].
    key_share: [u8; 32],
    /// `fullRaw` — pub‖ct‖tag (96B).
    full_raw: [u8; 96],
    /// Post-handshake: `sessionKey` = `salsaKey` (same 32B in the binary).
    session_key: Mutex<[u8; 32]>,
}

impl Keys {
    /// `crypto_scalarmult_base` + `crypto_scalarmult` + `sub_100016F34`
    /// (AES-256-GCM seal of the 48B uid‖clientInfo, nonce = pub[0:12]).
    fn new(cfg: &Cfg) -> Keys {
        let mut privk = [0u8; 32];
        privk.copy_from_slice(&rand_bytes(32));
        let secret = x25519_dalek::StaticSecret::from(privk);
        let pubk = x25519_dalek::PublicKey::from(&secret);
        let server = x25519_dalek::PublicKey::from(cfg.server_pub);
        let shared = secret.diffie_hellman(&server).to_bytes();
        // clientInfo48 = uid(16)‖clientInfo(32): proxyMethod[0:12],
        // aeadMethod, unixTime:8BE, arc4random:4BE, zeros.
        let mut info = [0u8; 48];
        let n = cfg.uid.len().min(16);
        info[..n].copy_from_slice(&cfg.uid[..n]);
        let pm = cfg.proxy_method.as_bytes();
        let n = pm.len().min(12);
        info[16..16 + n].copy_from_slice(&pm[..n]);
        info[28] = cfg.aead;
        let t = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .unwrap_or_default()
            .as_secs();
        info[29..37].copy_from_slice(&t.to_be_bytes());
        info[37..41].copy_from_slice(&rand_bytes(4));
        // nonce = pub[0:12]; seal → ct(48)‖tag(16).
        let mut nonce = [0u8; 12];
        nonce.copy_from_slice(&pubk.as_bytes()[..12]);
        let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&shared));
        let sealed = gcm
            .encrypt(GcmNonce::from_slice(&nonce), info.as_ref())
            .expect("gcm seal");
        let mut ct_tag = [0u8; 64];
        ct_tag.copy_from_slice(&sealed);
        let mut full_raw = [0u8; 96];
        full_raw[..32].copy_from_slice(pubk.as_bytes());
        full_raw[32..].copy_from_slice(&ct_tag);
        let mut session_id = [0u8; 32];
        session_id.copy_from_slice(&ct_tag[..32]);
        let mut key_share = [0u8; 32];
        key_share.copy_from_slice(&ct_tag[32..]);
        Keys {
            random: *pubk.as_bytes(),
            shared,
            session_id,
            key_share,
            full_raw,
            session_key: Mutex::new([0u8; 32]),
        }
    }
}

/// `composeClientHello` — handshake body (record layer added after).
/// Returns bytes starting at `01` (client_hello).
fn compose_client_hello(k: &Keys, cfg: &Cfg) -> Vec<u8> {
    let mut d = Vec::with_capacity(560);
    d.push(0x01); // client_hello
    d.extend_from_slice(&[0x00, 0x01, 0xfc]); // stale hs_len literal (binary constant)
    d.extend_from_slice(&[0x03, 0x03]); // legacy_version
    d.extend_from_slice(&k.random); // 32B = ephemeral pubkey
    d.push(0x20); // session_id len
    d.extend_from_slice(&k.session_id); // ct[0:32]
                                        // cipher suites — firefox or chrome list (first slot is GREASE in chrome).
    if cfg.firefox {
        d.extend_from_slice(&[0x00, 0x24]); // 36B
                                            // 13 01 13 03 13 02 C0 2B C0 2F CC A9 CC A8 C0 2C C0 30
                                            // C0 0A C0 09 C0 13 C0 14 00 33 00 39 00 2F 00 35 00 0A
        d.extend_from_slice(&[
            0x13, 0x01, 0x13, 0x03, 0x13, 0x02, 0xC0, 0x2B, 0xC0, 0x2F, 0xCC, 0xA9, 0xCC, 0xA8,
            0xC0, 0x2C, 0xC0, 0x30, 0xC0, 0x0A, 0xC0, 0x09, 0xC0, 0x13, 0xC0, 0x14, 0x00, 0x33,
            0x00, 0x39, 0x00, 0x2F, 0x00, 0x35, 0x00, 0x0A,
        ]);
    } else {
        d.extend_from_slice(&[0x00, 0x22]); // 34B
        let g = grease_pair();
        d.extend_from_slice(&g); // GREASE suite
        d.extend_from_slice(&[
            0x13, 0x01, 0x13, 0x02, 0x13, 0x03, 0xC0, 0x2B, 0xC0, 0x2F, 0xC0, 0x2C, 0xC0, 0x30,
            0xCC, 0xA9, 0xCC, 0xA8, 0xC0, 0x13, 0xC0, 0x14, 0x00, 0x9C, 0x00, 0x9D, 0x00, 0x2F,
            0x00, 0x35, 0x00, 0x0A,
        ]);
    }
    d.push(0x01); // compression_methods len
    d.push(0x00); // null
    let ext_len_at = d.len();
    d.extend_from_slice(&[0x00, 0x00]); // extensions len — patched below
    if cfg.firefox {
        firefox_exts(&mut d, k, cfg);
    } else {
        chrome_exts(&mut d, k, cfg);
    }
    let ext_len = (d.len() - ext_len_at - 2) as u16;
    d[ext_len_at] = (ext_len >> 8) as u8;
    d[ext_len_at + 1] = ext_len as u8;
    // `addRecordLayer` — prepend `16 03 01 len:2BE`.
    let total = d.len() as u16;
    let mut out = Vec::with_capacity(5 + d.len());
    out.extend_from_slice(&[0x16, 0x03, 0x01, (total >> 8) as u8, total as u8]);
    out.extend_from_slice(&d);
    out
}

/// `addExtensionRecord:` — `type:2 + len:2BE + body` (zero-fill when
/// `body` is `None`, matching `increaseLengthBy:`).
fn ext(d: &mut Vec<u8>, ty: [u8; 2], body: Option<&[u8]>, pad_len: usize) {
    d.extend_from_slice(&ty);
    let n = body.map(|b| b.len()).unwrap_or(pad_len) as u16;
    d.extend_from_slice(&n.to_be_bytes());
    match body {
        Some(b) => d.extend_from_slice(b),
        None => d.resize(d.len() + pad_len, 0),
    }
}

/// `sni` — `[len+3:2BE][0x00][len:2BE][serverName]` (a whole
/// server_name_list: list_len ‖ type ‖ name_len ‖ name).
fn sni_field(cfg: &Cfg) -> Vec<u8> {
    let name = cfg.server_name.as_bytes();
    let mut s = Vec::with_capacity(5 + name.len());
    let l = (name.len() + 3) as u16;
    s.extend_from_slice(&l.to_be_bytes());
    s.push(0x00);
    s.extend_from_slice(&(name.len() as u16).to_be_bytes());
    s.extend_from_slice(name);
    s
}

/// `composeChromeExtensions` — the exact Chrome fingerprint, GREASE first.
fn chrome_exts(d: &mut Vec<u8>, k: &Keys, cfg: &Cfg) {
    let g = grease_pair();
    ext(d, g, None, 0); // GREASE ext, empty body
    let sni_at = d.len();
    let sni = sni_field(cfg);
    ext(d, [0x00, 0x00], Some(&sni), 0); // SNI
    let sni_end = d.len();
    ext(d, [0x00, 0x17], None, 0); // extended_master_secret
    ext(d, [0xff, 0x01], Some(&[0x00]), 0); // renegotiation_info
                                            // supported_groups: `00 08` + GREASE + x25519+p256+p384.
    let g = grease_pair();
    ext(
        d,
        [0x00, 0x0a],
        Some(&[0x00, 0x08, g[0], g[1], 0x00, 0x1d, 0x00, 0x17, 0x00, 0x18]),
        0,
    );
    ext(d, [0x00, 0x0b], Some(&[0x01, 0x00]), 0); // ec_point_formats
    ext(d, [0x00, 0x23], None, 0); // session_ticket
    ext(
        d,
        [0x00, 0x10],
        Some(&[
            0x00, 0x0c, 0x02, b'h', b'2', 0x08, b'h', b't', b't', b'p', b'/', b'1', b'.', b'1',
        ]),
        0,
    ); // ALPN
    ext(d, [0x00, 0x05], Some(&[0x01, 0x00, 0x00, 0x00, 0x00]), 0); // status_request
    ext(
        d,
        [0x00, 0x0d],
        Some(&[
            0x00, 0x12, 0x04, 0x03, 0x08, 0x04, 0x04, 0x01, 0x05, 0x03, 0x08, 0x05, 0x05, 0x01,
            0x08, 0x06, 0x06, 0x01, 0x02, 0x01,
        ]),
        0,
    ); // signature_algorithms
    ext(d, [0x00, 0x12], None, 0); // signed_certificate_timestamp
                                   // key_share: `00 29` + GREASE share(grp, len1, key 00) + `001D 0020` + key.
    let g = grease_pair();
    let mut ks = Vec::with_capacity(43);
    ks.extend_from_slice(&[
        0x00, 0x29, g[0], g[1], 0x00, 0x01, 0x00, 0x00, 0x1d, 0x00, 0x20,
    ]);
    ks.extend_from_slice(&k.key_share);
    ext(d, [0x00, 0x33], Some(&ks), 0);
    ext(d, [0x00, 0x2d], Some(&[0x01, 0x01]), 0); // psk_key_exchange_modes
                                                  // supported_versions: `0A` + GREASE + 0304 0303 0302 0301.
    let g = grease_pair();
    ext(
        d,
        [0x00, 0x2b],
        Some(&[
            0x0a, g[0], g[1], 0x03, 0x04, 0x03, 0x03, 0x03, 0x02, 0x03, 0x01,
        ]),
        0,
    );
    let g = grease_pair();
    ext(d, g, Some(&[0x00]), 0); // trailing GREASE ext, 1B body
                                 // padding — `225 - (sni ext total)`; `v5 - v12 + 225`.
    let sni_ext_total = sni_end - sni_at;
    let pad = 225i64 - sni_ext_total as i64;
    let pad = if pad > 0 { pad as usize } else { 0 };
    ext(d, [0x00, 0x15], None, pad);
}

/// `composeFirefoxExtensions` — the firefox fingerprint.
fn firefox_exts(d: &mut Vec<u8>, k: &Keys, cfg: &Cfg) {
    let sni = sni_field(cfg);
    ext(d, [0x00, 0x00], Some(&sni), 0); // SNI
    ext(d, [0x00, 0x17], None, 0); // extended_master_secret
    ext(d, [0xff, 0x01], Some(&[0x00]), 0); // renegotiation_info
                                            // supported_groups: `00 0C` + 1D 17 18 19 + ffdhe2048/3072.
    ext(
        d,
        [0x00, 0x0a],
        Some(&[
            0x00, 0x0c, 0x00, 0x1d, 0x00, 0x17, 0x00, 0x18, 0x00, 0x19, 0x01, 0x00, 0x01, 0x01,
        ]),
        0,
    );
    ext(d, [0x00, 0x0b], Some(&[0x01, 0x00]), 0);
    ext(d, [0x00, 0x23], None, 0);
    ext(
        d,
        [0x00, 0x10],
        Some(&[
            0x00, 0x0c, 0x02, b'h', b'2', 0x08, b'h', b't', b't', b'p', b'/', b'1', b'.', b'1',
        ]),
        0,
    );
    ext(d, [0x00, 0x05], Some(&[0x01, 0x00, 0x00, 0x00, 0x00]), 0);
    // key_share FF: `00 69` + x25519(key_share blob) + `00 17 00 41` + 65B rand.
    let mut ks = Vec::with_capacity(107);
    ks.extend_from_slice(&[0x00, 0x69, 0x00, 0x1d, 0x00, 0x20]);
    ks.extend_from_slice(&k.key_share);
    ks.extend_from_slice(&[0x00, 0x17, 0x00, 0x41]);
    ks.extend_from_slice(&rand_bytes(65));
    ext(d, [0x00, 0x33], Some(&ks), 0);
    // supported_versions: `08` + 0304 0303 0302 0301 (no GREASE).
    ext(
        d,
        [0x00, 0x2b],
        Some(&[0x08, 0x03, 0x04, 0x03, 0x03, 0x03, 0x02, 0x03, 0x01]),
        0,
    );
    // signature_algorithms FF list (22B).
    ext(
        d,
        [0x00, 0x0d],
        Some(&[
            0x00, 0x16, 0x04, 0x03, 0x05, 0x03, 0x06, 0x03, 0x08, 0x04, 0x08, 0x05, 0x08, 0x06,
            0x04, 0x01, 0x05, 0x01, 0x06, 0x01, 0x02, 0x03, 0x02, 0x01,
        ]),
        0,
    );
    ext(d, [0x00, 0x2d], Some(&[0x01, 0x01]), 0); // psk_key_exchange_modes
    ext(d, [0x00, 0x1c], Some(&[0x40, 0x01]), 0); // record_size_limit
                                                  // padding — `163 - sni.len` where `sni` is the full field (5+name).
    let pad = 163i64 - sni.len() as i64;
    let pad = if pad > 0 { pad as usize } else { 0 };
    ext(d, [0x00, 0x15], None, pad);
}

// ============================================================================
// Frame codec — `writePayload:streamId:closing:` / `readFrameData:`.
// ============================================================================

/// salsa20 the 14B inner header in place; nonce = last 8B of `tail`
/// (`crypto_stream_salsa20_xor(...,14, len+payload-8, salsaKey)`).
fn salsa_hdr(hdr: &mut [u8; 14], tail: &[u8], key: &[u8; 32]) {
    debug_assert!(tail.len() >= 8);
    let mut nonce = [0u8; 8];
    nonce.copy_from_slice(&tail[tail.len() - 8..]);
    let mut c = Salsa20::new(SalsaKey::from_slice(key), &nonce.into());
    c.apply_keystream(hdr);
}

/// The `sequenceIds` dict — per-stream u64 counter; `closing` removes.
struct Seqs(Mutex<HashMap<u32, u64>>);

impl Seqs {
    fn new() -> Seqs {
        Seqs(Mutex::new(HashMap::new()))
    }
    /// `v24 = seq[sid]` goes into the field either way — closing removes
    /// the entry, live writes back `v24 + 1`.
    fn take(&self, sid: u32, closing: bool) -> u64 {
        let mut m = self.0.lock().unwrap();
        if closing {
            m.remove(&sid).unwrap_or(0)
        } else {
            let n = m.get(&sid).copied().unwrap_or(0);
            m.insert(sid, n + 1);
            n
        }
    }
    fn clear(&self, sid: u32) {
        self.0.lock().unwrap().remove(&sid);
    }
}

/// `writePayload:streamId:closing:` — returns the bytes to put on the wire.
fn write_frame(
    k: &Keys,
    record_layer: bool,
    aead: u8,
    seqs: &Seqs,
    sid: u32,
    closing: bool,
    payload: &[u8],
) -> Vec<u8> {
    // `v9` — the taglen/padlen byte and the trailing region it sizes.
    let tagpad = if aead != AEAD_PLAIN {
        16usize
    } else if payload.len() > 7 {
        0
    } else {
        8 - payload.len()
    };
    let mut inner = Vec::with_capacity(14 + payload.len() + tagpad);
    let seq = seqs.take(sid, closing);
    inner.extend_from_slice(&sid.to_be_bytes());
    inner.extend_from_slice(&seq.to_be_bytes());
    inner.push(if closing { 1 } else { 0 });
    inner.push(tagpad as u8);
    match aead {
        AEAD_AES_GCM => {
            // nonce = the 12 unencrypted header bytes.
            let mut nonce = [0u8; 12];
            nonce.copy_from_slice(&inner[..12]);
            let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(
                &k.session_key.lock().unwrap()[..],
            ));
            inner.extend_from_slice(
                &gcm.encrypt(GcmNonce::from_slice(&nonce), payload)
                    .unwrap_or_else(|_| payload.to_vec()),
            );
        }
        AEAD_CHACHA => {
            let mut nonce = [0u8; 12];
            nonce.copy_from_slice(&inner[..12]);
            let c = ChaCha20Poly1305::new(chacha20poly1305::Key::from_slice(
                &k.session_key.lock().unwrap()[..],
            ));
            inner.extend_from_slice(
                &c.encrypt(ChNonce::from_slice(&nonce), payload)
                    .unwrap_or_else(|_| payload.to_vec()),
            );
        }
        _ => {
            inner.extend_from_slice(payload);
            inner.extend_from_slice(&rand_bytes(tagpad));
        }
    }
    // salsa the 14B header; nonce = last 8B of the payload region.
    let mut hdr = [0u8; 14];
    hdr.copy_from_slice(&inner[..14]);
    let key = *k.session_key.lock().unwrap();
    salsa_hdr(&mut hdr, &inner[14..], &key);
    inner[..14].copy_from_slice(&hdr);
    // outer layer.
    if record_layer {
        let total = inner.len() as u16;
        let mut out = Vec::with_capacity(5 + inner.len());
        out.extend_from_slice(&[0x17, 0x03, 0x03, (total >> 8) as u8, total as u8]);
        out.extend_from_slice(&inner);
        out
    } else {
        // WS masked binary frame: `0x82`, len byte (|0x80), mask, masked body.
        let mut out = Vec::with_capacity(8 + inner.len());
        out.push(0x82);
        if inner.len() <= 0x7d {
            out.push(0x80 | inner.len() as u8);
        } else if inner.len() <= 0xffff {
            out.push(0xfe);
            out.extend_from_slice(&(inner.len() as u16).to_be_bytes());
        } else {
            out.push(0x80); // binary's degenerate >64K arm: len byte 0x80
        }
        // `arc4random_uniform(0xFFFF)` → 4B mask; body XORed from v34 on.
        let mut mask = [0u8; 4];
        mask.copy_from_slice(&rand_bytes(4));
        out.extend_from_slice(&mask);
        for (i, b) in inner.iter().enumerate() {
            out.push(b ^ mask[i & 3]);
        }
        out
    }
}

/// `readFrameData:` — parse an inner frame body (`DLWCloakFrame`).
/// `data` = the record/WS payload (inner frame). Returns
/// `(streamId, closing, payload)`; `Err` = AEAD verify failed → drop.
fn read_frame(k: &Keys, aead: u8, data: &[u8]) -> Option<(u32, bool, Vec<u8>)> {
    if data.len() < 14 + 8 {
        return None;
    }
    let mut hdr = [0u8; 14];
    hdr.copy_from_slice(&data[..14]);
    let key = *k.session_key.lock().unwrap();
    salsa_hdr(&mut hdr, &data[14..], &key);
    let sid = u32::from_be_bytes([hdr[0], hdr[1], hdr[2], hdr[3]]);
    let closing = hdr[12] != 0;
    let tagpad = hdr[13] as usize;
    let body = &data[14..];
    let payload = match aead {
        AEAD_AES_GCM => {
            let mut nonce = [0u8; 12];
            nonce.copy_from_slice(&hdr[..12]);
            let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&key));
            gcm.decrypt(GcmNonce::from_slice(&nonce), body).ok()?
        }
        AEAD_CHACHA => {
            let mut nonce = [0u8; 12];
            nonce.copy_from_slice(&hdr[..12]);
            let c = ChaCha20Poly1305::new(chacha20poly1305::Key::from_slice(&key));
            c.decrypt(ChNonce::from_slice(&nonce), body).ok()?
        }
        _ => {
            let n = body.len().saturating_sub(tagpad);
            body[..n].to_vec()
        }
    };
    Some((sid, closing, payload))
}

/// `readFrameLength:` — u16 BE at offset 3 of a 5B record header.
fn record_len(hdr5: &[u8]) -> usize {
    u16::from_be_bytes([hdr5[3], hdr5[4]]) as usize
}

/// `isTLSHandshake:` — exactly three length-prefixed TLS records.
fn is_tls_handshake(buf: &[u8]) -> bool {
    if buf.len() < 5 {
        return false;
    }
    let l1 = record_len(buf);
    if l1 + 5 > buf.len() || l1 + 10 > buf.len() {
        return false;
    }
    let l2 = record_len(&buf[l1 + 5..]);
    if l1 + l2 + 15 > buf.len() {
        return false;
    }
    let l3 = record_len(&buf[l1 + l2 + 10..]);
    l1 + l2 + 15 + l3 == buf.len()
}

/// `readTLSHandshake:` — derive the session keys from the 3-record reply.
fn read_tls_handshake(k: &Keys, resp: &[u8]) -> bool {
    if resp.len() < 0x79 {
        return false;
    }
    // nonce = resp[11:23]; open-input = resp[23:43] ‖ resp[89:117].
    let mut input = Vec::with_capacity(48);
    input.extend_from_slice(&resp[23..43]);
    input.extend_from_slice(&resp[89..117]);
    let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&k.shared));
    let pt = match gcm.decrypt(GcmNonce::from_slice(&resp[11..23]), input.as_ref()) {
        Ok(p) => p,
        Err(_) => return false,
    };
    let n = pt.len().min(32);
    k.session_key.lock().unwrap()[..n].copy_from_slice(&pt[..n]);
    true
}

/// `isWebsocketHandshake:` — `\r\n\r\n` present and exactly 66B total tail.
fn ws_handshake_len(buf: &[u8]) -> Option<usize> {
    let pos = find_crlfcrlf(buf)?;
    if buf.len() == pos + 66 {
        Some(pos)
    } else {
        None
    }
}

fn find_crlfcrlf(buf: &[u8]) -> Option<usize> {
    buf.windows(4).position(|w| w == b"\r\n\r\n")
}

/// `readWebsocketHandshake:` — the 62B trailer is a WS binary frame
/// `[0x82][0x3C][nonce:12][ct:32][tag:16]`; `b0&0xF==2`, `b1&0x7F==0x3C`.
fn read_ws_handshake(k: &Keys, resp: &[u8]) -> bool {
    let pos = match find_crlfcrlf(resp) {
        Some(p) => p,
        None => return false,
    };
    let body = &resp[pos + 4..];
    if body.len() != 62 || body[0] & 0x0f != 2 || body[1] & 0x7f != 0x3c {
        return false;
    }
    let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&k.shared));
    let pt = match gcm.decrypt(GcmNonce::from_slice(&body[2..14]), body[14..62].as_ref()) {
        Ok(p) => p,
        Err(_) => return false,
    };
    let n = pt.len().min(32);
    k.session_key.lock().unwrap()[..n].copy_from_slice(&pt[..n]);
    true
}

/// The WS upgrade request — `tcpSocket:didConnectToHost:`'s format string.
/// `Hidden:` is `fullRaw` printed as `NSData`'s hex description.
fn ws_handshake_req(k: &Keys, cfg: &Cfg, srv: &Server) -> String {
    let key = b64_encode(&rand_bytes(16));
    // Host: serverName → host, plus :port when it differs from the
    // TLS-layer default (443 with TLS, 80 without).
    let mut host = cfg.server_name.clone();
    if host.is_empty() {
        host = srv.host.clone();
    }
    let default_port = if cfg.transport == Transport::Cdn {
        443
    } else {
        80
    };
    if srv.port != default_port {
        host = format!("{host}:{}", srv.port);
    }
    format!(
        "GET / HTTP/1.1\r\nHost: {host}\r\nUser-Agent: Mozilla/5.0\r\n\
         Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\
         Connection: Upgrade\r\nHidden: {}\r\nUpgrade: websocket\r\n\r\n",
        nsdata_desc(&k.full_raw)
    )
}

/// `NSData.description` — `<` + 4-byte hex groups separated by spaces + `>`.
fn nsdata_desc(d: &[u8]) -> String {
    let mut s = String::with_capacity(d.len() * 2 + d.len() / 4 + 2);
    s.push('<');
    for (i, b) in d.iter().enumerate() {
        if i > 0 && i % 4 == 0 {
            s.push(' ');
        }
        s.push_str(&format!("{b:02x}"));
    }
    s.push('>');
    s
}

// ============================================================================
// Session — `DLWCloakSession`: one transport conn, streams = Cloak frames.
// ============================================================================

use std::collections::VecDeque;
use std::net::UdpSocket;

struct Core {
    state: Mutex<State>,
    avail: Condvar,
    wr: Mutex<WriteCore>,
    next_sid: Mutex<u32>,
    keys: Keys,
    aead: u8,
    record_layer: bool,
    seqs: Seqs,
}

struct State {
    queues: HashMap<u32, VecDeque<u8>>,
    wakes: HashMap<u32, UdpSocket>,
    ended: std::collections::HashSet<u32>,
    dead: Option<String>,
    idle_since: Option<std::time::Instant>,
    reuse_times: u64,
}

struct WriteCore {
    io: Box<dyn Stream>,
    dead: bool,
}

/// One Cloak session = one transport connection (record-layer TLS disguise
/// or WS) carrying salsa/AEAD-framed streams.
pub struct Session {
    core: Arc<Core>,
}

/// Inbound WS demux state — `didReadData` tags 6/7/8/9/10.
#[derive(Clone, Copy)]
enum WsState {
    /// Need the 2B WS header.
    Hdr,
    /// Need the 2B extended length; `binary` picks the target tag.
    ExtLen { binary: bool },
    /// Need `n` payload bytes; `binary` picks the target tag.
    Body { n: usize, binary: bool },
}

/// Inbound record-layer state — tags 3/4 (hdr5 then record payload).
#[derive(Clone, Copy)]
enum RdState {
    RecordHdr,
    RecordBody { n: usize },
    Ws(WsState),
}

/// `didReadData:` — the pump: read transport, run the state machine,
/// deliver `(streamId, payload|closing)` into per-stream queues.
fn pump(mut io: Box<dyn Stream>, core: Arc<Core>, mut rd: RdState) {
    let mut tmp = [0u8; 16 * 1024];
    let mut ws_frame = Vec::new();
    loop {
        if core.state.lock().unwrap().dead.is_some() {
            return;
        }
        let n = match io.read(&mut tmp) {
            Ok(0) => {
                die(&core, "cloak session EOF".into());
                return;
            }
            Ok(n) => n,
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                if let Some(sock) = io.poll_socket() {
                    let mut fds = [crate::poller::PollFd::new(sock, crate::poller::POLLIN)];
                    let _ = crate::poller::poll(&mut fds, 5000);
                } else {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                continue;
            }
            Err(e) => {
                die(&core, e.to_string());
                return;
            }
        };
        let mut st = core.state.lock().unwrap();
        for &b in &tmp[..n] {
            // Byte-at-a-time state machine — the binary reads exact
            // `readDataToLength` chunks; a buffer collect is equivalent.
            match rd {
                RdState::RecordHdr => {
                    ws_frame.push(b);
                    if ws_frame.len() == 5 {
                        rd = RdState::RecordBody {
                            n: record_len(&ws_frame),
                        };
                        ws_frame.clear();
                    }
                }
                RdState::RecordBody { n } => {
                    ws_frame.push(b);
                    if ws_frame.len() == n {
                        deliver(&core, &mut st, &ws_frame);
                        ws_frame.clear();
                        rd = RdState::RecordHdr;
                    }
                }
                RdState::Ws(s) => match s {
                    WsState::Hdr => {
                        ws_frame.push(b);
                        if ws_frame.len() == 2 {
                            let opcode = ws_frame[0] & 0x0f;
                            let l = ws_frame[1] & 0x7f;
                            let binary = opcode == 2;
                            if l == 126 {
                                rd = RdState::Ws(WsState::ExtLen { binary });
                            } else if l == 0 {
                                if !binary {
                                    st.dead = Some("websocket final".into());
                                    core.avail.notify_all();
                                    return;
                                }
                                rd = RdState::Ws(WsState::Hdr);
                            } else {
                                rd = RdState::Ws(WsState::Body {
                                    n: l as usize,
                                    binary,
                                });
                            }
                            ws_frame.clear();
                        }
                    }
                    WsState::ExtLen { binary } => {
                        ws_frame.push(b);
                        if ws_frame.len() == 2 {
                            let n = u16::from_be_bytes([ws_frame[0], ws_frame[1]]) as usize;
                            rd = if n == 0 {
                                if !binary {
                                    st.dead = Some("websocket final".into());
                                    core.avail.notify_all();
                                    return;
                                }
                                RdState::Ws(WsState::Hdr)
                            } else {
                                RdState::Ws(WsState::Body { n, binary })
                            };
                            ws_frame.clear();
                        }
                    }
                    WsState::Body { n, binary } => {
                        ws_frame.push(b);
                        if ws_frame.len() == n {
                            if binary {
                                deliver(&core, &mut st, &ws_frame);
                            } else if !deliver_final(&core, &mut st, &ws_frame) {
                                st.dead = Some("websocket final".into());
                                core.avail.notify_all();
                                return;
                            }
                            ws_frame.clear();
                            rd = RdState::Ws(WsState::Hdr);
                        }
                    }
                },
            }
            if st.dead.is_some() {
                core.avail.notify_all();
                return;
            }
        }
        core.avail.notify_all();
        drop(st);
    }
}

fn die(core: &Core, reason: String) {
    let mut st = core.state.lock().unwrap();
    st.dead = Some(reason);
    core.avail.notify_all();
}

/// `didReadData:withStreamId:`/`didDisconnectWithStreamId:` delivery.
fn deliver(core: &Core, st: &mut State, frame: &[u8]) {
    if let Some((sid, closing, payload)) = read_frame(&core.keys, core.aead, frame) {
        // tag 9: `payload.length` nonzero → `didReadData`; only an EMPTY
        // payload then consults `closing` → `didDisconnectWithStreamId:`.
        if !payload.is_empty() {
            // Stream ids are client-allocated; a frame for an unknown id is
            // dropped, matching the manager's streamId lookup.
            if let Some(q) = st.queues.get_mut(&sid) {
                q.extend(&payload);
                if let Some(w) = st.wakes.get(&sid) {
                    let _ = w.send(&[1]);
                }
            }
        } else if closing {
            st.ended.insert(sid);
            core.seqs.clear(sid);
            if let Some(w) = st.wakes.get(&sid) {
                let _ = w.send(&[1]);
            }
        }
    }
}

/// tag 10: a non-binary WS body is still run through `readFrameData:` —
/// a frame that parses ends that stream; anything else disconnects the
/// session (`websocket final`).
fn deliver_final(core: &Core, st: &mut State, frame: &[u8]) -> bool {
    if let Some((sid, _, _)) = read_frame(&core.keys, core.aead, frame) {
        st.ended.insert(sid);
        core.seqs.clear(sid);
        if let Some(w) = st.wakes.get(&sid) {
            let _ = w.send(&[1]);
        }
        true
    } else {
        false
    }
}

impl Session {
    /// `initWithDelegate:address:server:queue:sessionId:` +
    /// `didConnectToHost:` — connect, send the handshake, parse the reply.
    /// `io` must already reach the server (TCP or, for `cdn`, TLS-over-TCP).
    /// `srv` supplies the WS Host/port only.
    pub fn connect(io: Box<dyn Stream>, cfg: &Cfg, srv: &Server) -> io::Result<Arc<Session>> {
        let keys = Keys::new(cfg);
        let mut io = io;
        // The handshake — record-layer CH or the WS upgrade request.
        let rd = if cfg.transport == Transport::Direct {
            let hello = compose_client_hello(&keys, cfg);
            io.write_all(&hello)?;
            // Accumulate until `isTLSHandshake` (3 records) or the 0x1000 cap.
            let mut buf = Vec::new();
            let mut tmp = [0u8; 2048];
            let ok = loop {
                if buf.len() > 0x1000 {
                    break false;
                }
                match io.read(&mut tmp) {
                    Ok(0) => break false,
                    Ok(n) => {
                        buf.extend_from_slice(&tmp[..n]);
                        if is_tls_handshake(&buf) {
                            break true;
                        }
                    }
                    Err(_) => break false,
                }
            };
            if !ok || !read_tls_handshake(&keys, &buf) {
                return Err(invalid("cloak: TLS handshake failed".into()));
            }
            RdState::RecordHdr
        } else {
            let req = ws_handshake_req(&keys, cfg, srv);
            io.write_all(req.as_bytes())?;
            let mut buf = Vec::new();
            let mut tmp = [0u8; 2048];
            let ok = loop {
                if buf.len() > 0x1000 {
                    break false;
                }
                match io.read(&mut tmp) {
                    Ok(0) => break false,
                    Ok(n) => {
                        buf.extend_from_slice(&tmp[..n]);
                        if ws_handshake_len(&buf).is_some() {
                            break true;
                        }
                    }
                    Err(_) => break false,
                }
            };
            if !ok || !read_ws_handshake(&keys, &buf) {
                return Err(invalid("cloak: websocket handshake failed".into()));
            }
            RdState::Ws(WsState::Hdr)
        };
        let rd_io = io.dup()?;
        let sess = Arc::new(Session {
            core: Arc::new(Core {
                state: Mutex::new(State {
                    queues: HashMap::new(),
                    wakes: HashMap::new(),
                    ended: std::collections::HashSet::new(),
                    dead: None,
                    // `idleSince` stays 0 until the first emptied session.
                    idle_since: None,
                    reuse_times: 0,
                }),
                avail: Condvar::new(),
                wr: Mutex::new(WriteCore { io, dead: false }),
                next_sid: Mutex::new(1),
                keys,
                aead: cfg.aead,
                record_layer: cfg.transport == Transport::Direct,
                seqs: Seqs::new(),
            }),
        });
        let pump_core = sess.core.clone();
        std::thread::Builder::new()
            .name("cloak-pump".into())
            .spawn(move || pump(rd_io, pump_core, rd))?;
        Ok(sess)
    }

    pub fn usable(&self) -> bool {
        let st = self.core.state.lock().unwrap();
        let wr = self.core.wr.lock().unwrap();
        st.dead.is_none() && !wr.dead
    }

    /// `DLWMuxManager nextStreamId` — per-session u32 stream ids.
    fn alloc_sid(&self) -> u32 {
        let mut n = self.core.next_sid.lock().unwrap();
        let st = self.core.state.lock().unwrap();
        loop {
            let sid = *n;
            *n = n.wrapping_add(1);
            if sid == 0 || st.queues.contains_key(&sid) {
                continue;
            }
            return sid;
        }
    }

    /// `addStream:` — register the stream; the first write goes out as a
    /// normal (non-closing) frame with seq 0 (no New-frame equivalent —
    /// a stream exists by virtue of its first frame's streamId).
    pub fn open(self: &Arc<Self>) -> io::Result<CloakStream> {
        let sid = self.alloc_sid();
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
        {
            let mut st = self.core.state.lock().unwrap();
            st.queues.insert(sid, VecDeque::new());
            st.wakes.insert(sid, wake_wr);
            st.idle_since = None;
            st.reuse_times = st.reuse_times.saturating_add(1);
        }
        Ok(CloakStream {
            shared: Arc::new(StreamShared {
                sess: self.clone(),
                sid,
                ended: AtomicBool::new(false),
                nb: AtomicBool::new(false),
            }),
            wake_rd,
        })
    }

    fn write_frame(&self, sid: u32, closing: bool, payload: &[u8]) -> io::Result<()> {
        let frame = write_frame(
            &self.core.keys,
            self.core.record_layer,
            self.core.aead,
            &self.core.seqs,
            sid,
            closing,
            payload,
        );
        let mut wr = self.core.wr.lock().unwrap();
        if wr.dead {
            return Err(broken("cloak session closed"));
        }
        match wr.io.write_all(&frame) {
            Ok(()) => {
                self.core.state.lock().unwrap().idle_since = None;
                Ok(())
            }
            Err(e) => {
                wr.dead = true;
                Err(e)
            }
        }
    }

    fn end_stream(&self, sid: u32) {
        let mut st = self.core.state.lock().unwrap();
        st.queues.remove(&sid);
        st.ended.remove(&sid);
        st.wakes.remove(&sid);
        if st.queues.is_empty() {
            st.idle_since = Some(std::time::Instant::now());
        }
        self.core.avail.notify_all();
    }

    /// `total` — live stream count.
    pub fn stream_count(&self) -> usize {
        self.core.state.lock().unwrap().queues.len()
    }

    /// `isFull` — `total > 7` live streams.
    pub fn is_full(&self) -> bool {
        self.stream_count() > 7
    }

    /// `isSessionTimeout` — `lastActive` idle for `streamTimeout`.
    pub fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        match self.core.state.lock().unwrap().idle_since {
            Some(t) => t.elapsed() >= timeout,
            None => false,
        }
    }
}

struct StreamShared {
    sess: Arc<Session>,
    sid: u32,
    ended: AtomicBool,
    nb: AtomicBool,
}

impl Drop for StreamShared {
    fn drop(&mut self) {
        if !self.ended.swap(true, Ordering::SeqCst) {
            let _ = self.sess.write_frame(self.sid, true, &[]);
        }
        self.sess.end_stream(self.sid);
    }
}

/// `DLWMuxConnection` over a cloak stream.
pub struct CloakStream {
    shared: Arc<StreamShared>,
    wake_rd: UdpSocket,
}

impl CloakStream {
    fn drain_wake(&self) {
        let mut sink = [0u8; 512];
        while self.wake_rd.recv(&mut sink).is_ok() {}
    }
}

impl Read for CloakStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let sh = &self.shared;
        let mut st = sh.sess.core.state.lock().unwrap();
        loop {
            if let Some(q) = st.queues.get_mut(&sh.sid) {
                let n = q.len().min(buf.len());
                for (i, b) in q.drain(..n).enumerate() {
                    buf[i] = b;
                }
                if n > 0 {
                    if q.is_empty() {
                        self.drain_wake();
                    }
                    sh.sess.core.avail.notify_all();
                    return Ok(n);
                }
            }
            if st.ended.contains(&sh.sid) || !st.queues.contains_key(&sh.sid) {
                self.drain_wake();
                return Ok(0);
            }
            if let Some(reason) = &st.dead {
                let reason = reason.clone();
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if sh.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = sh.sess.core.avail.wait(st).unwrap();
        }
    }
}

impl Write for CloakStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let sh = &self.shared;
        if sh.ended.load(Ordering::SeqCst) {
            return Err(broken("cloak stream ended"));
        }
        sh.sess.write_frame(sh.sid, false, buf)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

impl Stream for CloakStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(CloakStream {
            shared: self.shared.clone(),
            wake_rd: self.wake_rd.try_clone()?,
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let sh = &self.shared;
        if !sh.ended.swap(true, Ordering::SeqCst) {
            sh.sess.write_frame(sh.sid, true, &[])?;
        }
        Ok(())
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.shared.nb.store(on, Ordering::SeqCst);
        Ok(())
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
    }
}

fn broken(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, msg.to_string())
}

/// `sessionWithServer:` — TCP connect + (cdn: TLS wrap) + `Session::connect`.
pub fn connect(srv: &Server, cfg: &Cfg) -> io::Result<Arc<Session>> {
    let addr = crate::dns_tunnel::resolve_dial(&srv.dial_host(), srv.final_port())?
        .into_iter()
        .next()
        .ok_or_else(|| invalid(format!("{}:{} resolves to nothing", srv.host, srv.port)))?;
    let tcp = std::net::TcpStream::connect_timeout(&addr, std::time::Duration::from_secs(5))?;
    let io: Box<dyn Stream> = Box::new(crate::io_util::TcpStreamBox::new(tcp));
    let io = if cfg.transport == Transport::Cdn {
        // `hasTLSLayer` — real TLS under the WS handshake (pinned public
        // roots like every other backend path).
        let roots = Arc::new(crate::tls::public_roots());
        let sni = if cfg.server_name.is_empty() {
            srv.host.clone()
        } else {
            cfg.server_name.clone()
        };
        Box::new(crate::tls::connect_over_resolved(
            io,
            &sni,
            &srv.host,
            roots,
            &[],
            srv.allow_insecure,
            &srv.fragment_cfg(),
            srv.pin_sha256(),
            srv.client_auth(),
        )?)
    } else {
        io
    };
    Session::connect(io, cfg, srv)
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::json;

    fn cfg_with(m: serde_json::Value) -> Cfg {
        Cfg::from_plugin_params(m.as_object().unwrap()).unwrap()
    }

    fn cfg() -> Cfg {
        cfg_with(json!({
            "publicKey": b64_encode(&[7u8; 32]),
            "uid": b64_encode(b"0123456789abcdef"),
            "serverName": "cdn.example.com",
            "proxyMethod": "shadowsocks",
            "decryptionMethod": "aes-gcm",
            "transport": "direct",
        }))
    }

    fn keys(cfg: &Cfg) -> Keys {
        let k = Keys::new(cfg);
        *k.session_key.lock().unwrap() = [0x5au8; 32];
        k
    }

    #[test]
    fn option_dict_decodes() {
        let c = cfg();
        assert_eq!(c.server_name, "cdn.example.com");
        assert_eq!(c.proxy_method, "shadowsocks");
        assert_eq!(c.aead, AEAD_AES_GCM);
        assert!(matches!(c.transport, Transport::Direct));
        assert_eq!(c.stream_timeout.as_secs(), 300);
        let c = cfg_with(json!({
            "publicKey": b64_encode(&[7u8; 32]),
            "decryptionMethod": "chacha20-poly1305",
            "browser": "firefox",
            "transport": "cdn",
            "streamTimeout": 5.0,
            "alternativeNames": ["a.test", "b.test", "c.test"],
            "serverName": "ignored.example",
        }));
        assert_eq!(c.aead, AEAD_CHACHA);
        assert!(c.firefox);
        assert!(matches!(c.transport, Transport::Cdn));
        assert_eq!(c.stream_timeout.as_secs(), 5);
        assert!(["a.test", "b.test", "c.test"].contains(&c.server_name.as_str()));
        // `publicKey` decode failure is a hard error.
        assert!(Cfg::from_plugin_params(&json!({}).as_object().unwrap()).is_err());
    }

    #[test]
    fn keys_seal_round_trips_client_info() {
        let c = cfg();
        let k = Keys::new(&c);
        // `fullRaw` = pub(32)‖ct(48)‖tag(16); open ct_tag with shared.
        let ct_tag = &k.full_raw[32..];
        let mut nonce = [0u8; 12];
        nonce.copy_from_slice(&k.random[..12]);
        let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&k.shared));
        let pt = gcm
            .decrypt(GcmNonce::from_slice(&nonce), ct_tag.as_ref())
            .expect("clientInfo opens with the shared secret");
        assert_eq!(pt.len(), 48);
        assert_eq!(&pt[..16], b"0123456789abcdef");
        assert_eq!(&pt[16..28], b"shadowsocks\0");
        assert_eq!(pt[28], AEAD_AES_GCM);
        // sessionId = ct[0:32], keyShare = ct[32:48]‖tag.
        assert_eq!(&k.session_id[..], &ct_tag[..32]);
        assert_eq!(&k.key_share[..], &ct_tag[32..]);
        assert_eq!(&k.full_raw[..32], &k.random[..]);
    }

    #[test]
    fn chrome_hello_structure() {
        let c = cfg();
        let k = keys(&c);
        let d = compose_client_hello(&k, &c);
        assert_eq!(&d[..3], &[0x16, 0x03, 0x01]);
        let total = u16::from_be_bytes([d[3], d[4]]) as usize;
        assert_eq!(total, d.len() - 5);
        let h = &d[5..];
        assert_eq!(h[0], 0x01); // client_hello
        assert_eq!(&h[1..4], &[0x00, 0x01, 0xfc]); // stale literal
        assert_eq!(&h[4..6], &[0x03, 0x03]);
        assert_eq!(&h[6..38], &k.random[..]);
        assert_eq!(h[38], 0x20);
        assert_eq!(&h[39..71], &k.session_id[..]);
        assert_eq!(&h[71..73], &[0x00, 0x22]); // chrome: 34B suites
        let suites = &h[73..73 + 34];
        assert_eq!(suites[0] & 0xf0, 0x00); // quirky GREASE: b0 = r&0xF
        assert_eq!(suites[1] & 0x0f, 0x0a); // b1 = (r<<4)|0xA
        assert_eq!(&suites[2..8], &[0x13, 0x01, 0x13, 0x02, 0x13, 0x03]);
        assert_eq!(&suites[30..34], &[0x00, 0x35, 0x00, 0x0a]); // ends 0035, 000A
        let comp = &h[73 + 34..];
        assert_eq!(&comp[..2], &[0x01, 0x00]);
        let ext_len = u16::from_be_bytes([comp[2], comp[3]]) as usize;
        assert_eq!(comp.len() - 4, ext_len);
        // SNI ext present, key_share carries k.key_share.
        let blob = String::from_utf8_lossy(&d).into_owned();
        assert!(d.windows(15).any(|w| w == b"cdn.example.com"));
        assert!(d.windows(32).any(|w| w == &k.key_share[..]));
        let _ = blob;
    }

    #[test]
    fn firefox_hello_structure() {
        let c = cfg_with(json!({
            "publicKey": b64_encode(&[7u8; 32]),
            "serverName": "cdn.example.com",
            "browser": "firefox",
        }));
        let k = keys(&c);
        let d = compose_client_hello(&k, &c);
        assert_eq!(&d[..3], &[0x16, 0x03, 0x01]);
        let h = &d[5..];
        assert_eq!(&h[71..73], &[0x00, 0x24]); // firefox: 36B suites
        let suites = &h[73..73 + 36];
        assert_eq!(
            suites,
            &[
                0x13, 0x01, 0x13, 0x03, 0x13, 0x02, 0xC0, 0x2B, 0xC0, 0x2F, 0xCC, 0xA9, 0xCC, 0xA8,
                0xC0, 0x2C, 0xC0, 0x30, 0xC0, 0x0A, 0xC0, 0x09, 0xC0, 0x13, 0xC0, 0x14, 0x00, 0x33,
                0x00, 0x39, 0x00, 0x2F, 0x00, 0x35, 0x00, 0x0A,
            ][..]
        );
        // firefox key_share blob carries k.key_share after `001D 0020`.
        assert!(d
            .windows(4)
            .position(|w| w == [0x00, 0x1d, 0x00, 0x20])
            .map(|p| &d[p + 4..p + 36] == &k.key_share[..])
            .unwrap_or(false));
    }

    #[test]
    fn seqs_count_and_closing() {
        let s = Seqs::new();
        assert_eq!(s.take(1, false), 0);
        assert_eq!(s.take(1, false), 1);
        assert_eq!(s.take(2, false), 0);
        // closing emits the accumulated count and clears.
        assert_eq!(s.take(1, true), 2);
        assert_eq!(s.take(1, false), 0);
    }

    fn strip_ws(frame: &[u8]) -> Vec<u8> {
        assert_eq!(frame[0], 0x82);
        let (body_at, mask_at, len) = if frame[1] == 0xfe {
            (8, 4, u16::from_be_bytes([frame[2], frame[3]]) as usize)
        } else {
            (6, 2, (frame[1] & 0x7f) as usize)
        };
        let mask = &frame[mask_at..mask_at + 4];
        let body = &frame[body_at..body_at + len];
        body.iter()
            .enumerate()
            .map(|(i, b)| b ^ mask[i & 3])
            .collect()
    }

    #[test]
    fn frame_round_trip_all_aeads() {
        for aead in [AEAD_PLAIN, AEAD_AES_GCM, AEAD_CHACHA] {
            let c = cfg();
            let k = keys(&c);
            let seqs = Seqs::new();
            let payload = b"hello cloak world";
            let w = write_frame(&k, true, aead, &seqs, 7, false, payload);
            assert_eq!(&w[..3], &[0x17, 0x03, 0x03]);
            let n = u16::from_be_bytes([w[3], w[4]]) as usize;
            assert_eq!(n, w.len() - 5);
            let (sid, closing, pt) = read_frame(&k, aead, &w[5..]).expect("decodes");
            assert_eq!((sid, closing), (7, false));
            assert_eq!(pt, payload);
            // WS variant — unmask then decode.
            let w = write_frame(&k, false, aead, &seqs, 7, false, payload);
            let inner = strip_ws(&w);
            let (sid, closing, pt) = read_frame(&k, aead, &inner).expect("ws decodes");
            assert_eq!((sid, closing), (7, false));
            assert_eq!(pt, payload);
            // closing frame: empty payload, closing flag, seq = last count.
            let w = write_frame(&k, true, aead, &seqs, 7, true, &[]);
            let (sid, closing, pt) = read_frame(&k, aead, &w[5..]).expect("closing decodes");
            assert_eq!((sid, closing), (7, true));
            assert!(pt.is_empty());
        }
    }

    #[test]
    fn frame_seq_monotonic_and_tamper_drops() {
        let c = cfg();
        let k = keys(&c);
        let seqs = Seqs::new();
        let a = write_frame(&k, true, AEAD_AES_GCM, &seqs, 3, false, b"a");
        let b = write_frame(&k, true, AEAD_AES_GCM, &seqs, 3, false, b"b");
        // headers are salsa'd; decode both and compare seq fields.
        let key = *k.session_key.lock().unwrap();
        let mut ha = [0u8; 14];
        ha.copy_from_slice(&a[5..19]);
        salsa_hdr(&mut ha, &a[19..], &key);
        let mut hb = [0u8; 14];
        hb.copy_from_slice(&b[5..19]);
        salsa_hdr(&mut hb, &b[19..], &key);
        let sa = u64::from_be_bytes(ha[4..12].try_into().unwrap());
        let sb = u64::from_be_bytes(hb[4..12].try_into().unwrap());
        assert_eq!(sb, sa + 1);
        // tampered AEAD frame fails verification → dropped.
        let mut bad = b.clone();
        let n = bad.len();
        bad[n - 1] ^= 1;
        assert!(read_frame(&k, AEAD_AES_GCM, &bad[5..]).is_none());
    }

    #[test]
    fn tls_handshake_parses_three_records() {
        let c = cfg();
        let k = keys(&c);
        // Build the 3-record reply: nonce@11:23, open-input @23:43‖89:117.
        let pt = [0xabu8; 32];
        let mut nonce = [0u8; 12];
        nonce.copy_from_slice(&rand_bytes(12));
        let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&k.shared));
        let sealed = gcm
            .encrypt(GcmNonce::from_slice(&nonce), pt.as_ref())
            .unwrap();
        assert_eq!(sealed.len(), 48);
        let mut resp = vec![0x16, 0x03, 0x03, 0x00, 0x2b]; // rec1 len 43
        resp.extend_from_slice(&[0u8; 6]); // rec1 body 5..11
        resp.extend_from_slice(&nonce); // 11..23
        resp.extend_from_slice(&sealed[..20]); // 23..43
        resp.extend_from_slice(&[0u8; 5]); // 43..48 end of rec1
        resp.extend_from_slice(&[0x16, 0x03, 0x03, 0x00, 0x15]); // rec2 len 21
        resp.extend_from_slice(&[0u8; 21]); // 53..74
        resp.extend_from_slice(&[0x16, 0x03, 0x03, 0x00, 0x2a]); // rec3 len 42
        resp.extend_from_slice(&[0u8; 10]); // 79..89
        resp.extend_from_slice(&sealed[20..]); // 89..117
        resp.extend_from_slice(&[0u8; 4]); // 117..121 end of rec3
        assert_eq!(resp.len(), 121);
        assert!(is_tls_handshake(&resp));
        assert!(read_tls_handshake(&k, &resp));
        assert_eq!(&k.session_key.lock().unwrap()[..], &pt[..]);
    }

    #[test]
    fn ws_handshake_parses_62b_trailer() {
        let c = cfg();
        let k = keys(&c);
        let pt = [0xcd; 32];
        let mut nonce = [0u8; 12];
        nonce.copy_from_slice(&rand_bytes(12));
        let gcm = Aes256Gcm::new(GcmKey::<Aes256Gcm>::from_slice(&k.shared));
        let sealed = gcm
            .encrypt(GcmNonce::from_slice(&nonce), pt.as_ref())
            .unwrap();
        let mut resp = b"HTTP/1.1 101 Switching Protocols\r\n\r\n".to_vec();
        resp.push(0x82);
        resp.push(0x3c);
        resp.extend_from_slice(&nonce);
        resp.extend_from_slice(&sealed);
        assert_eq!(ws_handshake_len(&resp), Some(32));
        assert!(read_ws_handshake(&k, &resp));
        assert_eq!(&k.session_key.lock().unwrap()[..], &pt[..]);
        // Wrong total length → no handshake boundary.
        let mut short = resp.clone();
        short.truncate(resp.len() - 1);
        assert!(ws_handshake_len(&short).is_none());
    }

    #[test]
    fn ws_request_shape() {
        let c = cfg_with(json!({
            "publicKey": b64_encode(&[7u8; 32]),
            "serverName": "cdn.example.com",
            "transport": "websocket",
        }));
        let k = keys(&c);
        let mut srv = crate::backend::Server::default();
        srv.host = "1.2.3.4".into();
        srv.port = 80;
        let r = ws_handshake_req(&k, &c, &srv);
        assert!(r.starts_with(
            "GET / HTTP/1.1\r\nHost: cdn.example.com\r\nUser-Agent: Mozilla/5.0\r\nSec-WebSocket-Key: "
        ));
        assert!(r.contains("\r\nSec-WebSocket-Version: 13\r\nConnection: Upgrade\r\nHidden: <"));
        assert!(r.ends_with("\r\nUpgrade: websocket\r\n\r\n"));
        // `Hidden:` = `<hex 4-byte groups>` of the 96B fullRaw.
        let hidden = r
            .split("Hidden: ")
            .nth(1)
            .unwrap()
            .split("\r\n")
            .next()
            .unwrap();
        assert_eq!(hidden.len(), 2 + 96 * 2 + 23); // <> + hex + 23 spaces
        assert!(hidden.starts_with('<') && hidden.ends_with('>'));
        // non-default port appends :port.
        srv.port = 8443;
        let r = ws_handshake_req(&k, &c, &srv);
        assert!(r.contains("Host: cdn.example.com:8443\r\n"));
    }
}
