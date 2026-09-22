//! Stream plumbing: the `Stream` contract backends hand back, plus `Conn`,
//! the buffered client connection the inbound handshakes read from.
//!
//! `Conn` owns its read-ahead buffer, so a handshake consumes exactly the
//! bytes of its request: anything the peer sent early stays queued and is
//! replayed into the data path instead of being dropped.

use crate::poller::{self, PollFd};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::thread;

const CHUNK: usize = 4096;

/// The poll relay's per-connection scratch buffer, sized to the receive window the author's engine
/// gives each flow rather than to `pump`'s 32 KiB.
///
/// That window is `0xFFFF` (64 KiB): lwIP's `_tcp_alloc` initialises `rcv_wnd` to it and `tcp_recved`
/// caps it there (see `analysis/.ida-mcp/raw/`, and `SUPER_HANDOVER.md` §8b-17). It matters here
/// because a pass now reads until the socket would-block, so this buffer is what caps how much one
/// pass can carry: at 32 KiB a pass could hold two records, at 64 KiB up to four. The cost is one
/// buffer per connection, which is the axis this kernel is furthest ahead on (RSS 2.7-7.0 MiB
/// against 29-42 for the reference kernels).
#[cfg(unix)]
const RELAY_BUF: usize = 64 * 1024;

/// A bidirectional byte stream a backend returns. `dup` lets the copy loop
/// split it into two directions without unsafe.
pub trait Stream: Read + Write + Send {
    fn dup(&self) -> io::Result<Box<dyn Stream>>;

    /// Propagate EOF to the peer without dropping our read side (half-close).
    /// Without this the relay deadlocks: the peer keeps waiting for a FIN that
    /// only arrives once the whole pipe drains, which needs the peer to close.
    fn shutdown_write(&self) -> io::Result<()> {
        Ok(())
    }

    /// Switch between blocking and pollable operation, so a single thread can
    /// service many flows. Streams that cannot report an error and the caller
    /// falls back to blocking (the in-memory devices used by tests).
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        let _ = on;
        Ok(())
    }

    /// Whether one thread per direction may use this stream.
    ///
    /// A TLS session says no: it is a single object holding both directions, so
    /// a blocking read in one thread would hold it while the other thread waits
    /// to write - a deadlock, not a slow path. Such a stream has to be driven
    /// by `poll_pipe`, which interleaves both directions on one thread.
    fn shareable_across_threads(&self) -> bool {
        true
    }

    /// The handle `poll` can watch, when the stream has one.
    ///
    /// `poll_pipe` needs this to know when a direction has something to do. `None` means the stream
    /// cannot be driven that way, and the caller must not pretend otherwise.
    ///
    /// The type is the platform's (`poller::Socket`), not a Unix descriptor: a Windows `SOCKET` is
    /// pointer-sized, and an accessor called `fd` returning an `i32` would be a lie that a port pays
    /// for by truncating a handle. An implementation that can only work on Unix leaves this at
    /// `None` there and fills it in on the platform it knows - which is what the `#[cfg]` in each
    /// implementation is for, rather than a `#[cfg]` around this declaration.
    fn socket(&self) -> Option<crate::poller::Socket> {
        None
    }

    /// Whether the stream is holding output that the socket would not take yet.
    ///
    /// Only a session that buffers internally (TLS) says yes here; it is what
    /// makes waiting for writability meaningful instead of a busy loop.
    fn wants_write(&self) -> bool {
        false
    }

    /// Whether this stream can take more bytes right now.
    ///
    /// A socket says yes: a write that does not fit returns `WouldBlock`, and `POLLOUT` on the
    /// descriptor is exactly how it says when to try again. A stream that owns a window of its own
    /// (mKCP's, which is full until the peer acknowledges) says no while that window is full - its
    /// descriptor would be reported writable the whole time, and waiting on that would spin the
    /// loop instead of waiting for the acknowledgement that empties the window.
    fn writable(&self) -> bool {
        true
    }

    /// When this stream next needs to be driven even though nothing is ready, if it does.
    ///
    /// A retransmission timer is the case: no descriptor will report anything, and the relay's own
    /// timeout is a second - which would make every lost datagram wait up to that long. `None` is
    /// the ordinary stream, which only ever has something to do when a descriptor says so.
    fn next_timer(&self) -> Option<std::time::Duration> {
        None
    }
}

/// Wrapper so a plain TcpStream participates in the Stream trait.
pub struct TcpStreamBox(pub TcpStream);

impl Read for TcpStreamBox {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.0.read(buf)
    }
}
impl Write for TcpStreamBox {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.0.write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.0.flush()
    }
}
impl Stream for TcpStreamBox {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(TcpStreamBox(self.0.try_clone()?)))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.0.shutdown(std::net::Shutdown::Write)
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.0.set_nonblocking(on)
    }
    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        use std::os::fd::AsRawFd;
        Some(self.0.as_raw_fd())
    }
}

/// A client socket with a read-ahead queue.
///
/// `Read` drains the queue before touching the socket, and the handshakes use
/// `read_line`/`read_n` so they never over-consume. Whatever is left queued
/// when the handshake returns flows straight into the relay loop.
pub struct Conn {
    stream: TcpStream,
    buf: Vec<u8>,
    off: usize,
}

impl Conn {
    /// `prefix` seeds the queue with a byte already consumed while sniffing
    /// the protocol (mixed inbound), so the handshake still sees it.
    pub fn new(stream: TcpStream, prefix: Option<u8>) -> Self {
        let buf = match prefix {
            Some(b) => vec![b],
            None => Vec::new(),
        };
        Conn {
            stream,
            buf,
            off: 0,
        }
    }

    #[inline]
    fn avail(&self) -> usize {
        self.buf.len() - self.off
    }

    /// Drop consumed bytes once nothing ahead of the cursor is needed.
    fn compact(&mut self) {
        if self.off == 0 {
            return;
        }
        if self.off == self.buf.len() {
            self.buf.clear();
        } else {
            self.buf.drain(..self.off);
        }
        self.off = 0;
    }

    /// Pull one more chunk from the socket into the queue; returns bytes read.
    fn fill(&mut self) -> io::Result<usize> {
        self.compact();
        let mut tmp = [0u8; CHUNK];
        let n = self.stream.read(&mut tmp)?;
        self.buf.extend_from_slice(&tmp[..n]);
        Ok(n)
    }

    /// Read up to and including the next `\n`. Returns the line, or whatever
    /// remains at EOF (empty when the peer closed cleanly).
    pub fn read_line(&mut self) -> io::Result<Vec<u8>> {
        loop {
            if let Some(i) = self.buf[self.off..].iter().position(|&c| c == b'\n') {
                let end = self.off + i + 1;
                let line = self.buf[self.off..end].to_vec();
                self.off = end;
                return Ok(line);
            }
            if self.fill()? == 0 {
                let line = self.buf[self.off..].to_vec();
                self.off = self.buf.len();
                return Ok(line);
            }
        }
    }

    /// Read exactly `n` bytes without consuming more.
    pub fn read_n(&mut self, n: usize) -> io::Result<Vec<u8>> {
        while self.avail() < n {
            if self.fill()? == 0 {
                return Err(io::Error::new(io::ErrorKind::UnexpectedEof, "short read"));
            }
        }
        let out = self.buf[self.off..self.off + n].to_vec();
        self.off += n;
        Ok(out)
    }

    /// Look at the next byte without consuming it.
    pub fn peek_byte(&mut self) -> io::Result<Option<u8>> {
        if self.avail() == 0 && self.fill()? == 0 {
            return Ok(None);
        }
        Ok(Some(self.buf[self.off]))
    }

    /// Give the socket back as a `Stream`, replaying any queued bytes first.
    pub fn into_stream(self) -> Box<dyn Stream> {
        let Conn { stream, buf, off } = self;
        if off >= buf.len() {
            Box::new(TcpStreamBox(stream))
        } else {
            Box::new(Conn { stream, buf, off })
        }
    }
}

impl Read for Conn {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        if self.avail() == 0 {
            // Steady state: relay straight into the caller's buffer.
            self.compact();
            return self.stream.read(out);
        }
        let n = self.avail().min(out.len());
        out[..n].copy_from_slice(&self.buf[self.off..self.off + n]);
        self.off += n;
        Ok(n)
    }
}

impl Write for Conn {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.stream.write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.stream.flush()
    }
}

impl Stream for Conn {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Conn {
            stream: self.stream.try_clone()?,
            buf: self.buf.clone(),
            off: self.off,
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.stream.shutdown(std::net::Shutdown::Write)
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.stream.set_nonblocking(on)
    }
    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        use std::os::fd::AsRawFd;
        Some(self.stream.as_raw_fd())
    }
}

/// One direction of a relay: copy until EOF, then forward the EOF as a FIN.
fn pump(rd: &mut dyn Stream, wr: &mut dyn Stream) {
    let mut buf = [0u8; 32 * 1024];
    loop {
        match rd.read(&mut buf) {
            Ok(0) => break,
            Ok(n) => {
                if wr.write_all(&buf[..n]).is_err() {
                    return;
                }
            }
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(_) => return,
        }
    }
    let _ = wr.flush();
    let _ = wr.shutdown_write();
}

/// Copy bytes both ways until either side closes (half-close on shutdown).
pub fn pipe(a: Box<dyn Stream>, b: Box<dyn Stream>) {
    let (mut a_rd, mut b_rd) = match (a.dup(), b.dup()) {
        (Ok(x), Ok(y)) => (x, y),
        _ => return,
    };
    let mut a_wr = a;
    let mut b_wr = b;
    let t = thread::spawn(move || pump(&mut *a_rd, &mut *b_wr));
    pump(&mut *b_rd, &mut *a_wr);
    let _ = t.join();
}

/// One direction of the poll relay: bytes taken from the source that the sink
/// has not accepted yet, plus how far that direction has got.
///
/// The residue is what makes waiting-for-writability meaningful: without it the
/// loop would have to ask for `POLLOUT` unconditionally, and a socket that is
/// almost always writable would spin.
struct Half {
    pending: Vec<u8>,
    off: usize,
    /// The source ended. Nothing more arrives on this direction.
    eof: bool,
    /// The sink was already told about that end (FIN or close_notify).
    ended: bool,
    /// What this direction did, for `SHADOWCORE_RELAY_STATS`. Counters rather than a wall-clock
    /// profile: throughput on this machine moves by tens of percent between runs, but "how many
    /// syscalls per megabyte did we make" does not - and that is the question a gap against another
    /// kernel has to be answered with.
    bytes: u64,
    reads: u64,
    writes: u64,
    /// Whether it is worth trying to read this direction.
    ///
    /// Cleared when a read comes back empty (`EAGAIN`), set again by `poll` when the descriptor says
    /// readable, or by a read that moved bytes. Without this the loop tried a read on **every pass**,
    /// on the direction a download does not use: counted in `SHADOWCORE_RELAY_STATS`, a 128 MiB
    /// download did 10257 reads on the idle direction for 0 bytes - one wasted syscall per pass, about
    /// half of all syscalls the relay made.
    readable: bool,
    /// Whether it is worth trying to write this direction, which is the same idea as `readable` and
    /// was missing for longer.
    ///
    /// Cleared when the sink takes nothing - a full socket says `EAGAIN`, a session with its own
    /// queue says `Ok(0)` - and set again by `poll` reporting `POLLOUT`. Without it every pass paid a
    /// write syscall to rediscover that the socket was still full, and an upload at sixteen
    /// connections is where that shows: 230 write syscalls per MiB against six at one connection,
    /// with the sink accepting about seven KiB per writable event.
    writable: bool,
}

impl Half {
    fn new() -> Self {
        Half {
            pending: Vec::new(),
            off: 0,
            eof: false,
            ended: false,
            bytes: 0,
            reads: 0,
            writes: 0,
            readable: true,
            // Optimistic for the same reason `readable` is: the first pass has no `poll` behind it,
            // and a direction that has never been tried is not a direction known to be blocked.
            writable: true,
        }
    }

    fn leftover(&self) -> usize {
        self.pending.len() - self.off
    }
}

/// Move `src` -> `dst` as far as it will go without waiting. Returns whether
/// anything changed - bytes moved, or the end of a direction observed - because
/// that is the signal that another pass is worth making before polling.
fn step(src: &mut dyn Stream, dst: &mut dyn Stream, h: &mut Half, buf: &mut [u8]) -> bool {
    let mut moved = false;

    if h.readable && !h.eof && h.leftover() < buf.len() {
        // Fill the buffer rather than take one read per pass, and hand the sink one `write` for
        // whatever came home. The counters at 16 connections say why: 2209 reads averaging 15189 B
        // over 2213 passes - one record per pass - so every pass paid a read *and* a write syscall
        // for one record. The loop ends on the first would-block, so it never waits for data that has
        // not arrived; `readable` is cleared there, which is what keeps the next pass from trying a
        // read the poll did not report.
        let mut n = 0usize;
        while n < buf.len() {
            h.reads += 1;
            match src.read(&mut buf[n..]) {
                Ok(0) => {
                    h.eof = true;
                    break;
                }
                Ok(got) => {
                    h.bytes += got as u64;
                    n += got;
                    moved = true;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    h.readable = false;
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                // A broken source is an end of direction, not something to retry
                // forever; the sink still needs its half-close.
                Err(_) => {
                    h.eof = true;
                    break;
                }
            }
        }
        if n > 0 {
            if h.leftover() == 0 && h.writable {
                // Nothing queued, so the bytes can go straight from the scratch buffer the read landed
                // in, and only what the sink would not take is queued. The old shape copied every byte
                // into `pending` first and wrote from there - one memcpy per byte that this path does
                // not need, since a sink on the fast side takes the whole buffer. This is the shape
                // `io.Copy` has, which is what the comparison against the other kernels is about.
                let mut off = 0;
                while off < n {
                    h.writes += 1;
                    match dst.write(&buf[off..n]) {
                        Ok(0) => {
                            // The sink is full. Wait for writability rather than asking again next
                            // pass: asking again is what a write syscall per pass was spent on.
                            h.writable = false;
                            break;
                        }
                        Ok(w) => off += w,
                        Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                            h.writable = false;
                            break;
                        }
                        Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                        Err(_) => {
                            h.eof = true;
                            break;
                        }
                    }
                }
                if off < n {
                    h.pending.extend_from_slice(&buf[off..n]);
                }
            } else {
                // Bytes are already queued, and they have to reach the sink first.
                h.pending.extend_from_slice(&buf[..n]);
            }
        }
    }

    while h.leftover() > 0 && h.writable {
        h.writes += 1;
        match dst.write(&h.pending[h.off..]) {
            // Not an error: a session whose own buffer is full accepts nothing
            // rather than reporting would-block (see `TlsStream::write`).
            Ok(0) => {
                h.writable = false;
                break;
            }
            Ok(n) => {
                h.off += n;
                moved = true;
            }
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                h.writable = false;
                break;
            }
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(_) => {
                h.pending.clear();
                h.off = 0;
                h.eof = true;
                break;
            }
        }
    }
    if h.off == h.pending.len() {
        h.pending.clear();
        h.off = 0;
    }

    // Forward the end of a direction only once everything read has been written,
    // so the peer sees the same byte stream before the FIN.
    if h.eof && !h.ended && h.leftover() == 0 {
        let _ = dst.flush();
        let _ = dst.shutdown_write();
        h.ended = true;
        moved = true;
    }
    moved
}

/// Events worth waiting for on one descriptor: readable while the direction reading from it can still
/// take more, writable while the direction writing to it still holds bytes.
///
/// The readability half is the same condition `step` reads on, and it has to be: asking for `POLLIN`
/// on a direction whose queue is already full is asking to be woken for a byte that cannot be taken.
/// A descriptor reported readable every time makes the caller's `poll` return immediately, every
/// time, with nothing moved - and an upload at sixteen connections is where that showed, 26000 polls
/// to move 64 MiB. What has to wake that loop instead is the *sink* becoming writable, which is the
/// other half of this set.
#[cfg(unix)]
fn interest(src: &Half, sink: &Half, s: &dyn Stream) -> i16 {
    let mut e: i16 = 0;
    if !src.eof && src.leftover() < RELAY_BUF {
        e |= poller::POLLIN;
    }
    // `s.writable()` is the half that is not about the socket: a stream whose own window is full
    // cannot take the residue, and its descriptor would lie about that.
    if (sink.leftover() > 0 && s.writable()) || s.wants_write() {
        e |= poller::POLLOUT;
    }
    e
}

/// A pair of streams being relayed on one thread.
///
/// This state used to live inline in `poll_pipe`; it is a type of its own so the
/// same machine can be driven by something other than its own loop - a worker
/// servicing many connections at once, which is the shape that stops the thread
/// count from growing with the connection count.
#[cfg(unix)]
pub struct Relay {
    a: Box<dyn Stream>,
    b: Box<dyn Stream>,
    socket_a: poller::Socket,
    socket_b: poller::Socket,
    /// a -> b.
    fwd: Half,
    /// b -> a.
    back: Half,
    buf: [u8; RELAY_BUF],
    /// Passes through `advance` and waits in `poll`, for the report `Drop` can print.
    passes: u64,
    polls: u64,
}

#[cfg(unix)]
impl Relay {
    /// Take ownership of a pair whose two ends both expose a descriptor.
    ///
    /// Both ends go non-blocking for as long as the relay lives, and `Drop`
    /// puts them back, so a stream handed to a caller that assumes blocking
    /// behaves predictably. A stream with no descriptor is refused here rather
    /// than half-driven.
    pub fn new(a: Box<dyn Stream>, b: Box<dyn Stream>) -> io::Result<Relay> {
        let unsupported = || io::Error::from(io::ErrorKind::Unsupported);
        let socket_a = a.socket().ok_or_else(unsupported)?;
        let socket_b = b.socket().ok_or_else(unsupported)?;
        a.set_nonblocking(true)?;
        b.set_nonblocking(true)?;
        Ok(Relay {
            a,
            b,
            socket_a,
            socket_b,
            fwd: Half::new(),
            back: Half::new(),
            buf: [0u8; RELAY_BUF],
            passes: 0,
            polls: 0,
        })
    }

    /// Take the readiness `poll` just reported, so a direction that was quiet is tried again and one
    /// that was not stays quiet. Called with the same vector `poll_set` filled, in the same order.
    pub fn note_poll(&mut self, fds: &[PollFd]) {
        let mut it = fds.iter();
        if let Some(a) = it.next() {
            if a.revents & poller::POLLIN != 0 {
                self.fwd.readable = true;
            }
            // `a` is where the `back` direction writes, so its writability is that direction's.
            if a.revents & poller::POLLOUT != 0 {
                self.back.writable = true;
            }
        }
        if let Some(b) = it.next() {
            if b.revents & poller::POLLIN != 0 {
                self.back.readable = true;
            }
            if b.revents & poller::POLLOUT != 0 {
                self.fwd.writable = true;
            }
        }
    }

    /// Move whatever each direction can move without waiting, and let each end
    /// flush what it holds. Returns whether anything changed - bytes moved, or
    /// the end of a direction observed - because that is the signal that
    /// another pass is worth making before waiting.
    pub fn advance(&mut self) -> bool {
        self.passes += 1;
        let fwd = step(&mut *self.a, &mut *self.b, &mut self.fwd, &mut self.buf);
        let back = step(&mut *self.b, &mut *self.a, &mut self.back, &mut self.buf);
        // A session may hold output the socket would not take; give it another
        // chance, and wait for writability only if it still holds some. Gated on
        // that writability for the same reason `step` is: a flush that the
        // socket has no room for is a syscall spent to learn what `poll` would
        // have said - and `poll` is asked for `POLLOUT` while a session wants
        // to write, so waiting for it costs nothing.
        if self.back.writable {
            let _ = self.a.flush();
        }
        if self.fwd.writable {
            let _ = self.b.flush();
        }
        fwd | back
    }

    /// Whether this relay wants to be driven before its own timeout: a stream with a timer (mKCP's
    /// retransmissions) says how long, and the other stream in the pair may say nothing.
    pub fn next_timer(&self) -> Option<u32> {
        let a = self
            .a
            .next_timer()
            .map(|d| d.as_millis().min(u32::MAX as u128) as u32);
        let b = self
            .b
            .next_timer()
            .map(|d| d.as_millis().min(u32::MAX as u128) as u32);
        match (a, b) {
            (Some(a), Some(b)) => Some(a.min(b)),
            (one, none) => one.or(none),
        }
    }

    /// Both directions have ended and both ends were told about it.
    pub fn done(&self) -> bool {
        self.fwd.ended && self.back.ended
    }

    /// One line of state, for the diagnostics a shared loop prints when it has
    /// been idle while holding relays.
    ///
    /// A relay that is polled but silent is otherwise invisible: the worker
    /// looks exactly like an idle one. The only way to tell "no descriptor has
    /// anything" apart from "we are watching the wrong descriptor" is to print
    /// what the relay actually holds, and this is what lets that be read off a
    /// reproduction instead of argued about.
    pub fn state(&self) -> String {
        format!(
            "socket_a={} socket_b={} fwd{{eof={} ended={} left={}}} back{{eof={} ended={} left={}}} a_wants={} b_wants={}",
            self.socket_a,
            self.socket_b,
            self.fwd.eof,
            self.fwd.ended,
            self.fwd.leftover(),
            self.back.eof,
            self.back.ended,
            self.back.leftover(),
            self.a.wants_write(),
            self.b.wants_write(),
        )
    }

    /// Append the descriptors this relay waits on, returning whether anything
    /// is left to wait for: `false` means neither direction can make progress,
    /// so the caller must finish this relay instead of polling.
    ///
    /// Both descriptors are appended even when only one has interest, so a
    /// relay always occupies the same slots in the caller's set.
    pub fn poll_set(&mut self, out: &mut Vec<PollFd>) -> bool {
        let events_a = interest(&self.fwd, &self.back, &*self.a);
        let events_b = interest(&self.back, &self.fwd, &*self.b);
        if events_a == 0 && events_b == 0 {
            return false;
        }
        out.push(PollFd::new(self.socket_a, events_a));
        out.push(PollFd::new(self.socket_b, events_b));
        true
    }
}

/// Put both ends back to blocking, so a finished relay leaves nothing behind.
#[cfg(unix)]
impl Drop for Relay {
    fn drop(&mut self) {
        let _ = self.a.set_nonblocking(false);
        let _ = self.b.set_nonblocking(false);
        // Off unless asked for: the counters cost a few adds per syscall, but the print would land in
        // the logs of every connection a normal run makes.
        if std::env::var_os("SHADOWCORE_RELAY_STATS").is_some() {
            let line = |name: &str, h: &Half| {
                let kib = h.bytes / 1024;
                let avg = h.bytes.checked_div(h.reads).unwrap_or(0);
                let per_mib = if h.bytes > 0 {
                    (h.reads + h.writes) as f64 / (h.bytes as f64 / 1048576.0)
                } else {
                    0.0
                };
                format!(
                    "{name} {kib} KiB, {} reads (avg {avg} B), {} writes => {per_mib:.1} syscalls/MiB",
                    h.reads, h.writes
                )
            };
            crate::log::info(format!(
                "[relay] {} | {} | {} passes, {} polls",
                line("a->b", &self.fwd),
                line("b->a", &self.back),
                self.passes,
                self.polls
            ));
        }
    }
}

/// Relay two streams on one thread, alternating between the directions.
///
/// `pipe` is the fast shape - one blocking thread per direction - but it cannot
/// drive a stream that owns both directions under one lock, which is exactly
/// what a TLS session is. This loop interleaves instead: whatever either
/// direction can move without waiting gets moved, and then the thread waits on
/// the descriptors for whichever direction has something to do next.
///
/// Neither stream is left non-blocking on return, so a stream handed back to a
/// caller that assumes blocking behaves predictably.
#[cfg(unix)]
pub fn poll_pipe(a: Box<dyn Stream>, b: Box<dyn Stream>) -> io::Result<()> {
    let mut relay = Relay::new(a, b)?;
    // Reused across passes rather than rebuilt, so a steady-state relay stops
    // allocating once it has run its first pass.
    let mut fds: Vec<PollFd> = Vec::with_capacity(2);

    loop {
        let moved = relay.advance();
        if relay.done() {
            break;
        }
        if moved {
            continue;
        }

        fds.clear();
        if !relay.poll_set(&mut fds) {
            // Neither direction can make progress, so nothing will change.
            break;
        }
        // A timeout rather than an infinite wait, so a peer that dies without
        // closing cannot pin this thread to a dead descriptor for good - and never longer than
        // whatever the streams themselves are waiting for, which is how a retransmission timer gets
        // its own deadline instead of the second below.
        relay.polls += 1;
        let wait = relay.next_timer().map_or(1000, |ms| ms.min(1000));
        let _ = poller::poll(&mut fds, wait as i32);
        relay.note_poll(&fds);
    }

    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::TcpListener;

    /// A Conn fed by a real socket must hand back only the line the caller
    /// asked for, then replay everything that arrived in the same segment.
    #[test]
    fn read_line_keeps_readahead() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let h = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            s.write_all(b"GET / HTTP/1.1\r\nHost: x\r\n\r\nBODY")
                .unwrap();
            drop(s);
        });
        let c = TcpStream::connect(addr).unwrap();
        let mut conn = Conn::new(c, None);
        assert_eq!(conn.read_line().unwrap(), b"GET / HTTP/1.1\r\n");
        assert_eq!(conn.read_line().unwrap(), b"Host: x\r\n");
        assert_eq!(conn.read_line().unwrap(), b"\r\n");
        let mut rest = Vec::new();
        conn.read_to_end(&mut rest).unwrap();
        assert_eq!(rest, b"BODY");
        h.join().unwrap();
    }

    #[test]
    fn prefix_is_replayed() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let h = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            s.write_all(b"rest").unwrap();
        });
        let c = TcpStream::connect(addr).unwrap();
        let mut conn = Conn::new(c, Some(b'5'));
        assert_eq!(conn.peek_byte().unwrap(), Some(b'5'));
        let mut all = Vec::new();
        conn.read_to_end(&mut all).unwrap();
        assert_eq!(all, b"5rest");
        h.join().unwrap();
    }

    /// A relay must forward EOF as a FIN in both directions, otherwise the
    /// peer that finished first waits forever on a socket the relay still
    /// holds open. Regression test for the CONNECT-body hang.
    #[test]
    fn pipe_forwards_half_close() {
        use std::net::Shutdown;
        use std::time::Duration;

        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let cl_addr = cl.local_addr().unwrap();
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let ol_addr = ol.local_addr().unwrap();

        let mut client = TcpStream::connect(cl_addr).unwrap();
        let (client_side, _) = cl.accept().unwrap();
        let origin_side = TcpStream::connect(ol_addr).unwrap();
        let (mut origin, _) = ol.accept().unwrap();

        client
            .set_read_timeout(Some(Duration::from_secs(5)))
            .unwrap();
        origin
            .set_read_timeout(Some(Duration::from_secs(5)))
            .unwrap();

        let h = thread::spawn(move || {
            pipe(
                Box::new(TcpStreamBox(client_side)),
                Box::new(TcpStreamBox(origin_side)),
            )
        });

        client.write_all(b"ping").unwrap();
        client.shutdown(Shutdown::Write).unwrap();
        let mut buf = [0u8; 64];
        let mut got = Vec::new();
        loop {
            match origin.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) => panic!("origin read: {e}"),
            }
        }
        assert_eq!(got, b"ping");

        origin.write_all(b"pong").unwrap();
        origin.shutdown(Shutdown::Write).unwrap();
        let mut got2 = Vec::new();
        loop {
            match client.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got2.extend_from_slice(&buf[..n]),
                Err(e) => panic!("client read: {e}"),
            }
        }
        assert_eq!(got2, b"pong");
        drop(origin);
        let _ = h.join();
    }

    /// The poll relay must move data both ways on one thread and still forward
    /// each half-close, because that is the whole reason it exists: a stream
    /// that owns both directions cannot be split into two blocking threads.
    #[cfg(unix)]
    #[test]
    fn poll_pipe_carries_both_directions_and_half_closes() {
        use std::net::Shutdown;
        use std::time::Duration;

        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let cl_addr = cl.local_addr().unwrap();
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let ol_addr = ol.local_addr().unwrap();

        let mut client = TcpStream::connect(cl_addr).unwrap();
        let (client_side, _) = cl.accept().unwrap();
        let origin_side = TcpStream::connect(ol_addr).unwrap();
        let (mut origin, _) = ol.accept().unwrap();

        client
            .set_read_timeout(Some(Duration::from_secs(5)))
            .unwrap();
        origin
            .set_read_timeout(Some(Duration::from_secs(5)))
            .unwrap();

        let h = thread::spawn(move || {
            poll_pipe(
                Box::new(TcpStreamBox(client_side)),
                Box::new(TcpStreamBox(origin_side)),
            )
        });

        // Both directions at once, so a serialised relay would still pass this
        // first part - the half-close below is what pins the interleaving.
        client.write_all(b"request").unwrap();
        origin.write_all(b"early").unwrap();
        let mut buf = [0u8; 64];
        let n = origin.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"request");
        let n = client.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"early");

        // The client finishes first: the origin must see the FIN, and the reply
        // must still come back afterwards.
        client.shutdown(Shutdown::Write).unwrap();
        let mut got = Vec::new();
        loop {
            match origin.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) => panic!("origin read: {e}"),
            }
        }
        assert!(got.is_empty(), "nothing more was sent: {got:?}");

        origin.write_all(b"reply").unwrap();
        origin.shutdown(Shutdown::Write).unwrap();
        let mut back = Vec::new();
        loop {
            match client.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => back.extend_from_slice(&buf[..n]),
                Err(e) => panic!("client read: {e}"),
            }
        }
        assert_eq!(back, b"reply");
        drop(origin);
        h.join().unwrap().expect("poll relay");
    }

    /// A stream with no descriptor cannot be driven by the poll relay, and the
    /// relay must say so rather than returning as if it had worked.
    #[cfg(unix)]
    #[test]
    fn poll_pipe_refuses_a_stream_without_a_descriptor() {
        struct NoFd;
        impl Read for NoFd {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Ok(0)
            }
        }
        impl Write for NoFd {
            fn write(&mut self, b: &[u8]) -> io::Result<usize> {
                Ok(b.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for NoFd {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Ok(Box::new(NoFd))
            }
        }

        let e = poll_pipe(Box::new(NoFd), Box::new(NoFd)).expect_err("no descriptor");
        assert_eq!(e.kind(), io::ErrorKind::Unsupported);
    }

    /// A source that hands back one prepared chunk per read, then would-blocks: the shape a socket
    /// has when two records have already arrived and no third one has.
    struct Chunks(Vec<Vec<u8>>);

    impl Read for Chunks {
        fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
            match self.0.first() {
                Some(chunk) => {
                    let n = chunk.len();
                    buf[..n].copy_from_slice(chunk);
                    self.0.remove(0);
                    Ok(n)
                }
                None => Err(io::ErrorKind::WouldBlock.into()),
            }
        }
    }

    impl Stream for Chunks {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Chunks(self.0.clone())))
        }
    }

    /// The other half of `Stream`: this direction is read from, never written to.
    impl Write for Chunks {
        fn write(&mut self, _buf: &[u8]) -> io::Result<usize> {
            Err(io::ErrorKind::Unsupported.into())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    /// A sink that takes everything it is given, and counts the calls that took it.
    struct Counting {
        data: Vec<u8>,
        writes: usize,
    }

    impl Write for Counting {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.writes += 1;
            self.data.extend_from_slice(buf);
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    impl Stream for Counting {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Counting {
                data: Vec::new(),
                writes: 0,
            }))
        }
    }

    /// The other half of `Stream`: nothing is ever read from a sink that has no data of its own.
    impl Read for Counting {
        fn read(&mut self, _buf: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::WouldBlock.into())
        }
    }

    /// Records already in hand go to the sink in one write.
    ///
    /// The relay counters at 16 connections measured one read (15189 B on average) and one write per
    /// pass, i.e. a write syscall per record, while a sink takes whole buffers. Asking the source
    /// until it would-blocks is therefore one syscall fewer per pass - and it is *not* a wait for
    /// more data, which is what the would-block terminating the loop shows.
    #[test]
    fn records_already_in_hand_go_out_in_one_write() {
        let one = vec![b'a'; 15000];
        let two = vec![b'b'; 15000];
        let mut src = Chunks(vec![one.clone(), two.clone()]);
        let mut sink = Counting {
            data: Vec::new(),
            writes: 0,
        };
        let mut h = Half::new();
        let mut buf = [0u8; RELAY_BUF];

        assert!(step(&mut src, &mut sink, &mut h, &mut buf), "bytes moved");
        assert_eq!(sink.writes, 1, "one write for both records");
        assert_eq!(sink.data.len(), one.len() + two.len());
        assert_eq!(&sink.data[..one.len()], &one[..]);
        assert_eq!(&sink.data[one.len()..], &two[..]);
        assert_eq!(h.reads, 3, "two reads with data, then the one that blocked");
        assert!(!h.readable, "the would-block cleared the gate");
    }
}
