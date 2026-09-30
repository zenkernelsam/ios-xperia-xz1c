//! MASQUE — `DLWMasqueSocket`'s Cloudflare `cf-connect-ip` CONNECT-IP client.
//!
//! Evidence chain (`analysis/.ida-mcp/raw` + live decompiles of PacketTunnel):
//!
//! * `masque_config_init`/`masque_session_new`: transport 0=H3 1=H2
//!   (`server.h2`), port 443 default, sni `consumer-masque.cloudflareclient.com`
//!   (`server.peer`; empty/"off"/"nosni" all fall back to it), uri
//!   `https://cloudflareaccess.com` (`server.link`), wire mtu fixed 1400
//!   (clamped into [1200, 65527]), link mtu `mtu==0||>1280 -> 1280`,
//!   keepalive `0->15, <10->10` s with idle `2*ka`, congestion `proto`
//!   reno=0/cubic=1/bbr=2/brutal=3.
//! * `masque_tls_init`: the private key is mandatory ("invalid private key"
//!   aborts session creation); a self-signed `CN=masque-client` cert
//!   (serial 0, validity now..now+86400) is signed by it and installed for
//!   mTLS. Peer auth is *only* an SPKI pin (`masque_tls_verify_peer_public_key`,
//!   skipped under `allowInsecure` or when no pin is configured); no CA chain
//!   is ever checked (SSL_VERIFY_NONE). ALPN "\x02h3" for H3; H2 tolerates a
//!   missing ALPN but requires "h2" when one is negotiated.
//! * `masque_h3_submit_connect`: HEADERS `{:method CONNECT, :scheme https,
//!   :authority <uri-authority>, :path <uri-path>, :protocol cf-connect-ip,
//!   capsule-protocol ?1, user-agent ""}` on a client bidi stream, gated on
//!   the peer SETTINGS; `:status` 2xx + end-headers -> connected (state 5),
//!   then one ROUTE_ADVERTISEMENT capsule on the stream.
//! * `sub_1004484DC` (H2): nghttp2 settings + CONNECT `{:method,
//!   :authority host[:port], cf-connect-proto: cf-connect-ip,
//!   pq-enabled: false, user-agent ""}`; DATA frames carry capsules;
//!   2xx -> connected.
//! * `masque_quic_send_datagram`: `varint(sid>>2) || varint(0) || pkt`,
//!   total <= 1400.
//! * `sub_100449DF8` (datagram rx): `4*qsid` must equal the connect stream id,
//!   context varint must be 0, payload must pass `masque_ip_is_valid_packet`.
//! * `masque_h2_send_ip`/`sub_100448A1C`: `capsule(0, pkt)` streamed as DATA;
//!   inbound capsules are parsed with residue carry, type 0 delivers a packet.
//! * `masque_session_send_ip`: cfg+73 bit0 is always set by
//!   `setupSessionOnQueue` — outbound packets go out verbatim (the
//!   TTL/hop-limit decrement + IPv4 checksum fixup in
//!   `masque_ip_prepare_outbound` is compiled in but bypassed; it is cloned
//!   here for parity and exercised by the unit tests).
//! * `masque_h3_advertise_default_routes`: capsule type 3, 44-byte body —
//!   `{4, 0.0.0.0, 255.255.255.255, 0} {6, ::, ffff::ffff.., 0}` per RFC 9484.
//! * `masque_ip_is_valid_packet`: v4 len>=20 && ihl*4>=20 && ihl*4<=len;
//!   v6 len>=40. Applied to inbound only.

use crate::backend::ssh::ec;
use crate::backend::ssh::keys::{self, parse_private_key_der, PrivKey};
use crate::backend::{Backend, Datagrams, Server};
use crate::h2 as h2wire;
use crate::h3::{self, qpack};
use crate::io_util::Stream;
use crate::net::Net;
use crate::poller::Socket;
use crate::quic::{self, Quic};
use crate::tls;
use crate::tun::TunDevice;
use quinn_proto::StreamId;
use rustls::pki_types::{CertificateDer, PrivateKeyDer, ServerName, UnixTime};
use smoltcp::iface::SocketHandle;
use smoltcp::socket::{dns, udp::UdpMetadata};
use smoltcp::wire::{IpAddress, IpEndpoint};
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::net::{IpAddr, SocketAddr};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex, MutexGuard};
use std::time::{Duration, Instant as StdInstant};

const HANDSHAKE_TIMEOUT: Duration = Duration::from_secs(15);
/// The lwIP connect deadline — `connectToAddress:server:withTimeout:` clamps
/// `supportsL3` dials to `a5 = 5.0` (0x10008339c) before the lwip socket arms
/// `startConnectTimeout:`.
const CONNECT_TIMEOUT: Duration = Duration::from_secs(5);
const DNS_TIMEOUT: Duration = Duration::from_secs(5);

/// `masque_config_init` literals.
const DEFAULT_SNI: &str = "consumer-masque.cloudflareclient.com";
const DEFAULT_URI: &str = "https://cloudflareaccess.com";
/// `v84 = 1400` — the datagram/capsule wire cap, independent of link mtu.
const WIRE_MTU: usize = 1400;
/// `clampMasqueMTU` — `0` or `>1280` clamps to 1280.
const LINK_MTU: usize = 1280;

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidInput, msg.into())
}

fn bad(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

fn would_block() -> io::Error {
    io::Error::new(io::ErrorKind::WouldBlock, "masque: would block")
}

fn dead_err(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, msg.into())
}

fn resolve(host: &str, port: u16) -> io::Result<SocketAddr> {
    // `didLookupWithRemoteAddrress:` failure → `resolve fail` (the caller
    // maps it to `invalid server address` — the sockaddr gate); the QUIC
    // relay connects only the IPv4-preferred family.
    crate::dns_tunnel::resolve_udp_dial(host, port).map_err(|_| invalid("resolve fail"))
}

// ---------------------------------------------------------------------------
// Wire helpers — `masque_varint_*` is RFC 9000 (`h3::` shares the encoding).
// ---------------------------------------------------------------------------

/// `decodedKeyDataFromString:name:` — trimmed base64, base64url fallback.
fn decode_key64(s: &str) -> Option<Vec<u8>> {
    let s = s.trim();
    if s.is_empty() {
        return None;
    }
    base64_dec(s, false).or_else(|| base64_dec(s, true))
}

fn base64_dec(s: &str, url: bool) -> Option<Vec<u8>> {
    fn val(c: u8, url: bool) -> Option<u8> {
        match c {
            b'A'..=b'Z' => Some(c - b'A'),
            b'a'..=b'z' => Some(c - b'a' + 26),
            b'0'..=b'9' => Some(c - b'0' + 52),
            b'+' => Some(62).filter(|_| !url),
            b'/' => Some(63).filter(|_| !url),
            b'-' => Some(62).filter(|_| url),
            b'_' => Some(63).filter(|_| url),
            _ => None,
        }
    }
    let mut out = Vec::with_capacity(s.len() * 3 / 4);
    let mut acc = 0u32;
    let mut n = 0u32;
    for &c in s.as_bytes() {
        if c == b'=' || c.is_ascii_whitespace() {
            continue;
        }
        acc = (acc << 6) | val(c, url)? as u32;
        n += 6;
        if n >= 8 {
            n -= 8;
            out.push((acc >> n) as u8);
            acc &= (1 << n) - 1;
        }
    }
    if n >= 6 {
        return None;
    }
    Some(out)
}

/// `masque_h3_submit_connect`'s URI split: text after `://`, authority up to
/// the first `/`, path is the remainder (or `/`). Empty input falls back to
/// `cloudflareaccess.com` + `/`.
fn uri_split(uri: &str) -> (String, String) {
    let body = match uri.find("://") {
        Some(i) => &uri[i + 3..],
        None => uri,
    };
    if body.is_empty() {
        return ("cloudflareaccess.com".into(), "/".into());
    }
    match body.find('/') {
        Some(i) => (body[..i].to_string(), body[i..].to_string()),
        None => (body.to_string(), "/".into()),
    }
}

/// The H2 `:authority`: append `:<port>` unless the authority already carries
/// one (`host:port` or `[v6]:port`); a bracketed literal without `:port` also
/// gets the suffix — `sub_1004484DC`'s `memchr(':')`/`memchr(']')` rule.
fn h2_authority(authority: &str, port: u16) -> String {
    let has_port = if authority.starts_with('[') {
        authority
            .find(']')
            .map(|i| authority.as_bytes().get(i + 1) == Some(&b':'))
            .unwrap_or(false)
    } else {
        authority.contains(':')
    };
    if has_port {
        authority.to_string()
    } else {
        format!("{authority}:{port}")
    }
}

/// `masque_capsule_encode` — `varint(type) || varint(len) || payload`.
fn capsule_encode(typ: u64, payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(payload.len() + 16);
    h3::put_varint(&mut out, typ);
    h3::put_varint(&mut out, payload.len() as u64);
    out.extend_from_slice(payload);
    out
}

/// `masque_h3_advertise_default_routes` — capsule type 3, 44-byte body:
/// v4 range 0.0.0.0..255.255.255.255 proto 0, then v6 ::..ffff.. proto 0.
fn route_advertisement_capsule() -> Vec<u8> {
    let mut body = Vec::with_capacity(44);
    body.push(4);
    body.extend_from_slice(&[0, 0, 0, 0]);
    body.extend_from_slice(&[255, 255, 255, 255]);
    body.push(0);
    body.push(6);
    body.extend_from_slice(&[0u8; 16]);
    body.extend_from_slice(&[0xffu8; 16]);
    body.push(0);
    capsule_encode(3, &body)
}

/// Pop one complete `[varint type][varint len][payload]` capsule off `buf`,
/// keeping the residue — `sub_100448A1C`'s exact consume rule.
fn capsule_take(buf: &mut Vec<u8>) -> Option<(u64, Vec<u8>)> {
    let (typ, n1) = h3::get_varint(buf)?;
    let (len, n2) = h3::get_varint(&buf[n1..])?;
    let start = n1 + n2;
    let end = start.checked_add(len as usize)?;
    if buf.len() < end {
        return None;
    }
    let payload = buf[start..end].to_vec();
    buf.drain(..end);
    Some((typ, payload))
}

/// `masque_quic_send_datagram`'s wire shape — `varint(sid>>2) || varint(0)
/// || pkt`. The quarter-stream-id is exactly `StreamId::index()`.
fn h3_datagram(sid: StreamId, pkt: &[u8]) -> Vec<u8> {
    let mut d = Vec::with_capacity(pkt.len() + 16);
    h3::put_varint(&mut d, sid.index());
    h3::put_varint(&mut d, 0);
    d.extend_from_slice(pkt);
    d
}

/// `sub_100449DF8` — quarter-id must map back to the connect stream, the
/// context varint must be 0, and the payload must be a valid IP packet.
/// Returns the packet slice on success.
fn h3_datagram_decode<'a>(connect_sid: StreamId, d: &'a [u8]) -> Option<&'a [u8]> {
    let (qsid, n1) = h3::get_varint(d)?;
    if 4 * qsid != u64::from(connect_sid) {
        return None;
    }
    let (ctx, n2) = h3::get_varint(&d[n1..])?;
    if ctx != 0 {
        return None;
    }
    let pkt = &d[n1 + n2..];
    if valid_ip_packet(pkt) {
        Some(pkt)
    } else {
        None
    }
}

/// `masque_ip_is_valid_packet` — v4 needs len>=20, version 4, ihl>=5 and
/// ihl*4<=len; v6 needs len>=40.
fn valid_ip_packet(p: &[u8]) -> bool {
    match p.first().map(|b| b >> 4) {
        Some(6) => p.len() >= 40,
        Some(4) => {
            p.len() >= 20 && (p[0] & 0xf0) == 0x40 && {
                let ihl = 4 * (p[0] & 0x0f) as usize;
                ihl >= 20 && ihl <= p.len()
            }
        }
        _ => false,
    }
}

/// `masque_ipv4_checksum` — one's-complement header checksum, host order.
fn ipv4_checksum(h: &[u8]) -> u16 {
    let mut sum = 0u32;
    let mut i = 0;
    while i + 1 < h.len() {
        sum += u16::from_be_bytes([h[i], h[i + 1]]) as u32;
        i += 2;
    }
    if i < h.len() {
        sum += (h[i] as u32) << 8;
    }
    while sum >> 16 != 0 {
        sum = (sum & 0xffff) + (sum >> 16);
    }
    !sum as u16
}

/// `masque_ip_prepare_outbound` — TTL/hop-limit >= 2 required, decremented,
/// and the IPv4 header checksum is zeroed and rewritten. In PacketTunnel's
/// socket the flag that bypasses this is always set, so the send path calls
/// it only when `prepare` is configured on (kept for parity + tests).
fn prepare_outbound(p: &mut [u8]) -> io::Result<()> {
    match p.first().map(|b| b >> 4) {
        Some(6) => {
            if p.len() >= 40 {
                let hl = p[7];
                if hl >= 2 {
                    p[7] = hl - 1;
                    return Ok(());
                }
            }
        }
        Some(4) if p.len() >= 20 && (p[0] & 0xf0) == 0x40 => {
            let ihl = 4 * (p[0] & 0x0f) as usize;
            if ihl >= 20 && ihl <= p.len() {
                let ttl = p[8];
                if ttl >= 2 {
                    p[8] = ttl - 1;
                    p[10] = 0;
                    p[11] = 0;
                    let sum = ipv4_checksum(&p[..ihl]);
                    p[10..12].copy_from_slice(&sum.to_be_bytes());
                    return Ok(());
                }
            }
        }
        _ => {}
    }
    Err(invalid("masque: not an outbound IP packet"))
}

// ---------------------------------------------------------------------------
// DER emit — the `CN=masque-client` self-signed client cert from
// `masque_tls_init` (v3, serial 0, now..now+86400, signed by the client key).
// ---------------------------------------------------------------------------

fn der_tlv(tag: u8, body: &[u8]) -> Vec<u8> {
    let mut out = vec![tag];
    if body.len() < 0x80 {
        out.push(body.len() as u8);
    } else if body.len() < 0x100 {
        out.extend_from_slice(&[0x81, body.len() as u8]);
    } else if body.len() < 0x10000 {
        out.extend_from_slice(&[0x82, (body.len() >> 8) as u8, body.len() as u8]);
    } else {
        out.extend_from_slice(&[
            0x83,
            (body.len() >> 16) as u8,
            (body.len() >> 8) as u8,
            body.len() as u8,
        ]);
    }
    out.extend_from_slice(body);
    out
}

fn der_seq(parts: &[&[u8]]) -> Vec<u8> {
    der_tlv(0x30, &parts.concat())
}

fn der_int_be(v: &[u8]) -> Vec<u8> {
    let mut b = v;
    while b.len() > 1 && b[0] == 0 && b[1] & 0x80 == 0 {
        b = &b[1..];
    }
    let mut body = if b.first().map(|x| x & 0x80) == Some(0x80) {
        vec![0u8]
    } else {
        Vec::new()
    };
    body.extend_from_slice(b);
    der_tlv(0x02, &body)
}

fn der_oid(encoded: &[u8]) -> Vec<u8> {
    der_tlv(0x06, encoded)
}

fn der_null() -> Vec<u8> {
    der_tlv(0x05, &[])
}

fn der_utf8(s: &str) -> Vec<u8> {
    der_tlv(0x0c, s.as_bytes())
}

fn der_utc(t: std::time::SystemTime) -> Vec<u8> {
    let secs = t
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs();
    let days = secs / 86400;
    let tod = secs % 86400;
    // Civil date from day count (Howard Hinnant's algorithm).
    let z = days as i64 + 719_468;
    let era = z.div_euclid(146_097);
    let doe = z.rem_euclid(146_097) as u64;
    let yoe = (doe - doe / 1460 + doe / 36524 - doe / 146_096) / 365;
    let y = yoe as i64 + era * 400;
    let doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    let mp = (5 * doy + 2) / 153;
    let d = doy - (153 * mp + 2) / 5 + 1;
    let m = if mp < 10 { mp + 3 } else { mp - 9 };
    let y = if m <= 2 { y + 1 } else { y };
    let s = format!(
        "{:02}{:02}{:02}{:02}{:02}{:02}Z",
        y % 100,
        m,
        d,
        tod / 3600,
        (tod % 3600) / 60,
        tod % 60
    );
    der_tlv(0x17, s.as_bytes())
}

fn der_bits(b: &[u8]) -> Vec<u8> {
    let mut body = vec![0u8];
    body.extend_from_slice(b);
    der_tlv(0x03, &body)
}

fn der_oct(b: &[u8]) -> Vec<u8> {
    der_tlv(0x04, b)
}

fn der_exp0(inner: &[u8]) -> Vec<u8> {
    der_tlv(0xa0, inner)
}

// OID content octets.
const OID_RSA_ENCRYPTION: &[u8] = &[0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01];
const OID_SHA256_WITH_RSA: &[u8] = &[0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0b];
const OID_EC_PUBLIC_KEY: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01];
const OID_P256: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07];
const OID_P384: &[u8] = &[0x2b, 0x81, 0x04, 0x00, 0x22];
const OID_P521: &[u8] = &[0x2b, 0x81, 0x04, 0x00, 0x23];
const OID_ED25519: &[u8] = &[0x2b, 0x65, 0x70];
const OID_ECDSA_SHA256: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x02];
const OID_ECDSA_SHA384: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x03];
const OID_ECDSA_SHA512: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x04];
const OID_CN: &[u8] = &[0x55, 0x04, 0x03];

/// The `AlgorithmIdentifier` for the key's public-key SPKI (alg seq).
fn spki_alg(key: &PrivKey) -> Vec<u8> {
    match key {
        PrivKey::Rsa { .. } => der_seq(&[&der_oid(OID_RSA_ENCRYPTION), &der_null()]),
        PrivKey::Ecdsa { curve, .. } => {
            let coid = match curve.len {
                32 => OID_P256,
                48 => OID_P384,
                _ => OID_P521,
            };
            der_seq(&[&der_oid(OID_EC_PUBLIC_KEY), &der_oid(coid)])
        }
        PrivKey::Ed25519 { .. } => der_seq(&[&der_oid(OID_ED25519)]),
    }
}

/// SubjectPublicKeyInfo DER for the private key's public half.
fn spki_der(key: &PrivKey) -> Vec<u8> {
    let bits = match key {
        PrivKey::Rsa { n, e, .. } => {
            der_seq(&[&der_int_be(&n.to_bytes_be()), &der_int_be(&e.to_bytes_be())])
        }
        PrivKey::Ecdsa { curve, q, .. } => ec::encode_point(curve, q),
        PrivKey::Ed25519 { pub_, .. } => pub_.to_vec(),
    };
    der_seq(&[&spki_alg(key), &der_bits(&bits)])
}

/// Signature AlgorithmIdentifier + the raw signature over `tbs`.
fn sign_tbs(key: &PrivKey, tbs: &[u8]) -> io::Result<(Vec<u8>, Vec<u8>)> {
    use sha2::Digest;
    match key {
        PrivKey::Rsa { n, d, .. } => {
            let digest = sha2::Sha256::digest(tbs);
            let em_len = ((n.bits() + 7) / 8) as usize;
            let em =
                keys::rsa_emsa("sha256", &digest, em_len).ok_or_else(|| bad("masque: rsa pad"))?;
            let sig = keys::rsa_crypt(d, n, &em);
            Ok((der_seq(&[&der_oid(OID_SHA256_WITH_RSA), &der_null()]), sig))
        }
        PrivKey::Ecdsa { curve, d, .. } => {
            let (digest, oid) = match curve.len {
                32 => (sha2::Sha256::digest(tbs).to_vec(), OID_ECDSA_SHA256),
                48 => (sha2::Sha384::digest(tbs).to_vec(), OID_ECDSA_SHA384),
                _ => (sha2::Sha512::digest(tbs).to_vec(), OID_ECDSA_SHA512),
            };
            let (r, s) =
                ec::ecdsa_sign(curve, d, &digest).ok_or_else(|| bad("masque: ecdsa sign"))?;
            let sig = der_seq(&[&der_int_be(&r.to_bytes_be()), &der_int_be(&s.to_bytes_be())]);
            Ok((der_seq(&[&der_oid(oid), &der_null()]), sig))
        }
        PrivKey::Ed25519 { seed, .. } => {
            let kp = ring::signature::Ed25519KeyPair::from_seed_unchecked(seed)
                .map_err(|_| bad("masque: ed25519 key"))?;
            Ok((
                der_seq(&[&der_oid(OID_ED25519)]),
                kp.sign(tbs).as_ref().to_vec(),
            ))
        }
    }
}

/// `masque_tls_init` — build the self-signed client cert:
/// v3, serial 0, `CN=masque-client` subject=issuer, now..now+86400.
fn self_signed_cert(key: &PrivKey) -> io::Result<Vec<u8>> {
    let alg = match key {
        PrivKey::Rsa { .. } => der_seq(&[&der_oid(OID_SHA256_WITH_RSA), &der_null()]),
        PrivKey::Ecdsa { curve, .. } => der_seq(&[
            &der_oid(match curve.len {
                32 => OID_ECDSA_SHA256,
                48 => OID_ECDSA_SHA384,
                _ => OID_ECDSA_SHA512,
            }),
            &der_null(),
        ]),
        PrivKey::Ed25519 { .. } => der_seq(&[&der_oid(OID_ED25519)]),
    };
    let name = der_seq(&[&der_tlv(
        0x31,
        &der_seq(&[&der_oid(OID_CN), &der_utf8("masque-client")]),
    )]);
    let now = std::time::SystemTime::now();
    let tbs = der_seq(&[
        &der_exp0(&der_int_be(&[2])),
        &der_int_be(&[0]),
        &alg,
        &name,
        &der_seq(&[&der_utc(now), &der_utc(now + Duration::from_secs(86400))]),
        &name,
        &spki_der(key),
    ]);
    let (_, sig) = sign_tbs(key, &tbs)?;
    Ok(der_seq(&[&tbs, &alg, &der_bits(&sig)]))
}

/// SubjectPublicKeyInfo bytes out of a DER certificate — the value
/// `EVP_PKEY_eq` compares (`X509_get_pubkey`).
fn spki_of_cert(cert_der: &[u8]) -> Option<Vec<u8>> {
    // (tag, header_len, body_len)
    fn tlv(b: &[u8]) -> Option<(u8, usize, usize)> {
        if b.len() < 2 {
            return None;
        }
        let mut len = b[1] as usize;
        let mut hl = 2;
        if len & 0x80 != 0 {
            let n = len & 0x7f;
            if n > 4 || 2 + n > b.len() {
                return None;
            }
            len = 0;
            for i in 0..n {
                len = (len << 8) | b[2 + i] as usize;
            }
            hl += n;
        }
        if hl + len > b.len() {
            return None;
        }
        Some((b[0], hl, len))
    }
    let (t, hl, len) = tlv(cert_der)?;
    if t != 0x30 {
        return None;
    }
    let tbs = &cert_der[hl..hl + len];
    let (t, hl, len) = tlv(tbs)?;
    if t != 0x30 {
        return None;
    }
    // TBS children: [0] version, serial, alg, issuer, validity, subject, SPKI.
    let mut rest = &tbs[hl..hl + len];
    let mut idx = 0;
    loop {
        let (tag, hl, len) = tlv(rest)?;
        let end = hl + len;
        if idx == 0 && tag != 0xa0 {
            return None;
        }
        if idx == 6 {
            return Some(rest[..end].to_vec());
        }
        idx += 1;
        rest = &rest[end..];
    }
}

/// Sniff the DER private-key container for rustls — PKCS8 wraps an
/// AlgorithmIdentifier SEQ, SEC1's second element is an OCTET STRING, and
/// PKCS1's is the modulus INTEGER.
fn key_der_variant(der: &[u8]) -> io::Result<PrivateKeyDer<'static>> {
    fn tlv(b: &[u8]) -> Option<(u8, usize, usize)> {
        if b.len() < 2 {
            return None;
        }
        let mut len = b[1] as usize;
        let mut hl = 2;
        if len & 0x80 != 0 {
            let n = len & 0x7f;
            if n > 4 || 2 + n > b.len() {
                return None;
            }
            len = 0;
            for i in 0..n {
                len = (len << 8) | b[2 + i] as usize;
            }
            hl += n;
        }
        Some((b[0], hl, len))
    }
    let (t, hl, len) = tlv(der).ok_or_else(|| invalid("masque: bad key DER"))?;
    if t != 0x30 || hl + len > der.len() {
        return Err(invalid("masque: bad key DER"));
    }
    let rest = &der[hl..hl + len];
    let (_, hl2, len2) = tlv(rest).ok_or_else(|| invalid("masque: bad key DER"))?;
    let (t2, _, _) = tlv(&rest[hl2 + len2..]).ok_or_else(|| invalid("masque: bad key DER"))?;
    let v = der.to_vec();
    Ok(match t2 {
        0x30 => PrivateKeyDer::Pkcs8(v.into()),
        0x04 => PrivateKeyDer::Sec1(v.into()),
        _ => PrivateKeyDer::Pkcs1(v.into()),
    })
}

/// `masque_tls_verify_peer_public_key` — the only peer check the binary
/// performs: SPKI equality with the configured `publicKey` (d2i_PUBKEY DER),
/// skipped when `allowInsecure` or no pin. No CA chain, no name check.
#[derive(Debug)]
struct SpkiPin {
    pin: Option<Vec<u8>>,
}

impl rustls::client::danger::ServerCertVerifier for SpkiPin {
    fn verify_server_cert(
        &self,
        end_entity: &CertificateDer<'_>,
        _intermediates: &[CertificateDer<'_>],
        _server_name: &ServerName<'_>,
        _ocsp_response: &[u8],
        _now: UnixTime,
    ) -> Result<rustls::client::danger::ServerCertVerified, rustls::Error> {
        if let Some(pin) = &self.pin {
            let spki = spki_of_cert(end_entity.as_ref()).ok_or(
                rustls::Error::InvalidCertificate(rustls::CertificateError::BadEncoding),
            )?;
            if &spki != pin {
                // "masque tls: peer public key mismatch"
                return Err(rustls::Error::InvalidCertificate(
                    rustls::CertificateError::ApplicationVerificationFailure,
                ));
            }
        }
        Ok(rustls::client::danger::ServerCertVerified::assertion())
    }

    fn verify_tls12_signature(
        &self,
        _m: &[u8],
        _c: &CertificateDer<'_>,
        _d: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        Ok(rustls::client::danger::HandshakeSignatureValid::assertion())
    }

    fn verify_tls13_signature(
        &self,
        _m: &[u8],
        _c: &CertificateDer<'_>,
        _d: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        Ok(rustls::client::danger::HandshakeSignatureValid::assertion())
    }

    fn supported_verify_schemes(&self) -> Vec<rustls::SignatureScheme> {
        use rustls::SignatureScheme::*;
        vec![
            ECDSA_NISTP256_SHA256,
            ECDSA_NISTP384_SHA384,
            ECDSA_NISTP521_SHA512,
            ED25519,
            RSA_PSS_SHA256,
            RSA_PSS_SHA384,
            RSA_PSS_SHA512,
            RSA_PKCS1_SHA256,
            RSA_PKCS1_SHA384,
            RSA_PKCS1_SHA512,
        ]
    }
}

// ---------------------------------------------------------------------------
// Config — `masque_config_init` + `setupSessionOnQueue` field mapping.
// ---------------------------------------------------------------------------

struct MasqueCfg {
    h2: bool,
    host: String,
    port: u16,
    /// `finalHost:finalPort` — fresh port pick per connect.
    dial: super::DialAddr,
    sni: String,
    authority: String,
    path: String,
    keepalive_s: u64,
    cc: &'static str,
    link_mtu: usize,
    /// Optional peer SPKI pin (`server.publicKey` DER); `None` when absent or
    /// `allowInsecure`.
    pin: Option<Vec<u8>>,
    /// `server.privateKey` DER — mandatory client identity.
    key_der: Vec<u8>,
}

fn cfg_from(srv: &Server) -> io::Result<MasqueCfg> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err(invalid("masque: server needs host:port"));
    }
    // SNI: empty/"off"/"nosni" -> the Cloudflare default (case-insensitive).
    let peer = srv.peer.trim();
    let sni = if peer.is_empty()
        || peer.eq_ignore_ascii_case("off")
        || peer.eq_ignore_ascii_case("nosni")
    {
        DEFAULT_SNI.to_string()
    } else {
        peer.to_string()
    };
    let uri = if srv.link.trim().is_empty() {
        DEFAULT_URI
    } else {
        srv.link.trim()
    };
    let (authority, path) = uri_split(uri);
    // keepalive: 0 -> 15, <10 -> 10 (seconds); idle = 2*ka.
    let ka = if srv.keepalive == 0 {
        15
    } else {
        srv.keepalive.max(10)
    };
    // `server.proto`: reno=0 cubic=1(default) bbr=2 brutal=3 — quinn-proto
    // has no brutal controller; it degrades to BBR.
    let cc = if srv.proto.eq_ignore_ascii_case("reno") {
        "reno"
    } else if srv.proto.eq_ignore_ascii_case("bbr") || srv.proto.eq_ignore_ascii_case("brutal") {
        "bbr"
    } else {
        // Empty/cubic/unknown -> the config_init default (cubic = 1).
        "cubic"
    };
    let key_der =
        decode_key64(&srv.private_key).ok_or_else(|| invalid("masque: invalid private key"))?;
    let pin = if srv.allow_insecure {
        None
    } else {
        decode_key64(&srv.public_key)
    };
    let link_mtu = if srv.mtu == 0 || srv.mtu as usize > LINK_MTU {
        LINK_MTU
    } else {
        srv.mtu as usize
    };
    Ok(MasqueCfg {
        h2: srv.h2,
        host: srv.host.clone(),
        port: srv.port,
        dial: srv.dial_addr(),
        sni,
        authority,
        path,
        keepalive_s: ka,
        cc,
        link_mtu,
        pin,
        key_der,
    })
}

fn rustls_config(cfg: &MasqueCfg, alpn: &[u8]) -> io::Result<rustls::ClientConfig> {
    let key = parse_private_key_der(&cfg.key_der)
        .ok_or_else(|| invalid("masque: invalid private key"))?;
    let cert = self_signed_cert(&key)?;
    let key_der = key_der_variant(&cfg.key_der)?;
    let mut c = rustls::ClientConfig::builder()
        .dangerous()
        .with_custom_certificate_verifier(Arc::new(SpkiPin {
            pin: cfg.pin.clone(),
        }))
        .with_client_auth_cert(vec![CertificateDer::from(cert)], key_der)
        .map_err(|e| invalid(format!("masque: client cert: {e}")))?;
    c.alpn_protocols = vec![alpn.to_vec()];
    Ok(c)
}

// ---------------------------------------------------------------------------
// H3 session — `masque_quic_*` + `masque_h3_*` over the tree's quinn wrapper.
// ---------------------------------------------------------------------------

struct H3Dev {
    q: Quic,
    /// CONNECT bidi stream — `session+520`.
    sid: Option<StreamId>,
    fresh_uni: VecDeque<StreamId>,
    /// Classified peer uni streams.
    ctrl_stream: Option<StreamId>,
    enc_stream: Option<StreamId>,
    ctrl_buf: Vec<u8>,
    enc_buf: Vec<u8>,
    /// HEADERS bytes accumulated on the connect stream (pre-connect).
    resp: Vec<u8>,
    qpack: qpack::Decoder,
    /// Peer SETTINGS seen (`*(a3+688)`) — gates `submit_connect`.
    settings_seen: bool,
    connected: bool,
    routes_sent: bool,
    /// Packets staged while the session is still handshaking.
    pendings: VecDeque<Vec<u8>>,
    rxq: VecDeque<Vec<u8>>,
    pkt: Vec<u8>,
    /// `:authority`/`:path` for the delayed CONNECT submission.
    cfg_auth: String,
    cfg_path: String,
    dead: Option<String>,
}

impl H3Dev {
    /// `setupSessionOnQueue` + `startMasqueSessionWithLocalAddress` —
    /// QUIC connect, H3 bootstrap, CONNECT, route advertisement.
    fn establish(cfg: &MasqueCfg) -> io::Result<H3Dev> {
        // `setupSessionOnQueue` — `isValidSockaddrData:` gates the server
        // address before the session is created.
        let remote = resolve(cfg.dial.host(), cfg.dial.port())
            .map_err(|_| invalid("invalid server address"))?;
        let tls = rustls_config(cfg, b"h3")?;
        let transport = quic::transport_config(cfg.keepalive_s, cfg.cc);
        // `masque_session_create` failure → closeWithReason:@"failed to
        // create session" (relay socket + ngtcp2 session alloc).
        let mut q = Quic::new(remote, &cfg.sni, Arc::new(tls), transport)
            .map_err(|_| invalid("failed to create session"))?;
        // `masque_session_start` ∉ {-9,0} → `start failed => %s`. A conn
        // lost during the handshake already carries its named literal
        // (`cert verify error`/`ngtcp2_conn_read_pkt`) — pass it through.
        if let Err(e) = q.wait_connected(quic::HANDSHAKE_TIMEOUT) {
            return Err(if q.lost().is_some() {
                bad(e.to_string())
            } else {
                bad(format!("start failed => {e}"))
            });
        }
        let mut d = H3Dev {
            q,
            sid: None,
            fresh_uni: VecDeque::new(),
            ctrl_stream: None,
            enc_stream: None,
            ctrl_buf: Vec::new(),
            enc_buf: Vec::new(),
            resp: Vec::new(),
            qpack: qpack::Decoder::new(),
            settings_seen: false,
            connected: false,
            routes_sent: false,
            pendings: VecDeque::new(),
            rxq: VecDeque::new(),
            pkt: Vec::new(),
            cfg_auth: cfg.authority.clone(),
            cfg_path: cfg.path.clone(),
            dead: None,
        };
        d.start_h3()?;
        // `masque_session_tick` states 3->4->5: SETTINGS -> CONNECT -> 2xx.
        let deadline = StdInstant::now() + HANDSHAKE_TIMEOUT;
        while !d.connected {
            d.pump()?;
            if let Some(e) = &d.dead {
                return Err(bad(e.clone()));
            }
            if StdInstant::now() > deadline {
                return Err(bad("masque: CONNECT timed out"));
            }
            std::thread::sleep(Duration::from_millis(4));
        }
        Ok(d)
    }

    /// `masque_h3_init` — control uni stream (type 0 + SETTINGS), then QPACK
    /// encoder/decoder uni streams (types 2/3) with their type varint.
    fn start_h3(&mut self) -> io::Result<()> {
        let ctrl = self
            .q
            .open_uni()
            .ok_or_else(|| invalid("masque: no uni stream for control"))?;
        let mut head = Vec::new();
        h3::put_varint(&mut head, h3::STREAM_CONTROL);
        head.extend_from_slice(&h3::frame(h3::FRAME_SETTINGS, &h3::settings_payload()));
        self.write_all(ctrl, &head)?;
        for typ in [h3::STREAM_QPACK_ENC, h3::STREAM_QPACK_DEC] {
            let id = self
                .q
                .open_uni()
                .ok_or_else(|| invalid("masque: no uni stream for qpack"))?;
            let mut t = Vec::new();
            h3::put_varint(&mut t, typ);
            self.write_all(id, &t)?;
        }
        Ok(())
    }

    fn write_all(&mut self, id: StreamId, mut data: &[u8]) -> io::Result<()> {
        while !data.is_empty() {
            match self.q.stream_write(id, data) {
                Ok(n) => data = &data[n..],
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    self.q.pump()?;
                    std::thread::sleep(Duration::from_millis(2));
                }
                Err(e) => return Err(e),
            }
        }
        Ok(())
    }

    /// `masque_h3_submit_connect` — the seven-field CONNECT block.
    fn submit_connect(&mut self) -> io::Result<()> {
        let sid = self
            .q
            .open_bidi()
            .ok_or_else(|| invalid("masque: no bidi stream for CONNECT"))?;
        let block = qpack::encode_block(&[
            (":method", "CONNECT"),
            (":scheme", "https"),
            (":authority", self.cfg_auth.as_str()),
            (":path", self.cfg_path.as_str()),
            (":protocol", "cf-connect-ip"),
            ("capsule-protocol", "?1"),
            ("user-agent", ""),
        ]);
        let head = h3::frame(h3::FRAME_HEADERS, &block);
        self.write_all(sid, &head)?;
        self.sid = Some(sid);
        Ok(())
    }

    /// Pump the QUIC engine and classify inbound streams/datagrams —
    /// `masque_session_tick` + `masque_quic_recv_udp` + the nghttp3 cbs.
    fn pump(&mut self) -> io::Result<()> {
        if self.dead.is_some() {
            return Ok(());
        }
        if let Err(e) = self.q.pump() {
            // A raw OS error is the relay UDP socket dying —
            // `relaySocketDidClose` → closeWithReason:@"relay socket
            // closed"; an engine-level packet-processing failure is
            // `masque_session_recv_packet` → `recv failed => %s`.
            self.dead = Some(if e.raw_os_error().is_some() {
                "relay socket closed".into()
            } else {
                format!("recv failed => {e}")
            });
            return Ok(());
        }
        if let Some(l) = self.q.lost() {
            // Session state 7/8 (draining/closed) observed mid-recv →
            // closeWithReason:@"session closed".
            let _ = l;
            self.dead = Some("session closed".into());
            return Ok(());
        }
        while let Some(id) = self.q.accept_uni() {
            self.fresh_uni.push_back(id);
        }
        // Classify fresh peer uni streams by their leading type varint.
        while let Some(&id) = self.fresh_uni.front() {
            let mut t = [0u8; 8192];
            match self.q.stream_read(id, &mut t) {
                Ok(0) => {
                    self.fresh_uni.pop_front();
                }
                Ok(n) => {
                    match h3::get_varint(&t[..n]) {
                        Some((typ, used)) if used <= n => {
                            match typ {
                                t if t == h3::STREAM_CONTROL => self.ctrl_stream = Some(id),
                                t if t == h3::STREAM_QPACK_ENC => self.enc_stream = Some(id),
                                _ => {}
                            }
                            if used < n {
                                if self.ctrl_stream == Some(id) {
                                    self.ctrl_buf.extend_from_slice(&t[used..n]);
                                } else if self.enc_stream == Some(id) {
                                    self.enc_buf.extend_from_slice(&t[used..n]);
                                }
                            }
                        }
                        _ => {}
                    }
                    self.fresh_uni.pop_front();
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(_) => {
                    self.fresh_uni.pop_front();
                }
            }
        }
        // Drain classified uni streams.
        for (sid, buf_is_ctrl) in [(self.ctrl_stream, true), (self.enc_stream, false)] {
            if let Some(id) = sid {
                let mut tmp = [0u8; 8192];
                loop {
                    match self.q.stream_read(id, &mut tmp) {
                        Ok(0) => break,
                        Ok(n) => {
                            if buf_is_ctrl {
                                self.ctrl_buf.extend_from_slice(&tmp[..n]);
                            } else {
                                self.enc_buf.extend_from_slice(&tmp[..n]);
                            }
                        }
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(_) => break,
                    }
                }
            }
        }
        // QPACK encoder instructions feed the decoder's dynamic table.
        if !self.enc_buf.is_empty() {
            let used = self.qpack.feed_encoder(&self.enc_buf).unwrap_or(0);
            self.enc_buf.drain(..used.min(self.enc_buf.len()));
        }
        // Control stream frames: SETTINGS gates CONNECT submission.
        while let Some((typ, payload)) = h3::pop_frame(&mut self.ctrl_buf) {
            if typ == h3::FRAME_SETTINGS {
                self.settings_seen = true;
                let _ = h3::parse_settings(&payload);
            }
        }
        // CONNECT response headers -> connected; stream data is consumed and
        // dropped (the binary's recv_data cb is a no-op).
        if let Some(sid) = self.sid {
            let mut buf = [0u8; 8192];
            loop {
                match self.q.stream_read(sid, &mut buf) {
                    Ok(0) => {
                        // `sub_100448DBC`: connect stream closed -> state 6.
                        self.dead = Some("masque: connect stream closed".into());
                        break;
                    }
                    Ok(n) => {
                        if !self.connected {
                            self.resp.extend_from_slice(&buf[..n]);
                            while let Some((typ, payload)) = h3::pop_frame(&mut self.resp) {
                                if typ != h3::FRAME_HEADERS {
                                    continue;
                                }
                                match self.qpack.decode_block(&payload) {
                                    Ok(fields) => {
                                        if let Some((_, st)) =
                                            fields.iter().find(|(n, _)| n == ":status")
                                        {
                                            if st
                                                .parse::<u16>()
                                                .map(|s| (200..300).contains(&s))
                                                .unwrap_or(false)
                                            {
                                                self.connected = true;
                                            } else {
                                                self.dead = Some(format!(
                                                    "masque h3: connect failed with status {st}"
                                                ));
                                            }
                                        }
                                    }
                                    Err(_) => {
                                        self.dead = Some("masque h3: bad response headers".into());
                                    }
                                }
                            }
                        }
                        // Post-connect stream bytes are capsules — consumed,
                        // not delivered (datagrams carry the packets).
                    }
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => {
                        self.dead = Some("masque h3: connect stream reset".into());
                        break;
                    }
                }
            }
        }
        // `sub_100449DF8` — datagrams for the connect stream only.
        while let Some(d) = self.q.recv_datagram() {
            let Some(sid) = self.sid else { break };
            if let Some(pkt) = h3_datagram_decode(sid, &d) {
                self.rxq.push_back(pkt.to_vec());
            }
        }
        // SETTINGS-gated CONNECT submission (state 4 -> 5 gate).
        if self.settings_seen && self.sid.is_none() {
            self.submit_connect()?;
        }
        // `masque_h3_advertise_default_routes` once, right after connected.
        // Stream writes go through nghttp3, which wraps the capsule bytes in
        // a DATA frame — `[0][len][capsule]` on the wire.
        if self.connected && !self.routes_sent {
            if let Some(sid) = self.sid {
                let cap = route_advertisement_capsule();
                let frame = h3::frame(h3::FRAME_DATA, &cap);
                self.write_all(sid, &frame)?;
                self.routes_sent = true;
            }
        }
        Ok(())
    }

    /// `masque_session_send_ip` — flag +73 is always set in PacketTunnel:
    /// no TTL/checksum mutation, the packet goes out verbatim. Pre-connect
    /// packets stage in `pendings` like the binary's queue.
    fn send_ip(&mut self, pkt: &[u8]) -> io::Result<()> {
        if !self.connected {
            self.pendings.push_back(pkt.to_vec());
            return Ok(());
        }
        while let Some(p) = self.pendings.pop_front() {
            self.emit_datagram(&p)?;
        }
        self.emit_datagram(pkt)
    }

    /// `masque_quic_send_datagram` — `varint(qsid) || varint(0) || pkt`,
    /// capped at the 1400 wire MTU; oversize drops like the binary.
    fn emit_datagram(&mut self, pkt: &[u8]) -> io::Result<()> {
        let Some(sid) = self.sid else {
            return Ok(());
        };
        let d = h3_datagram(sid, pkt);
        if d.len() > WIRE_MTU {
            // "masque quic: datagram too large" — logged and dropped.
            return Ok(());
        }
        match self.q.send_datagram(&d) {
            Ok(()) => Ok(()),
            Err(e) => {
                // `send_ip` maps -9/-230 (would-block) to a silent drop;
                // quinn's drop=true already absorbs those, so an Err here is
                // terminal (peer disabled datagrams / conn dead).
                self.dead = Some(format!("masque quic: {e}"));
                Err(dead_err("masque: send"))
            }
        }
    }
}

// ---------------------------------------------------------------------------
// H2 session — `masque_h2_*`: TLS over TCP, nghttp2 client, capsule stream.
// ---------------------------------------------------------------------------

struct H2Dev {
    h2: h2wire::Session,
    /// Inbound capsule residue (`session+544` buffer).
    cap: Vec<u8>,
    rxq: VecDeque<Vec<u8>>,
    pkt: Vec<u8>,
    dead: Option<String>,
}

impl H2Dev {
    fn establish(cfg: &MasqueCfg) -> io::Result<H2Dev> {
        // TCP leg — the family race (`connectWithAddress4:address6:` on a
        // plain TCP socket) applies; no chain-proxy gate is known for the
        // masque h2 path, so the dial is exempt.
        let tcp = crate::chain_proxy::connect_gated(cfg.dial.host(), cfg.dial.port(), true)?;
        tcp.set_nodelay(true).ok();
        let config = rustls_config(cfg, b"h2")?;
        let tls = tls::connect_config(tcp, &cfg.sni, config)?;
        // `masque_tls_init`'s ALPN check: absent tolerated, wrong rejected.
        if let Some(alpn) = tls.alpn() {
            if alpn != b"h2" {
                return Err(bad(format!("masque h2: unexpected alpn {alpn:?}")));
            }
        }
        // `sub_1004484DC` — 5 headers, no :path/:scheme.
        let authority = h2_authority(&cfg.authority, cfg.port);
        let h2 = h2wire::Session::open_fields(
            Box::new(tls),
            &[
                (":method", "CONNECT"),
                (":authority", authority.as_str()),
                ("cf-connect-proto", "cf-connect-ip"),
                ("pq-enabled", "false"),
                ("user-agent", ""),
            ],
        )?;
        h2.set_nonblocking(true)?;
        let mut d = H2Dev {
            h2,
            cap: Vec::new(),
            rxq: VecDeque::new(),
            pkt: Vec::new(),
            dead: None,
        };
        let deadline = StdInstant::now() + HANDSHAKE_TIMEOUT;
        loop {
            d.pump()?;
            match d.h2.status() {
                Some(s) if (200..300).contains(&s) => break,
                Some(s) => return Err(bad(format!("masque h2: bad response status {s}"))),
                None => {}
            }
            if let Some(e) = &d.dead {
                return Err(bad(e.clone()));
            }
            if StdInstant::now() > deadline {
                return Err(bad("masque: h2 CONNECT timed out"));
            }
            std::thread::sleep(Duration::from_millis(4));
        }
        Ok(d)
    }

    fn pump(&mut self) -> io::Result<()> {
        if self.dead.is_some() {
            return Ok(());
        }
        self.h2.flush().ok();
        let mut buf = [0u8; 16384];
        loop {
            match self.h2.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    self.cap.extend_from_slice(&buf[..n]);
                    while let Some((typ, payload)) = capsule_take(&mut self.cap) {
                        if typ == 0 && valid_ip_packet(&payload) {
                            self.rxq.push_back(payload);
                        }
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => {
                    self.dead = Some(format!("masque h2: {e}"));
                    break;
                }
            }
        }
        if self.h2.closed() {
            self.dead = Some("masque h2: stream closed".into());
        }
        Ok(())
    }

    /// `masque_h2_send_ip` — capsule type 0 as DATA payload.
    fn send_ip(&mut self, pkt: &[u8]) -> io::Result<()> {
        self.h2.queue_data(&capsule_encode(0, pkt), false);
        match self.h2.flush() {
            Ok(()) => Ok(()),
            Err(e) => Err(dead_err(format!("masque h2: {e}"))),
        }
    }
}

// ---------------------------------------------------------------------------
// Device + backend plumbing — same shape as the OpenConnect device.
// ---------------------------------------------------------------------------

enum Dev {
    H3(H3Dev),
    H2(H2Dev),
}

impl Dev {
    fn dead(&self) -> Option<String> {
        match self {
            Dev::H3(d) => d.dead.clone(),
            Dev::H2(d) => d.dead.clone(),
        }
    }

    fn poll_socket(&self) -> Option<Socket> {
        match self {
            Dev::H3(d) => d.q.poll_socket(),
            Dev::H2(d) => d.h2.poll_socket(),
        }
    }

    fn pump(&mut self) -> io::Result<()> {
        match self {
            Dev::H3(d) => d.pump(),
            Dev::H2(d) => d.pump(),
        }
    }
}

impl TunDevice for Dev {
    fn name(&self) -> &str {
        "masque"
    }

    fn recv(&mut self) -> io::Result<&[u8]> {
        self.pump()?;
        let p = match self {
            Dev::H3(d) => d.rxq.pop_front(),
            Dev::H2(d) => d.rxq.pop_front(),
        };
        match p {
            Some(pkt) => {
                let slot = match self {
                    Dev::H3(d) => &mut d.pkt,
                    Dev::H2(d) => &mut d.pkt,
                };
                *slot = pkt;
                Ok(slot)
            }
            None => {
                if let Some(e) = self.dead() {
                    return Err(dead_err(e));
                }
                Err(would_block())
            }
        }
    }

    fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
        match self {
            Dev::H3(d) => d.send_ip(pkt),
            Dev::H2(d) => d.send_ip(pkt),
        }
    }
}

struct Inner {
    net: Net<Dev>,
    dns: Vec<IpAddress>,
}

impl Inner {
    fn new(dev: Dev, link_mtu: usize, dns: Vec<IpAddress>) -> io::Result<Inner> {
        // CONNECT-IP assigns addresses out of band (`server.ip`); absent, the
        // interface runs unnumbered — smoltcp still needs a source address and
        // any_ip accepts the replies (same placeholder as openconnect).
        let addrs = vec![(
            IpAddress::from(std::net::Ipv4Addr::new(10, 200, 200, 200)),
            32,
        )];
        let mut net = Net::with_addrs(dev, &addrs, link_mtu);
        net.add_default_route(smoltcp::wire::Ipv4Address::new(10, 200, 200, 200));
        Ok(Inner { net, dns })
    }

    fn pump(&mut self) {
        let _ = self.net.dev_mut().pump();
        while self.net.poll() {}
    }

    fn alloc_port(&mut self) -> u16 {
        static PORT: std::sync::atomic::AtomicU16 = std::sync::atomic::AtomicU16::new(49152);
        PORT.fetch_add(1, Ordering::Relaxed).max(49152) % 65000 + 1535
    }

    fn resolve(&mut self, host: &str) -> io::Result<IpAddr> {
        if let Ok(ip) = host.parse::<IpAddr>() {
            return Ok(ip);
        }
        if self.dns.is_empty() {
            return Err(invalid(format!(
                "masque: {host} needs resolution but the server declares no dns"
            )));
        }
        let sh = self.net.dns_open(&self.dns);
        let qh = self
            .net
            .dns_query(sh, host)
            .map_err(|_| invalid(format!("masque: dns query rejected for {host}")))?;
        let deadline = StdInstant::now() + DNS_TIMEOUT;
        let out = loop {
            self.pump();
            match self.net.dns(sh).get_query_result(qh) {
                Ok(addrs) => break addrs.first().map(|a| (*a).into()),
                Err(dns::GetQueryResultError::Pending) => {
                    if StdInstant::now() >= deadline {
                        break None;
                    }
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(_) => break None,
            }
        };
        self.net.remove(sh);
        out.ok_or_else(|| invalid(format!("masque: dns failed for {host}")))
    }
}

pub struct MasqueBackend {
    srv: Server,
    inner: Mutex<Option<Arc<Mutex<Inner>>>>,
}

impl MasqueBackend {
    fn session(&self) -> io::Result<Arc<Mutex<Inner>>> {
        let mut slot = self.inner.lock().expect("masque session slot");
        if let Some(inner) = slot.as_ref() {
            if inner
                .lock()
                .expect("masque inner")
                .net
                .dev_mut()
                .dead()
                .is_none()
            {
                return Ok(inner.clone());
            }
            *slot = None;
        }
        let cfg = cfg_from(&self.srv)?;
        let dns = self
            .srv
            .dns
            .split(',')
            .filter_map(|s| s.trim().parse::<IpAddr>().ok().map(IpAddress::from))
            .collect();
        let dev = if cfg.h2 {
            Dev::H2(H2Dev::establish(&cfg)?)
        } else {
            Dev::H3(H3Dev::establish(&cfg)?)
        };
        let inner = Arc::new(Mutex::new(Inner::new(dev, cfg.link_mtu, dns)?));
        *slot = Some(inner.clone());
        Ok(inner)
    }

    fn wait_connected(inner: &Arc<Mutex<Inner>>, handle: SocketHandle) -> io::Result<()> {
        let deadline = StdInstant::now() + CONNECT_TIMEOUT;
        loop {
            {
                let mut g = inner.lock().expect("masque inner");
                g.pump();
                let dead = g.net.dev_mut().dead();
                let s = g.net.tcp(handle);
                if s.may_send() && s.may_recv() {
                    return Ok(());
                }
                if let Some(d) = dead {
                    return Err(bad(d));
                }
                if !s.is_active() && !s.is_listening() && !s.is_open() {
                    return Err(bad("masque: connect refused"));
                }
            }
            if StdInstant::now() > deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "masque: connect timeout",
                ));
            }
            std::thread::sleep(Duration::from_millis(4));
        }
    }
}

impl Backend for MasqueBackend {
    fn name(&self) -> &str {
        "MASQUE"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid(format!("masque: bad target {target:?}")))?;
        let port: u16 = port.parse().map_err(|_| invalid("masque: bad port"))?;
        let inner = self.session()?;
        let (handle, dst) = {
            let mut g = inner.lock().expect("masque inner");
            let ip = g.resolve(host)?;
            let local = g.alloc_port();
            let dst = SocketAddr::new(ip, port);
            let handle = g.net.connect(local, dst);
            (handle, dst)
        };
        Self::wait_connected(&inner, handle)?;
        Ok(Box::new(MqStream {
            inner,
            handle,
            dst,
            wants_write: AtomicBool::new(false),
        }))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let inner = self.session()?;
        let (handle, dst) = {
            let mut g = inner.lock().expect("masque inner");
            let ip = g.resolve(host)?;
            let local = g.alloc_port();
            let handle = g.net.udp_bind(local);
            (handle, IpEndpoint::new(IpAddress::from(ip), port))
        };
        inner.lock().expect("masque inner").pump();
        Ok(Box::new(MqUdp { inner, handle, dst }))
    }
}

struct MqStream {
    inner: Arc<Mutex<Inner>>,
    handle: SocketHandle,
    dst: SocketAddr,
    wants_write: AtomicBool,
}

impl MqStream {
    fn inner(&self) -> MutexGuard<'_, Inner> {
        self.inner.lock().expect("masque inner")
    }
}

impl Read for MqStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner();
        g.pump();
        if let Some(d) = g.net.dev_mut().dead() {
            return Err(bad(d));
        }
        let s = g.net.tcp(self.handle);
        if !s.may_recv() {
            return Ok(0);
        }
        match s.recv_slice(buf) {
            Ok(0) => Err(would_block()),
            Ok(n) => Ok(n),
            Err(_) if !s.is_open() => Ok(0),
            Err(_) => Err(would_block()),
        }
    }
}

impl Write for MqStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut g = self.inner();
        g.pump();
        if let Some(d) = g.net.dev_mut().dead() {
            return Err(bad(d));
        }
        let s = g.net.tcp(self.handle);
        if !s.may_send() {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "masque: flow closed",
            ));
        }
        let n = s.send_slice(buf).unwrap_or(0);
        self.wants_write.store(n < buf.len(), Ordering::Relaxed);
        if n == 0 && !buf.is_empty() {
            return Err(would_block());
        }
        g.pump();
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut g = self.inner();
        g.pump();
        Ok(())
    }
}

impl Stream for MqStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(invalid("masque: streams cannot be duplicated"))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let mut g = self.inner();
        g.net.tcp(self.handle).close();
        g.pump();
        Ok(())
    }
    fn set_nonblocking(&self, _on: bool) -> io::Result<()> {
        Ok(())
    }
    fn shareable_across_threads(&self) -> bool {
        false
    }
    fn poll_socket(&self) -> Option<Socket> {
        let mut g = self.inner();
        g.net.dev_mut().poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.wants_write.load(Ordering::Relaxed)
    }
}

impl Drop for MqStream {
    fn drop(&mut self) {
        let mut g = self.inner();
        g.net.tcp(self.handle).abort();
        g.net.remove(self.handle);
        g.pump();
    }
}

struct MqUdp {
    inner: Arc<Mutex<Inner>>,
    handle: SocketHandle,
    dst: IpEndpoint,
}

impl Datagrams for MqUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut g = self.inner.lock().expect("masque inner");
        g.pump();
        let s = g.net.udp(self.handle);
        s.send_slice(data, UdpMetadata::from(self.dst))
            .map_err(|_| invalid("masque: udp send rejected"))?;
        g.pump();
        Ok(())
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner.lock().expect("masque inner");
        g.pump();
        if let Some(d) = g.net.dev_mut().dead() {
            return Err(bad(d));
        }
        let s = g.net.udp(self.handle);
        match s.recv_slice(buf) {
            Ok((n, _meta)) => Ok(n),
            Err(_) => Err(would_block()),
        }
    }

    fn poll_socket(&self) -> Option<Socket> {
        let mut g = self.inner.lock().expect("masque inner");
        g.net.dev_mut().poll_socket()
    }
}

impl Drop for MqUdp {
    fn drop(&mut self) {
        let mut g = self.inner.lock().expect("masque inner");
        g.net.remove(self.handle);
        g.pump();
    }
}

/// `DLWMasqueBackend`'s registry builder — `backendHandshake` returns YES.
pub fn new(s: &Server) -> Result<Box<dyn Backend>, String> {
    if s.host.is_empty() || s.port == 0 {
        return Err("masque: server needs host:port".into());
    }
    Ok(Box::new(MasqueBackend {
        srv: s.clone(),
        inner: Mutex::new(None),
    }))
}

#[cfg(test)]
mod tests;
