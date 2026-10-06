//! kcptun as a transport: the node connection is a UDP socket carrying `crate::mux_session`'s stream.
//!
//! This is the engine's other KCP road - not the one `DLWMkcpConfig` describes, which rides under a
//! V2ray session, but the one `-[DLWServer sessionClass]` picks when a node's `plugin` is `kcptun`
//! (it asks `supportsHTTP2` first, and that answers a different session entirely). The layers under it
//! are already here and already checked: the reliable layer (`crate::kcp`), the frames over it
//! (`crate::mux_session`), and the cipher and FEC it wears in the engine's own order
//! (`crate::kcp_crypt`, `crate::mkcp_fec`). What this file adds is the last step the plan was missing:
//! a caller - a `Stream` the relay can drive.
//!
//! Three things about the shape come from the engine's `-[DLWKcpSession …]` rather than from taste:
//!
//! * **The session opens its own socket.** `createSocket` calls `socket(family, SOCK_DGRAM, 0)`, sets
//!   it non-blocking, and connects it to the address the mux layer chose; there is no
//!   `initWithSocket:`.
//! * **The conversation id is random.** `setupKcp` starts with `arc4random()`, and the peer learns it
//!   from the first segment: the two ends only have to agree on it for the one session.
//! * **A stream is optimistic.** Opening one sends a smux SYN, and the engine treats the session as
//!   handshaked from `connect` rather than from an answer, so nothing here waits for one either.
//!
//! Like the mKCP transport beside it, nothing blocks: a read with nothing in it says `WouldBlock`, and
//! the clock belongs to the relay, which is why `next_timer` hands it the connection's own interval.

use std::io::{self, Read, Write};
use std::net::UdpSocket;
use std::time::{Duration, Instant};

use crate::io_util::Stream;
use crate::kcp::Tune;
use crate::mux_session::Session as Mux;

fn invalid(message: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidInput, message)
}

/// One stream over a kcptun session, as a stream the relay can drive.
pub struct KcptunStream {
    socket: UdpSocket,
    session: Mux,
    stream_id: u32,
    /// The clock every deadline in the session is measured against, in milliseconds since this stream
    /// was made. Both ends of a session have to share one monotonic base, and `Instant` cannot go back.
    started: Instant,
    /// The interval the session wants to be updated at, which is its own flush interval.
    interval: Duration,
    /// Where one datagram lands, reused.
    buf: Vec<u8>,
    /// What a read took out of the stream and the caller's buffer did not have room for.
    pending: Vec<u8>,
    /// Set by `shutdown_write`, read by the next `pump`: the FIN is sent from there, because a `&self`
    /// method cannot touch the session.
    closing: std::cell::Cell<bool>,
}

impl KcptunStream {
    /// Open one stream to a node over the kcptun road.
    pub fn connect(host: &str, port: u16, tune: Tune) -> io::Result<KcptunStream> {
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
        // Non-blocking from the socket's first use: the relay polls it, so a read that would wait is a
        // read that should have said `WouldBlock`.
        socket.set_nonblocking(true)?;

        let buffer = tune.mtu + 1;
        let interval = Duration::from_millis(tune.interval.max(1) as u64);
        let mut random = [0u8; 4];
        getrandom::fill(&mut random)
            .map_err(|e| io::Error::other(format!("no randomness for the conversation: {e}")))?;
        let conv = u32::from_le_bytes(random);

        let mut session = Mux::new(conv, tune).map_err(invalid)?;
        // The first thing a stream does is say it exists; the engine does not wait for an answer to
        // that, and neither does this.
        let stream_id = session.open().map_err(invalid)?;

        let mut stream = KcptunStream {
            socket,
            session,
            stream_id,
            started: Instant::now(),
            interval,
            buf: vec![0u8; buffer],
            pending: Vec::new(),
            closing: std::cell::Cell::new(false),
        };
        // The SYN goes out now, so a caller that writes immediately is not a caller whose first frame
        // waits a turn of the relay.
        stream.pump()?;
        Ok(stream)
    }

    /// What the peer's address is, for diagnostics.
    pub fn peer(&self) -> Option<std::net::SocketAddr> {
        self.socket.peer_addr().ok()
    }

    fn now(&self) -> u32 {
        self.started.elapsed().as_millis().min(u32::MAX as u128) as u32
    }

    /// Take everything the socket has, then put back what the session wants to send.
    ///
    /// This is the only place the session's clock is read, so every path that can move it goes through
    /// here: a read, a write, a flush, and the relay's timer.
    fn pump(&mut self) -> io::Result<()> {
        loop {
            match self.socket.recv(&mut self.buf) {
                Ok(n) => {
                    let datagram = self.buf[..n].to_vec();
                    // A datagram the session cannot read is the peer's problem, not a stream error:
                    // ending the stream over one malformed datagram would end a working connection.
                    let _ = self.session.feed(&datagram);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        if self.closing.get() {
            let _ = self.session.fin(self.stream_id);
        }
        let now = self.now();
        let _ = self.session.update(now);
        for datagram in self.session.drain_datagrams() {
            // A datagram socket that refuses a send has nowhere to put the byte, and there is no
            // useful answer but to let the retransmission timer try again.
            let _ = self.socket.send(&datagram);
        }
        Ok(())
    }

    /// Move what has arrived into `pending`, if anything has.
    fn fill(&mut self) {
        if !self.pending.is_empty() {
            return;
        }
        self.pending = self.session.read(self.stream_id);
    }
}

impl Read for KcptunStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        self.fill();
        if !self.pending.is_empty() {
            let taken = self.pending.len().min(out.len());
            out[..taken].copy_from_slice(&self.pending[..taken]);
            self.pending.drain(..taken);
            return Ok(taken);
        }
        if self.session.is_closed(self.stream_id) {
            // Everything the peer sent has been taken and it said it was done.
            return Ok(0);
        }
        self.pump()?;
        self.fill();
        if !self.pending.is_empty() {
            let taken = self.pending.len().min(out.len());
            out[..taken].copy_from_slice(&self.pending[..taken]);
            self.pending.drain(..taken);
            return Ok(taken);
        }
        if self.session.is_closed(self.stream_id) {
            return Ok(0);
        }
        Err(io::Error::new(
            io::ErrorKind::WouldBlock,
            "nothing delivered yet",
        ))
    }
}

impl Write for KcptunStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        // The mux layer takes the payload into the stream's queue, and the pump is what puts it on the
        // wire - so this runs even when the session's own window is full, because acknowledgements
        // arrive on this socket and not reading them is how the window stays full.
        self.session.payload(self.stream_id, buf).map_err(invalid)?;
        self.pump()?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        self.pump()
    }
}

impl Stream for KcptunStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        // One session is one object holding both directions and a window; there is no second descriptor
        // to drive it by, which is also why it is not shareable across threads.
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "a kcptun stream cannot be duplicated",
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
        // Both directions live in one session, so two threads (one per direction) would need it under a
        // lock and a blocking read would hold that lock while the other waited to write. `poll_pipe`
        // interleaves them on one thread instead.
        false
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        use std::os::fd::AsRawFd;
        Some(self.socket.as_raw_fd())
    }

    fn writable(&self) -> bool {
        // The mux layer queues what a write hands it; it is the session's own window, below that, that
        // decides when it goes out, and the relay is told to wait by `next_timer`.
        true
    }

    fn next_timer(&self) -> Option<Duration> {
        // The session's retransmission and flushing both hang off its clock, and its clock is this
        // stream's, so the relay is given its interval rather than its own second.
        Some(self.interval)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::kcp::Crypt;

    /// A node, in-process: a datagram socket, a session that learns the conversation from the first
    /// segment it is handed, and an answer for anything that arrives on a stream.
    ///
    /// The cipher and the FEC are off here on purpose - what this test is about is the wiring the plan
    /// was missing (a socket, a session, and one stream over it), and those two layers have their own
    /// tests and their own peer vectors.
    fn node(
        socket: UdpSocket,
        done: std::sync::Arc<std::sync::atomic::AtomicBool>,
    ) -> std::thread::JoinHandle<()> {
        use std::sync::atomic::Ordering;
        std::thread::spawn(move || {
            let tune = Tune {
                crypt: Crypt::None,
                ..Tune::default()
            };
            let mut peer: Option<Mux> = None;
            let mut watched: Vec<u32> = Vec::new();
            let mut buf = vec![0u8; tune.mtu + 1];
            let started = Instant::now();
            let mut caller: Option<std::net::SocketAddr> = None;
            // The node runs until the test says it is finished rather than for a count of its own:
            // under a full test run the machine is busy, and a loop that gave up after a fixed number
            // of turns gave up before the round trip had happened.
            while !done.load(Ordering::Relaxed) {
                std::thread::sleep(Duration::from_millis(1));
                let now = started.elapsed().as_millis() as u32;
                if let Ok((n, from)) = socket.recv_from(&mut buf) {
                    caller = Some(from);
                    let datagram = buf[..n].to_vec();
                    // The conversation is the first four bytes of a segment, which is how a peer
                    // learns an id this end never agreed on out of band.
                    let conv =
                        u32::from_le_bytes(datagram[..4].try_into().expect("a segment header"));
                    let session = peer.get_or_insert_with(|| {
                        Mux::new(conv, tune.clone()).expect("the peer's session")
                    });
                    let _ = session.feed(&datagram);
                    // The SYN is how a peer learns which streams exist - the engine reads the same
                    // frame - and `next_stream` keeps this end's numbering clear of the peer's.
                    while let Some(frame) = session.next_control() {
                        if matches!(frame.command, crate::mux::Command::Syn)
                            && !watched.contains(&frame.stream_id)
                        {
                            watched.push(frame.stream_id);
                            session.next_stream(frame.stream_id);
                        }
                    }
                    if let Some(session) = peer.as_mut() {
                        for stream in watched.clone() {
                            let payload = session.read(stream);
                            if !payload.is_empty() {
                                // Answer on the same stream, in a few pieces, so the caller's read has
                                // something to reassemble.
                                for piece in payload.chunks(8) {
                                    let _ = session.payload(stream, piece);
                                }
                            }
                        }
                    }
                }
                // The node ticks whether or not anything arrived. A retransmission has no datagram to
                // announce it, so a node that only moved when it was spoken to let one lost datagram
                // end the session - which is exactly how this test failed under a full test run and
                // passed on its own.
                if let (Some(session), Some(caller)) = (peer.as_mut(), caller) {
                    let _ = session.update(now);
                    for datagram in session.drain_datagrams() {
                        let _ = socket.send_to(&datagram, caller);
                    }
                }
            }
        })
    }

    fn read_with_deadline(stream: &mut KcptunStream, out: &mut [u8]) -> usize {
        let deadline = Instant::now() + Duration::from_secs(30);
        while Instant::now() < deadline {
            match stream.read(out) {
                Ok(n) if n > 0 => return n,
                Ok(_) => return 0,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2));
                }
                Err(e) => panic!("read through the road: {e}"),
            }
        }
        panic!("nothing arrived within the deadline");
    }

    /// A stream crosses a kcptun session over a real socket, on the road the plan said had no caller.
    #[test]
    fn a_stream_crosses_a_kcptun_session_over_loopback() {
        let socket = UdpSocket::bind("127.0.0.1:0").expect("bind");
        let addr = socket.local_addr().expect("addr");
        let done = std::sync::Arc::new(std::sync::atomic::AtomicBool::new(false));
        let node = node(socket, done.clone());

        let tune = Tune {
            crypt: Crypt::None,
            ..Tune::default()
        };
        let mut stream =
            KcptunStream::connect(&addr.ip().to_string(), addr.port(), tune).expect("connect");
        assert_eq!(stream.peer().map(|p| p.port()), Some(addr.port()));

        stream.write_all(b"the request").expect("write");
        stream.flush().expect("flush");
        let mut got = vec![0u8; 64];
        let n = read_with_deadline(&mut stream, &mut got);
        assert_eq!(
            &got[..n],
            b"the request",
            "the node answered on the same stream"
        );

        // And the stream ends the way a half-close does, with a FIN rather than a dropped socket.
        stream.shutdown_write().expect("shutdown");
        stream.flush().expect("flush");

        done.store(true, std::sync::atomic::Ordering::Relaxed);
        node.join().expect("the node finishes when it is told to");
    }
}
