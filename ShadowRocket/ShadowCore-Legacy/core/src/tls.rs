//! TLS for the transports that need it (the spec's `tlsWrap`, §3.4's settings).
//!
//! A thin adapter over rustls, because a relay needs three things
//! `StreamOwned` does not hand over directly: a non-blocking write that does not
//! make the caller resend plaintext it already gave us, a half-close, and `dup`
//! so the two copy directions can split the stream.

use crate::io_util::Stream;
use rustls::client::EchMode;
use rustls::pki_types::{CertificateDer, ServerName};
use rustls::{ClientConfig, ClientConnection, RootCertStore, StreamOwned};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::sync::{Arc, Mutex};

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
    session(sock, server_name, roots, &[])
}

/// Open a TLS session that offers `alpn` as the protocols this client speaks.
///
/// The engine passes the same list to its TLS layer (`OpenSSLSetALPNProtocols`, §3.4) and reads back
/// what was agreed (`ALPN`). rustls enforces the agreement rather than leaving it to the caller: a
/// server that does not choose one of these fails the handshake with "no application protocol",
/// which is a decision about the transport and not about whatever was going to be sent.
pub fn connect_with_alpn(
    sock: TcpStream,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[&str],
) -> io::Result<TlsStream> {
    session(sock, server_name, roots, alpn)
}

fn session(
    sock: TcpStream,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[&str],
) -> io::Result<TlsStream> {
    let config = client_config(roots, alpn, None)?;
    let name = ServerName::try_from(server_name.to_string()).map_err(|e| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            format!("bad server name {server_name:?}: {e}"),
        )
    })?;
    handshake(sock, config, name)
}

/// Turn the ECH config list a DNS record carried into the form rustls takes.
///
/// The `ech` parameter of an HTTPS/SVCB record is **base64 of an ECHConfigList** (RFC 9460 §7.5), and
/// rustls parses the list itself and picks a compatible entry - so what this adds is the decoding and
/// the provider question below, not a second parser.
pub fn ech_config(base64_list: &str) -> io::Result<rustls::client::EchConfig> {
    let bytes = crate::ws::unbase64(base64_list).map_err(invalid)?;
    rustls::client::EchConfig::new(
        bytes.into(),
        // The one place the two providers meet. ECH needs HPKE, and rustls implements HPKE **only**
        // for `aws_lc_rs` (there is no `hpke.rs` under the ring provider), so a node that asks for
        // ECH is the one node whose handshake is built with that provider. Every ordinary handshake
        // and the whole data path stay on ring, which is the provider §6d's measurements were taken
        // with - the choice is per configuration, not per build.
        rustls::crypto::aws_lc_rs::hpke::ALL_SUPPORTED_SUITES,
    )
    .map_err(|e| invalid(format!("the ECH config list: {e}")))
}

/// A TLS session that asks for ECH, from the config list a DNS record carried.
///
/// `server_name` is the name the **inner** hello carries - the node the caller actually wants - and it
/// is this name the certificate is verified against. The **outer** name is not a parameter: rustls
/// takes it from the `public_name` inside the config list, because that is the name the front presents
/// and the whole point of the split - a middlebox sees a connection to the front, and only a server
/// holding the ECH keys learns which site was asked for (RFC 9849's outer/inner split).
pub fn connect_ech(
    sock: TcpStream,
    server_name: &str,
    roots: Arc<RootCertStore>,
    alpn: &[&str],
    ech_base64: &str,
) -> io::Result<TlsStream> {
    let ech = EchMode::Enable(ech_config(ech_base64)?);
    let config = client_config(roots, alpn, Some(ech))?;
    let name = ServerName::try_from(server_name.to_string()).map_err(|e| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            format!("bad server name {server_name:?}: {e}"),
        )
    })?;
    handshake(sock, config, name)
}

/// Install `ring` as the process-wide default provider, once.
///
/// Both providers are in the build on purpose - ECH needs `aws_lc_rs` for HPKE, and everything else
/// has always used `ring` - and rustls **refuses to guess between two**: with both features on, its
/// ordinary `ClientConfig::builder()` panics with "Could not automatically determine the process-level
/// CryptoProvider from Rustls crate features" until somebody says which one it is. Saying it here, as
/// an explicit choice, is what keeps every handshake that is not an ECH handshake on exactly the
/// provider §6d's measurements were taken with - as a decision rather than as a side effect of which
/// feature happened to be enabled.
pub(crate) fn ring_provider() {
    static ONCE: std::sync::OnceLock<()> = std::sync::OnceLock::new();
    ONCE.get_or_init(|| {
        // A second install is an error and not a problem: something else got there first, and the
        // default is what this call would have installed anyway.
        let _ = rustls::crypto::ring::default_provider().install_default();
    });
}

/// Build the client config: the pinned anchors, the ALPN list, and - when asked for - ECH.
fn client_config(
    roots: Arc<RootCertStore>,
    alpn: &[&str],
    ech: Option<EchMode>,
) -> io::Result<ClientConfig> {
    ring_provider();
    let mut config = match ech {
        // `with_ech` fixes the versions to TLS 1.3, which is where ECH lives; it also means the
        // provider has to be named here rather than taken from the feature-selected default.
        Some(mode) => ClientConfig::builder_with_provider(Arc::new(
            rustls::crypto::aws_lc_rs::default_provider(),
        ))
        .with_ech(mode)
        .map_err(|e| invalid(format!("ECH cannot be enabled: {e}")))?
        .with_root_certificates(roots)
        .with_no_client_auth(),
        None => ClientConfig::builder()
            .with_root_certificates(roots)
            .with_no_client_auth(),
    };
    config.alpn_protocols = alpn.iter().map(|name| name.as_bytes().to_vec()).collect();
    Ok(config)
}

fn handshake(
    sock: TcpStream,
    config: ClientConfig,
    name: ServerName<'static>,
) -> io::Result<TlsStream> {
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
        inner: Arc::new(Mutex::new(owned)),
    })
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidInput, e)
}

/// Whether a handshake failed because the server would not agree to the protocol this client asked
/// for.
///
/// rustls reports it as an `io::Error` with rustls's own wording inside, so the check is on that text:
/// it is the only signal the layer gives, and a caller that wants to try another protocol has to have
/// some way to tell this apart from a certificate that did not verify.
pub fn no_application_protocol(error: &io::Error) -> bool {
    error.to_string().contains("no application protocol")
}

/// A TLS stream usable as one end of a relay.
pub struct TlsStream {
    /// Shared because a session cannot be cloned, and the relay uses each half
    /// in one direction only, so the lock is uncontended.
    inner: Arc<Mutex<StreamOwned<ClientConnection, TcpStream>>>,
}

impl TlsStream {
    /// Whether the handshake is still in progress, for diagnostics.
    pub fn is_handshaking(&self) -> bool {
        self.inner
            .lock()
            .expect("tls session")
            .conn
            .is_handshaking()
    }

    /// What the handshake agreed to carry, which is what says whether HTTP/2 was negotiated rather
    /// than assumed. The engine reads the same thing back through `ALPN` (§3.4).
    pub fn alpn(&self) -> Option<Vec<u8>> {
        self.inner
            .lock()
            .expect("tls session")
            .conn
            .alpn_protocol()
            .map(<[u8]>::to_vec)
    }
}

/// Push whatever the session has ready. A would-block here is not an error: the
/// bytes stay queued inside the session.
fn push(s: &mut StreamOwned<ClientConnection, TcpStream>) -> io::Result<usize> {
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
        // rustls keeps a partial record internally and reports WouldBlock, so a
        // short read here cannot desynchronise anything.
        match s.read(out) {
            Ok(n) => Ok(n),
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                Err(io::ErrorKind::WouldBlock.into())
            }
            Err(e) => Err(e),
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
            let mut writer = s.conn.writer();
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
        push(&mut s)?;
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("tls session");
        push(&mut s).map(|_| ())
    }
}

impl Stream for TlsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(TlsStream {
            inner: Arc::clone(&self.inner),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner
            .lock()
            .expect("tls session")
            .sock
            .set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // One session, both directions, under one lock: `poll_pipe` is the only
        // driver that can interleave them.
        false
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        use std::os::fd::AsRawFd;
        Some(self.inner.lock().expect("tls session").sock.as_raw_fd())
    }

    fn wants_write(&self) -> bool {
        // The socket may have refused part of a record; without this the relay
        // would wait on readability alone and never retry the send.
        self.inner.lock().expect("tls session").conn.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("tls session");
        // Tell the peer this is a clean end, then flush the alert before the
        // FIN so it is not cut off.
        s.conn.send_close_notify();
        let _ = push(&mut s);
        s.sock.shutdown(std::net::Shutdown::Write)
    }
}

/// An ECHConfigList, built byte by byte, for the tests below.
///
/// The format is the record's, not rustls's type: a 2-octet list length, then one config of
/// `version(2) length(2) contents`, and the contents are `config_id(1) kem_id(2) public_key(u16
/// length) cipher_suites(u16 length) maximum_name_length(1) public_name(u8 length) extensions(u16
/// length)` (RFC 9460 §7.5 / the ESNI draft it came from). The key is 32 random bytes because
/// nothing on this side can be a valid X25519 *point* check - what is being tested is that the
/// list parses and reaches the handshake, and rustls is the one that decides whether an entry is
/// usable.
#[cfg(test)]
pub(crate) fn ech_config_list(public_name: &str) -> String {
    let mut contents = Vec::new();
    contents.push(7); // config_id
    contents.extend_from_slice(&0x0020u16.to_be_bytes()); // DHKEM(X25519, HKDF-SHA256)
    contents.extend_from_slice(&32u16.to_be_bytes());
    let mut key = [0u8; 32];
    for (i, byte) in key.iter_mut().enumerate() {
        *byte = (i as u8).wrapping_mul(7).wrapping_add(3) | 1;
    }
    contents.extend_from_slice(&key);
    contents.extend_from_slice(&4u16.to_be_bytes()); // one cipher suite
    contents.extend_from_slice(&0x0001u16.to_be_bytes()); // HKDF-SHA256
    contents.extend_from_slice(&0x0001u16.to_be_bytes()); // AES-128-GCM
    contents.push(0); // maximum_name_length
    contents.push(public_name.len() as u8);
    contents.extend_from_slice(public_name.as_bytes());
    contents.extend_from_slice(&0u16.to_be_bytes()); // no extensions

    let mut config = Vec::new();
    config.extend_from_slice(&0xfe0du16.to_be_bytes()); // the ECH version
    config.extend_from_slice(&(contents.len() as u16).to_be_bytes());
    config.extend_from_slice(&contents);

    let mut list = Vec::new();
    list.extend_from_slice(&(config.len() as u16).to_be_bytes());
    list.extend_from_slice(&config);
    crate::ws::base64(&list)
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
        let e = pinned_roots("/nonexistent/cert.der").expect_err("missing");
        assert_eq!(e.kind(), io::ErrorKind::NotFound);
    }

    /// The extensions of a captured ClientHello, as (type, bytes) pairs.
    fn client_hello_extensions(hello: &[u8]) -> Vec<(u16, Vec<u8>)> {
        // record(5) + handshake header(4) + version(2) + random(32).
        let mut at = 5 + 4 + 2 + 32;
        at += 1 + usize::from(hello[at]); // session id
        let suites = u16::from_be_bytes([hello[at], hello[at + 1]]) as usize;
        at += 2 + suites;
        // The compression field is a length *and* the methods it counts: skipping only the byte puts
        // every offset after it out by one, which is how this scan first read an empty extension list.
        at += 1 + usize::from(hello[at]);
        let total = u16::from_be_bytes([hello[at], hello[at + 1]]) as usize;
        at += 2;
        let end = at + total;
        let mut out = Vec::new();
        while at + 4 <= end {
            let kind = u16::from_be_bytes([hello[at], hello[at + 1]]);
            let len = u16::from_be_bytes([hello[at + 2], hello[at + 3]]) as usize;
            out.push((kind, hello[at + 4..at + 4 + len].to_vec()));
            at += 4 + len;
        }
        out
    }

    const ECH_EXTENSION: u16 = 0xfe0d;
    const SERVER_NAME_EXTENSION: u16 = 0x0000;

    fn sni_in(extensions: &[(u16, Vec<u8>)]) -> Option<String> {
        let (_, data) = extensions
            .iter()
            .find(|(k, _)| *k == SERVER_NAME_EXTENSION)?;
        // list length(2), name type(1) = 0, name length(2), name.
        let len = u16::from_be_bytes([data[3], data[4]]) as usize;
        Some(String::from_utf8_lossy(&data[5..5 + len]).to_string())
    }

    /// Capture what a dial sends, and hand back the dial's error as well.
    ///
    /// The error is kept rather than discarded: the witness is not a TLS server, so the handshake
    /// cannot finish - but "it failed" and "it failed *before sending anything*" are very different
    /// findings, and the second one is silent if the error is thrown away (which is how this helper
    /// first reported a missing ECH extension that was really a dial that never wrote).
    fn capture_client_hello(
        dial: impl FnOnce(TcpStream) -> io::Result<TlsStream>,
    ) -> (Vec<u8>, io::Error) {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").expect("bind");
        let addr = listener.local_addr().expect("addr");
        let witness = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            // A short read timeout, because the end of the first flight is a *pause* and not a close: the
            // client writes its hello and then waits for a server that is never going to answer. Without
            // this the witness waits for a close while the dial waits for a reply - a deadlock, which is
            // how this helper behaved the first time it was written.
            sock.set_read_timeout(Some(std::time::Duration::from_millis(300)))
                .expect("a read timeout");
            let mut all = Vec::new();
            let mut chunk = [0u8; 4096];
            loop {
                match sock.read(&mut chunk) {
                    Ok(0) => break,
                    Ok(n) => all.extend_from_slice(&chunk[..n]),
                    Err(_) => break,
                }
            }
            all
        });
        let sock = TcpStream::connect(addr).expect("connect");
        // `.err().expect(..)` rather than `expect_err`: `TlsStream` is not `Debug`, which is exactly the
        // case clippy's `err_expect` leaves alone.
        let error = dial(sock)
            .err()
            .expect("a witness that does not speak TLS cannot finish a handshake");
        (witness.join().expect("the witness thread"), error)
    }

    /// The ECH config list a record carries has to parse, and the provider question has a wrong answer
    /// that is easy to reach: with only ring in the build there is no HPKE, and this is the test that
    /// says the suite list is real rather than empty.
    #[test]
    fn an_ech_config_list_from_a_record_parses() {
        let list = ech_config_list("front.example");
        assert!(ech_config(&list).is_ok());

        // And a list that is not one is refused rather than silently dropped: a node reachable only
        // with ECH must not end up on a plain connection.
        assert!(ech_config("").is_err(), "an empty list has no config");
        assert!(ech_config("not base64!").is_err(), "not the alphabet");
        let mut short = Vec::new();
        short.extend_from_slice(&4u16.to_be_bytes());
        short.extend_from_slice(&[0xfe, 0x0d, 0x00, 0x01]);
        assert!(
            ech_config(&crate::ws::base64(&short)).is_err(),
            "a truncated config"
        );
    }

    /// What ECH *is*, asserted on the wire: the ClientHello carries the extension, and the name it
    /// offers on the outside is the **public name** from the config rather than the node's.
    ///
    /// The outer SNI is the part a fake ECH cannot fake: it is the layer a middlebox sees, and it has
    /// to be the front's name. The control is the same handshake without ECH, which must have neither.
    #[test]
    fn ech_reaches_the_client_hello_and_hides_the_node_name_behind_the_public_name() {
        let dir = std::env::temp_dir().join(format!("sc_ech_ca_{}.der", std::process::id()));
        // A trust anchor has to be something, and nothing here verifies it: the handshake is not going
        // to complete against a witness that does not speak TLS.
        let cert = read_a_real_certificate();
        std::fs::write(&dir, &cert).expect("write the anchor");
        let roots = Arc::new(pinned_roots(dir.to_str().unwrap()).expect("the anchor loads"));
        let list = ech_config_list("front.example");

        let (with_ech, error) = capture_client_hello(|sock| {
            connect_ech(sock, "node.example", Arc::clone(&roots), &[], &list)
        });
        assert!(
            with_ech.len() > 5,
            "nothing was sent before the dial gave up: {error}"
        );
        let extensions = client_hello_extensions(&with_ech);
        assert!(
            extensions.iter().any(|(k, _)| *k == ECH_EXTENSION),
            "the ECH extension ({ECH_EXTENSION:#06x}) is not on the wire"
        );
        assert_eq!(
            sni_in(&extensions).as_deref(),
            Some("front.example"),
            "the outer hello names the public name, not the node"
        );

        let (without, _error) =
            capture_client_hello(|sock| session(sock, "node.example", roots, &[]));
        let plain = client_hello_extensions(&without);
        assert!(
            !plain.iter().any(|(k, _)| *k == ECH_EXTENSION),
            "a handshake without ECH must not carry the extension"
        );
        assert_eq!(
            sni_in(&plain).as_deref(),
            Some("node.example"),
            "and the control names the node, which is the difference"
        );
        let _ = std::fs::remove_file(&dir);
    }

    /// A DER certificate this test can pin, minted here rather than checked in: a trust anchor has to be
    /// a real one - rustls refuses anything else with `BadEncoding` - and minting it keeps a private key
    /// out of the repository, which is the same rule the DoQ tests follow.
    fn read_a_real_certificate() -> Vec<u8> {
        let cert = rcgen::generate_simple_self_signed(vec!["front.example".to_string()])
            .expect("a self-signed certificate");
        cert.cert.der().to_vec()
    }
}
