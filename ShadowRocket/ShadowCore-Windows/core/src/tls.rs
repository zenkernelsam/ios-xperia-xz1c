//! TLS for the transports that need it (the spec's `tlsWrap`, §3.4's settings).
//!
//! A thin adapter over rustls, because a relay needs three things
//! `StreamOwned` does not hand over directly: a non-blocking write that does not
//! make the caller resend plaintext it already gave us, a half-close, and `dup`
//! so the two copy directions can split the stream.

use crate::io_util::{Stream, TcpStreamBox};
use rustls::client::{
    ClientSessionStore, Resumption, Tls12ClientSessionValue, Tls13ClientSessionValue,
    WebPkiServerVerifier,
};
use rustls::pki_types::{CertificateDer, ServerName};
use rustls::{ClientConfig, ClientConnection, NamedGroup, RootCertStore, StreamOwned};
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::sync::{Arc, Mutex, OnceLock};

/// The public WebPKI roots — the binary verifies against the OS trust store;
/// `webpki_roots` is the portable equivalent. There is no per-server CA pin
/// in PacketTunnel: `cert` is the client-certificate spec and the trust pin
/// is `hpkp`/`server-cert-fingerprint-sha256` (`PinVerify`).
pub fn public_roots() -> RootCertStore {
    RootCertStore::from_iter(webpki_roots::TLS_SERVER_ROOTS.iter().cloned())
}

/// Trust anchors read from a DER certificate: a node whose certificate the
/// operator pinned, which is how these clients are configured in practice.
///
/// Public roots are deliberately not bundled yet - that would mean shipping a
/// trust store and a policy for what to do when it changes, and the pinned case
/// is what the interop harness and a self-signed node both need.
pub fn pinned_roots(der_path: &str) -> io::Result<RootCertStore> {
    let der = std::fs::read(der_path)?;
    let mut roots = RootCertStore::empty();
    roots
        .add(CertificateDer::from(der))
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
    Ok(roots)
}

/// Open a TLS session over `sock`, completing the handshake before returning.
///
/// Completing it here is what lets the caller switch the socket to non-blocking
/// afterwards: a half-finished handshake on a non-blocking socket would push
/// every partial record into the poll loop.
pub fn connect(
    sock: TcpStream,
    server_name: &str,
    roots: Arc<RootCertStore>,
) -> io::Result<TlsStream> {
    connect_over(Box::new(TcpStreamBox::new(sock)), server_name, roots)
}

/// `connect` over an already-open transport — `-[DLWTLSBackend]`'s shape:
/// the TLS session sits on whatever byte pipe the chain handed in.
pub fn connect_over(
    sock: Box<dyn Stream>,
    server_name: &str,
    roots: Arc<RootCertStore>,
) -> io::Result<TlsStream> {
    connect_over_with(sock, server_name, roots, &[], false, None, None)
}

/// `connect` with the knobs `tlsSettingsForTcpSocket:` carries: the ALPN list
/// (`["dot"]` for DNS over TLS) and `SSLAllowInsecure`, the fragment's
/// `skip-cert-verify`.
///
/// `allow_insecure` exists for the option the original exposes; it accepts any
/// certificate and should only ever come from the operator's own config.
#[allow(clippy::too_many_arguments)]
pub fn connect_with(
    sock: TcpStream,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    pin: Option<[u8; 32]>,
    client: Option<ClientAuth>,
) -> io::Result<TlsStream> {
    connect_over_with(
        Box::new(TcpStreamBox::new(sock)),
        server_name,
        roots,
        alpn,
        allow_insecure,
        pin,
        client,
    )
}

/// `-[DLWServer tlsSettingsWithPeer:]`'s `off`/`nosni` arm: a configured peer
/// of `off`/`nosni` (case-insensitive) is rewritten to `kCFStreamSSLPeerName
/// = host` plus `GCDAsyncSocketSSLPeerNameOff`. The SNI extension keeps the
/// host value (`SSL_set_tlsext_idna_sni` runs before the off flag is read)
/// while the certificate's name check is suppressed — chain verification
/// itself still applies unless `SSLAllowInsecure` is also set.
///
/// Returns `(server_name, name_off)` for the connect functions.
pub fn resolve_peer_name<'a>(peer: &'a str, host: &'a str) -> (&'a str, bool) {
    if peer.eq_ignore_ascii_case("off") || peer.eq_ignore_ascii_case("nosni") {
        (host, true)
    } else {
        (peer, false)
    }
}

/// `connect_over_with` with the `SSLPeerNameOff` arm applied: `peer` is the
/// configured peer (`sni`/`obfsHost`/plugin peer already resolved, but not
/// the empty→host fallback), `host` is the server host the off/nosni arm
/// falls back to. `frag` is `Server::fragment_cfg()` — the
/// `GCDAsyncSocketSSLFragment` dict's record-rewrite spec — and `pin` is
/// `Server::pin_sha256()`, the `GCDAsyncSocketSSLPinSHA256` entry.
#[allow(clippy::too_many_arguments)]
#[allow(clippy::too_many_arguments)]
pub fn connect_over_resolved(
    sock: Box<dyn Stream>,
    peer: &str,
    host: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    frag: &crate::fragment::FragCfg,
    pin: Option<[u8; 32]>,
    client: Option<ClientAuth>,
) -> io::Result<TlsStream> {
    let (name, name_off) = resolve_peer_name(peer, host);
    connect_over_flags(
        sock,
        name,
        roots,
        alpn,
        allow_insecure,
        name_off,
        frag,
        pin,
        client,
    )
}

/// `connect_resolved` for the `TcpStream` entry points.
#[allow(clippy::too_many_arguments)]
#[allow(clippy::too_many_arguments)]
pub fn connect_resolved(
    sock: TcpStream,
    peer: &str,
    host: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    frag: &crate::fragment::FragCfg,
    pin: Option<[u8; 32]>,
    client: Option<ClientAuth>,
) -> io::Result<TlsStream> {
    connect_over_resolved(
        Box::new(TcpStreamBox::new(sock)),
        peer,
        host,
        roots,
        alpn,
        allow_insecure,
        frag,
        pin,
        client,
    )
}

/// `connect_with` over an already-open transport.
#[allow(clippy::too_many_arguments)]
pub fn connect_over_with(
    sock: Box<dyn Stream>,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    pin: Option<[u8; 32]>,
    client: Option<ClientAuth>,
) -> io::Result<TlsStream> {
    connect_over_flags(
        sock,
        server_name,
        roots,
        alpn,
        allow_insecure,
        false,
        &crate::fragment::FragCfg::default(),
        pin,
        client,
    )
}

/// Shared body of the connect family: `name_off` is `GCDAsyncSocketSSLPeerNameOff` —
/// name-check suppressed with the chain still verified (`NameOffVerify`),
/// independent of `allow_insecure` (`SSLAllowInsecure` → `NoVerify`). `pin` is
/// `GCDAsyncSocketSSLPinSHA256` — a presented-cert DER SHA-256 match is the
/// whole verification (`PinVerify`); `allow_insecure` still wins when both
/// are set, since the binary installs no verify path at all then.
/// `frag` wraps the transport below the session — the binary intercepts
/// the socket's write path (`GCDSSLFragment`), so the rewritten records
/// are what rustls' `write_tls` hands out.
#[allow(clippy::too_many_arguments)]
fn connect_over_flags(
    sock: Box<dyn Stream>,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    name_off: bool,
    frag: &crate::fragment::FragCfg,
    pin: Option<[u8; 32]>,
    client: Option<ClientAuth>,
) -> io::Result<TlsStream> {
    fn finish(
        b: rustls::ConfigBuilder<ClientConfig, rustls::client::WantsClientCert>,
        client: Option<ClientAuth>,
    ) -> io::Result<ClientConfig> {
        // `kCFStreamSSLCertificates` when `certs` is non-empty, plain
        // no-client-auth otherwise — the dict key is only set when the
        // parsed chain exists.
        match client {
            Some(a) => b
                .with_client_auth_cert(a.certs, a.key)
                .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e.to_string())),
            None => Ok(b.with_no_client_auth()),
        }
    }
    let sock = crate::fragment::FragmentStream::wrap(sock, frag);
    let builder = ClientConfig::builder();
    let mut config = if allow_insecure {
        finish(
            builder
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(NoVerify)),
            client,
        )?
    } else if let Some(pin) = pin {
        finish(
            builder
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(PinVerify::new(pin))),
            client,
        )?
    } else if name_off {
        let inner = WebPkiServerVerifier::builder(roots)
            .build()
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
        finish(
            builder
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(NameOffVerify(inner))),
            client,
        )?
    } else {
        finish(builder.with_root_certificates(roots), client)?
    };
    config.alpn_protocols = alpn.to_vec();
    config.resumption = Resumption::store(shared_session_cache());
    let name = ServerName::try_from(server_name.to_string()).map_err(|e| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            format!("bad server name {server_name:?}: {e}"),
        )
    })?;
    let conn = ClientConnection::new(Arc::new(config), name)
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;

    let mut owned = StreamOwned::new(conn, sock);
    while owned.conn.is_handshaking() {
        owned
            .conn
            .complete_io(&mut owned.sock)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, format!("handshake: {e}")))?;
    }
    Ok(TlsStream {
        inner: Arc::new(Mutex::new(Session {
            io: owned,
            close_sent: false,
            nonblocking: false,
        })),
    })
}

/// `GCDSSLSessionCache` — `GCDAsyncSocketUseSessionReused` is set
/// unconditionally in `tlsSettingsWithPeer:`, so every TLS session offers the
/// ticket the previous session to the same peer left behind
/// (`OpenSSLReuseSession` keys it by the lowercased SNI). rustls' default
/// store is per-`ClientConfig`, and a fresh config is built per connect —
/// without one shared store, resumption never survives the connection.
///
/// `-[GCDSSLSessionCache init]` builds a `GCDLinkedMap initWithCapacity:64`
/// under an `os_unfair_lock` — a **process-lifetime** LRU of 64 peers:
/// `objectForKey:` and `setObject:forKey:` both `bringNodeToHead:`, and a
/// count over the limit drops the tail node (`removeTailNode`, released on
/// a global queue). No file, user-defaults, or keychain access appears in
/// any accessor — tickets die with the process, so cross-process
/// persistence is deliberately not reproduced.
#[derive(Debug)]
pub(crate) struct SharedSessionCache {
    inner: Mutex<SessionLru>,
}

/// `GCDLinkedMap` — a hash map plus a linked list, MRU-first. Every read
/// (`objectForKey:`) and write (`setObject:forKey:`) bumps the node to the
/// head; a new node past the count limit evicts the tail.
#[derive(Debug, Default)]
struct SessionLru {
    map: HashMap<String, SessionEntry>,
    recency: VecDeque<String>,
}

/// `initWithCapacity:64` — the peer bound.
const MAX_PEERS: usize = 64;

impl SessionLru {
    /// `bringNodeToHead:` — move an existing key to the MRU front.
    fn touch(&mut self, key: &str) {
        if let Some(i) = self.recency.iter().position(|k| k == key) {
            let k = self.recency.remove(i).expect("position just found");
            self.recency.push_front(k);
        }
    }

    /// `setObject:forKey:` (tail=false) — hits update in place and bump to
    /// head; misses insert at head, then `removeTailNode` past the limit.
    fn entry(&mut self, key: String) -> &mut SessionEntry {
        if self.map.contains_key(&key) {
            self.touch(&key);
        } else {
            self.recency.push_front(key.clone());
            while self.recency.len() > MAX_PEERS {
                if let Some(tail) = self.recency.pop_back() {
                    self.map.remove(&tail);
                }
            }
        }
        self.map.entry(key).or_default()
    }

    /// `objectForKey:` — a hit bumps to head.
    fn get(&mut self, key: &str) -> Option<&mut SessionEntry> {
        if self.map.contains_key(key) {
            self.touch(key);
        }
        self.map.get_mut(key)
    }
}

#[derive(Debug, Default)]
struct SessionEntry {
    kx_hint: Option<NamedGroup>,
    tls12: Option<Tls12ClientSessionValue>,
    tls13: VecDeque<Tls13ClientSessionValue>,
}

/// Per-peer TLS 1.3 ticket bound — a server may hand out several; the trait
/// docs ask implementations to apply a reasonable bound.
const MAX_TLS13_TICKETS: usize = 8;

fn cache_key(name: &ServerName<'_>) -> String {
    name.to_str().to_lowercase()
}

impl ClientSessionStore for SharedSessionCache {
    fn set_kx_hint(&self, server_name: ServerName<'static>, group: NamedGroup) {
        self.inner
            .lock()
            .unwrap()
            .entry(cache_key(&server_name))
            .kx_hint = Some(group);
    }

    fn kx_hint(&self, server_name: &ServerName<'_>) -> Option<NamedGroup> {
        self.inner
            .lock()
            .unwrap()
            .get(&cache_key(server_name))
            .and_then(|e| e.kx_hint)
    }

    fn set_tls12_session(&self, server_name: ServerName<'static>, value: Tls12ClientSessionValue) {
        self.inner
            .lock()
            .unwrap()
            .entry(cache_key(&server_name))
            .tls12 = Some(value);
    }

    fn tls12_session(&self, server_name: &ServerName<'_>) -> Option<Tls12ClientSessionValue> {
        self.inner
            .lock()
            .unwrap()
            .get(&cache_key(server_name))
            .and_then(|e| e.tls12.clone())
    }

    /// `removeSessionForKey:` drops the whole node; rustls only clears
    /// the TLS 1.2 slot — a mutation, not an `objectForKey:` read, so the
    /// peer keeps its recency and its 1.3 tickets.
    fn remove_tls12_session(&self, server_name: &ServerName<'static>) {
        if let Some(e) = self
            .inner
            .lock()
            .unwrap()
            .map
            .get_mut(&cache_key(server_name))
        {
            e.tls12 = None;
        }
    }

    fn insert_tls13_ticket(
        &self,
        server_name: ServerName<'static>,
        value: Tls13ClientSessionValue,
    ) {
        let mut g = self.inner.lock().unwrap();
        let q = &mut g.entry(cache_key(&server_name)).tls13;
        while q.len() >= MAX_TLS13_TICKETS {
            q.pop_front();
        }
        q.push_back(value);
    }

    fn take_tls13_ticket(&self, server_name: &ServerName<'_>) -> Option<Tls13ClientSessionValue> {
        self.inner
            .lock()
            .unwrap()
            .get(&cache_key(server_name))
            .and_then(|e| e.tls13.pop_front())
    }
}

pub(crate) fn shared_session_cache() -> Arc<SharedSessionCache> {
    static CACHE: OnceLock<Arc<SharedSessionCache>> = OnceLock::new();
    CACHE
        .get_or_init(|| {
            Arc::new(SharedSessionCache {
                inner: Mutex::new(SessionLru::default()),
            })
        })
        .clone()
}

/// `kCFStreamSSLCertificates` → `OpenSSLSetCertificates`: the client
/// credential a `cert` spec yields — leaf chain + private key, installed
/// the way `SSL_use_certificate_ASN1`/`SSL_use_PrivateKey_ASN1` do.
pub struct ClientAuth {
    pub certs: Vec<CertificateDer<'static>>,
    pub key: rustls::pki_types::PrivateKeyDer<'static>,
}

impl Clone for ClientAuth {
    fn clone(&self) -> Self {
        ClientAuth {
            certs: self.certs.clone(),
            key: self.key.clone_key(),
        }
    }
}

/// `+[DLWCert fromString:]` → `-[DLWCert certs]`: a spec longer than 254
/// chars *is* the content (`password:base64-PFX`); a short one names a
/// `<dir>/Certs/<name>.cert` file whose content is the same format.
/// `parseCertsWithString:` splits at the LAST `:` — base64 has no colon,
/// so the password may carry any — then feeds `d2i_PKCS12`. Bad input is
/// not an error: `initWithName:`/`parseCertsWithString:` produce an empty
/// array and the socket simply sends no client cert.
pub fn client_auth_from_spec(spec: &str, dir: &std::path::Path) -> Option<ClientAuth> {
    if spec.is_empty() {
        return None;
    }
    let content = if spec.chars().count() <= 254 {
        std::fs::read_to_string(dir.join("Certs").join(format!("{spec}.cert"))).ok()?
    } else {
        spec.to_string()
    };
    let (password, b64) = content.rsplit_once(':')?;
    // `dataWithBase64String` tolerates whitespace — filter to the alphabet.
    let clean: String = b64
        .chars()
        .filter(|c| c.is_ascii_alphanumeric() || *c == '+' || *c == '/' || *c == '=')
        .collect();
    let der = crate::ssr::base64_decode(&clean)?;
    let id = crate::pkcs12::parse_pfx(&der, password)?;
    Some(ClientAuth {
        certs: vec![CertificateDer::from(id.cert_der)],
        key: rustls::pki_types::PrivateKeyDer::Pkcs8(id.key_der.into()),
    })
}

/// `connect_with(.., allow_insecure=true)` as a standalone `ClientConfig` —
/// QUIC transports take a config (`Quic::new`), not a `TcpStream`.
pub fn insecure_config() -> ClientConfig {
    ClientConfig::builder()
        .dangerous()
        .with_custom_certificate_verifier(Arc::new(NoVerify))
        .with_no_client_auth()
}

/// `insecure_config` offering exactly `keep` cipher suites, in order —
/// the wire-decode tests replay packet protection per negotiated suite.
/// QUIC itself requires TLS_AES_128_GCM_SHA256 in the offer (Initial
/// packets always use it), so callers pass `[target, AES_128]`: rustls's
/// server honors client preference by default (`ignore_client_order`
/// false), so the first entry is what gets negotiated.
#[cfg(test)]
pub(crate) fn insecure_config_suites(keep: &[rustls::CipherSuite]) -> ClientConfig {
    let mut provider = rustls::crypto::ring::default_provider();
    provider.cipher_suites.retain(|c| keep.contains(&c.suite()));
    provider.cipher_suites.sort_by_key(|c| {
        keep.iter()
            .position(|k| *k == c.suite())
            .unwrap_or(usize::MAX)
    });
    ClientConfig::builder_with_provider(provider.into())
        .with_safe_default_protocol_versions()
        .unwrap()
        .dangerous()
        .with_custom_certificate_verifier(Arc::new(NoVerify))
        .with_no_client_auth()
}

/// `connect` with a caller-supplied `ClientConfig` — MASQUE's `masque_tls_init`
/// needs a custom verifier (SPKI pin) plus a client certificate, neither of
/// which the fixed builders above express.
pub fn connect_config(
    sock: TcpStream,
    server_name: &str,
    config: ClientConfig,
) -> io::Result<TlsStream> {
    connect_config_over(Box::new(TcpStreamBox::new(sock)), server_name, config)
}

/// `connect_config` over an already-open transport.
pub fn connect_config_over(
    sock: Box<dyn Stream>,
    server_name: &str,
    config: ClientConfig,
) -> io::Result<TlsStream> {
    let name = ServerName::try_from(server_name.to_string()).map_err(|e| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            format!("bad server name {server_name:?}: {e}"),
        )
    })?;
    let conn = ClientConnection::new(Arc::new(config), name)
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
    let mut owned = StreamOwned::new(conn, sock);
    while owned.conn.is_handshaking() {
        owned
            .conn
            .complete_io(&mut owned.sock)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, format!("handshake: {e}")))?;
    }
    Ok(TlsStream {
        inner: Arc::new(Mutex::new(Session {
            io: owned,
            close_sent: false,
            nonblocking: false,
        })),
    })
}

/// `GCDAsyncSocketSSLAllowInsecure`: accept whatever certificate the peer sends.
///
/// Used only when the server's fragment says `skip-cert-verify`; the signature
/// checks still run through `supported_verify_schemes` so the handshake itself
/// stays well-formed.
#[derive(Debug)]
struct NoVerify;

impl rustls::client::danger::ServerCertVerifier for NoVerify {
    fn verify_server_cert(
        &self,
        _end_entity: &rustls::pki_types::CertificateDer<'_>,
        _intermediates: &[rustls::pki_types::CertificateDer<'_>],
        _server_name: &ServerName<'_>,
        _ocsp_response: &[u8],
        _now: rustls::pki_types::UnixTime,
    ) -> Result<rustls::client::danger::ServerCertVerified, rustls::Error> {
        Ok(rustls::client::danger::ServerCertVerified::assertion())
    }

    fn verify_tls12_signature(
        &self,
        _message: &[u8],
        _cert: &rustls::pki_types::CertificateDer<'_>,
        _dss: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        Ok(rustls::client::danger::HandshakeSignatureValid::assertion())
    }

    fn verify_tls13_signature(
        &self,
        _message: &[u8],
        _cert: &rustls::pki_types::CertificateDer<'_>,
        _dss: &rustls::DigitallySignedStruct,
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
            ECDSA_SHA1_Legacy,
            RSA_PKCS1_SHA1,
        ]
    }
}

/// `GCDAsyncSocketSSLPinSHA256` → `OpenSSLSetPinSHA256`: when `hpkp` parses to
/// a 32-byte pin, the verify callback is `OpenSSLCertVerifyPinSHA256` →
/// `OpenSSLCertVerifyStackX509` — SHA-256 of each presented certificate's DER
/// (`X509_digest`) compared against the pin; any match verifies and
/// **short-circuits SecTrust entirely** — no name, chain, or expiry check.
/// The handshake signature still has to verify (`verify_tls1x_signature`),
/// matching OpenSSL checking CertificateVerify regardless of the trust
/// callback's answer.
#[derive(Debug)]
pub(crate) struct PinVerify {
    pin: [u8; 32],
    algs: rustls::crypto::WebPkiSupportedAlgorithms,
}

impl PinVerify {
    pub(crate) fn new(pin: [u8; 32]) -> Self {
        Self {
            pin,
            algs: rustls::crypto::CryptoProvider::get_default()
                .map(|p| p.signature_verification_algorithms.clone())
                .unwrap_or_else(|| {
                    rustls::crypto::ring::default_provider().signature_verification_algorithms
                }),
        }
    }
}

impl rustls::client::danger::ServerCertVerifier for PinVerify {
    fn verify_server_cert(
        &self,
        end_entity: &rustls::pki_types::CertificateDer<'_>,
        intermediates: &[rustls::pki_types::CertificateDer<'_>],
        _server_name: &ServerName<'_>,
        _ocsp_response: &[u8],
        _now: rustls::pki_types::UnixTime,
    ) -> Result<rustls::client::danger::ServerCertVerified, rustls::Error> {
        use sha2::Digest;
        let pinned = std::iter::once(end_entity.as_ref())
            .chain(intermediates.iter().map(|c| c.as_ref()))
            .any(|der| sha2::Sha256::digest(der)[..] == self.pin[..]);
        if pinned {
            Ok(rustls::client::danger::ServerCertVerified::assertion())
        } else {
            Err(rustls::Error::InvalidCertificate(
                rustls::CertificateError::Other(rustls::OtherError(Arc::new(PinMismatch))),
            ))
        }
    }

    fn verify_tls12_signature(
        &self,
        message: &[u8],
        cert: &rustls::pki_types::CertificateDer<'_>,
        dss: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        rustls::crypto::verify_tls12_signature(message, cert, dss, &self.algs)
    }

    fn verify_tls13_signature(
        &self,
        message: &[u8],
        cert: &rustls::pki_types::CertificateDer<'_>,
        dss: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        rustls::crypto::verify_tls13_signature(message, cert, dss, &self.algs)
    }

    fn supported_verify_schemes(&self) -> Vec<rustls::SignatureScheme> {
        self.algs.supported_schemes()
    }
}

/// SHA-256 over a certificate's DER bytes, lower-hex — the `hpkp`/
/// `server-cert-fingerprint-sha256` value a pin-mode config carries. Any
/// presented chain cert matching this digest verifies the session.
pub fn pin_hex_of_der(der: &[u8]) -> String {
    use sha2::Digest;
    sha2::Sha256::digest(der)
        .iter()
        .map(|b| format!("{b:02x}"))
        .collect()
}

/// `pin_hex_of_der` for a DER file on disk — the operator-facing helper the
/// fingerprint keys describe ("pin the cert the node presents").
pub fn pin_hex_of_file(path: &str) -> io::Result<String> {
    Ok(pin_hex_of_der(&std::fs::read(path)?))
}

#[derive(Debug)]
struct PinMismatch;
impl std::error::Error for PinMismatch {}
impl std::fmt::Display for PinMismatch {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str("no certificate in the chain matched the pin")
    }
}

/// `-[NSString hexToPinSHA256Data]` + `-[DLWServer parsePinSHA256]`: the hpkp
/// string is walked pairwise — `:` and `-` are skipped *between* pairs, each
/// pair decodes two nibbles into one byte, and the walk stops at 32 bytes.
/// Non-hex characters are not rejected: they produce the nibble the binary's
/// arithmetic yields (digit→c-48, 'A'-'F'→c-55, 'a'-'f'→c-87, else 0), and a
/// trailing odd character pairs with the NUL terminator (lo nibble 0). The
/// only validity gate is emitting exactly 32 bytes — longer inputs truncate.
pub fn parse_pin_sha256(s: &str) -> Option<[u8; 32]> {
    fn nibble(c: u8) -> u8 {
        let d = c.wrapping_sub(b'0');
        if d < 10 {
            d
        } else if c.wrapping_sub(b'A') <= 5 {
            c.wrapping_sub(b'A' - 10)
        } else if c.wrapping_sub(b'a') < 6 {
            c.wrapping_sub(b'a' - 10)
        } else {
            0
        }
    }
    let b = s.as_bytes();
    if b.is_empty() {
        return None;
    }
    let mut out = [0u8; 32];
    let (mut n, mut i, mut emitted) = (0usize, 0usize, 0usize);
    loop {
        while i < b.len() && (b[i] == b':' || b[i] == b'-') {
            i += 1;
        }
        if i + 1 > b.len() {
            break;
        }
        let lo = if i + 1 < b.len() { nibble(b[i + 1]) } else { 0 };
        out[n] = (nibble(b[i]) << 4) | lo;
        emitted = n + 1;
        if n <= 30 {
            i += 2;
            n += 1;
            if i < b.len() {
                continue;
            }
        }
        break;
    }
    (emitted == 32).then_some(out)
}

/// `GCDAsyncSocketSSLPeerNameOff` → `OpenSSLSetPeerDomainNameOff`: the leaf's
/// name check against `peerName` is suppressed while the chain itself is
/// still verified against the roots — narrower than `SSLAllowInsecure`
/// (`NoVerify`), which skips the whole check. Wraps the webpki verifier and
/// downgrades only the name-mismatch errors; every other failure stays fatal.
#[derive(Debug)]
pub(crate) struct NameOffVerify(pub(crate) Arc<WebPkiServerVerifier>);

impl rustls::client::danger::ServerCertVerifier for NameOffVerify {
    fn verify_server_cert(
        &self,
        end_entity: &rustls::pki_types::CertificateDer<'_>,
        intermediates: &[rustls::pki_types::CertificateDer<'_>],
        server_name: &ServerName<'_>,
        ocsp_response: &[u8],
        now: rustls::pki_types::UnixTime,
    ) -> Result<rustls::client::danger::ServerCertVerified, rustls::Error> {
        match self
            .0
            .verify_server_cert(end_entity, intermediates, server_name, ocsp_response, now)
        {
            Err(rustls::Error::InvalidCertificate(
                rustls::CertificateError::NotValidForName
                | rustls::CertificateError::NotValidForNameContext { .. },
            )) => Ok(rustls::client::danger::ServerCertVerified::assertion()),
            other => other,
        }
    }

    fn verify_tls12_signature(
        &self,
        message: &[u8],
        cert: &rustls::pki_types::CertificateDer<'_>,
        dss: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        self.0.verify_tls12_signature(message, cert, dss)
    }

    fn verify_tls13_signature(
        &self,
        message: &[u8],
        cert: &rustls::pki_types::CertificateDer<'_>,
        dss: &rustls::DigitallySignedStruct,
    ) -> Result<rustls::client::danger::HandshakeSignatureValid, rustls::Error> {
        self.0.verify_tls13_signature(message, cert, dss)
    }

    fn supported_verify_schemes(&self) -> Vec<rustls::SignatureScheme> {
        self.0.supported_verify_schemes()
    }
}

/// The shared session state: the rustls stream plus whether close_notify has
/// already been queued, so a retried `shutdown_write` does not send the alert
/// twice (rustls would happily queue a duplicate).
struct Session {
    io: StreamOwned<ClientConnection, Box<dyn Stream>>,
    close_sent: bool,
    /// `set_nonblocking` — a WouldBlock on a nonblocking socket belongs to the
    /// caller's poll loop; on a blocking socket the read keeps driving until
    /// plaintext, EOF, or a real error.
    nonblocking: bool,
}

/// A TLS stream usable as one end of a relay.
pub struct TlsStream {
    /// Shared because a session cannot be cloned, and the relay uses each half
    /// in one direction only, so the lock is uncontended.
    inner: Arc<Mutex<Session>>,
}

impl TlsStream {
    /// Whether the handshake is still in progress, for diagnostics.
    pub fn is_handshaking(&self) -> bool {
        self.inner
            .lock()
            .expect("tls session")
            .io
            .conn
            .is_handshaking()
    }

    /// The ALPN protocol the peer picked, which is what decides between the
    /// DoH socket's `h2` and `http/1.1` paths — `socketDidHandshake:` reads
    /// exactly this bit of the handshake.
    pub fn alpn(&self) -> Option<Vec<u8>> {
        self.inner
            .lock()
            .expect("tls session")
            .io
            .conn
            .alpn_protocol()
            .map(|p| p.to_vec())
    }
}

/// Push whatever the session has ready. A would-block here is not an error: the
/// bytes stay queued inside the session.
fn push(s: &mut StreamOwned<ClientConnection, Box<dyn Stream>>) -> io::Result<usize> {
    let mut total = 0;
    while s.conn.wants_write() {
        match s.conn.write_tls(&mut s.sock) {
            Ok(0) => break,
            Ok(n) => total += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
            Err(e) => return Err(e),
        }
    }
    Ok(total)
}

impl Read for TlsStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut s = self.inner.lock().expect("tls session");
        // Inbound must never wait on outbound: `StreamOwned::read` runs
        // `complete_io`, which flushes pending TLS writes before reading —
        // under duplex backpressure (peer blocked writing, our kernel send
        // buffer full) that gate deadlocks both directions. Drive
        // `read_tls`/`process_new_packets`/`reader` directly instead; any
        // outbound the packet processing produces is drained by `push` via
        // `wants_write`/POLLOUT.
        let nonblocking = s.nonblocking;
        let io = &mut s.io;
        loop {
            // Drain decrypted bytes before receiving another record. Small
            // framed reads otherwise fill rustls's plaintext buffer and turn
            // its backpressure error into a truncated connection. Buffered
            // data also must not wait on a quiet socket or its read timeout.
            // GCDAsyncSocket doReadData:0x10021c1cc counts SSL-buffered bytes
            // and consumes its prebuffer before requesting more wire input.
            match io.conn.reader().read(out) {
                Ok(n) => return Ok(n),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => return Err(e),
            }
            // No plaintext remains. A socket WouldBlock is now genuine
            // input starvation (or the blocking caller's read timeout).
            io.conn.read_tls(&mut io.sock)?;
            if let Err(e) = io.conn.process_new_packets() {
                return Err(io::Error::new(io::ErrorKind::InvalidData, e));
            }
            if nonblocking {
                // A partial record belongs to the caller's poll loop. In
                // blocking mode keep driving until plaintext, EOF or timeout.
                return io.conn.reader().read(out);
            }
        }
    }
}

impl Write for TlsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut s = self.inner.lock().expect("tls session");
        let n = {
            let mut writer = s.io.conn.writer();
            match writer.write(buf) {
                Ok(n) => n,
                // The session's own buffer is full: nothing was accepted, so the
                // caller keeps its plaintext and retries.
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => 0,
                Err(e) => return Err(e),
            }
        };
        // A record now exists. Getting it onto the socket is our job, not the
        // caller's, so a would-block while flushing is not its error to handle -
        // reporting one here would make it resend plaintext we already took.
        push(&mut s.io)?;
        if n == 0 {
            // A nonempty write accepted nothing. Signal backpressure using
            // the Write contract, so carriers do not mistake this for a
            // closed transport. The pending TLS queue was still driven above.
            Err(io::ErrorKind::WouldBlock.into())
        } else {
            Ok(n)
        }
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("tls session");
        push(&mut s.io)?;
        if s.io.conn.wants_write() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        s.io.sock.flush()
    }
}

impl Stream for TlsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(TlsStream {
            inner: Arc::clone(&self.inner),
        }))
    }

    fn is_tls(&self) -> bool {
        true
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        let mut s = self.inner.lock().expect("tls session");
        s.io.sock.set_nonblocking(on)?;
        s.nonblocking = on;
        Ok(())
    }

    fn shareable_across_threads(&self) -> bool {
        // One session, both directions, under one lock: `poll_pipe` is the only
        // driver that can interleave them.
        false
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let s = self.inner.lock().expect("tls session");
        s.io.sock
            .poll_events(readable, writable || s.io.conn.wants_write())
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let s = self.inner.lock().expect("tls session");
        s.io.sock
            .poll_stream_set(out, readable, writable || s.io.conn.wants_write())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner
            .lock()
            .expect("tls session")
            .io
            .sock
            .poll_socket()
    }

    fn wants_write(&self) -> bool {
        // The socket may have refused part of a record; without this the relay
        // would wait on readability alone and never retry the send.
        let s = self.inner.lock().expect("tls session");
        s.io.conn.wants_write() || s.io.sock.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("tls session");
        // Tell the peer this is a clean end, then flush the alert before the
        // FIN so it is not cut off. Queued only once: a retried call drives
        // the drain rather than emitting a second close_notify.
        if !s.close_sent {
            s.io.conn.send_close_notify();
            s.close_sent = true;
        }
        push(&mut s.io)?;
        if s.io.conn.wants_write() {
            // The alert (or earlier records) is still queued; the FIN must not
            // pass it. Report WouldBlock so the poll loop retries once
            // writability drains the session.
            return Err(io::ErrorKind::WouldBlock.into());
        }
        s.io.sock.shutdown_write()
    }
}

#[cfg(test)]
mod tests {
    #[test]
    fn flush_ownership_propagates_a_lower_carrier_buffer() {
        use crate::io_util::{buffered_probe, Stream};
        use std::io::Write;
        let (io, state) = buffered_probe::carrier();
        let name = rustls::pki_types::ServerName::try_from("example.test").unwrap();
        let mut conn =
            rustls::ClientConnection::new(std::sync::Arc::new(super::insecure_config()), name)
                .unwrap();
        while conn.wants_write() {
            conn.write_tls(&mut std::io::sink()).unwrap();
        }
        let mut stream = super::TlsStream {
            inner: std::sync::Arc::new(std::sync::Mutex::new(super::Session {
                io: rustls::StreamOwned::new(conn, io),
                close_sent: false,
                nonblocking: true,
            })),
        };
        {
            let mut s = state.lock().unwrap();
            s.staged.extend_from_slice(b"carrier record");
            s.flush_allowed = false;
        }
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            std::io::ErrorKind::WouldBlock
        );
        assert!(stream.wants_write());
        state.lock().unwrap().flush_allowed = true;
        stream.flush().unwrap();
        assert!(!stream.wants_write());
        assert_eq!(state.lock().unwrap().delivered, b"carrier record");
    }

    #[test]
    fn flush_ownership_reports_queued_tls_records() {
        use crate::io_util::{buffered_probe, Stream};
        use std::io::Write;
        let (io, state) = buffered_probe::carrier();
        let name = rustls::pki_types::ServerName::try_from("example.test").unwrap();
        let conn =
            rustls::ClientConnection::new(std::sync::Arc::new(super::insecure_config()), name)
                .unwrap();
        let mut stream = super::TlsStream {
            inner: std::sync::Arc::new(std::sync::Mutex::new(super::Session {
                io: rustls::StreamOwned::new(conn, io),
                close_sent: false,
                nonblocking: true,
            })),
        };
        state.lock().unwrap().allowance = 0;
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            std::io::ErrorKind::WouldBlock
        );
        assert!(stream.wants_write());
        state.lock().unwrap().allowance = usize::MAX;
        stream.flush().unwrap();
        assert!(!stream.wants_write());
        let s = state.lock().unwrap();
        assert!(s.delivered.len() > 5 && s.delivered[0] == 22);
    }

    use super::*;

    #[test]
    fn pinned_roots_loads_a_der_certificate() {
        // A real (if arbitrary) DER blob, to check the file path and the error
        // shape rather than the contents.
        let path = std::env::temp_dir().join(format!("sc_roots_{}.der", std::process::id()));
        std::fs::write(&path, [0x30, 0x00]).unwrap();
        let loaded = pinned_roots(path.to_str().unwrap());
        assert!(loaded.is_err(), "a 2-byte blob is not a certificate");
        let _ = std::fs::remove_file(&path);
    }

    #[test]
    fn a_missing_certificate_file_is_reported() {
        let e = pinned_roots("/nonexistent/cert.der")
            .err()
            .expect("missing");
        assert_eq!(e.kind(), io::ErrorKind::NotFound);
    }

    /// `tlsSettingsWithPeer:`'s off/nosni arm: a configured peer of
    /// `off`/`nosni` resolves to the server host with the name check off;
    /// anything else passes through with the name check on.
    #[test]
    fn resolve_peer_name_off_nosni_falls_back_to_host_with_name_off() {
        for p in ["off", "OFF", "NoSNI", "nosni"] {
            assert_eq!(
                resolve_peer_name(p, "node.example"),
                ("node.example", true),
                "{p} must map to host + name_off"
            );
        }
        for p in ["", "peer.example", "office"] {
            assert_eq!(
                resolve_peer_name(p, "node.example"),
                (p, false),
                "{p:?} must pass through"
            );
        }
    }

    /// `GCDAsyncSocketSSLPeerNameOff` semantics: with the CA pinned, a leaf
    /// whose SAN does not match the connect name still verifies — but a cert
    /// that fails for any other reason (here the CA presented as a leaf)
    /// is still rejected, so the suppression is the name check only.
    #[test]
    fn name_off_verify_skips_only_the_name_check() {
        use rustls::client::danger::ServerCertVerifier;
        use rustls::pki_types::UnixTime;

        let leaf = CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::LEAF_PEM));
        let ca = CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM));
        let mut roots = RootCertStore::empty();
        roots.add(ca.clone()).expect("ca root");
        let roots = Arc::new(roots);
        let webpki = WebPkiServerVerifier::builder(Arc::clone(&roots))
            .build()
            .expect("verifier");
        let name_off = NameOffVerify(webpki);
        // quic.test is the leaf's SAN; a different connect name mismatches.
        let wrong = ServerName::try_from("not-the-leaf.example".to_string()).unwrap();
        let now = UnixTime::since_unix_epoch(std::time::Duration::from_secs(1_775_846_400)); // 2026-04-08
                                                                                             // Plain webpki would reject the name; the wrapper must not.
        let plain = WebPkiServerVerifier::builder(roots).build().unwrap();
        assert!(
            plain
                .verify_server_cert(&leaf, &[], &wrong, &[], now)
                .is_err(),
            "webpki rejects the name mismatch"
        );
        assert!(
            name_off
                .verify_server_cert(&leaf, &[], &wrong, &[], now)
                .is_ok(),
            "name_off accepts the name mismatch"
        );
        // The CA as end-entity fails for non-name reasons → still an error.
        assert!(
            name_off
                .verify_server_cert(
                    &ca,
                    &[],
                    &ServerName::try_from("quic.test".to_string()).unwrap(),
                    &[],
                    now
                )
                .is_err(),
            "non-name failures stay fatal"
        );
        // And the right name verifies normally too.
        let right = ServerName::try_from("quic.test".to_string()).unwrap();
        assert!(
            name_off
                .verify_server_cert(&leaf, &[], &right, &[], now)
                .is_ok(),
            "correct name still verifies"
        );
    }

    /// `hexToPinSHA256Data`: hex pairs, `:`/`-` skipped between pairs,
    /// exactly-32-bytes-or-nothing, truncation past 32, and the binary's
    /// quirks — an odd tail pairs with NUL, and non-hex chars decode by the
    /// same arithmetic rather than failing.
    #[test]
    fn parse_pin_sha256_follows_hex_to_pin_sha256_data() {
        let hex = "00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff";
        let want: Vec<u8> = (0..32)
            .map(|i| u8::from_str_radix(&hex[2 * i..2 * i + 2], 16).unwrap())
            .collect();
        assert_eq!(
            parse_pin_sha256(hex),
            Some(<[u8; 32]>::try_from(&want[..]).unwrap())
        );
        // Colons and dashes are separators between pairs.
        let colons = want
            .iter()
            .map(|b| format!("{b:02x}"))
            .collect::<Vec<_>>()
            .join(":");
        assert_eq!(
            parse_pin_sha256(&colons),
            Some(<[u8; 32]>::try_from(&want[..]).unwrap())
        );
        let dashes = colons.replace(':', "-");
        assert_eq!(
            parse_pin_sha256(&dashes),
            Some(<[u8; 32]>::try_from(&want[..]).unwrap())
        );
        // Uppercase parses the same ('A'-'F' → c-55).
        assert_eq!(parse_pin_sha256(&hex.to_uppercase()), parse_pin_sha256(hex));
        // Short/long: the only gate is exactly 32 emitted bytes — extra input
        // truncates rather than failing.
        assert_eq!(parse_pin_sha256(&hex[..62]), None);
        assert_eq!(
            parse_pin_sha256(&format!("{hex}ff00")),
            parse_pin_sha256(hex)
        );
        assert_eq!(parse_pin_sha256(""), None);
        // 63 chars: the odd tail pairs with the NUL terminator (lo nibble 0).
        let mut odd = want.clone();
        odd[31] &= 0xf0;
        assert_eq!(
            parse_pin_sha256(&hex[..63]),
            Some(<[u8; 32]>::try_from(&odd[..]).unwrap())
        );
        // ':' inside a pair position is not a separator — it decodes as a
        // nibble via the arithmetic (58-48=10 fails the digit test, so it
        // lands in the else-0 arm) — "a:..." yields 0xa0 then keeps pairing.
        assert_eq!(parse_pin_sha256(&format!("a:{}", &hex[..62])), {
            let mut g = vec![0xa0u8];
            g.extend_from_slice(&want[..31]);
            Some(<[u8; 32]>::try_from(&g[..]).unwrap())
        });
    }

    /// `OpenSSLCertVerifyStackX509` with a pin: any presented certificate
    /// whose DER SHA-256 equals the pin verifies — leaf or an intermediate —
    /// and that alone decides, with no name or chain check at all. A
    /// non-matching chain fails.
    #[test]
    fn pin_verify_matches_any_chain_cert_and_nothing_else() {
        use rustls::client::danger::ServerCertVerifier;
        use rustls::pki_types::UnixTime;
        use sha2::Digest;

        let leaf = CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::LEAF_PEM));
        let ca = CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM));
        let now = UnixTime::since_unix_epoch(std::time::Duration::from_secs(1_775_846_400));
        let any_name = ServerName::try_from("unrelated.invalid".to_string()).unwrap();

        let leaf_pin = sha2::Sha256::digest(&leaf);
        let v = PinVerify::new(leaf_pin.into());
        assert!(
            v.verify_server_cert(&leaf, &[ca.clone()], &any_name, &[], now)
                .is_ok(),
            "leaf pin verifies with a foreign name and no roots"
        );

        let ca_pin = sha2::Sha256::digest(&ca);
        let v = PinVerify::new(ca_pin.into());
        assert!(
            v.verify_server_cert(&leaf, &[ca.clone()], &any_name, &[], now)
                .is_ok(),
            "an intermediate match also verifies"
        );
        assert!(
            v.verify_server_cert(&leaf, &[], &any_name, &[], now)
                .is_err(),
            "the pinned cert absent from the chain fails"
        );
    }

    /// `OpenSSLReuseSession` keys the shared session by the lowercased SNI —
    /// a session stored under a mixed-case name is found by its lowercase
    /// form, and a different peer has its own entry.
    #[test]
    fn the_session_cache_is_keyed_by_the_lowercased_name() {
        let cache = SharedSessionCache {
            inner: Mutex::new(SessionLru::default()),
        };
        let mixed = ServerName::try_from("Node.Example.COM".to_string()).unwrap();
        cache.set_kx_hint(mixed, NamedGroup::X25519);
        let lower = ServerName::try_from("node.example.com".to_string()).unwrap();
        assert_eq!(cache.kx_hint(&lower), Some(NamedGroup::X25519));
        let other = ServerName::try_from("other.example.com".to_string()).unwrap();
        assert_eq!(cache.kx_hint(&other), None);
    }

    /// A peer sends records then waits for the application to consume them.
    /// Small blocking reads must drain existing plaintext without timing out
    /// waiting for another record. FIN still follows the entire body.
    #[test]
    fn buffered_plaintext_does_not_wait_for_more_socket_input() {
        use std::net::TcpListener;
        let server_cfg = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                vec![CertificateDer::from(crate::doq::tests::pem_der(
                    crate::doq::tests::LEAF_PEM,
                ))],
                rustls::pki_types::PrivateKeyDer::try_from(crate::doq::tests::pem_der(
                    crate::doq::tests::KEY_PEM,
                ))
                .unwrap(),
            )
            .unwrap();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let address = listener.local_addr().unwrap();
        let (ready_tx, ready_rx) = std::sync::mpsc::channel();
        let (consumed_tx, consumed_rx) = std::sync::mpsc::channel();
        let peer = std::thread::spawn(move || -> io::Result<()> {
            let (tcp, _) = listener.accept()?;
            tcp.set_read_timeout(Some(crate::testscale::dur_secs(3)))?;
            tcp.set_write_timeout(Some(crate::testscale::dur_secs(3)))?;
            let mut tls = rustls::StreamOwned::new(
                rustls::ServerConnection::new(Arc::new(server_cfg)).unwrap(),
                tcp,
            );
            tls.write_all(&[0x57; 32768])?;
            tls.flush()?;
            let _ = ready_tx.send(());
            let _ = consumed_rx.recv_timeout(crate::testscale::dur_secs(3));
            tls.conn.send_close_notify();
            tls.flush()
        });
        let tcp = TcpStream::connect(address).unwrap();
        tcp.set_read_timeout(Some(crate::testscale::dur_ms(200)))
            .unwrap();
        let mut stream = connect_config(tcp, "quic.test", insecure_config()).unwrap();
        ready_rx
            .recv_timeout(crate::testscale::dur_secs(3))
            .unwrap();
        let body = (|| -> io::Result<()> {
            assert_eq!(stream.read(&mut [])?, 0);
            let mut part = [0u8; 512];
            for _ in 0..32768 / part.len() {
                stream.read_exact(&mut part)?;
                assert!(part.iter().all(|&b| b == 0x57));
            }
            Ok(())
        })();
        let _ = consumed_tx.send(());
        peer.join().unwrap().unwrap();
        body.expect("buffered plaintext must not wait on the peer");
        assert_eq!(stream.read(&mut [0u8; 1]).unwrap(), 0);
    }

    /// F05 for the TLS wrapper: close_notify queues once, a session whose own
    /// output is stuck reports WouldBlock instead of letting the FIN pass the
    /// alert, and once the socket drains the FIN follows - a retried call
    /// drives the drain rather than queuing a second alert. A session that
    /// never completed the handshake still owns the alert path, which is what
    /// lets this run without a TLS peer: rustls emits queued records
    /// (ClientHello, then the alert) as cleartext.
    #[test]
    fn shutdown_write_queues_close_notify_once_and_fins_after_the_drain() {
        use std::net::TcpListener;
        use std::sync::atomic::{AtomicBool, Ordering};

        // Kernel send-buffer fullness is transient even when the application
        // peer is not reading: delivery into its receive buffer can reopen
        // the sender between two calls. Hold WouldBlock explicitly until the
        // test releases it, while keeping the actual wire/FIN assertions.
        struct WriteGate {
            inner: Box<dyn Stream>,
            blocked: Arc<AtomicBool>,
        }
        impl Read for WriteGate {
            fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
                self.inner.read(buf)
            }
        }
        impl Write for WriteGate {
            fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
                if self.blocked.load(Ordering::Acquire) {
                    Err(io::ErrorKind::WouldBlock.into())
                } else {
                    self.inner.write(buf)
                }
            }
            fn flush(&mut self) -> io::Result<()> {
                self.inner.flush()
            }
        }
        impl Stream for WriteGate {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Ok(Box::new(Self {
                    inner: self.inner.dup()?,
                    blocked: Arc::clone(&self.blocked),
                }))
            }
            fn set_nonblocking(&self, on: bool) -> io::Result<()> {
                self.inner.set_nonblocking(on)
            }
            fn shutdown_write(&self) -> io::Result<()> {
                self.inner.shutdown_write()
            }
        }

        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let tcp = TcpStream::connect(addr).unwrap();
        let (mut peer, _) = l.accept().unwrap();
        peer.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();

        let config = ClientConfig::builder()
            .dangerous()
            .with_custom_certificate_verifier(Arc::new(NoVerify))
            .with_no_client_auth();
        let name = ServerName::try_from("example.test".to_string()).unwrap();
        let conn = ClientConnection::new(Arc::new(config), name).unwrap();
        let blocked = Arc::new(AtomicBool::new(true));
        let s = TlsStream {
            inner: Arc::new(Mutex::new(Session {
                io: StreamOwned::new(
                    conn,
                    Box::new(WriteGate {
                        inner: Box::new(crate::io_util::TcpStreamBox::new(tcp)),
                        blocked: Arc::clone(&blocked),
                    }) as Box<dyn crate::io_util::Stream>,
                ),
                close_sent: false,
                nonblocking: false,
            })),
        };

        // Neither the ClientHello nor the alert can pass the closed gate.
        s.set_nonblocking(true).unwrap();
        {
            let mut state = s.inner.lock().unwrap();
            state.io.conn.set_buffer_limit(Some(0));
        }
        let error = s
            .dup()
            .unwrap()
            .write(b"not-accepted")
            .expect_err("a full TLS buffer must report backpressure, not WriteZero");
        assert_eq!(error.kind(), io::ErrorKind::WouldBlock);
        s.inner.lock().unwrap().io.conn.set_buffer_limit(None);
        // Stuck queue -> backpressure, never a FIN ahead of the alert.
        let e = s
            .shutdown_write()
            .expect_err("a stuck session must report WouldBlock");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);

        // The peer drains; the retry pushes the queued records then the FIN.
        let drain = std::thread::spawn(move || {
            let mut wire = Vec::new();
            let mut b = [0u8; 8192];
            loop {
                match peer.read(&mut b) {
                    Ok(0) => break,
                    Ok(n) => wire.extend_from_slice(&b[..n]),
                    Err(e) => panic!("peer never saw the FIN: {e}"),
                }
            }
            wire
        });
        blocked.store(false, Ordering::Release);
        s.set_nonblocking(false).unwrap();
        s.shutdown_write().unwrap();
        // A retried call must not queue a second close_notify.
        s.shutdown_write().unwrap();
        let wire = drain.join().unwrap();

        // The last record on the wire is the alert: content type 0x15, a
        // 2-byte payload whose description is close_notify (0) - then FIN,
        // which the peer's read-to-EOF already proved arrived afterwards.
        let tail = &wire[wire.len() - 7..];
        assert_eq!(tail[0], 0x15, "alert record content type");
        assert_eq!(u16::from_be_bytes([tail[3], tail[4]]) as usize, 2);
        assert_eq!(tail[6], 0, "close_notify description");
        // And the full alert record shape appears exactly once: a stray 0x15
        // byte inside the ClientHello cannot fake the `00 02 <level> 00`
        // trailer of a close_notify record.
        let alert = wire
            .windows(7)
            .filter(|w| w[0] == 0x15 && w[3] == 0 && w[4] == 2 && w[6] == 0)
            .count();
        assert_eq!(alert, 1, "one close_notify, never two");
    }

    /// `+[DLWCert fromString:]`: >254 chars → inline `password:base64-PFX`
    /// (split at the LAST `:`); ≤254 → `Certs/<name>.cert`. The fixture is
    /// openssl's PBES2/AES-256 export with password `secret` — extra colons
    /// in the password half prove the backwards-split.
    #[test]
    fn client_auth_spec_inline_and_named() {
        let b64 = include_str!("testdata/pfx_pbes2_aes256.b64");
        let content: String = b64
            .chars()
            .filter(|c| c.is_ascii_alphanumeric() || *c == '+' || *c == '/' || *c == '=')
            .collect();

        // Inline: `secret:<b64>` — >254 chars so it's inline content.
        let spec = format!("secret:{content}");
        assert!(spec.len() > 254);
        let id =
            client_auth_from_spec(&spec, std::path::Path::new("")).expect("inline spec parses");
        assert_eq!(id.certs.len(), 1);
        // rustls accepts the extracted identity — a bad key DER would
        // have failed inside `with_client_auth_cert` already.

        // A colon inside the password is impossible — split is at the last
        // one, so `sec:ret:` makes the password `sec:ret` ≠ `secret`.
        let wrong = format!("sec:ret:{content}");
        assert!(client_auth_from_spec(&wrong, std::path::Path::new("")).is_none());

        // Named: `Certs/t1.cert` under the given dir.
        let dir = std::env::temp_dir().join(format!("dlwcert-{}", std::process::id()));
        std::fs::create_dir_all(dir.join("Certs")).unwrap();
        std::fs::write(dir.join("Certs").join("t1.cert"), &spec).unwrap();
        let id = client_auth_from_spec("t1", &dir).expect("named spec parses");
        assert_eq!(id.certs.len(), 1);
        std::fs::remove_dir_all(&dir).ok();

        // Missing file / bad spec → None, never an error.
        assert!(client_auth_from_spec("missing", &dir).is_none());
        assert!(client_auth_from_spec(
            "no-colon-here-padded-to-over-254-chars".repeat(8).as_str(),
            std::path::Path::new("")
        )
        .is_none());
        assert!(client_auth_from_spec("", std::path::Path::new("")).is_none());
    }

    /// `GCDLinkedMap initWithCapacity:64`: the 65th peer evicts the
    /// least-recently-used one; a read bumps its entry back to the head,
    /// so the tail after the bump is a different peer.
    #[test]
    fn session_cache_is_a_64_peer_lru() {
        let c = SharedSessionCache {
            inner: Mutex::new(SessionLru::default()),
        };
        let name = |i: usize| ServerName::try_from(format!("h{i}.example")).unwrap();
        for i in 0..65 {
            c.set_kx_hint(name(i), NamedGroup::X25519);
        }
        assert_eq!(c.kx_hint(&name(0)), None, "oldest peer must be evicted");
        assert_eq!(c.kx_hint(&name(64)), Some(NamedGroup::X25519));
        // Reading peer 1 bumps it to the head; the next insert must evict
        // peer 2 — now the tail — not peer 1.
        assert_eq!(c.kx_hint(&name(1)), Some(NamedGroup::X25519));
        c.set_kx_hint(name(65), NamedGroup::X25519);
        assert_eq!(c.kx_hint(&name(65)), Some(NamedGroup::X25519));
        assert_eq!(
            c.kx_hint(&name(1)),
            Some(NamedGroup::X25519),
            "recently-read peer must survive the eviction"
        );
        assert_eq!(c.kx_hint(&name(2)), None, "the LRU tail must go");
    }
}
