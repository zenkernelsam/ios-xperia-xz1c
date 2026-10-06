//! `DLWDNSCryptSocket` — the DNSCrypt upstream, cloned from PacketTunnel.
//!
//! Three pieces mirror the binary's classes:
//!
//! - [`Stamp`] is `DLWDNSCryptStamp`: the `sdns://` record carrying the server
//!   address, provider Ed25519 key, provider name, and property bits. The stamp
//!   is the only source of host/port — the `DLWDNSServer` fields are copied out
//!   of it, and the default port is 443, not 53.
//! - `Session` is `DLWDNSCryptSession`: an X25519 client keypair, a provider
//!   public key, and the certificate state the signed `DNSC…` TXT answer
//!   installs — construction (1 = XSalsa20-Poly1305, 2 = XChaCha20-Poly1305),
//!   shared key, client magic, serial, and validity interval.
//! - [`Socket`] is `DLWDNSCryptSocket` folded synchronous: the certificate
//!   fetch runs inline before the first query (UDP first, TCP on timeout,
//!   truncation, or a bad answer), queries go out as
//!   `[clientMagic 8][clientPK 32][clientNonce 12][box]` datagrams, and a
//!   truncated decrypted answer retries over TCP exactly like the engine's.
//!
//! The wire nonce is the 12-byte client nonce followed by twelve zero bytes;
//! the server fills the second half in the response. Pending matching is by
//! the client nonce bytes — here the exchange is synchronous so at most one
//! query is in flight and the nonce check drops foreign datagrams.

use crate::dns;
use crate::dns_server::DnsServer;
use std::fmt;
use std::io::{self, Read, Write};
use std::net::{IpAddr, SocketAddr, TcpStream, UdpSocket};
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

/// `r6fnvWj8` — the first eight bytes of an encrypted DNSCrypt response.
const RESPONSE_MAGIC: &[u8; 8] = b"r6fnvWj8";
/// The certificate's leading bytes, compared for four like the binary's
/// `sodium_memcmp(bytes, "DNSCr6fnvWj8", 4)` — only `DNSC` is checked.
const CERT_MAGIC: &[u8; 4] = b"DNSC";
/// The smallest certificate that can hold every field.
const CERT_MIN_LEN: usize = 0x7C;
/// Encrypted responses are accepted only inside this window.
const RESPONSE_MIN_LEN: usize = 0x3D;
const RESPONSE_MAX_LEN: usize = 0x1030;
/// `DLWDNSCryptSession` UDP ceiling for the plaintext query.
const UDP_QUERY_MAX: usize = 1147;
/// The TCP ceiling for the plaintext query.
const TCP_QUERY_MAX: usize = 4027;
/// `_minimumUDPPacketLength` starts at 256 and climbs by 64 per truncated
/// answer until 1216.
const UDP_PACKET_INIT: usize = 256;
const UDP_PACKET_MAX: usize = 1216;
/// A padded UDP packet at or above this size means the query goes over TCP.
const UDP_PADDED_MAX: usize = 0x4C1;
/// The certificate fetch over UDP gives up and switches to TCP after this.
const CERT_UDP_TIMEOUT: Duration = Duration::from_secs(3);

/// `DLWDNSCryptErrorDomain` — a code and the message the binary formats.
#[derive(Debug)]
pub struct Error {
    /// The NSError code the binary uses; useful for tests and dispatch.
    pub code: i64,
    /// The `localizedDescription` string.
    pub message: String,
}

impl Error {
    fn new(code: i64, message: impl Into<String>) -> Error {
        Error {
            code,
            message: message.into(),
        }
    }
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}", self.message)
    }
}

impl std::error::Error for Error {}

impl From<Error> for io::Error {
    fn from(e: Error) -> io::Error {
        io::Error::other(e.message)
    }
}

impl From<io::Error> for Error {
    fn from(e: io::Error) -> Error {
        Error::new(0, e.to_string())
    }
}

fn now_secs() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

fn rand_bytes<const N: usize>() -> [u8; N] {
    let mut b = [0u8; N];
    let _ = getrandom::fill(&mut b);
    b
}

/// `DLWDNSCryptStamp` — the parsed `sdns://` record.
#[derive(Clone, Debug)]
pub struct Stamp {
    /// The server address — the stamp requires an IP literal, never a name.
    pub host: String,
    /// The port, 443 when the stamp names none.
    pub port: u16,
    /// `providerName` — the name the certificate TXT query asks for.
    pub provider_name: String,
    /// The provider's Ed25519 signing key; also the key that verifies the
    /// certificate.
    pub provider_public_key: [u8; 32],
    /// The stamp's 64 property bits (DNSSEC / no-log / no-filter flags).
    pub properties: u64,
    pub is_ipv4: bool,
    pub is_ipv6: bool,
}

impl Stamp {
    /// `+[DLWDNSCryptStamp stampWithString:error:]` — base64url-decode the
    /// stamp, then read `type(1) | properties(8) | addr LP | pk LP(32) |
    /// providerName LP` where the name must end the buffer exactly.
    pub fn parse(stamp: &str) -> Result<Stamp, Error> {
        let err = |m: &str| Error::new(1, m);
        let Some(rest) = stamp.strip_prefix("sdns://") else {
            return Err(err("DNSCrypt stamp must start with sdns://"));
        };
        let body = rest.split('#').next().unwrap_or("");
        if body.is_empty() || body.len() % 4 == 1 {
            return Err(err("Invalid DNS stamp encoding"));
        }
        if !body
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || b == b'-' || b == b'_')
        {
            return Err(err("Invalid character in DNS stamp"));
        }
        let mut b64 = body.replace('-', "+").replace('_', "/");
        while b64.len() % 4 != 0 {
            b64.push('=');
        }
        let raw =
            crate::ssr::base64_decode(&b64).ok_or_else(|| err("Invalid DNS stamp encoding"))?;
        if raw.len() <= 0x2B {
            return Err(err("DNSCrypt stamp is too short"));
        }
        if raw[0] != 1 {
            return Err(err("DNS stamp is not a DNSCrypt stamp"));
        }
        let mut properties = 0u64;
        for (i, b) in raw[1..9].iter().enumerate() {
            properties |= (*b as u64) << (i * 8);
        }
        if raw.len() < 10 {
            return Err(err("DNSCrypt stamp has no address"));
        }
        let addr_len = raw[9] as usize;
        if addr_len == 0 || raw.len() - 10 < addr_len {
            return Err(err("Invalid DNSCrypt server address"));
        }
        let addr_end = 10 + addr_len;
        let addr = String::from_utf8(raw[10..addr_end].to_vec())
            .map_err(|_| err("DNSCrypt stamp contains invalid UTF-8"))?;
        if addr_end >= raw.len() {
            return Err(err("DNSCrypt stamp has no provider key"));
        }
        if raw[addr_end] != 32 || raw.len() - (addr_end + 1) <= 0x1F {
            return Err(err("DNSCrypt provider key must be 32 bytes"));
        }
        let mut provider_public_key = [0u8; 32];
        provider_public_key.copy_from_slice(&raw[addr_end + 1..addr_end + 33]);
        let name_at = addr_end + 33;
        if name_at >= raw.len() {
            return Err(err("DNSCrypt stamp has no provider name"));
        }
        let name_len = raw[name_at] as usize;
        if name_len == 0 || raw.len() - (name_at + 1) != name_len {
            return Err(err("Invalid DNSCrypt provider name"));
        }
        let provider_name = String::from_utf8(raw[name_at + 1..].to_vec())
            .map_err(|_| err("DNSCrypt stamp contains invalid UTF-8"))?;
        if addr.is_empty() || provider_name.is_empty() {
            return Err(err("DNSCrypt stamp contains invalid UTF-8"));
        }
        // The address is `host`, `host:port`, `[v6]`, or `[v6]:port`; the host
        // must be an IP literal, the port all digits in [1, 65535], 443 by
        // default.
        let (host, port, v6) = if let Some(rest) = addr.strip_prefix('[') {
            let Some(end) = rest.find(']') else {
                return Err(err("Invalid bracketed IPv6 address"));
            };
            if end < 1 {
                return Err(err("Invalid bracketed IPv6 address"));
            }
            let host = &rest[..end];
            let tail = &rest[end + 1..];
            let port = if tail.is_empty() {
                443
            } else if tail.len() > 1 && tail.starts_with(':') {
                parse_stamp_port(&tail[1..]).ok_or_else(|| err("Invalid DNSCrypt server port"))?
            } else {
                return Err(err("Invalid DNSCrypt server port"));
            };
            let bare = host.split('%').next().unwrap_or(host);
            if bare.parse::<std::net::Ipv6Addr>().is_err() {
                return Err(err("Invalid IPv6 address in DNSCrypt stamp"));
            }
            (host.to_string(), port, true)
        } else {
            let (host, tail) = match addr.rfind(':') {
                Some(i) => (&addr[..i], Some(&addr[i + 1..])),
                None => (addr.as_str(), None),
            };
            let port = match tail {
                None => 443,
                Some(p) => {
                    parse_stamp_port(p).ok_or_else(|| err("Invalid DNSCrypt server port"))?
                }
            };
            if host.is_empty() || host.parse::<std::net::Ipv4Addr>().is_err() {
                return Err(err("DNSCrypt stamp address must be an IP address"));
            }
            (host.to_string(), port, false)
        };
        Ok(Stamp {
            host,
            port,
            provider_name,
            provider_public_key,
            properties,
            is_ipv4: !v6,
            is_ipv6: v6,
        })
    }
}

/// The stamp's port rule: all digits, and the value in `[1, 65535]`.
fn parse_stamp_port(s: &str) -> Option<u16> {
    if s.is_empty() || !s.bytes().all(|b| b.is_ascii_digit()) {
        return None;
    }
    s.parse::<u16>().ok().filter(|&p| p != 0)
}

/// `sub_10007A444` — the certificate query: random id, RD, one TXT question
/// for the provider name, and an EDNS OPT pseudo-record promising a 1252-byte
/// payload so the certificate answer is not truncated.
fn cert_query(provider_name: &str) -> Option<(Vec<u8>, u16)> {
    let id = dns::random_id();
    let name = provider_name.strip_suffix('.').unwrap_or(provider_name);
    if name.is_empty() {
        return None;
    }
    let mut out = Vec::with_capacity(64);
    out.extend_from_slice(&id.to_be_bytes());
    out.extend_from_slice(&[0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01]);
    let mut wire_len = 1usize;
    for label in name.split('.') {
        if label.is_empty() || !label.is_ascii() || label.len() > 0x3F {
            return None;
        }
        wire_len += label.len() + 1;
        if wire_len > 0xFF {
            return None;
        }
        out.push(label.len() as u8);
        out.extend_from_slice(label.as_bytes());
    }
    out.push(0);
    out.extend_from_slice(&[0x00, 0x10, 0x00, 0x01]); // TXT / IN
    out.extend_from_slice(&[0x00, 0x00, 0x29, 0x04, 0xE4]); // root + OPT + 1252
    out.extend_from_slice(&[0x00, 0x00, 0x00, 0x00, 0x00, 0x00]); // TTL + rdlen
    Some((out, id))
}

/// `sub_10007A814` — the response's query id, 0 when it cannot carry one.
fn message_id(msg: &[u8]) -> u16 {
    if msg.len() >= 12 {
        u16::from_be_bytes([msg[0], msg[1]])
    } else {
        0
    }
}

/// `sub_10007A7C0` — the TC bit.
fn message_truncated(msg: &[u8]) -> bool {
    msg.len() >= 12 && (msg[2] >> 1) & 1 == 1
}

/// `crypto_box_beforenm` — the shared key for one certificate: X25519 with the
/// server box key, run through HSalsa20 for the classic construction or used
/// raw for the XChaCha one.
fn shared_key(
    client_secret: &x25519_dalek::StaticSecret,
    server_box_key: &[u8; 32],
    construction: u16,
) -> Option<[u8; 32]> {
    let peer = x25519_dalek::PublicKey::from(*server_box_key);
    let shared = client_secret.diffie_hellman(&peer);
    if !shared.was_contributory() {
        return None;
    }
    if construction == 2 {
        Some(shared.to_bytes())
    } else {
        Some(hsalsa20(&shared.to_bytes(), &[0u8; 16]))
    }
}

/// `crypto_core_hsalsa20` — twenty rounds of the Salsa20 core over a key and a
/// 16-byte nonce, emitting the eight output words (0,5,10,15,6,7,8,9).
fn hsalsa20(key: &[u8; 32], nonce: &[u8; 16]) -> [u8; 32] {
    const SIGMA: [u32; 4] = [0x6170_7865, 0x3320_646e, 0x7962_2d32, 0x6b20_6574];
    let k = |i: usize| u32::from_le_bytes(key[i * 4..i * 4 + 4].try_into().unwrap());
    let n = |i: usize| u32::from_le_bytes(nonce[i * 4..i * 4 + 4].try_into().unwrap());
    let mut s = [
        SIGMA[0],
        k(0),
        k(1),
        k(2),
        k(3),
        SIGMA[1],
        n(0),
        n(1),
        n(2),
        n(3),
        SIGMA[2],
        k(4),
        k(5),
        k(6),
        k(7),
        SIGMA[3],
    ];
    for _ in 0..10 {
        // column rounds
        s[4] ^= (s[0].wrapping_add(s[12])).rotate_left(7);
        s[8] ^= (s[4].wrapping_add(s[0])).rotate_left(9);
        s[12] ^= (s[8].wrapping_add(s[4])).rotate_left(13);
        s[0] ^= (s[12].wrapping_add(s[8])).rotate_left(18);
        s[9] ^= (s[5].wrapping_add(s[1])).rotate_left(7);
        s[13] ^= (s[9].wrapping_add(s[5])).rotate_left(9);
        s[1] ^= (s[13].wrapping_add(s[9])).rotate_left(13);
        s[5] ^= (s[1].wrapping_add(s[13])).rotate_left(18);
        s[14] ^= (s[10].wrapping_add(s[6])).rotate_left(7);
        s[2] ^= (s[14].wrapping_add(s[10])).rotate_left(9);
        s[6] ^= (s[2].wrapping_add(s[14])).rotate_left(13);
        s[10] ^= (s[6].wrapping_add(s[2])).rotate_left(18);
        s[3] ^= (s[15].wrapping_add(s[11])).rotate_left(7);
        s[7] ^= (s[3].wrapping_add(s[15])).rotate_left(9);
        s[11] ^= (s[7].wrapping_add(s[3])).rotate_left(13);
        s[15] ^= (s[11].wrapping_add(s[7])).rotate_left(18);
        // row rounds
        s[1] ^= (s[0].wrapping_add(s[3])).rotate_left(7);
        s[2] ^= (s[1].wrapping_add(s[0])).rotate_left(9);
        s[3] ^= (s[2].wrapping_add(s[1])).rotate_left(13);
        s[0] ^= (s[3].wrapping_add(s[2])).rotate_left(18);
        s[6] ^= (s[5].wrapping_add(s[4])).rotate_left(7);
        s[7] ^= (s[6].wrapping_add(s[5])).rotate_left(9);
        s[4] ^= (s[7].wrapping_add(s[6])).rotate_left(13);
        s[5] ^= (s[4].wrapping_add(s[7])).rotate_left(18);
        s[11] ^= (s[10].wrapping_add(s[9])).rotate_left(7);
        s[8] ^= (s[11].wrapping_add(s[10])).rotate_left(9);
        s[9] ^= (s[8].wrapping_add(s[11])).rotate_left(13);
        s[10] ^= (s[9].wrapping_add(s[8])).rotate_left(18);
        s[12] ^= (s[15].wrapping_add(s[14])).rotate_left(7);
        s[13] ^= (s[12].wrapping_add(s[15])).rotate_left(9);
        s[14] ^= (s[13].wrapping_add(s[12])).rotate_left(13);
        s[15] ^= (s[14].wrapping_add(s[13])).rotate_left(18);
    }
    let mut out = [0u8; 32];
    for (i, w) in [s[0], s[5], s[10], s[15], s[6], s[7], s[8], s[9]]
        .iter()
        .enumerate()
    {
        out[i * 4..i * 4 + 4].copy_from_slice(&w.to_le_bytes());
    }
    out
}

/// Poly1305 over the message — the `update_padded`/`finalize` pair the SSH
/// cipher module already uses.
fn poly1305_tag(msg: &[u8], key: &[u8; 32]) -> [u8; 16] {
    use poly1305::universal_hash::{KeyInit, UniversalHash};
    let mut p = poly1305::Poly1305::new(key.into());
    p.update_padded(msg);
    p.finalize().into()
}

/// `crypto_box_easy_afternm` for construction 1 — the NaCl secretbox: the
/// XSalsa20 keystream's first 32 bytes are the Poly1305 key, the message is
/// XORed with the rest, and the tag rides in front.
fn xsalsa_seal(key: &[u8; 32], nonce: &[u8; 24], msg: &[u8]) -> Vec<u8> {
    use salsa20::cipher::{KeyIvInit, StreamCipher};
    let mut buf = Vec::with_capacity(32 + msg.len());
    buf.extend_from_slice(&[0u8; 32]);
    buf.extend_from_slice(msg);
    salsa20::XSalsa20::new(key.into(), nonce.into()).apply_keystream(&mut buf);
    let tag = poly1305_tag(&buf[32..], &buf[..32].try_into().expect("poly key"));
    let mut out = Vec::with_capacity(16 + msg.len());
    out.extend_from_slice(&tag);
    out.extend_from_slice(&buf[32..]);
    out
}

/// `crypto_box_open_easy_afternm` for construction 1.
fn xsalsa_open(key: &[u8; 32], nonce: &[u8; 24], ct: &[u8]) -> Option<Vec<u8>> {
    use salsa20::cipher::{KeyIvInit, StreamCipher};
    if ct.len() < 16 {
        return None;
    }
    let mut buf = Vec::with_capacity(32 + ct.len() - 16);
    buf.extend_from_slice(&[0u8; 32]);
    buf.extend_from_slice(&ct[16..]);
    salsa20::XSalsa20::new(key.into(), nonce.into()).apply_keystream(&mut buf);
    let expect = poly1305_tag(&ct[16..], &buf[..32].try_into().expect("poly key"));
    if expect != ct[..16] {
        return None;
    }
    Some(buf[32..].to_vec())
}

/// `crypto_box_curve25519xchacha20poly1305_easy_afternm` — the crate's
/// XChaCha20-Poly1305, whose `ciphertext || tag` is exactly the easy format.
fn xchacha_seal(key: &[u8; 32], nonce: &[u8; 24], msg: &[u8]) -> Vec<u8> {
    use chacha20poly1305::aead::{Aead, KeyInit};
    chacha20poly1305::XChaCha20Poly1305::new(key.into())
        .encrypt(nonce.into(), msg)
        .expect("aead")
}

fn xchacha_open(key: &[u8; 32], nonce: &[u8; 24], ct: &[u8]) -> Option<Vec<u8>> {
    use chacha20poly1305::aead::{Aead, KeyInit};
    chacha20poly1305::XChaCha20Poly1305::new(key.into())
        .decrypt(nonce.into(), ct)
        .ok()
}

/// One certificate that passed signature and validity checks — the candidate
/// `parseCertificate:candidate:` writes out.
struct Candidate {
    construction: u16,
    serial: u32,
    not_before: u32,
    not_after: u32,
    client_magic: [u8; 8],
    shared_key: [u8; 32],
}

/// `DLWDNSCryptSession` — client keypair, provider key, and the certificate
/// state `updateCertificateFromDNSResponse:` installs.
struct Session {
    client_secret: x25519_dalek::StaticSecret,
    client_public: [u8; 32],
    provider_public_key: [u8; 32],
    ready: bool,
    construction: u16,
    shared_key: [u8; 32],
    client_magic: [u8; 8],
    certificate_serial: u32,
    certificate_not_before: u32,
    certificate_not_after: u32,
    minimum_udp_packet_length: usize,
}

impl Session {
    /// `initWithProviderPublicKey:` — a 32-byte provider key and a fresh
    /// X25519 client keypair, or nothing.
    fn new(provider_public_key: &[u8]) -> Option<Session> {
        let provider_public_key: &[u8; 32] = provider_public_key.try_into().ok()?;
        let client_secret = x25519_dalek::StaticSecret::from(rand_bytes::<32>());
        let client_public = *x25519_dalek::PublicKey::from(&client_secret).as_bytes();
        Some(Session {
            client_secret,
            client_public,
            provider_public_key: *provider_public_key,
            ready: false,
            construction: 0,
            shared_key: [0u8; 32],
            client_magic: [0u8; 8],
            certificate_serial: 0,
            certificate_not_before: 0,
            certificate_not_after: 0,
            minimum_udp_packet_length: UDP_PACKET_INIT,
        })
    }

    /// `hasUsableCertificate` — a ready session inside its certificate's
    /// validity window.
    fn has_usable(&self, now: u64) -> bool {
        self.ready
            && now >= self.certificate_not_before as u64
            && now < self.certificate_not_after as u64
    }

    /// `encryptQuery:tcp:clientNonce:error:` — pad the query, box it with the
    /// certificate's construction, and frame it as
    /// `[clientMagic][clientPK][clientNonce][box]`. Errors carry the binary's
    /// codes: 4 when the certificate is not usable, 5 when the query must go
    /// over TCP, 6 for short queries and crypto failures.
    fn encrypt_query(
        &self,
        query: &[u8],
        tcp: bool,
        now: u64,
    ) -> Result<(Vec<u8>, [u8; 12]), Error> {
        if !self.ready
            || now < self.certificate_not_before as u64
            || now >= self.certificate_not_after as u64
        {
            return Err(Error::new(
                4,
                "DNSCrypt certificate is not ready or has expired",
            ));
        }
        if query.len() <= 0xB {
            return Err(Error::new(6, "DNS query is too short"));
        }
        let limit = if tcp { TCP_QUERY_MAX } else { UDP_QUERY_MAX };
        if query.len() > limit {
            return Err(Error::new(
                5,
                if tcp {
                    "DNSCrypt TCP query is too large"
                } else {
                    "DNSCrypt UDP query requires TCP"
                },
            ));
        }
        let padded = if tcp {
            let base = (query.len() + 132) & !63;
            let extra = ((4096usize.saturating_sub(base)) >> 6).min(3) + 1;
            let mut b = [0u8; 4];
            let _ = getrandom::fill(&mut b);
            let pick = (u32::from_be_bytes(b) % extra as u32) as usize;
            base + (pick << 6)
        } else {
            let need = (query.len() + 69).max(self.minimum_udp_packet_length);
            let padded = (need + 63) & !63;
            if padded >= UDP_PADDED_MAX {
                return Err(Error::new(5, "DNSCrypt UDP query requires TCP"));
            }
            padded
        };
        // The padded plaintext is `packet - 68` bytes: the query, a 0x80, and
        // zeros to the boundary.
        let mut plain = vec![0u8; padded - 68];
        plain[..query.len()].copy_from_slice(query);
        plain[query.len()] = 0x80;
        let mut nonce24 = [0u8; 24];
        let _ = getrandom::fill(&mut nonce24[..12]);
        let mut client_nonce = [0u8; 12];
        client_nonce.copy_from_slice(&nonce24[..12]);
        let mut packet = vec![0u8; padded];
        packet[..8].copy_from_slice(&self.client_magic);
        packet[8..40].copy_from_slice(&self.client_public);
        packet[40..52].copy_from_slice(&client_nonce);
        let sealed = if self.construction == 2 {
            xchacha_seal(&self.shared_key, &nonce24, &plain)
        } else {
            xsalsa_seal(&self.shared_key, &nonce24, &plain)
        };
        packet[52..].copy_from_slice(&sealed);
        Ok((packet, client_nonce))
    }

    /// `decryptResponse:clientNonce:error:` — the `r6fnvWj8` frame, the client
    /// nonce echo, the open box, and the `0x80` padding strip. Every failure
    /// is error 7.
    fn decrypt_response(&self, resp: &[u8], client_nonce: &[u8; 12]) -> Result<Vec<u8>, Error> {
        let err7 = |m: &str| Error::new(7, m);
        if !self.ready
            || resp.len() < RESPONSE_MIN_LEN
            || resp.len() > RESPONSE_MAX_LEN
            || &resp[..8] != RESPONSE_MAGIC
        {
            return Err(err7("Invalid DNSCrypt response header"));
        }
        if resp[8..20] != client_nonce[..] {
            return Err(err7("Unexpected DNSCrypt response nonce"));
        }
        let mut nonce24 = [0u8; 24];
        nonce24.copy_from_slice(&resp[8..32]);
        let plain = if self.construction == 2 {
            xchacha_open(&self.shared_key, &nonce24, &resp[32..])
        } else {
            xsalsa_open(&self.shared_key, &nonce24, &resp[32..])
        };
        let plain = plain.ok_or_else(|| err7("DNSCrypt response authentication failed"))?;
        // Trailing zeros then a 0x80 — the padding the server applied.
        let end = plain
            .iter()
            .rposition(|&b| b != 0)
            .ok_or_else(|| err7("Invalid DNSCrypt response padding"))?;
        if plain[end] != 0x80 {
            return Err(err7("Invalid DNSCrypt response padding"));
        }
        Ok(plain[..end].to_vec())
    }

    /// `noteTruncatedUDPResponse` — the minimum UDP packet climbs 64 bytes at
    /// a time, capped at 1216.
    fn note_truncated(&mut self) {
        self.minimum_udp_packet_length = (self.minimum_udp_packet_length + 64).min(UDP_PACKET_MAX);
    }

    /// `clear` — drop the key material and certificate state.
    #[allow(dead_code)]
    fn clear(&mut self) {
        self.ready = false;
        self.shared_key = [0u8; 32];
        self.client_magic = [0u8; 8];
        self.construction = 0;
    }

    /// `updateCertificateFromDNSResponse:error:` — walk the answer section for
    /// TXT records, concatenate each record's character-strings into a
    /// certificate blob, keep the best candidate (serial, then construction),
    /// and install it unless it would roll the serial or construction back.
    fn update_certificate(&mut self, msg: &[u8], now: u64) -> Result<(), Error> {
        if msg.len() <= 0xB {
            return Err(Error::new(2, "DNSCrypt certificate response is too short"));
        }
        let response = dns::parse(msg)
            .map_err(|_| Error::new(2, "Invalid DNSCrypt certificate DNS response"))?;
        let mut best: Option<Candidate> = None;
        for answer in &response.answers {
            if answer.rtype != 16 {
                continue;
            }
            let dns::RData::Other(rdata) = &answer.rdata else {
                continue;
            };
            // Character-strings: `[len][bytes]` runs; a truncated run means the
            // record is skipped, an exact walk means it is a certificate
            // candidate.
            let mut blob = Vec::with_capacity(rdata.len());
            let mut at = 0usize;
            let mut complete = rdata.is_empty();
            while at < rdata.len() {
                let len = rdata[at] as usize;
                if rdata.len() - (at + 1) < len {
                    break;
                }
                blob.extend_from_slice(&rdata[at + 1..at + 1 + len]);
                at += 1 + len;
                if at >= rdata.len() {
                    complete = true;
                    break;
                }
            }
            if !complete {
                continue;
            }
            if let Some(candidate) = self.parse_certificate(&blob, now) {
                let better = match &best {
                    None => true,
                    Some(b) => {
                        candidate.serial > b.serial
                            || (candidate.serial == b.serial
                                && candidate.construction > b.construction)
                    }
                };
                if better {
                    best = Some(candidate);
                }
            }
        }
        let Some(c) = best else {
            return Err(Error::new(3, "No usable DNSCrypt certificate"));
        };
        let install = !self.ready
            || c.serial > self.certificate_serial
            || (c.serial == self.certificate_serial && c.construction >= self.construction);
        if !install {
            return Err(Error::new(2, "DNSCrypt certificate rollback rejected"));
        }
        self.shared_key = c.shared_key;
        self.client_magic = c.client_magic;
        self.construction = c.construction;
        self.certificate_serial = c.serial;
        self.certificate_not_before = c.not_before;
        self.certificate_not_after = c.not_after;
        self.ready = true;
        Ok(())
    }

    /// `parseCertificate:candidate:` — `DNSC` magic, `es_version` 1 or 2, minor
    /// version 0, the provider's Ed25519 signature over everything after the
    /// signature bytes, the validity window, and the shared key.
    fn parse_certificate(&self, blob: &[u8], now: u64) -> Option<Candidate> {
        if blob.len() < CERT_MIN_LEN || &blob[..4] != CERT_MAGIC {
            return None;
        }
        let construction = u16::from_be_bytes([blob[4], blob[5]]);
        if !(1..=2).contains(&construction) || u16::from_be_bytes([blob[6], blob[7]]) != 0 {
            return None;
        }
        let signature = &blob[8..72];
        let signed = &blob[72..];
        let key = ring::signature::UnparsedPublicKey::new(
            &ring::signature::ED25519,
            &self.provider_public_key[..],
        );
        key.verify(signed, signature).ok()?;
        let server_box_key: &[u8; 32] = blob[72..104].try_into().ok()?;
        let mut client_magic = [0u8; 8];
        client_magic.copy_from_slice(&blob[104..112]);
        let serial = u32::from_be_bytes(blob[112..116].try_into().unwrap());
        let not_before = u32::from_be_bytes(blob[116..120].try_into().unwrap());
        let not_after = u32::from_be_bytes(blob[120..124].try_into().unwrap());
        if now < not_before as u64 || now >= not_after as u64 {
            return None;
        }
        let shared_key = shared_key(&self.client_secret, server_box_key, construction)?;
        Some(Candidate {
            construction,
            serial,
            not_before,
            not_after,
            client_magic,
            shared_key,
        })
    }
}

/// `DLWDNSCryptSocket` folded synchronous: one certificate fetch ahead of the
/// query that needs it, one datagram or TCP frame per exchange.
pub struct Socket {
    session: Session,
    server: SocketAddr,
    /// `plainTCPServer` — `tcp://host:port` of the same resolver.
    tcp_server: SocketAddr,
    provider_name: String,
    /// `server.DNSCryptTCP` — `tcp` or `force-tcp` in the fragment.
    dnscrypt_tcp: bool,
    timeout: Duration,
    udp: Option<UdpSocket>,
    /// The packet counters `dnsStatus` prints.
    pub tx_packets: u64,
    pub rx_packets: u64,
}

impl Socket {
    /// `connectWithServer:` — build the session from the stamp's provider key;
    /// the certificate itself is fetched lazily, the way the binary defers it
    /// until the UDP socket reports connected.
    pub fn connect(server: &DnsServer, timeout: Duration) -> Result<Socket, Error> {
        let stamp = server
            .dnscrypt_stamp()
            .ok_or_else(|| Error::new(0, "invalid DNSCrypt session"))?;
        let session = Session::new(&stamp.provider_public_key)
            .ok_or_else(|| Error::new(0, "invalid DNSCrypt session"))?;
        let dnscrypt_tcp = server.dnscrypt_tcp();
        let ip: IpAddr = stamp
            .host
            .parse()
            .map_err(|_| Error::new(1, "DNSCrypt stamp address must be an IP address"))?;
        let server = SocketAddr::new(ip, stamp.port);
        Ok(Socket {
            session,
            server,
            tcp_server: server,
            provider_name: stamp.provider_name.clone(),
            dnscrypt_tcp,
            timeout,
            udp: None,
            tx_packets: 0,
            rx_packets: 0,
        })
    }

    /// The certificate is usable — ready and inside its window.
    fn has_usable_certificate(&self) -> bool {
        self.session.has_usable(now_secs())
    }

    /// The lazily-bound UDP socket every exchange shares, the way the binary
    /// keeps one `DLWDNSPlainSocket` for the socket's life.
    fn udp_socket(&mut self) -> Result<&UdpSocket, Error> {
        if self.udp.is_none() {
            let bind: SocketAddr = if self.server.is_ipv4() {
                "0.0.0.0:0".parse().expect("v4 bind")
            } else {
                "[::]:0".parse().expect("v6 bind")
            };
            let sock = UdpSocket::bind(bind).map_err(Error::from)?;
            sock.connect(self.server).map_err(Error::from)?;
            crate::poller::udp_no_connreset(&sock);
            self.udp = Some(sock);
        }
        Ok(self.udp.as_ref().expect("udp"))
    }

    /// Drop the transport on an error — the binary's `UDP transport closed`
    /// path, after which the next query rebinds.
    fn udp_failed(&mut self) {
        self.udp = None;
    }

    /// `beginCertificateFetchUsingTCP:` — the TXT query for the provider name,
    /// over UDP with a three-second timeout and over TCP on timeout,
    /// truncation, or an unusable answer. A still-valid certificate survives a
    /// failed fetch, matching `certificateFetchFailed:`.
    fn fetch_certificate(&mut self) -> Result<(), Error> {
        let (query, query_id) = cert_query(&self.provider_name)
            .ok_or_else(|| Error::new(0, "unable to create certificate query"))?;
        let result = if self.dnscrypt_tcp {
            self.cert_over_tcp(&query, query_id)
        } else {
            match self.cert_over_udp(&query, query_id) {
                Ok(()) => Ok(()),
                Err(_) => self.cert_over_tcp(&query, query_id),
            }
        };
        match result {
            Ok(()) => Ok(()),
            Err(e) => {
                // `certificateFetchFailed:` — an existing usable certificate
                // keeps serving while the refresh is retried later.
                if self.session.has_usable(now_secs()) {
                    Ok(())
                } else {
                    Err(e)
                }
            }
        }
    }

    /// The UDP leg of the fetch: datagrams are sifted the way the socket's
    /// receive handler sifts them — encrypted-looking answers and answers to a
    /// different query id are dropped, a truncated answer or one the session
    /// cannot use moves the fetch to TCP.
    fn cert_over_udp(&mut self, query: &[u8], query_id: u16) -> Result<(), Error> {
        let deadline = Instant::now() + CERT_UDP_TIMEOUT;
        {
            let sock = self.udp_socket()?;
            sock.set_read_timeout(Some(CERT_UDP_TIMEOUT))
                .map_err(Error::from)?;
            sock.send(query).map_err(Error::from)?;
        }
        let mut buf = vec![0u8; 4096];
        loop {
            let remaining = deadline.saturating_duration_since(Instant::now());
            if remaining.is_zero() {
                return Err(Error::new(0, "certificate UDP timeout"));
            }
            let sock = self.udp.as_ref().expect("udp");
            let n = match sock.recv(&mut buf) {
                Ok(n) => n,
                Err(e)
                    if e.kind() == io::ErrorKind::TimedOut
                        || e.kind() == io::ErrorKind::WouldBlock =>
                {
                    return Err(Error::new(0, "certificate UDP timeout"));
                }
                Err(e) => {
                    self.udp_failed();
                    return Err(Error::from(e));
                }
            };
            let resp = &buf[..n];
            if resp.len() >= 8 && &resp[..8] == RESPONSE_MAGIC {
                // An encrypted datagram here has no pending query to match —
                // the socket drops it and keeps waiting.
                continue;
            }
            if message_id(resp) != query_id {
                continue;
            }
            if message_truncated(resp) {
                return Err(Error::new(0, "certificate response truncated"));
            }
            if self.session.update_certificate(resp, now_secs()).is_err() {
                return Err(Error::new(0, "certificate response unusable"));
            }
            return Ok(());
        }
    }

    /// The TCP leg — the same query framed `[len][message]` against the plain
    /// TCP server; a wrong id or an unusable certificate ends the fetch.
    fn cert_over_tcp(&mut self, query: &[u8], query_id: u16) -> Result<(), Error> {
        let resp = tcp_exchange(self.tcp_server, query, self.timeout)?;
        if message_id(&resp) != query_id {
            return Err(Error::new(0, "unexpected certificate response identifier"));
        }
        self.session.update_certificate(&resp, now_secs())
    }

    /// `writeData:` → `sendQuery:` folded: ensure a certificate, encrypt for
    /// UDP (falling to TCP when the session says so), decrypt the answer, and
    /// retry over TCP when the decrypted answer is truncated.
    pub fn query(&mut self, query: &[u8]) -> Result<Vec<u8>, Error> {
        self.tx_packets += 1;
        if !self.has_usable_certificate() {
            self.fetch_certificate()?;
        }
        if self.dnscrypt_tcp {
            return self.tcp_query(query);
        }
        match self.session.encrypt_query(query, false, now_secs()) {
            Ok((packet, nonce)) => self.udp_query(&packet, &nonce, query),
            Err(e) if e.code == 5 => self.tcp_query(query),
            Err(e) if e.code == 4 => {
                // The certificate expired between the check and the encrypt —
                // fetch again, then send whichever way the session allows.
                self.fetch_certificate()?;
                match self.session.encrypt_query(query, false, now_secs()) {
                    Ok((packet, nonce)) => self.udp_query(&packet, &nonce, query),
                    Err(e) if e.code == 5 => self.tcp_query(query),
                    Err(e) => Err(e),
                }
            }
            Err(e) => Err(e),
        }
    }

    /// The UDP exchange: send the packet, sift datagrams until the answer for
    /// this client nonce arrives. Wrong-magic datagrams are dropped (the
    /// socket routes them to the certificate path, which is not fetching), a
    /// matching one is decrypted — bad ones discarded — and a truncated
    /// plaintext retries over TCP.
    fn udp_query(
        &mut self,
        packet: &[u8],
        nonce: &[u8; 12],
        original: &[u8],
    ) -> Result<Vec<u8>, Error> {
        let timeout = self.timeout;
        {
            let sock = self.udp_socket()?;
            sock.set_read_timeout(Some(timeout)).map_err(Error::from)?;
            if let Err(e) = sock.send(packet) {
                self.udp_failed();
                return Err(Error::from(e));
            }
        }
        let deadline = Instant::now() + timeout;
        let mut buf = vec![0u8; 4096];
        loop {
            let remaining = deadline.saturating_duration_since(Instant::now());
            if remaining.is_zero() {
                return Err(Error::new(0, "timed out"));
            }
            let sock = self.udp.as_ref().expect("udp");
            let n = match sock.recv(&mut buf) {
                Ok(n) => n,
                Err(e)
                    if e.kind() == io::ErrorKind::TimedOut
                        || e.kind() == io::ErrorKind::WouldBlock =>
                {
                    return Err(Error::from(e));
                }
                Err(e) => {
                    self.udp_failed();
                    return Err(Error::from(e));
                }
            };
            let resp = &buf[..n];
            if resp.len() < 8 || &resp[..8] != RESPONSE_MAGIC {
                continue;
            }
            if resp.len() < 20 || resp[8..20] != nonce[..] {
                continue;
            }
            match self.session.decrypt_response(resp, nonce) {
                Ok(dns) => {
                    if message_truncated(&dns) {
                        self.session.note_truncated();
                        return self.tcp_query(original);
                    }
                    self.rx_packets += 1;
                    return Ok(dns);
                }
                Err(_) => continue,
            }
        }
    }

    /// The TCP exchange: encrypt for TCP, one framed round-trip, decrypt with
    /// the request's nonce.
    fn tcp_query(&mut self, query: &[u8]) -> Result<Vec<u8>, Error> {
        let encrypted = match self.session.encrypt_query(query, true, now_secs()) {
            Ok(v) => v,
            Err(e) if e.code == 4 => {
                self.fetch_certificate()?;
                self.session.encrypt_query(query, true, now_secs())?
            }
            Err(e) => return Err(e),
        };
        let (packet, nonce) = encrypted;
        let resp = tcp_exchange(self.tcp_server, &packet, self.timeout)?;
        let dns = self.session.decrypt_response(&resp, &nonce)?;
        self.rx_packets += 1;
        Ok(dns)
    }
}

/// `DLWDotSocket`'s single exchange on the plain TCP server: `[len][frame]`
/// out, one framed answer back.
fn tcp_exchange(server: SocketAddr, payload: &[u8], timeout: Duration) -> Result<Vec<u8>, Error> {
    let mut conn = TcpStream::connect_timeout(&server, timeout).map_err(Error::from)?;
    conn.set_read_timeout(Some(timeout)).map_err(Error::from)?;
    conn.set_write_timeout(Some(timeout)).map_err(Error::from)?;
    let mut framed = Vec::with_capacity(payload.len() + 2);
    framed.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    framed.extend_from_slice(payload);
    conn.write_all(&framed).map_err(Error::from)?;
    conn.flush().map_err(Error::from)?;
    let mut len = [0u8; 2];
    conn.read_exact(&mut len).map_err(Error::from)?;
    let mut body = vec![0u8; u16::from_be_bytes(len) as usize];
    conn.read_exact(&mut body).map_err(Error::from)?;
    Ok(body)
}

#[cfg(test)]
mod tests {
    use super::*;
    use ring::signature::KeyPair as _;
    use std::net::Ipv4Addr;

    /// URL-safe stamp base64 (`-`/`_` alphabet) the way `sdns://` carries it.
    fn stamp64(raw: &[u8]) -> String {
        crate::ssr::base64_encode(raw)
            .replace('+', "-")
            .replace('/', "_")
            .trim_end_matches('=')
            .to_string()
    }

    /// The stamp's encoder — the parse tests build stamps rather than trusting
    /// a pasted one.
    fn stamp_of(host: &str, port: Option<u16>, pk: &[u8; 32], name: &str) -> String {
        let addr = match port {
            Some(p) => format!("{host}:{p}"),
            None => host.to_string(),
        };
        let mut raw = Vec::new();
        raw.push(1u8);
        raw.extend_from_slice(&0u64.to_le_bytes());
        raw.push(addr.len() as u8);
        raw.extend_from_slice(addr.as_bytes());
        raw.push(32u8);
        raw.extend_from_slice(pk);
        raw.push(name.len() as u8);
        raw.extend_from_slice(name.as_bytes());
        let b64 = stamp64(&raw);
        format!(
            "sdns://{}",
            b64.trim_end_matches('=')
                .replace('+', "-")
                .replace('/', "_")
        )
    }

    #[test]
    fn stamp_round_trip() {
        let pk = [0x42u8; 32];
        let s = Stamp::parse(&stamp_of(
            "185.22.33.44",
            None,
            &pk,
            "2.dnscrypt-cert.example.com",
        ))
        .unwrap();
        assert_eq!(s.host, "185.22.33.44");
        assert_eq!(s.port, 443, "the stamp's default port is 443");
        assert_eq!(s.provider_name, "2.dnscrypt-cert.example.com");
        assert_eq!(s.provider_public_key, pk);
        assert!(s.is_ipv4 && !s.is_ipv6);

        let s = Stamp::parse(&stamp_of("9.9.9.9", Some(8443), &pk, "p")).unwrap();
        assert_eq!((s.host.as_str(), s.port), ("9.9.9.9", 8443));

        let s = Stamp::parse(&stamp_of("[2620:fe::fe]", Some(53), &pk, "p")).unwrap();
        assert_eq!(
            (s.host.as_str(), s.port, s.is_ipv6),
            ("2620:fe::fe", 53, true)
        );
    }

    #[test]
    fn stamp_rejections() {
        let pk = [1u8; 32];
        assert_eq!(
            Stamp::parse("sdns://").unwrap_err().message,
            "Invalid DNS stamp encoding"
        );
        assert_eq!(
            Stamp::parse("http://AAAA").unwrap_err().message,
            "DNSCrypt stamp must start with sdns://"
        );
        // Wrong stamp type byte.
        let mut raw = vec![0u8; 60];
        raw[0] = 0x02;
        let b64 = stamp64(&raw);
        assert_eq!(
            Stamp::parse(&format!("sdns://{b64}")).unwrap_err().message,
            "DNS stamp is not a DNSCrypt stamp"
        );
        // A name, not an IP literal.
        assert_eq!(
            Stamp::parse(&stamp_of("dns.example", None, &pk, "p"))
                .unwrap_err()
                .message,
            "DNSCrypt stamp address must be an IP address"
        );
        // Trailing bytes after the provider name.
        let mut raw = Vec::new();
        raw.push(1u8);
        raw.extend_from_slice(&0u64.to_le_bytes());
        raw.push(9);
        raw.extend_from_slice(b"1.2.3.4:5");
        raw.push(32u8);
        raw.extend_from_slice(&pk);
        raw.push(1u8);
        raw.extend_from_slice(b"p");
        raw.extend_from_slice(b"junk");
        let b64 = stamp64(&raw);
        assert_eq!(
            Stamp::parse(&format!("sdns://{b64}")).unwrap_err().message,
            "Invalid DNSCrypt provider name"
        );
        // Port 0 and non-digit ports.
        for addr in ["1.2.3.4:0", "1.2.3.4:http", "[::1]:"] {
            let mut raw = Vec::new();
            raw.push(1u8);
            raw.extend_from_slice(&0u64.to_le_bytes());
            raw.push(addr.len() as u8);
            raw.extend_from_slice(addr.as_bytes());
            raw.push(32u8);
            raw.extend_from_slice(&pk);
            raw.push(1u8);
            raw.extend_from_slice(b"p");
            let b64 = stamp64(&raw);
            let err = Stamp::parse(&format!("sdns://{b64}")).unwrap_err();
            assert!(
                err.message.contains("port") || err.message.contains("IP"),
                "{addr} => {err}"
            );
        }
    }

    #[test]
    fn cert_query_wire() {
        let (q, id) = cert_query("2.dnscrypt-cert.example.com").unwrap();
        assert_eq!(u16::from_be_bytes([q[0], q[1]]), id);
        assert_eq!(
            &q[2..12],
            &[0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01]
        );
        // The tail is `0010 0001 | 00 | 0029 | 04E4 | 00000000 | 0000`.
        assert_eq!(
            &q[q.len() - 15..],
            &[0, 0x10, 0, 1, 0, 0, 0x29, 0x04, 0xE4, 0, 0, 0, 0, 0, 0]
        );
        assert!(cert_query("").is_none());
        assert!(cert_query(&"x".repeat(64)).is_none(), "label > 0x3F");
    }

    /// Build a certificate blob the way a provider signs it, then the DNS TXT
    /// response that carries it — the test server's half of the handshake.
    struct TestProvider {
        signing: ring::signature::Ed25519KeyPair,
        server_secret: x25519_dalek::StaticSecret,
        client_magic: [u8; 8],
        construction: u16,
    }

    impl TestProvider {
        fn new(construction: u16) -> (TestProvider, [u8; 32]) {
            let rng = ring::rand::SystemRandom::new();
            let doc = ring::signature::Ed25519KeyPair::generate_pkcs8(&rng).unwrap();
            let signing = ring::signature::Ed25519KeyPair::from_pkcs8(doc.as_ref()).unwrap();
            let mut provider_pk = [0u8; 32];
            provider_pk.copy_from_slice(signing.public_key().as_ref());
            (
                TestProvider {
                    signing,
                    server_secret: x25519_dalek::StaticSecret::from(rand_bytes::<32>()),
                    client_magic: rand_bytes::<8>(),
                    construction,
                },
                provider_pk,
            )
        }

        fn certificate(&self, serial: u32, begin: u32, end: u32) -> Vec<u8> {
            let server_pk = x25519_dalek::PublicKey::from(&self.server_secret);
            let mut tail = Vec::with_capacity(52);
            tail.extend_from_slice(server_pk.as_bytes());
            tail.extend_from_slice(&self.client_magic);
            tail.extend_from_slice(&serial.to_be_bytes());
            tail.extend_from_slice(&begin.to_be_bytes());
            tail.extend_from_slice(&end.to_be_bytes());
            let sig = self.signing.sign(&tail);
            let mut cert = Vec::with_capacity(124);
            cert.extend_from_slice(b"DNSCr6fnvWj8"[..4].as_ref());
            cert.extend_from_slice(&self.construction.to_be_bytes());
            cert.extend_from_slice(&0u16.to_be_bytes());
            cert.extend_from_slice(sig.as_ref());
            cert.extend_from_slice(&tail);
            cert
        }

        /// Wrap the cert into single-string TXT answers inside a DNS response
        /// for the cert query id.
        fn cert_response(&self, query: &[u8], serial: u32, begin: u32, end: u32) -> Vec<u8> {
            let cert = self.certificate(serial, begin, end);
            let mut out = Vec::with_capacity(query.len() + 64 + cert.len());
            out.extend_from_slice(&query[..12]);
            out[2] = 0x81;
            out[3] = 0x80;
            out[6] = 0;
            out[7] = 1; // one answer
            out[10] = 0;
            out[11] = 0; // no additional
                         // echo the question
            let qend = question_end(query);
            out.extend_from_slice(&query[12..qend]);
            // answer: name ptr, TXT/IN, ttl, rdata = one charstring
            out.extend_from_slice(&[0xC0, 0x0C]);
            out.extend_from_slice(&[0x00, 0x10, 0x00, 0x01]);
            out.extend_from_slice(&3600u32.to_be_bytes());
            let rdlen = 1 + cert.len();
            out.extend_from_slice(&(rdlen as u16).to_be_bytes());
            out.push(cert.len() as u8);
            out.extend_from_slice(&cert);
            out
        }

        /// Server side of the box: open a client packet, seal a response.
        fn open_query(&self, packet: &[u8], construction: u16) -> Option<([u8; 12], Vec<u8>)> {
            if packet.len() < 52 + 16 {
                return None;
            }
            let client_pk: &[u8; 32] = packet[8..40].try_into().ok()?;
            let mut nonce24 = [0u8; 24];
            nonce24[..12].copy_from_slice(&packet[40..52]);
            let mut client_nonce = [0u8; 12];
            client_nonce.copy_from_slice(&packet[40..52]);
            let key = shared_key(&self.server_secret, client_pk, construction)?;
            let plain = if construction == 2 {
                xchacha_open(&key, &nonce24, &packet[52..])
            } else {
                xsalsa_open(&key, &nonce24, &packet[52..])
            }?;
            Some((client_nonce, plain))
        }

        fn seal_response(
            &self,
            plain: &[u8],
            client_nonce: &[u8; 12],
            client_pk: &[u8; 32],
            construction: u16,
            server_nonce: &[u8; 12],
        ) -> Vec<u8> {
            let key = shared_key(&self.server_secret, client_pk, construction).unwrap();
            let mut nonce24 = [0u8; 24];
            nonce24[..12].copy_from_slice(client_nonce);
            nonce24[12..].copy_from_slice(server_nonce);
            let mut padded = plain.to_vec();
            padded.push(0x80);
            while padded.len() % 64 != 0 {
                padded.push(0);
            }
            let sealed = if construction == 2 {
                xchacha_seal(&key, &nonce24, &padded)
            } else {
                xsalsa_seal(&key, &nonce24, &padded)
            };
            let mut out = Vec::with_capacity(32 + sealed.len());
            out.extend_from_slice(RESPONSE_MAGIC);
            out.extend_from_slice(client_nonce);
            out.extend_from_slice(server_nonce);
            out.extend_from_slice(&sealed);
            out
        }
    }

    /// The offset just past the question section of a DNS message.
    fn question_end(query: &[u8]) -> usize {
        let mut at = 12;
        loop {
            let len = query[at] as usize;
            at += 1;
            if len == 0 {
                break;
            }
            at += len;
        }
        at + 4
    }

    fn session_with(construction: u16) -> (Session, TestProvider) {
        let (provider, provider_pk) = TestProvider::new(construction);
        let mut session = Session::new(&provider_pk).unwrap();
        let (q, _id) = cert_query("test.provider").unwrap();
        let now = now_secs() as u32;
        let resp = provider.cert_response(&q, 7, now - 60, now + 3600);
        session.update_certificate(&resp, now_secs()).unwrap();
        (session, provider)
    }

    #[test]
    fn certificate_installs_and_encrypts() {
        for construction in [1u16, 2] {
            let (session, provider) = session_with(construction);
            assert!(session.ready);
            assert_eq!(session.construction, construction);
            assert_eq!(session.certificate_serial, 7);
            // Encrypt a query, open it as the server, and seal the response.
            let query = dns::query(0x1234, "example.com", 1).unwrap();
            let (packet, nonce) = session.encrypt_query(&query, false, now_secs()).unwrap();
            assert_eq!(&packet[..8], &session.client_magic);
            assert_eq!(&packet[8..40], &session.client_public);
            assert_eq!(&packet[40..52], &nonce);
            let (got_nonce, plain) = provider.open_query(&packet, construction).unwrap();
            assert_eq!(got_nonce, nonce);
            // The server sees `query || 0x80 || zeros`.
            assert_eq!(&plain[..query.len()], &query[..]);
            assert_eq!(plain[query.len()], 0x80);
            // Seal a response and decrypt it back.
            let answer = dns::fake_answer(&query, Ipv4Addr::new(1, 2, 3, 4), 60).unwrap();
            let server_nonce = rand_bytes::<12>();
            let resp = provider.seal_response(
                &answer,
                &nonce,
                &session.client_public,
                construction,
                &server_nonce,
            );
            let got = session.decrypt_response(&resp, &nonce).unwrap();
            assert_eq!(got, answer);
        }
    }

    #[test]
    fn certificate_best_candidate_and_rollback() {
        let (provider, provider_pk) = TestProvider::new(1);
        let mut session = Session::new(&provider_pk).unwrap();
        let (q, _) = cert_query("p").unwrap();
        let now = now_secs() as u32;
        let resp = provider.cert_response(&q, 7, now - 60, now + 3600);
        session.update_certificate(&resp, now_secs()).unwrap();
        // An older serial is a rollback, not a refresh.
        let old = provider.cert_response(&q, 5, now - 60, now + 3600);
        let err = session.update_certificate(&old, now_secs()).unwrap_err();
        assert_eq!(err.message, "DNSCrypt certificate rollback rejected");
        // A newer serial installs.
        let new = provider.cert_response(&q, 9, now - 60, now + 3600);
        session.update_certificate(&new, now_secs()).unwrap();
        assert_eq!(session.certificate_serial, 9);
        // An expired certificate is not a candidate at all.
        let dead = provider.cert_response(&q, 11, now - 3600, now - 60);
        assert_eq!(
            session
                .update_certificate(&dead, now_secs())
                .unwrap_err()
                .message,
            "No usable DNSCrypt certificate"
        );
    }

    #[test]
    fn encrypt_gates_match_the_binary() {
        let (mut session, _provider) = session_with(1);
        let query = dns::query(1, "a.b", 1).unwrap();
        // Not ready → code 4.
        let fresh = Session::new(&[0u8; 32]).unwrap();
        let err = fresh.encrypt_query(&query, false, now_secs()).unwrap_err();
        assert_eq!(err.code, 4);
        // Too short → code 6.
        let err = session
            .encrypt_query(&[0u8; 8], false, now_secs())
            .unwrap_err();
        assert_eq!(err.code, 6);
        // UDP oversize → code 5 "requires TCP"; TCP oversize → code 5 "too large".
        let big = vec![0u8; UDP_QUERY_MAX + 1];
        let err = session.encrypt_query(&big, false, now_secs()).unwrap_err();
        assert_eq!(
            (err.code, err.message.as_str()),
            (5, "DNSCrypt UDP query requires TCP")
        );
        let huge = vec![0u8; TCP_QUERY_MAX + 1];
        let err = session.encrypt_query(&huge, true, now_secs()).unwrap_err();
        assert_eq!(
            (err.code, err.message.as_str()),
            (5, "DNSCrypt TCP query is too large")
        );
        // Expired certificate → code 4.
        session.certificate_not_after = now_secs() as u32 - 1;
        let err = session
            .encrypt_query(&query, false, now_secs())
            .unwrap_err();
        assert_eq!(err.code, 4);
    }

    #[test]
    fn udp_padding_tracks_truncation() {
        let (mut session, provider) = session_with(1);
        let query = dns::query(1, "a.b", 1).unwrap();
        let (packet, nonce) = session.encrypt_query(&query, false, now_secs()).unwrap();
        assert_eq!(packet.len(), 256, "min UDP packet starts at 256");
        session.note_truncated();
        assert_eq!(session.minimum_udp_packet_length, 320);
        for _ in 0..40 {
            session.note_truncated();
        }
        assert_eq!(session.minimum_udp_packet_length, UDP_PACKET_MAX);
        // A truncated decrypted answer still decrypts first.
        let answer = dns::fake_answer(&query, Ipv4Addr::new(9, 9, 9, 9), 60).unwrap();
        let mut tc = answer.clone();
        tc[2] |= 0x02;
        let resp =
            provider.seal_response(&tc, &nonce, &session.client_public, 1, &rand_bytes::<12>());
        let got = session.decrypt_response(&resp, &nonce).unwrap();
        assert!(message_truncated(&got));
        let _ = answer;
    }

    /// Strip the `0x80` padding the client applied — the server's view of a
    /// decrypted query.
    fn unpad(plain: &[u8]) -> &[u8] {
        let end = plain.iter().rposition(|&b| b != 0).expect("padded");
        assert_eq!(plain[end], 0x80);
        &plain[..end]
    }

    /// The loopback DNSCrypt server for the live legs: plaintext DNS
    /// datagrams are certificate queries, datagrams opening with the issued
    /// client magic are box'd DNS queries.
    fn serve_udp(
        sock: UdpSocket,
        provider: &'static TestProvider,
        construction: u16,
        truncate: bool,
        queries: std::sync::Arc<std::sync::atomic::AtomicUsize>,
    ) {
        let mut buf = [0u8; 8192];
        loop {
            let (n, peer) = match sock.recv_from(&mut buf) {
                Ok(v) => v,
                Err(_) => return,
            };
            let pkt = &buf[..n];
            if pkt.len() >= 8 && &pkt[..8] == provider.client_magic {
                if let Some((nonce, plain)) = provider.open_query(pkt, construction) {
                    let query = unpad(&plain).to_vec();
                    let mut answer = dns::fake_answer(&query, Ipv4Addr::new(203, 0, 113, 7), 30)
                        .unwrap_or(query);
                    if truncate {
                        answer[2] |= 0x02;
                    }
                    let resp = provider.seal_response(
                        &answer,
                        &nonce,
                        &pkt[8..40].try_into().unwrap(),
                        construction,
                        &rand_bytes::<12>(),
                    );
                    queries.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                    let _ = sock.send_to(&resp, peer);
                }
                continue;
            }
            if pkt.len() >= 12 {
                let now = now_secs() as u32;
                let resp = provider.cert_response(pkt, 7, now - 60, now + 3600);
                let _ = sock.send_to(&resp, peer);
            }
        }
    }

    /// The TCP half of the same server: one framed request per connection —
    /// cert queries answered in plaintext, box'd queries answered sealed.
    fn serve_tcp(
        listener: std::net::TcpListener,
        provider: &'static TestProvider,
        construction: u16,
    ) {
        for stream in listener.incoming() {
            let Ok(mut stream) = stream else { return };
            let mut len = [0u8; 2];
            if stream.read_exact(&mut len).is_err() {
                continue;
            }
            let mut body = vec![0u8; u16::from_be_bytes(len) as usize];
            if stream.read_exact(&mut body).is_err() {
                continue;
            }
            let resp = if body.len() >= 8 && &body[..8] == provider.client_magic {
                let Some((nonce, plain)) = provider.open_query(&body, construction) else {
                    continue;
                };
                let query = unpad(&plain).to_vec();
                let answer =
                    dns::fake_answer(&query, Ipv4Addr::new(203, 0, 113, 8), 30).unwrap_or(query);
                provider.seal_response(
                    &answer,
                    &nonce,
                    &body[8..40].try_into().unwrap(),
                    construction,
                    &rand_bytes::<12>(),
                )
            } else {
                let now = now_secs() as u32;
                provider.cert_response(&body, 7, now - 60, now + 3600)
            };
            let mut framed = Vec::with_capacity(resp.len() + 2);
            framed.extend_from_slice(&(resp.len() as u16).to_be_bytes());
            framed.extend_from_slice(&resp);
            let _ = stream.write_all(&framed);
        }
    }

    /// A `DnsServer` for the loopback provider — built through the public
    /// `sdns://` parser like a configured upstream.
    fn test_server(addr: SocketAddr, provider_pk: &[u8; 32], name: &str) -> DnsServer {
        let host = if addr.is_ipv4() {
            addr.ip().to_string()
        } else {
            format!("[{}]", addr.ip())
        };
        let mut raw = Vec::new();
        raw.push(1u8);
        raw.extend_from_slice(&0u64.to_le_bytes());
        let a = format!("{host}:{}", addr.port());
        raw.push(a.len() as u8);
        raw.extend_from_slice(a.as_bytes());
        raw.push(32u8);
        raw.extend_from_slice(provider_pk);
        raw.push(name.len() as u8);
        raw.extend_from_slice(name.as_bytes());
        let b64 = stamp64(&raw);
        let sdns = format!(
            "sdns://{}",
            b64.trim_end_matches('=')
                .replace('+', "-")
                .replace('/', "_")
        );
        DnsServer::parse(&sdns).expect("stamp parses")
    }

    #[test]
    fn live_udp_query_round_trip() {
        for construction in [1u16, 2] {
            let (provider, provider_pk) = TestProvider::new(construction);
            let provider: &'static TestProvider = Box::leak(Box::new(provider));
            let udp = UdpSocket::bind("127.0.0.1:0").unwrap();
            crate::poller::udp_no_connreset(&udp);
            let addr = udp.local_addr().unwrap();
            let queries = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
            {
                let queries = queries.clone();
                std::thread::spawn(move || serve_udp(udp, provider, construction, false, queries));
            }
            let server = test_server(addr, &provider_pk, "test.provider");
            let mut sock = Socket::connect(&server, Duration::from_secs(5)).unwrap();
            let q = dns::query(dns::random_id(), "example.com", 1).unwrap();
            let resp = sock.query(&q).unwrap();
            let parsed = dns::parse(&resp).unwrap();
            assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(203, 0, 113, 7)]);
            assert_eq!(parsed.id, message_id(&q));
            assert_eq!(queries.load(std::sync::atomic::Ordering::SeqCst), 1);
            // A second query reuses the installed certificate — no new fetch.
            let q2 = dns::query(dns::random_id(), "two.example", 28).unwrap();
            let resp2 = sock.query(&q2).unwrap();
            assert_eq!(dns::parse(&resp2).unwrap().id, message_id(&q2));
        }
    }

    #[test]
    fn live_truncated_udp_retries_tcp() {
        let (provider, provider_pk) = TestProvider::new(1);
        let provider: &'static TestProvider = Box::leak(Box::new(provider));
        let udp = UdpSocket::bind("127.0.0.1:0").unwrap();
        crate::poller::udp_no_connreset(&udp);
        let addr = udp.local_addr().unwrap();
        let queries = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
        {
            let queries = queries.clone();
            std::thread::spawn(move || serve_udp(udp, provider, 1, true, queries));
        }
        let tcp = std::net::TcpListener::bind(addr).unwrap();
        std::thread::spawn(move || serve_tcp(tcp, provider, 1));
        let server = test_server(addr, &provider_pk, "test.provider");
        let mut sock = Socket::connect(&server, Duration::from_secs(5)).unwrap();
        let q = dns::query(dns::random_id(), "big.example", 1).unwrap();
        let resp = sock.query(&q).unwrap();
        let parsed = dns::parse(&resp).unwrap();
        assert_eq!(
            parsed.addresses(),
            vec![Ipv4Addr::new(203, 0, 113, 8)],
            "the TCP retry's answer, not the truncated UDP one"
        );
    }

    #[test]
    fn live_dnscrypt_tcp_only() {
        let (provider, provider_pk) = TestProvider::new(2);
        let provider: &'static TestProvider = Box::leak(Box::new(provider));
        let udp = UdpSocket::bind("127.0.0.1:0").unwrap();
        crate::poller::udp_no_connreset(&udp);
        let addr = udp.local_addr().unwrap();
        drop(udp);
        let tcp = std::net::TcpListener::bind(addr).unwrap();
        std::thread::spawn(move || serve_tcp(tcp, provider, 2));
        let mut raw = Vec::new();
        raw.push(1u8);
        raw.extend_from_slice(&0u64.to_le_bytes());
        let a = format!("127.0.0.1:{}", addr.port());
        raw.push(a.len() as u8);
        raw.extend_from_slice(a.as_bytes());
        raw.push(32u8);
        raw.extend_from_slice(&provider_pk);
        raw.push(13u8);
        raw.extend_from_slice(b"test.provider");
        let b64 = stamp64(&raw);
        let sdns = format!(
            "sdns://{}#tcp=true",
            b64.trim_end_matches('=')
                .replace('+', "-")
                .replace('/', "_")
        );
        let server = DnsServer::parse(&sdns).expect("stamp parses");
        assert!(server.dnscrypt_tcp());
        let mut sock = Socket::connect(&server, Duration::from_secs(5)).unwrap();
        let q = dns::query(dns::random_id(), "tcp.example", 1).unwrap();
        let resp = sock.query(&q).unwrap();
        let parsed = dns::parse(&resp).unwrap();
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(203, 0, 113, 8)]);
    }

    /// UDP that drops plaintext (certificate) queries but answers box'd ones —
    /// the fetch falls to TCP while queries keep using UDP.
    fn serve_udp_certless(sock: UdpSocket, provider: &'static TestProvider, construction: u16) {
        let mut buf = [0u8; 8192];
        loop {
            let (n, peer) = match sock.recv_from(&mut buf) {
                Ok(v) => v,
                Err(_) => return,
            };
            let pkt = &buf[..n];
            if pkt.len() >= 8 && &pkt[..8] == provider.client_magic {
                if let Some((nonce, plain)) = provider.open_query(pkt, construction) {
                    let query = unpad(&plain).to_vec();
                    let answer = dns::fake_answer(&query, Ipv4Addr::new(203, 0, 113, 9), 30)
                        .unwrap_or(query);
                    let resp = provider.seal_response(
                        &answer,
                        &nonce,
                        &pkt[8..40].try_into().unwrap(),
                        construction,
                        &rand_bytes::<12>(),
                    );
                    let _ = sock.send_to(&resp, peer);
                }
            }
        }
    }

    #[test]
    fn live_udp_cert_fetch_timeout_falls_to_tcp() {
        let (provider, provider_pk) = TestProvider::new(1);
        let provider: &'static TestProvider = Box::leak(Box::new(provider));
        let udp = UdpSocket::bind("127.0.0.1:0").unwrap();
        crate::poller::udp_no_connreset(&udp);
        let addr = udp.local_addr().unwrap();
        std::thread::spawn(move || serve_udp_certless(udp, provider, 1));
        let tcp = std::net::TcpListener::bind(addr).unwrap();
        std::thread::spawn(move || serve_tcp(tcp, provider, 1));
        let server = test_server(addr, &provider_pk, "test.provider");
        let mut sock = Socket::connect(&server, Duration::from_secs(5)).unwrap();
        let q = dns::query(dns::random_id(), "fallback.example", 1).unwrap();
        let resp = sock.query(&q).unwrap();
        // The cert came over TCP; the query itself answered over UDP.
        assert_eq!(
            dns::parse(&resp).unwrap().addresses(),
            vec![Ipv4Addr::new(203, 0, 113, 9)]
        );
    }

    /// A certificate whose validity window lapses is re-fetched lazily by the
    /// next query — the binary's refresh timer folded into the per-query gate.
    #[test]
    fn live_expired_certificate_is_refetched() {
        let (provider, provider_pk) = TestProvider::new(1);
        let provider: &'static TestProvider = Box::leak(Box::new(provider));
        let udp = UdpSocket::bind("127.0.0.1:0").unwrap();
        crate::poller::udp_no_connreset(&udp);
        let addr = udp.local_addr().unwrap();
        let certs = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
        {
            let certs = certs.clone();
            std::thread::spawn(move || {
                let mut buf = [0u8; 8192];
                loop {
                    let (n, peer) = match udp.recv_from(&mut buf) {
                        Ok(v) => v,
                        Err(_) => return,
                    };
                    let pkt = &buf[..n];
                    if pkt.len() >= 8 && &pkt[..8] == provider.client_magic {
                        if let Some((nonce, plain)) = provider.open_query(pkt, 1) {
                            let query = unpad(&plain).to_vec();
                            let answer =
                                dns::fake_answer(&query, Ipv4Addr::new(203, 0, 113, 10), 30)
                                    .unwrap_or(query);
                            let resp = provider.seal_response(
                                &answer,
                                &nonce,
                                &pkt[8..40].try_into().unwrap(),
                                1,
                                &rand_bytes::<12>(),
                            );
                            let _ = udp.send_to(&resp, peer);
                        }
                        continue;
                    }
                    if pkt.len() >= 12 {
                        let now = now_secs() as u32;
                        // One second of validity — the next query after it
                        // lapses must fetch a fresh certificate.
                        let resp = provider.cert_response(pkt, 7, now - 60, now + 1);
                        certs.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                        let _ = udp.send_to(&resp, peer);
                    }
                }
            });
        }
        let server = test_server(addr, &provider_pk, "test.provider");
        let mut sock = Socket::connect(&server, Duration::from_secs(5)).unwrap();
        let q = dns::query(dns::random_id(), "example.com", 1).unwrap();
        sock.query(&q).unwrap();
        assert_eq!(certs.load(std::sync::atomic::Ordering::SeqCst), 1);
        std::thread::sleep(Duration::from_millis(1200));
        let q2 = dns::query(dns::random_id(), "two.example", 1).unwrap();
        sock.query(&q2).unwrap();
        assert_eq!(
            certs.load(std::sync::atomic::Ordering::SeqCst),
            2,
            "an expired certificate is re-fetched before the next query"
        );
    }

    /// The query-rate leg — `cargo test ... -- --ignored perf` runs it.
    #[test]
    #[ignore]
    fn perf_query_rate() {
        let (provider, provider_pk) = TestProvider::new(1);
        let provider: &'static TestProvider = Box::leak(Box::new(provider));
        let udp = UdpSocket::bind("127.0.0.1:0").unwrap();
        crate::poller::udp_no_connreset(&udp);
        let addr = udp.local_addr().unwrap();
        let queries = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
        {
            let queries = queries.clone();
            std::thread::spawn(move || serve_udp(udp, provider, 1, false, queries));
        }
        let server = test_server(addr, &provider_pk, "test.provider");
        let mut sock = Socket::connect(&server, Duration::from_secs(10)).unwrap();
        let start = Instant::now();
        let total = 500usize;
        for i in 0..total {
            let q = dns::query(i as u16, "perf.example", 1).unwrap();
            sock.query(&q).unwrap();
        }
        let elapsed = start.elapsed();
        eprintln!(
            "dnscrypt perf: {total} queries in {elapsed:.2?} — {:.0} q/s, {:.2}ms avg",
            total as f64 / elapsed.as_secs_f64(),
            elapsed.as_secs_f64() * 1000.0 / total as f64
        );
    }
}
