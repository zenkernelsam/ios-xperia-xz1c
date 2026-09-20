//! TLS for the transports that need it (the spec's `tlsWrap`, §3.4's settings).
//!
//! A thin adapter over rustls, because a relay needs three things
//! `StreamOwned` does not hand over directly: a non-blocking write that does not
//! make the caller resend plaintext it already gave us, a half-close, and `dup`
//! so the two copy directions can split the stream.

use crate::io_util::Stream;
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
    let mut config = ClientConfig::builder()
        .with_root_certificates(roots)
        .with_no_client_auth();
    config.alpn_protocols = alpn.iter().map(|name| name.as_bytes().to_vec()).collect();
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
        inner: Arc::new(Mutex::new(owned)),
    })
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
    fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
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
}
