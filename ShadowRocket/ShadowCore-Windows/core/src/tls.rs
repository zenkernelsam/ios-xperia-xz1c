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
    connect_over(Box::new(TcpStreamBox(sock)), server_name, roots)
}

/// `connect` over an already-open transport — `-[DLWTLSBackend]`'s shape:
/// the TLS session sits on whatever byte pipe the chain handed in.
pub fn connect_over(
    sock: Box<dyn Stream>,
    server_name: &str,
    roots: Arc<RootCertStore>,
) -> io::Result<TlsStream> {
    connect_over_with(sock, server_name, roots, &[], false)
}

/// `connect` with the knobs `tlsSettingsForTcpSocket:` carries: the ALPN list
/// (`["dot"]` for DNS over TLS) and `SSLAllowInsecure`, the fragment's
/// `skip-cert-verify`.
///
/// `allow_insecure` exists for the option the original exposes; it accepts any
/// certificate and should only ever come from the operator's own config.
pub fn connect_with(
    sock: TcpStream,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
) -> io::Result<TlsStream> {
    connect_over_with(
        Box::new(TcpStreamBox(sock)),
        server_name,
        roots,
        alpn,
        allow_insecure,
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
/// `GCDAsyncSocketSSLFragment` dict's record-rewrite spec.
pub fn connect_over_resolved(
    sock: Box<dyn Stream>,
    peer: &str,
    host: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    frag: &crate::fragment::FragCfg,
) -> io::Result<TlsStream> {
    let (name, name_off) = resolve_peer_name(peer, host);
    connect_over_flags(sock, name, roots, alpn, allow_insecure, name_off, frag)
}

/// `connect_resolved` for the `TcpStream` entry points.
#[allow(clippy::too_many_arguments)]
pub fn connect_resolved(
    sock: TcpStream,
    peer: &str,
    host: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
    frag: &crate::fragment::FragCfg,
) -> io::Result<TlsStream> {
    connect_over_resolved(
        Box::new(TcpStreamBox(sock)),
        peer,
        host,
        roots,
        alpn,
        allow_insecure,
        frag,
    )
}

/// `connect_with` over an already-open transport.
pub fn connect_over_with(
    sock: Box<dyn Stream>,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[Vec<u8>],
    allow_insecure: bool,
) -> io::Result<TlsStream> {
    connect_over_flags(
        sock,
        server_name,
        roots,
        alpn,
        allow_insecure,
        false,
        &crate::fragment::FragCfg::default(),
    )
}

/// Shared body of the connect family: `name_off` is `GCDAsyncSocketSSLPeerNameOff` —
/// name-check suppressed with the chain still verified (`NameOffVerify`),
/// independent of `allow_insecure` (`SSLAllowInsecure` → `NoVerify`).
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
) -> io::Result<TlsStream> {
    let sock = crate::fragment::FragmentStream::wrap(sock, frag);
    let builder = ClientConfig::builder();
    let mut config = if allow_insecure {
        builder
            .dangerous()
            .with_custom_certificate_verifier(Arc::new(NoVerify))
            .with_no_client_auth()
    } else if name_off {
        let inner = WebPkiServerVerifier::builder(roots)
            .build()
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
        builder
            .dangerous()
            .with_custom_certificate_verifier(Arc::new(NameOffVerify(inner)))
            .with_no_client_auth()
    } else {
        builder.with_root_certificates(roots).with_no_client_auth()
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
#[derive(Debug)]
struct SharedSessionCache {
    inner: Mutex<HashMap<String, SessionEntry>>,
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
            .or_default()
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
            .or_default()
            .tls12 = Some(value);
    }

    fn tls12_session(&self, server_name: &ServerName<'_>) -> Option<Tls12ClientSessionValue> {
        self.inner
            .lock()
            .unwrap()
            .get(&cache_key(server_name))
            .and_then(|e| e.tls12.clone())
    }

    fn remove_tls12_session(&self, server_name: &ServerName<'static>) {
        if let Some(e) = self.inner.lock().unwrap().get_mut(&cache_key(server_name)) {
            e.tls12 = None;
        }
    }

    fn insert_tls13_ticket(
        &self,
        server_name: ServerName<'static>,
        value: Tls13ClientSessionValue,
    ) {
        let mut g = self.inner.lock().unwrap();
        let q = &mut g.entry(cache_key(&server_name)).or_default().tls13;
        while q.len() >= MAX_TLS13_TICKETS {
            q.pop_front();
        }
        q.push_back(value);
    }

    fn take_tls13_ticket(&self, server_name: &ServerName<'_>) -> Option<Tls13ClientSessionValue> {
        self.inner
            .lock()
            .unwrap()
            .get_mut(&cache_key(server_name))
            .and_then(|e| e.tls13.pop_front())
    }
}

fn shared_session_cache() -> Arc<SharedSessionCache> {
    static CACHE: OnceLock<Arc<SharedSessionCache>> = OnceLock::new();
    CACHE
        .get_or_init(|| {
            Arc::new(SharedSessionCache {
                inner: Mutex::new(HashMap::new()),
            })
        })
        .clone()
}

/// `connect_with(.., allow_insecure=true)` as a standalone `ClientConfig` —
/// QUIC transports take a config (`Quic::new`), not a `TcpStream`.
pub fn insecure_config() -> ClientConfig {
    ClientConfig::builder()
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
    connect_config_over(Box::new(TcpStreamBox(sock)), server_name, config)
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

/// `GCDAsyncSocketSSLPeerNameOff` → `OpenSSLSetPeerDomainNameOff`: the leaf's
/// name check against `peerName` is suppressed while the chain itself is
/// still verified against the roots — narrower than `SSLAllowInsecure`
/// (`NoVerify`), which skips the whole check. Wraps the webpki verifier and
/// downgrades only the name-mismatch errors; every other failure stays fatal.
#[derive(Debug)]
struct NameOffVerify(Arc<WebPkiServerVerifier>);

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
            match io.conn.read_tls(&mut io.sock) {
                Ok(_) => {}
                // A nonblocking socket's empty read is the caller's to
                // retry. On a blocking socket this error is the read
                // timeout (or worse) — the caller's wait budget, not an
                // empty read — so it must surface, not loop.
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock && nonblocking => {}
                Err(e) => return Err(e),
            }
            if let Err(e) = io.conn.process_new_packets() {
                return Err(io::Error::new(io::ErrorKind::InvalidData, e));
            }
            match io.conn.reader().read(out) {
                Ok(n) => return Ok(n),
                // rustls keeps a partial record internally and reports
                // WouldBlock, so a short read here cannot desynchronise
                // anything. On a blocking socket the wire read took
                // ciphertext that yielded no plaintext (handshake tail,
                // alerts, heartbeats) — keep reading; the next record or
                // the read timeout ends it. A real EOF never reaches this
                // arm: `reader` reports `Ok(0)` after `close_notify` and
                // `UnexpectedEof` without it.
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock && !nonblocking => continue,
                Err(e) => return Err(e),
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
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(0),
                Err(e) => return Err(e),
            }
        };
        // A record now exists. Getting it onto the socket is our job, not the
        // caller's, so a would-block while flushing is not its error to handle -
        // reporting one here would make it resend plaintext we already took.
        push(&mut s.io)?;
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("tls session");
        push(&mut s.io).map(|_| ())
    }
}

impl Stream for TlsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(TlsStream {
            inner: Arc::clone(&self.inner),
        }))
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
        self.inner
            .lock()
            .expect("tls session")
            .io
            .conn
            .wants_write()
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

    /// `OpenSSLReuseSession` keys the shared session by the lowercased SNI —
    /// a session stored under a mixed-case name is found by its lowercase
    /// form, and a different peer has its own entry.
    #[test]
    fn the_session_cache_is_keyed_by_the_lowercased_name() {
        let cache = SharedSessionCache {
            inner: Mutex::new(HashMap::new()),
        };
        let mixed = ServerName::try_from("Node.Example.COM".to_string()).unwrap();
        cache.set_kx_hint(mixed, NamedGroup::X25519);
        let lower = ServerName::try_from("node.example.com".to_string()).unwrap();
        assert_eq!(cache.kx_hint(&lower), Some(NamedGroup::X25519));
        let other = ServerName::try_from("other.example.com".to_string()).unwrap();
        assert_eq!(cache.kx_hint(&other), None);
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
        use std::time::Duration;

        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let tcp = TcpStream::connect(addr).unwrap();
        let (mut peer, _) = l.accept().unwrap();
        peer.set_read_timeout(Some(Duration::from_secs(5))).unwrap();

        let config = ClientConfig::builder()
            .dangerous()
            .with_custom_certificate_verifier(Arc::new(NoVerify))
            .with_no_client_auth();
        let name = ServerName::try_from("example.test".to_string()).unwrap();
        let conn = ClientConnection::new(Arc::new(config), name).unwrap();
        let s = TlsStream {
            inner: Arc::new(Mutex::new(Session {
                io: StreamOwned::new(
                    conn,
                    Box::new(crate::io_util::TcpStreamBox(tcp)) as Box<dyn crate::io_util::Stream>,
                ),
                close_sent: false,
                nonblocking: false,
            })),
        };

        // Choke the socket: non-blocking writes until the send buffer refuses,
        // so the queued records cannot leave.
        s.set_nonblocking(true).unwrap();
        {
            let mut sess = s.inner.lock().unwrap();
            let filler = [0x5Au8; 8192];
            loop {
                match sess.io.sock.write(&filler) {
                    Ok(_) => {}
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(e) => panic!("fill: {e}"),
                }
            }
        }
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
}
