//! mKCP as a transport: the node connection is a UDP socket carrying `crate::mkcp_conn`'s stream.
//!
//! This is Xray's `network: "kcp"`. The three layers under it are already here and already checked
//! against something outside this project: the segment format (`crate::mkcp`) against Xray's own
//! `Serialize`/`ReadSegment` through `scripts/mkcp-peer`, and the reliable layer
//! (`crate::mkcp_conn`) against Xray's `sending.go`/`receiving.go`/`connection.go` read file by
//! file. What this file adds is the last step: a `Stream` the rest of the kernel can relay, over a
//! connected datagram socket.
//!
//! Two things about the shape are worth knowing before reading the code.
//!
//! **Nothing here blocks.** A `read` that finds nothing returns `WouldBlock` - the relay's poll loop
//! is what waits - and a `write` whose window is full does too. The connection owns the window, so
//! `Stream::writable` reports whether it can take anything at all; without that the relay would ask
//! its descriptor for `POLLOUT`, be told yes immediately (a datagram socket is always writable) and
//! spin while the window filled and emptied.
//!
//! **The timers are this stream's.** A retransmission has no descriptor to announce it, so
//! `Stream::next_timer` hands the relay the deadline the connection is waiting for, and the relay
//! waits on that instead of its own second. `pump` is where the clock is read and where both
//! directions move: it drains the socket into the connection and puts back whatever the connection
//! wants on the wire.
//!
//! Deliberately not here, and the reason each is a layer above or beside this one: the obfuscation
//! header (`DLWMkcpObfs`), Xray's `header`/`security` (AES) and FEC - all of which change what goes
//! inside the datagram rather than how it is driven - and TLS over mKCP, which is refused by name
//! where a node asks for both (see `vmess.rs`'s `open_socket`).

use std::io::{self, Read, Write};
use std::net::UdpSocket;
use std::time::{Duration, Instant};

use crate::io_util::Stream;
use crate::mkcp_conn::{Conn, Tune};

/// One mKCP connection, as a stream the relay can drive.
pub struct MkcpStream {
    socket: UdpSocket,
    conn: Conn,
    /// The clock every deadline in the connection is measured against: milliseconds since this
    /// stream was made. Xray uses wall-clock milliseconds; what matters is that both ends of a
    /// connection use one monotonic base, and `Instant` is the one that cannot go backwards.
    started: Instant,
    /// Where one datagram lands, reused.
    buf: Vec<u8>,
    /// Datagrams the connection wants on the wire, reused between passes.
    out: Vec<Vec<u8>>,
    /// Set by `shutdown_write`, read by the next `pump`: the terminate is sent from there rather
    /// than from a `&self` method that cannot touch the connection.
    closing: std::cell::Cell<bool>,
}

impl MkcpStream {
    /// Connect to a node over mKCP.
    ///
    /// The conversation id is the caller's: Xray's listener demultiplexes by it, and its own client
    /// derives it from the node's `seed` when one is configured. Two ends only have to agree on
    /// *one* connection's id, which is why this takes it rather than inventing it silently.
    pub fn connect(host: &str, port: u16, conv: u16, tune: Tune) -> io::Result<MkcpStream> {
        use std::net::ToSocketAddrs;
        let addr = (host, port).to_socket_addrs()?.next().ok_or_else(|| {
            io::Error::new(io::ErrorKind::AddrNotAvailable, format!("{host}:{port}"))
        })?;
        let bind = match addr {
            std::net::SocketAddr::V4(_) => "0.0.0.0:0",
            std::net::SocketAddr::V6(_) => "[::]:0",
        };
        let socket = UdpSocket::bind(bind)?;
        socket.connect(addr)?;
        // Non-blocking from the socket's very first use: the relay polls it, so a read that would
        // wait is a read that should have returned `WouldBlock`.
        socket.set_nonblocking(true)?;
        // The datagram buffer is one MTU, which is what the tune says before it is moved in.
        let buffer = tune.mtu as usize + 1;
        Ok(MkcpStream {
            socket,
            conn: Conn::new(conv, tune),
            started: Instant::now(),
            buf: vec![0u8; buffer],
            out: Vec::new(),
            closing: std::cell::Cell::new(false),
        })
    }

    /// What the peer's address is, for diagnostics.
    pub fn peer(&self) -> Option<std::net::SocketAddr> {
        self.socket.peer_addr().ok()
    }

    fn now(&self) -> u32 {
        self.started.elapsed().as_millis().min(u32::MAX as u128) as u32
    }

    /// Take everything the socket has, then put back what the connection wants to send.
    ///
    /// This is the only place the connection's clock is read, so every path that can move the
    /// connection goes through it: a read, a write, a flush, and the relay's timer.
    fn pump(&mut self) -> io::Result<()> {
        loop {
            match self.socket.recv(&mut self.buf) {
                Ok(n) => {
                    let datagram = self.buf[..n].to_vec();
                    // A datagram we cannot read is the peer's problem, not a stream error: refusing
                    // the whole stream over one malformed datagram would end a working connection.
                    let _ = self.conn.recv(&datagram, self.now());
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        if self.closing.get() {
            self.conn.shutdown_write();
        }
        let now = self.now();
        self.out.clear();
        self.conn.flush(now, &mut self.out);
        for datagram in &self.out {
            // A datagram socket that refuses a send has nowhere to put the byte, and there is no
            // useful answer but to let the retransmission timer try again.
            let _ = self.socket.send(datagram);
        }
        Ok(())
    }
}

impl Read for MkcpStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let taken = self.conn.read(out);
        if taken > 0 {
            return Ok(taken);
        }
        if self.conn.peer_ended() {
            // Everything the peer sent has been taken and it said it was done.
            return Ok(0);
        }
        self.pump()?;
        let taken = self.conn.read(out);
        if taken > 0 {
            return Ok(taken);
        }
        if self.conn.peer_ended() {
            return Ok(0);
        }
        Err(io::Error::new(
            io::ErrorKind::WouldBlock,
            "nothing delivered yet",
        ))
    }
}

impl Write for MkcpStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let taken = self.conn.write(buf);
        // The pump runs even when nothing was taken: a full window is emptied by acknowledgements,
        // and they arrive on this socket, so not reading them would be how the window stays full.
        self.pump()?;
        if taken == 0 {
            return Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "the sending window is full",
            ));
        }
        Ok(taken)
    }

    fn flush(&mut self) -> io::Result<()> {
        self.pump()
    }
}

impl Stream for MkcpStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        // One connection is one object holding both directions and a window; there is no second
        // descriptor to drive it by, which is also why it is not shareable across threads.
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "an mKCP stream cannot be duplicated",
        ))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.closing.set(true);
        Ok(())
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.socket.set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // Both directions live in one `Conn`, so two threads (one per direction) would need it
        // under a lock and a blocking read would hold that lock while the other waited to write.
        // `poll_pipe` interleaves them on one thread instead.
        false
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        use std::os::fd::AsRawFd;
        Some(self.socket.as_raw_fd())
    }

    fn writable(&self) -> bool {
        self.conn.can_write()
    }

    fn next_timer(&self) -> Option<Duration> {
        self.conn
            .next_timeout(self.now())
            .map(|ms| Duration::from_millis(ms as u64))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::{Registry, Server};

    /// The whole road, as the interop section drives it: a request up through VLESS over mKCP to a
    /// node this project did not write, and the body back down.
    ///
    /// This is the test the wire agreement needs: the segment codec is checked against Xray's own
    /// code, and the reliable layer is checked against its own source - but only a real peer can say
    /// that the two layers *together*, driven by this stream, are a connection Xray will answer.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn mkcp_carries_a_body_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_MKCP_INTEROP")
            .expect("set SHADOWCORE_MKCP_INTEROP=host:port");
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");
        // The harness runs this once per header the node wears; nothing said is a bare KCP packet.
        let header = std::env::var("SHADOWCORE_MKCP_HEADER").unwrap_or_default();

        let srv = Server {
            kind: "VLESS".into(),
            host: host.into(),
            port: port.parse().expect("port"),
            password: uuid,
            kcp: true,
            kcp_tune: crate::mkcp_conn::Tune {
                header,
                ..Default::default()
            },
            ..Server::default()
        };
        let backend = Registry::builtin().build(&srv).expect("the backend builds");

        // Twice, so the second round runs over a connection whose window has already been through a
        // round trip rather than only the first segment's opening state.
        for round in 1..=2 {
            let mut conn = backend
                .dial(&target, Duration::from_secs(10))
                .expect("dial");
            conn.write_all(format!("GET / HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
                .expect("request");
            conn.flush().expect("flush");
            let mut got = Vec::new();
            let mut buf = [0u8; 4096];
            let marker = b"SHADOWCORE_SS_OK";
            // A deadline, because this test has no poll loop to end its wait: a node that never answers
            // must fail the round rather than spin on would-blocks forever. (It did once: a broken
            // configuration left this loop running for nineteen minutes.)
            let deadline = Instant::now() + Duration::from_secs(30);
            while Instant::now() < deadline {
                match conn.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        got.extend_from_slice(&buf[..n]);
                        if got.windows(marker.len()).any(|w| w == marker) {
                            break;
                        }
                    }
                    // A non-blocking stream says so; a stream test has no poll loop, so it waits a
                    // little and asks again.
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                        std::thread::sleep(Duration::from_millis(5));
                    }
                    Err(e) => panic!("round {round}: read through the node: {e}"),
                }
            }
            assert!(
                got.windows(marker.len()).any(|w| w == marker),
                "round {round}: the body never arrived within the deadline; {} bytes came back",
                got.len()
            );
        }
    }

    /// A stream whose window is full says it cannot take more, and says when it will be worth
    /// asking again - which is what keeps the relay from spinning on a datagram socket.
    #[test]
    fn a_full_window_is_not_writable_and_carries_a_deadline() {
        let tune = Tune {
            // A window of a few segments, so it fills quickly.
            write_buffer: 3 * 1332,
            ..Tune::default()
        };
        let mut stream = {
            // No peer: the socket is connected to a port nothing listens on, which is enough to
            // drive the connection's own bookkeeping.
            let listener = UdpSocket::bind("127.0.0.1:0").expect("bind");
            let addr = listener.local_addr().expect("addr");
            MkcpStream::connect(&addr.ip().to_string(), addr.port(), 1, tune).expect("connect")
        };
        let body = vec![b'x'; 1332 * 8];
        let mut written = 0;
        while written < body.len() {
            match stream.write(&body[written..]) {
                Ok(0) => break,
                Ok(n) => written += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => panic!("write: {e}"),
            }
        }
        assert!(written > 0, "something went in");
        assert!(
            !stream.writable(),
            "the window is full, so the relay must not wait for POLLOUT on a datagram socket"
        );
        assert!(
            stream.next_timer().is_some(),
            "and there is a deadline to wait for instead"
        );
    }
}
