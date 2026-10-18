//! SSH — a clone of PacketTunnel's bespoke `ssh_session` stack, not a port of
//! the Mac Rust code. Banner `SSH-2.0-ssh_session_1.0`, the binary's exact
//! KEXINIT algorithm ordering, `direct-tcpip` channels for TCP, and the
//! BadVPN-udpgw dialects (`server.udp` 1/2) over a `127.0.0.1:7300` channel.
//!
//! One `Session` (one TCP connection) is shared by every dial of this
//! backend — `DLWMuxSession`'s channel multiplexing, here as
//! `Arc<Mutex<Session>>` under each stream handle.

mod cipher;
pub(crate) mod ec;
mod kex;
pub(crate) mod keys;
mod session;
mod udpgw;
mod wire;

#[cfg(test)]
mod tests;

use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};
use std::time::Duration;

use super::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::poller::Socket;

const HANDSHAKE_TIMEOUT: Duration = Duration::from_secs(15);
const OPEN_TIMEOUT: Duration = Duration::from_secs(15);

type Shared = Arc<Mutex<session::Session>>;

/// `DLWSSHBackend`: holds the config, connects the mux session lazily on the
/// first dial.
pub struct SshBackend {
    srv: Server,
    sess: Mutex<Option<Shared>>,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    Ok(Box::new(SshBackend {
        srv: srv.clone(),
        sess: Mutex::new(None),
    }))
}

impl SshBackend {
    /// Connect + handshake once; the session then serves every channel.
    fn session(&self) -> io::Result<Shared> {
        let mut guard = self.sess.lock().unwrap();
        if let Some(s) = guard.as_ref() {
            return Ok(s.clone());
        }
        // `setupSocket`→`didNotConnect:errorNumber:` → `connect error
        // (%s)` on dial failure; `didConnect:` → "error enabling
        // non-blocking IO on socket" when the flag cannot be set. SSH is
        // a mux socket kind, so the chain gate passes it straight through.
        let sock = crate::chain_proxy::connect_server(&self.srv)
            .map_err(|e| io::Error::new(e.kind(), format!("connect error ({e})")))?;
        // `plugin=shadow-tls` — the mimic handshake wraps the node socket
        // before the SSH banner exchange (`supportsPluginForward`).
        let io = self
            .srv
            .shadow_tls_over(sock)
            .map_err(|e| io::Error::new(e.kind(), format!("connect error ({e})")))?;
        io.set_nonblocking(true)
            .map_err(|e| io::Error::new(e.kind(), "error enabling non-blocking IO on socket"))?;

        // Identity material comes from `path` (the binary's DLWIdentityFile):
        // the file's key material is the identity; `password` doubles as the
        // passphrase for an encrypted key and the password-auth credential.
        let mut key = None;
        if !self.srv.path.is_empty() {
            // `libssh_prepare_identity` — a configured identity that is not
            // available or yields no data is `closeWithReason:@"identity
            // file invalid"`, not a password-auth fallback.
            let data = std::fs::read(&self.srv.path).map_err(|_| {
                io::Error::new(io::ErrorKind::InvalidInput, "identity file invalid")
            })?;
            key = Some(
                keys::parse_private_key(&data, self.srv.password.as_bytes()).map_err(|_| {
                    io::Error::new(io::ErrorKind::InvalidInput, "identity file invalid")
                })?,
            );
        }

        let mut s = session::Session::new(
            io,
            self.srv.user.clone(),
            self.srv.password.clone().into_bytes(),
            key,
            self.srv.hpkp.clone(),
            self.srv.keepalive,
        );
        s.handshake(HANDSHAKE_TIMEOUT)?;
        let shared = Arc::new(Mutex::new(s));
        *guard = Some(shared.clone());
        Ok(shared)
    }
}

impl Backend for SshBackend {
    fn name(&self) -> &str {
        "SSH"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port_s) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad target {target}"))
        })?;
        let host = host
            .strip_prefix('[')
            .and_then(|h| h.strip_suffix(']'))
            .unwrap_or(host)
            .to_string();
        let port: u16 = port_s.parse().map_err(|_| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad port {port_s}"))
        })?;
        let sess = self.session()?;
        let chan = {
            let mut s = sess.lock().unwrap();
            let chan = s.open_direct_tcpip(&host, port)?;
            s.wait_channel(chan, OPEN_TIMEOUT)?;
            chan
        };
        Ok(Box::new(SshStream::new(sess, chan)))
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
        let sess = self.session()?;
        let dialect = udpgw::Dialect::from_udp(self.srv.udp);
        let connid = session::next_connid();
        let addr = udpgw::Addr::parse(host);
        let mut s = sess.lock().unwrap();
        // The datagram channel is a direct-tcpip open to the gateway —
        // `backendHandshake`'s hardcoded "127.0.0.1":7300.
        let chan = s.open_direct_tcpip("127.0.0.1", 7300)?;
        s.wait_channel(chan, OPEN_TIMEOUT)?;
        // For v1 + domain the first write is the DNS query (buildDNSData).
        let mut pending_dns = false;
        if dialect == udpgw::Dialect::V1 {
            if let udpgw::Addr::Domain(_) = addr {
                let q = udpgw::build_dns_query(host, connid);
                s.chan_write_raw(chan, &q)?;
                pending_dns = true;
            }
        }
        Ok(Box::new(SshUdp {
            sess: sess.clone(),
            chan,
            dialect,
            connid,
            addr,
            port,
            parser: udpgw::GwParser::new(dialect),
            rxq: VecDeque::new(),
            pending_dns,
        }))
    }
}

// ---------------------------------------------------------------------------
// TCP stream — one direct-tcpip channel
// ---------------------------------------------------------------------------

struct SshStream {
    sess: Shared,
    chan: u32,
    socket: Socket,
}

impl SshStream {
    fn new(sess: Shared, chan: u32) -> SshStream {
        let socket = {
            let s = sess.lock().unwrap();
            s.raw_socket()
        };
        SshStream { sess, chan, socket }
    }
}

impl Read for SshStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut s = self.sess.lock().unwrap();
        match s.chan_read(self.chan, buf) {
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                s.poll()?;
                s.chan_read(self.chan, buf)
            }
            r => r,
        }
    }
}

impl Write for SshStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut s = self.sess.lock().unwrap();
        s.chan_write(self.chan, buf)?;
        s.poll()?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        self.sess.lock().unwrap().poll()
    }
}

impl Stream for SshStream {
    /// The session transport is permanently nonblocking after session().
    /// Channel read/write/flush each perform one nonblocking session poll;
    /// toggling a facade must not change the shared transport's mode.
    fn set_nonblocking(&self, _: bool) -> io::Result<()> {
        Ok(())
    }
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SshStream {
            sess: self.sess.clone(),
            chan: self.chan,
            socket: self.socket,
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.sess.lock().unwrap();
        s.chan_eof(self.chan)?;
        s.poll()
    }
    fn poll_socket(&self) -> Option<Socket> {
        Some(self.socket)
    }
    fn wants_write(&self) -> bool {
        self.sess.lock().unwrap().wants_write()
    }
    fn shareable_across_threads(&self) -> bool {
        true
    }
}

impl Drop for SshStream {
    fn drop(&mut self) {
        if let Ok(mut s) = self.sess.lock() {
            let _ = s.chan_close(self.chan);
            let _ = s.poll();
        }
    }
}

// ---------------------------------------------------------------------------
// UDP — one connid on the shared 127.0.0.1:7300 gateway channel
// ---------------------------------------------------------------------------

struct SshUdp {
    sess: Shared,
    chan: u32,
    dialect: udpgw::Dialect,
    connid: u16,
    addr: udpgw::Addr,
    port: u16,
    parser: udpgw::GwParser,
    rxq: VecDeque<Vec<u8>>,
    /// v1 + domain: waiting on the DNS query response before real datagrams.
    pending_dns: bool,
}

impl Datagrams for SshUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if self.pending_dns {
            // The binary drops real datagrams until the domain resolves.
            // Still pump: the queued DNS query has to reach the wire and its
            // answer has to come back through the session.
            let _ = self.sess.lock().unwrap().poll();
            return Err(io::Error::new(io::ErrorKind::WouldBlock, "ssh: resolving"));
        }
        let frame = udpgw::frame(self.dialect, self.connid, &self.addr, self.port, data)
            .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidInput, "ssh: unframeable"))?;
        let mut s = self.sess.lock().unwrap();
        s.chan_write_raw(self.chan, &frame)?;
        s.poll()
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut s = self.sess.lock().unwrap();
        s.poll()?;
        if let Some(p) = self.rxq.pop_front() {
            let n = p.len().min(buf.len());
            buf[..n].copy_from_slice(&p[..n]);
            return Ok(n);
        }
        let mut got = s.chan_read_udp(self.chan, &mut self.parser)?;
        if self.pending_dns {
            // Consume only the DNS answer; subsequent packets are datagrams.
            while let Some(p) = got.pop_front() {
                if let Some(a) = udpgw::parse_dns_response(&p) {
                    self.addr = a;
                    self.pending_dns = false;
                }
            }
            return Err(io::Error::new(io::ErrorKind::WouldBlock, "ssh: resolving"));
        }
        self.rxq = got;
        if let Some(p) = self.rxq.pop_front() {
            let n = p.len().min(buf.len());
            buf[..n].copy_from_slice(&p[..n]);
            Ok(n)
        } else {
            Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "ssh: no datagram",
            ))
        }
    }

    fn poll_socket(&self) -> Option<Socket> {
        Some(self.socket())
    }

    fn wants_write(&self) -> bool {
        self.sess.lock().unwrap().wants_write()
    }
}

impl SshUdp {
    fn socket(&self) -> Socket {
        self.sess.lock().unwrap().raw_socket()
    }
}
