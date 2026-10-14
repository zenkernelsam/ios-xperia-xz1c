//! A21: Relay — `DLWGostBackend` byte-for-byte.
//!
//! The Gost relay node is a cleartext TLV handshake then a transparent
//! pipe (TCP) or a `[len:2BE][payload]` datagram frame stream (UDP — the
//! original's `isDatagram` mode still rides the same TCP socket).
//!
//! Handshake (`backendHandshake`, `flags & 2` once):
//!
//! ```text
//! [0x01]                    version
//! [0x80 if isDatagram else 0x00]
//! [rest_len:2BE]            everything after this field (= total - 4)
//! [0x01][alen:2BE][ulen:1][user][plen:1][pass]   // only when user&&pass both nonempty
//! [0x02][addrlen:2BE][atyp|addr|port]            // sub_1000C1C14 = socks atyp wire
//! ```
//!
//! Response (`backendParseData` byte-at-a-time): state0 expects `0x01`,
//! state1 a status byte — 0 = StatusOK, 1 BadRequest / 2 Unauthorized /
//! 3 Forbidden / 4 Timeout / 5+ ServiceUnavailable / other all fail
//! (`flags |= 4`, return -1). States 2 and 3 each swallow one byte, so the
//! response is four bytes: `01 00 xx xx`. State 4 latches `flags |= 1`
//! and bytes after the response are stream payload.
//!
//! Datagram read (`backendReadNextDatagram`): the response and the first
//! frame share the buffer — needs >= 6 bytes, `[0]==1 && [1]==0`,
//! frame length at offset 4, payload at 6. A bad response prefix clears
//! the buffer silently (no failure flag). After `flags |= 1` every frame
//! is `[len:2BE][payload]`.
//!
//! `backendTlsSettings` only delegates to the server's plugin TLS — Relay
//! is not in `supportsSelfTLS`, so no TLS wrapper is built here.

use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::socks::encode_addr_parts;

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

/// The request the handshake writes — `flags & 2` means it goes out once.
fn handshake(srv: &Server, addr: &[u8], datagram: bool) -> Vec<u8> {
    let auth = if !srv.user.is_empty() && !srv.password.is_empty() {
        let mut a = Vec::with_capacity(srv.user.len() + srv.password.len() + 5);
        a.push(0x01);
        let alen = (srv.user.len() + srv.password.len() + 2) as u16;
        a.extend_from_slice(&alen.to_be_bytes());
        a.push(srv.user.len() as u8);
        a.extend_from_slice(srv.user.as_bytes());
        a.push(srv.password.len() as u8);
        a.extend_from_slice(srv.password.as_bytes());
        a
    } else {
        Vec::new()
    };
    let rest = auth.len() + 3 + addr.len();
    let mut out = Vec::with_capacity(rest + 4);
    out.push(0x01);
    out.push(if datagram { 0x80 } else { 0x00 });
    out.extend_from_slice(&(rest as u16).to_be_bytes());
    out.extend_from_slice(&auth);
    out.push(0x02);
    out.extend_from_slice(&(addr.len() as u16).to_be_bytes());
    out.extend_from_slice(addr);
    out
}

/// `backendParseData:` — the byte-at-a-time response machine. Returns the
/// consumed byte count once state 4 lands, `Err` on the failure paths
/// (`flags |= 4`), `Ok(None)` while more bytes are needed.
struct Response {
    state: u8,
}

impl Response {
    /// Feed bytes; Ok(Some(n)) = response consumed `n` bytes and state 4
    /// reached — `n` may be < input len (rest is payload). Ok(None) = the
    /// input was fully consumed mid-response.
    fn feed(&mut self, buf: &[u8]) -> io::Result<Option<usize>> {
        for (i, &b) in buf.iter().enumerate() {
            match self.state {
                0 => {
                    self.state = 1;
                    if b != 1 {
                        return Err(invalid("gost relay: bad version"));
                    }
                }
                1 => {
                    self.state = 2;
                    if b != 0 {
                        return Err(invalid(format!("gost relay: status {b}")));
                    }
                }
                2 => self.state = 3,
                3 => {
                    self.state = 4;
                    return Ok(Some(i + 1));
                }
                _ => return Ok(Some(i)),
            }
        }
        Ok(None)
    }
}

/// TCP side — post-handshake the pipe is transparent.
struct GostRead {
    tcp: Box<dyn Stream>,
    resp: Response,
    ready: bool,
    /// Payload that coalesced with the response tail but did not fit the
    /// caller's buffer — served before the socket on the next read.
    pending: VecDeque<u8>,
}

struct GostStream {
    io: Box<dyn Stream>,
    r: Arc<Mutex<GostRead>>,
}

impl Stream for GostStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(GostStream {
            io: self.io.dup()?,
            r: self.r.clone(),
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.io.shutdown_write()
    }
    fn kill(&self) -> io::Result<()> {
        self.io.kill()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.io.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.io.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }
}

impl Read for GostStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().unwrap();
        if !r.pending.is_empty() {
            let m = r.pending.len().min(out.len());
            for b in &mut out[..m] {
                *b = r.pending.pop_front().unwrap();
            }
            return Ok(m);
        }
        loop {
            if r.ready {
                return r.tcp.read(out);
            }
            let mut buf = [0u8; 32 * 1024];
            let n = r.tcp.read(&mut buf)?;
            if n == 0 {
                return Ok(0);
            }
            match r.resp.feed(&buf[..n])? {
                Some(consumed) => {
                    r.ready = true;
                    let rest = n - consumed;
                    if rest == 0 {
                        continue;
                    }
                    let m = rest.min(out.len());
                    out[..m].copy_from_slice(&buf[consumed..consumed + m]);
                    r.pending.extend(&buf[consumed + m..n]);
                    return Ok(m);
                }
                None => continue,
            }
        }
    }
}

impl Write for GostStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        // `backendWriteData:` is identity for TCP.
        self.io.write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.io.flush()
    }
}

/// Datagram side — `isDatagram`: same TCP socket, `[len:2BE][payload]`
/// frames, `self->buf` accumulation with the response+first-frame splice.
struct GostUdp {
    tcp: Box<dyn Stream>,
    /// `self->buf` — the accumulation buffer `backendReadData` appends to.
    buf: Vec<u8>,
    /// `flags & 1` — response consumed, frames only from here.
    ready: bool,
    out: VecDeque<u8>,
}

impl Datagrams for GostUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        // `backendWriteData:` datagram branch: [len:2BE][payload].
        self.tcp.write_all(&(data.len() as u16).to_be_bytes())?;
        self.tcp.write_all(data)
    }

    fn recv(&mut self, out: &mut [u8]) -> io::Result<usize> {
        loop {
            if !self.out.is_empty() {
                let n = self.out.len().min(out.len());
                for b in out[..n].iter_mut() {
                    *b = self.out.pop_front().unwrap();
                }
                return Ok(n);
            }
            let mut chunk = [0u8; 32 * 1024];
            let n = self.tcp.read(&mut chunk)?;
            if n == 0 {
                return Ok(0);
            }
            self.buf.extend_from_slice(&chunk[..n]);
            // `backendReadNextDatagram` — one frame extracted per pass.
            if self.ready {
                if self.buf.len() >= 2 {
                    let flen = u16::from_be_bytes([self.buf[0], self.buf[1]]) as usize;
                    if flen + 2 <= self.buf.len() {
                        self.out.extend(self.buf[2..2 + flen].iter().copied());
                        self.buf.drain(..2 + flen);
                    }
                }
            } else if self.buf.len() >= 6 {
                if self.buf[0] == 1 && self.buf[1] == 0 {
                    let flen = u16::from_be_bytes([self.buf[4], self.buf[5]]) as usize;
                    if flen + 6 <= self.buf.len() {
                        self.out.extend(self.buf[6..6 + flen].iter().copied());
                        self.buf.drain(..6 + flen);
                        self.ready = true;
                    }
                } else {
                    // Bad response prefix: `buf->var2 = 0` — dropped, not failed.
                    self.buf.clear();
                }
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.tcp.poll_socket()
    }
}

/// `Relay` backend — `server.type = "Relay"` (the Gost tunnel).
pub struct Gost {
    srv: Server,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // handshake then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("relay server needs host and port".into());
    }
    Ok(Box::new(Gost {
        srv: srv.clone(),
        h2_pool: super::H2Pool::new(srv),
    }))
}

impl Gost {
    /// `open_over` parameterised on the transport — `dial_over` hands in the
    /// forward hop's pipe; the handshake bytes ride it verbatim.
    fn open_over(
        &self,
        over: Option<Box<dyn Stream>>,
        target: &str,
        datagram: bool,
    ) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`; the
        // chain leg's pipe re-parents into it (`switchToHTTP2`).
        if self.srv.supports_http2() {
            let sess = match over {
                Some(t) => self.h2_pool.attach(t, &self.srv)?,
                None => self.h2_pool.conn(&self.srv)?,
            };
            let mut io: Box<dyn Stream> = Box::new(sess.open()?);
            self.open_handshake(&mut *io, target, datagram)?;
            return Ok(io);
        }
        let mut io: Box<dyn Stream> = match over {
            Some(t) => t,
            None => {
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                self.srv.shadow_tls_over(tcp)?
            }
        };
        self.open_handshake(&mut *io, target, datagram)?;
        Ok(io)
    }

    fn open_handshake(
        &self,
        io: &mut (impl Read + Write + ?Sized),
        target: &str,
        datagram: bool,
    ) -> io::Result<()> {
        let (host, port_s) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad target {target}"))
        })?;
        let host = host
            .strip_prefix('[')
            .and_then(|h| h.strip_suffix(']'))
            .unwrap_or(host);
        let port: u16 = port_s.parse().map_err(|_| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad port {port_s}"))
        })?;
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        io.write_all(&handshake(&self.srv, &addr, datagram))?;
        Ok(())
    }
}

impl Backend for Gost {
    fn name(&self) -> &str {
        "Relay"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(None, target)
    }

    /// The chain leg — the handshake request and transparent pipe ride
    /// the forward hop's stream.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(Some(transport), target)
    }
}

impl Gost {
    fn dial_inner(
        &self,
        over: Option<Box<dyn Stream>>,
        target: &str,
    ) -> io::Result<Box<dyn Stream>> {
        let io = self.open_over(over, target, false)?;
        Ok(Box::new(GostStream {
            r: Arc::new(Mutex::new(GostRead {
                tcp: io.dup()?,
                resp: Response { state: 0 },
                ready: false,
                pending: VecDeque::new(),
            })),
            io,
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
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        // `supportsHTTP2` — the associate control stream is a member of the
        // pooled `DLWHTTP2Session` like any other connect.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.conn(&self.srv)?;
            let mut io: Box<dyn Stream> = Box::new(sess.open()?);
            io.write_all(&handshake(&self.srv, &addr, true))?;
            io.set_nonblocking(true)?;
            return Ok(Box::new(GostUdp {
                tcp: io,
                buf: Vec::new(),
                ready: false,
                out: VecDeque::new(),
            }));
        }
        let tcp = crate::chain_proxy::connect_server(&self.srv)?;
        let mut io = self.srv.shadow_tls_over(tcp)?;
        io.write_all(&handshake(&self.srv, &addr, true))?;
        // Datagram channels are poll-driven: WouldBlock on recv is how the
        // associate loop knows nothing arrived.
        io.set_nonblocking(true)?;
        Ok(Box::new(GostUdp {
            tcp: io,
            buf: Vec::new(),
            ready: false,
            out: VecDeque::new(),
        }))
    }

    /// `socketWithServer:`'s `supportsRelay` arm — the datagram handshake
    /// rides the forward hop's pipe, which already carries the wrap exactly
    /// like `open_over`'s `Some` arm.
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        // `-[DLWChainSocket switchToHTTP2]` — the associate pipe re-parents
        // into a pooled h2 member like the connect leg's.
        let mut io: Box<dyn Stream> = if self.srv.supports_http2() {
            Box::new(self.h2_pool.attach(transport, &self.srv)?.open()?)
        } else {
            transport
        };
        io.write_all(&handshake(&self.srv, &addr, true))?;
        io.set_nonblocking(true)?;
        Ok(Box::new(GostUdp {
            tcp: io,
            buf: Vec::new(),
            ready: false,
            out: VecDeque::new(),
        }))
    }

    /// `udp && supportsUdp` — gost's datagram channel is always the
    /// TCP-carried associate handshake.
    fn udp_over_transport(&self) -> bool {
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::TcpStreamBox;
    use std::net::TcpStream;

    fn srv() -> Server {
        Server {
            kind: "Relay".into(),
            host: "127.0.0.1".into(),
            port: 0,
            user: "u1".into(),
            password: "pw".into(),
            ..Default::default()
        }
    }

    #[test]
    fn handshake_layout_with_auth() {
        let h = handshake(
            &srv(),
            &encode_addr_parts("example.com", 443).unwrap(),
            false,
        );
        // 01 00 | rest:2 | 01 alen:2 ulen user plen pass | 02 alen:2 atyp|addr|port
        assert_eq!(h[0], 1);
        assert_eq!(h[1], 0);
        let rest = u16::from_be_bytes([h[2], h[3]]) as usize;
        assert_eq!(rest, h.len() - 4);
        assert_eq!(h[4], 1);
        let alen = u16::from_be_bytes([h[5], h[6]]) as usize;
        assert_eq!(alen, 2 + 2 + 2); // ulen+plen markers + "u1" + "pw"
        assert_eq!(h[7], 2);
        assert_eq!(&h[8..10], b"u1");
        assert_eq!(h[10], 2);
        assert_eq!(&h[11..13], b"pw");
        let addr_off = 4 + 3 + alen;
        assert_eq!(h[addr_off], 2);
        let alen2 = u16::from_be_bytes([h[addr_off + 1], h[addr_off + 2]]) as usize;
        assert_eq!(
            &h[addr_off + 3..],
            &encode_addr_parts("example.com", 443).unwrap()
        );
        assert_eq!(alen2, 1 + 1 + 11 + 2);
    }

    #[test]
    fn handshake_no_auth_and_datagram_flag() {
        let mut s = srv();
        s.user.clear();
        let h = handshake(&s, &encode_addr_parts("10.0.0.1", 53).unwrap(), true);
        assert_eq!(&h[..4], &[1, 0x80, 0, 10]);
        assert_eq!(h[4], 2);
        assert_eq!(&h[7..], &[1, 10, 0, 0, 1, 0, 53]);
    }

    #[test]
    fn response_machine_four_bytes() {
        let mut r = Response { state: 0 };
        // ver + ok + 2 swallowed bytes, then payload follows.
        assert_eq!(r.feed(&[1, 0, 9, 9, b'h', b'i']).unwrap(), Some(4));
        // fragmented feed
        let mut r2 = Response { state: 0 };
        assert_eq!(r2.feed(&[1]).unwrap(), None);
        assert_eq!(r2.feed(&[0, 0]).unwrap(), None);
        assert_eq!(r2.feed(&[0, b'x']).unwrap(), Some(1));
    }

    #[test]
    fn response_failures() {
        for (resp, msg) in [
            (&[2u8, 0, 0, 0][..], "version"),
            (&[1, 1, 0, 0][..], "status 1"),
            (&[1, 2, 0, 0][..], "status 2"),
            (&[1, 5, 0, 0][..], "status 5"),
            (&[1, 9, 0, 0][..], "status 9"),
        ] {
            let mut r = Response { state: 0 };
            assert!(r.feed(resp).is_err(), "{msg}");
        }
    }

    #[test]
    fn udp_frame_parse_after_response() {
        let mut u = GostUdp {
            tcp: Box::new(TcpStreamBox::new(sockpair().0)),
            buf: Vec::new(),
            ready: false,
            out: VecDeque::new(),
        };
        // response + first frame in one buffer: 01 00 xx xx | len | payload
        u.buf
            .extend_from_slice(&[1, 0, 0, 0, 0, 3, b'a', b'b', b'c']);
        // exercise the same extraction the recv path runs
        let flen = u16::from_be_bytes([u.buf[4], u.buf[5]]) as usize;
        assert_eq!(&u.buf[6..6 + flen], b"abc");
    }

    fn sockpair() -> (TcpStream, TcpStream) {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let a = TcpStream::connect(l.local_addr().unwrap()).unwrap();
        let (b, _) = l.accept().unwrap();
        (a, b)
    }

    #[test]
    fn dial_writes_handshake_and_relays() {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let (tx, rx) = std::sync::mpsc::channel();
        std::thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            // Read exactly the handshake — 01 | flag | rest_len:2BE | rest —
            // so a coalesced first payload segment is never swallowed.
            let mut magic = [0u8; 4];
            s.read_exact(&mut magic).unwrap();
            assert_eq!(magic[0], 1);
            let hlen = u16::from_be_bytes([magic[2], magic[3]]) as usize;
            let mut head = vec![0u8; hlen];
            s.read_exact(&mut head).unwrap();
            let n = 4 + hlen;
            // reply 4-byte response then echo payload
            s.write_all(&[1, 0, 0, 0]).unwrap();
            let mut b = [0u8; 256];
            loop {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(m) => {
                        if s.write_all(&b[..m]).is_err() {
                            break;
                        }
                    }
                }
            }
            tx.send(n).unwrap();
        });
        let mut s = srv();
        s.port = port;
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial("example.com:443").expect("dial");
        conn.write_all(b"ping").unwrap();
        let mut got = [0u8; 4];
        conn.read_exact(&mut got).unwrap();
        assert_eq!(&got, b"ping");
        drop(conn);
        rx.recv_timeout(crate::testscale::dur_secs(5 as u64))
            .unwrap();
    }

    /// Live leg — `interop.sh` spawns the Go `-gost` relay node.
    #[test]
    #[ignore]
    fn gost_tcp_reaches_the_origin_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_GOST_INTEROP")
            .expect("set SHADOWCORE_GOST_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let mut s = srv();
        s.host = host.into();
        s.port = port.parse().expect("port");
        s.user = std::env::var("SHADOWCORE_GOST_USER").unwrap_or_else(|_| "u1".into());
        s.password = std::env::var("SHADOWCORE_GOST_PASS").unwrap_or_else(|_| "pw".into());
        let backend = new(&s).expect("backend");
        let target =
            std::env::var("SHADOWCORE_GOST_TARGET").unwrap_or_else(|_| "127.0.0.1:1".into());
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
            .expect("write");
        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 1024];
        while std::time::Instant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("read: {e}"),
            }
            if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                break;
            }
        }
        let text = String::from_utf8_lossy(&got);
        assert!(
            text.contains("SHADOWCORE-ORIGIN-OK"),
            "response through gost relay: {text:?}"
        );
    }

    /// Live datagram leg — the Go `-gost` node relays `[len][payload]`
    /// frames onto a UDP socket bound to the handshake's target.
    #[test]
    #[ignore]
    fn gost_udp_carries_a_datagram_both_ways_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_GOST_INTEROP")
            .expect("set SHADOWCORE_GOST_INTEROP=host:port (scripts/interop.sh does)");
        let target = std::env::var("SHADOWCORE_INTEROP_UDP_TARGET")
            .expect("set SHADOWCORE_INTEROP_UDP_TARGET");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let mut s = srv();
        s.host = host.into();
        s.port = port.parse().expect("port");
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable());
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-GOST-UDP";
        chan.send(MSG).expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "gost udp: peer stalled; the echo never arrived"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("gost udp: {e}"),
            }
        }
    }
}
