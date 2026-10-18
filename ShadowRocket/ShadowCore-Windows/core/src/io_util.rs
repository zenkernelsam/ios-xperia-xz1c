//! Stream plumbing: the `Stream` contract backends hand back, plus `Conn`,
//! the buffered client connection the inbound handshakes read from.
//!
//! `Conn` owns its read-ahead buffer, so a handshake consumes exactly the
//! bytes of its request: anything the peer sent early stays queued and is
//! replayed into the data path instead of being dropped.

use crate::poller::{self, PollFd, Socket};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::thread;

#[cfg(windows)]
mod windows_recv;

const CHUNK: usize = 4096;

/// Reusable scratch owned by a shared worker or a dedicated poll loop. Relay
/// state contains no inline payload buffer; both drivers move 32 KiB chunks.
pub(crate) const RELAY_BUF: usize = 32 * 1024;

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

    /// Explicitly opt into nonblocking operation before sharing a worker.
    /// Unknown implementations refuse it so callers can retain their owners
    /// and fall back to a blocking relay when supported.
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        if on {
            Err(io::ErrorKind::Unsupported.into())
        } else {
            Ok(())
        }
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

    /// A descriptor `poll` can watch, when the stream has one.
    ///
    /// `poll_pipe` needs this to know when a direction has something to do.
    /// `None` means the stream cannot be driven that way, and the caller must
    /// not pretend otherwise.
    fn poll_socket(&self) -> Option<Socket> {
        None
    }

    /// Whether the stream is holding output that the socket would not take yet.
    ///
    /// Only a session that buffers internally (TLS) says yes here; it is what
    /// makes waiting for writability meaningful instead of a busy loop.
    fn wants_write(&self) -> bool {
        false
    }

    /// Readiness for work the caller could not complete. Most streams watch
    /// the socket directly; virtual streams can signal newly available write
    /// capacity through a readable wake descriptor instead of POLLOUT.
    /// Wrappers must preserve their transport's mapping and include any
    /// output they own when forwarding `writable`.
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        (if readable { poller::POLLIN } else { 0 })
            | if writable || self.wants_write() {
                poller::POLLOUT
            } else {
                0
            }
    }

    /// Append the descriptors needed by the requested operations and any
    /// buffered output. Virtual transports may have independent read and
    /// write notifications; wrappers must forward the whole set.
    fn poll_stream_set(
        &self,
        out: &mut Vec<PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let events = self.poll_events(readable, writable);
        if events != 0 {
            let fd = self.poll_socket().ok_or(io::ErrorKind::Unsupported)?;
            out.push(PollFd::new(fd, events));
        }
        Ok(())
    }

    /// Connection-level failure teardown: kill the socket outright, which is
    /// also how a pump wakes the sibling thread parked in a blocking read on
    /// the same socket (the duplicated half shares the socket object). The
    /// binary's `tcpSocketDidDisconnect:withError:` takes down the whole flow
    /// — unlike a clean EOF, which only forwards a FIN via `shutdown_write`.
    fn kill(&self) -> io::Result<()> {
        self.shutdown_write()
    }

    /// `SO_RCVTIMEO` for streams over a real socket — `setReadTimeout:`'s
    /// socket option. Transports without one (pipes, in-memory devices)
    /// accept the hint and ignore it.
    fn set_read_timeout(&self, _d: Option<std::time::Duration>) -> io::Result<()> {
        Ok(())
    }

    /// `isSecure` — the stream already runs a TLS session (the socket's
    /// `isSecure`/`-[DLWLwipSocket isSecure]` analog). A chain leg that
    /// would arm its own TLS (`backendTlsSettings`) must not wrap again —
    /// the pipe a `tlsWrap`/`nextTLS` backend hands down already carries
    /// it.
    fn is_tls(&self) -> bool {
        false
    }
}

/// Wrapper so a plain TcpStream participates in the Stream trait.
///
/// Windows reads wait with a cancellable, zero-byte OVERLAPPED request.
/// Ordinary recv delivers data without pinning the caller's buffer while idle.
/// Clones share one OS handle so CancelIoEx reaches every outstanding read;
/// each facade keeps its own receive event and caller-visible mode.
pub struct TcpStreamBox {
    s: std::sync::Arc<TcpSocket>,
    /// The caller-visible `set_nonblocking` intent — the socket itself
    /// stays non-blocking; Windows waits use cancellable readiness requests
    /// instead of a plain `recv` that shutdown could not wake.
    raw: std::cell::Cell<bool>,
    /// A failed `set_nonblocking` leaves a genuinely blocking socket —
    /// any op on it could park where `kill()` cannot reach, so the
    /// error is surfaced on first use instead of silently degrading.
    init_err: Option<io::ErrorKind>,
    #[cfg(windows)]
    receive_event: std::cell::OnceCell<std::os::windows::io::OwnedHandle>,
}

struct TcpSocket {
    stream: TcpStream,
    #[cfg(windows)]
    cancelled: std::sync::atomic::AtomicBool,
    #[cfg(windows)]
    timeout_ms: std::sync::atomic::AtomicU64,
}

impl TcpSocket {
    fn kill(&self) -> io::Result<()> {
        #[cfg(windows)]
        {
            self.cancelled
                .store(true, std::sync::atomic::Ordering::Release);
            windows_recv::cancel_all(&self.stream);
        }
        self.stream.shutdown(std::net::Shutdown::Both)
    }
}

/// A thread-safe whole-flow cancellation handle. Unlike a raw TCP clone's
/// shutdown, this also cancels any pending OVERLAPPED receive.
#[derive(Clone)]
pub struct TcpCancel(std::sync::Arc<TcpSocket>);

impl TcpCancel {
    pub fn kill(&self) -> io::Result<()> {
        self.0.kill()
    }
}

/// Bound for polled writes and the Unix fallback. Windows reads use their
/// completion event and do not wake periodically while idle.
const PARK_MS: i32 = 40;

impl TcpStreamBox {
    pub fn new(s: TcpStream) -> Self {
        let init_err = s.set_nonblocking(true).err().map(|e| e.kind());
        #[cfg(windows)]
        let timeout_ms = s
            .read_timeout()
            .ok()
            .flatten()
            .map_or(0, |d| d.as_millis() as u64);
        Self {
            init_err,
            s: std::sync::Arc::new(TcpSocket {
                stream: s,
                #[cfg(windows)]
                cancelled: std::sync::atomic::AtomicBool::new(false),
                #[cfg(windows)]
                timeout_ms: std::sync::atomic::AtomicU64::new(timeout_ms),
            }),
            raw: std::cell::Cell::new(false),
            #[cfg(windows)]
            receive_event: std::cell::OnceCell::new(),
        }
    }

    /// Constructor failure surfacing — every op funnels through this.
    fn check(&self) -> io::Result<()> {
        #[cfg(windows)]
        if self.s.cancelled.load(std::sync::atomic::Ordering::Acquire) {
            return Err(io::ErrorKind::ConnectionAborted.into());
        }
        match self.init_err {
            Some(kind) => Err(io::Error::new(
                kind,
                "tcpstreambox: nonblocking setup failed; socket would park",
            )),
            None => Ok(()),
        }
    }

    /// The wrapped socket, for endpoint information and raw socket options.
    pub fn socket(&self) -> &TcpStream {
        &self.s.stream
    }

    pub fn cancel_handle(&self) -> TcpCancel {
        TcpCancel(std::sync::Arc::clone(&self.s))
    }

    /// Duplicate the handle without changing the shared socket's mode or
    /// losing this caller's blocking intent.
    pub(crate) fn try_clone(&self) -> io::Result<Self> {
        self.check()?;
        Ok(Self {
            s: std::sync::Arc::clone(&self.s),
            raw: std::cell::Cell::new(self.raw.get()),
            init_err: None,
            #[cfg(windows)]
            receive_event: std::cell::OnceCell::new(),
        })
    }

    /// Receive directly into a framing buffer's spare capacity. `may_wait`
    /// is false after a framing reader has produced bytes, so it never
    /// waits for a peer that is waiting for those bytes itself.
    pub(crate) fn read_uninit(
        &self,
        buf: &mut [std::mem::MaybeUninit<u8>],
        may_wait: bool,
    ) -> io::Result<usize> {
        if buf.is_empty() {
            self.check()?;
            return Ok(0);
        }
        let socket = poller::socket(self.socket());
        self.read_with(may_wait, || poller::recv_tcp_uninit(socket, buf))
    }

    /// Wait before allocating an initial payload buffer. Peek consumes no
    /// bytes; false is EOF. The caller must own the read direction between
    /// this check and its receive, as the SS read-side lock does.
    #[cfg(windows)]
    pub(crate) fn wait_for_input(&self, may_wait: bool) -> io::Result<bool> {
        let mut byte = [0u8; 1];
        self.read_with(may_wait, || self.socket().peek(&mut byte))
            .map(|n| n != 0)
    }

    #[cfg(windows)]
    fn read_with(
        &self,
        may_wait: bool,
        mut receive: impl FnMut() -> io::Result<usize>,
    ) -> io::Result<usize> {
        self.check()?;
        // Already-available data needs only recv: no event reset, posted
        // request or completion query on this hot path.
        match receive() {
            Err(error)
                if error.kind() == io::ErrorKind::WouldBlock && may_wait && !self.raw.get() => {}
            result => return result,
        }
        let timeout_ms = self.s.timeout_ms.load(std::sync::atomic::Ordering::Acquire);
        let deadline = (timeout_ms != 0)
            .then(|| std::time::Instant::now() + std::time::Duration::from_millis(timeout_ms));
        if self.receive_event.get().is_none() {
            let event = windows_recv::event()?;
            // A facade is !Sync and has at most one borrowed receive.
            let _ = self.receive_event.set(event);
        }
        loop {
            windows_recv::wait_readable(
                self.socket(),
                self.receive_event.get().expect("receive event initialized"),
                deadline,
                &self.s.cancelled,
            )?;
            self.check()?;
            match receive() {
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => {
                    // Another reader may consume readiness first. Re-arm
                    // without treating a zero-byte notification as EOF or
                    // giving this read a fresh timeout on every wakeup.
                    if deadline.is_some_and(|end| std::time::Instant::now() >= end) {
                        return Err(io::ErrorKind::TimedOut.into());
                    }
                }
                result => return result,
            }
        }
    }

    #[cfg(unix)]
    fn read_with(
        &self,
        may_wait: bool,
        mut receive: impl FnMut() -> io::Result<usize>,
    ) -> io::Result<usize> {
        self.check()?;
        if !may_wait || self.raw.get() {
            return receive();
        }
        // SO_RCVTIMEO is stored on the socket (and shared by duplicates),
        // but an inert option for a non-blocking recv — the wait loop
        // enforces it as a deadline instead. It is fetched lazily so a
        // read that finds data pays exactly the recv syscall.
        let mut timeout = None;
        let start = std::time::Instant::now();
        loop {
            match receive() {
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    let rt = *timeout
                        .get_or_insert_with(|| self.socket().read_timeout().unwrap_or(None));
                    let wait = match rt {
                        Some(t) => {
                            let left = t.saturating_sub(start.elapsed());
                            if left.is_zero() {
                                // A real blocking recv reports the elapsed
                                // SO_RCVTIMEO as TimedOut (WSAETIMEDOUT).
                                return Err(io::ErrorKind::TimedOut.into());
                            }
                            PARK_MS.min(left.as_millis().max(1).min(i32::MAX as u128) as i32)
                        }
                        None => PARK_MS,
                    };
                    poller::poll_one(poller::socket(self.socket()), poller::POLLIN, wait)?;
                }
                r => return r,
            }
        }
    }
}

impl From<TcpStream> for TcpStreamBox {
    fn from(stream: TcpStream) -> Self {
        Self::new(stream)
    }
}

impl Read for TcpStreamBox {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        // SAFETY: MaybeUninit<u8> has the same layout as u8. Forgetting the
        // initialization is safe; the receive initializes exactly its returned
        // prefix, and never outlives this exclusive borrow (including cancel).
        let spare = unsafe { std::slice::from_raw_parts_mut(buf.as_mut_ptr().cast(), buf.len()) };
        self.read_uninit(spare, true)
    }
}

impl Write for TcpStreamBox {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        (&*self).write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.socket().flush()
    }
}

/// Record-layer shutdown runs through `&self` while holding its write-side
/// lock. It needs the same cancellable wait as an ordinary blocking write.
impl Write for &TcpStreamBox {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.check()?;
        loop {
            match self.socket().write(buf) {
                Err(e) if e.kind() == io::ErrorKind::WouldBlock && !self.raw.get() => {
                    poller::poll_one(poller::socket(self.socket()), poller::POLLOUT, PARK_MS)?;
                }
                r => return r,
            }
        }
    }
    fn flush(&mut self) -> io::Result<()> {
        self.socket().flush()
    }
}
impl Stream for TcpStreamBox {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(self.try_clone()?))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.check()?;
        self.socket().shutdown(std::net::Shutdown::Write)
    }
    fn kill(&self) -> io::Result<()> {
        self.s.kill()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.raw.set(on);
        Ok(())
    }
    fn poll_socket(&self) -> Option<Socket> {
        Some(poller::socket(self.socket()))
    }
    fn set_read_timeout(&self, d: Option<std::time::Duration>) -> io::Result<()> {
        self.socket().set_read_timeout(d)?;
        #[cfg(windows)]
        self.s.timeout_ms.store(
            self.socket()
                .read_timeout()?
                .map_or(0, |d| d.as_millis() as u64),
            std::sync::atomic::Ordering::Release,
        );
        Ok(())
    }
}

/// A client socket with a read-ahead queue.
///
/// `Read` drains the queue before touching the socket, and the handshakes use
/// `read_line`/`read_n` so they never over-consume. Whatever is left queued
/// when the handshake returns flows straight into the relay loop.
pub struct Conn {
    stream: TcpStreamBox,
    buf: Vec<u8>,
    off: usize,
}

impl Conn {
    /// `prefix` seeds the queue with a byte already consumed while sniffing
    /// the protocol (mixed inbound), so the handshake still sees it.
    pub fn new(stream: impl Into<TcpStreamBox>, prefix: Option<u8>) -> Self {
        let buf = match prefix {
            Some(b) => vec![b],
            None => Vec::new(),
        };
        Conn {
            stream: stream.into(),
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
        self.read_line_bounded(usize::MAX)
    }

    /// `read_line` with a cap: a peer that never sends `\n` would otherwise
    /// grow the read queue without bound during the handshake.
    pub fn read_line_bounded(&mut self, max: usize) -> io::Result<Vec<u8>> {
        loop {
            if let Some(i) = self.buf[self.off..].iter().position(|&c| c == b'\n') {
                let end = self.off + i + 1;
                if i + 1 > max {
                    return Err(io::Error::new(io::ErrorKind::InvalidData, "line too long"));
                }
                let line = self.buf[self.off..end].to_vec();
                self.off = end;
                return Ok(line);
            }
            if self.avail() >= max {
                return Err(io::Error::new(io::ErrorKind::InvalidData, "line too long"));
            }
            if self.fill()? == 0 {
                let line = self.buf[self.off..].to_vec();
                self.off = self.buf.len();
                return Ok(line);
            }
        }
    }

    /// Drain whatever the read queue already holds (no socket read) —
    /// the buffered tail of a line that overflowed `read_line_bounded`'s
    /// cap.
    pub fn take_buffered(&mut self) -> Vec<u8> {
        let out = self.buf[self.off..].to_vec();
        self.off = self.buf.len();
        out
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

    /// Look at up to `n` bytes without consuming; short at EOF.
    pub fn peek_up_to(&mut self, n: usize) -> io::Result<&[u8]> {
        while self.avail() < n {
            if self.fill()? == 0 {
                break;
            }
        }
        let end = self.buf.len().min(self.off + n);
        Ok(&self.buf[self.off..end])
    }

    /// Write raw bytes straight to the socket, past the read queue —
    /// the share listener's TLS-hello poke answers without consuming.
    pub fn write_raw(&mut self, bytes: &[u8]) -> io::Result<()> {
        self.stream.write_all(bytes)
    }

    /// Forget every queued byte — the sniffed chunk has been answered.
    pub fn drop_queued(&mut self) {
        self.buf.clear();
        self.off = 0;
    }

    /// Lift any read/write bound set for the handshake phase, so the relay
    /// phase decides for itself how long an idle flow may sit.
    pub fn clear_timeouts(&self) -> io::Result<()> {
        self.stream.set_read_timeout(None)?;
        self.stream.socket().set_write_timeout(None)
    }

    /// The local endpoint the client connected to - the SOCKS5 reply carries
    /// it as BND.ADDR, matching `GCDAsyncSocket localAddress` in the original.
    pub fn local_addr(&self) -> io::Result<std::net::SocketAddr> {
        self.stream.socket().local_addr()
    }

    /// Give the socket back as a `Stream`, replaying any queued bytes first.
    pub fn into_stream(self) -> Box<dyn Stream> {
        let Conn { stream, buf, off } = self;
        if off >= buf.len() {
            Box::new(stream)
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
        self.stream.shutdown_write()
    }
    fn kill(&self) -> io::Result<()> {
        self.stream.kill()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.stream.set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.stream.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.stream.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<Socket> {
        self.stream.poll_socket()
    }
}

/// One direction of a relay: copy until EOF, then forward the EOF as a FIN.
fn pump(rd: &mut dyn Stream, wr: &mut dyn Stream) {
    let trace = std::env::var_os("SC_PUMP_TRACE").is_some();
    let mut trace_reads = 0u64;
    let mut trace_bytes = 0u64;
    // Successful read sizes: <1 KiB, <4 KiB, <16 KiB, <32 KiB, full.
    let mut trace_sizes = [0u64; 5];
    let mut trace_tiny_bytes = 0u64;
    let mut trace_read_us = 0u128;
    let mut trace_write_us = 0u128;
    macro_rules! trace_totals {
        () => {
            if trace {
                eprintln!(
                    "[pump-stats] {{\"calls\":{trace_reads},\"bytes\":{trace_bytes},\"sizes\":{trace_sizes:?},\"tiny_bytes\":{trace_tiny_bytes},\"read_us\":{trace_read_us},\"write_us\":{trace_write_us}}}"
                );
            }
        };
    }
    if trace {
        eprintln!("[pump] start");
    }
    macro_rules! done {
        ($why:expr) => {{
            if trace {
                eprintln!("[pump] exit: {}", $why);
            }
            trace_totals!();
            return;
        }};
    }
    let mut buf = [0u8; 32 * 1024];
    loop {
        let t = trace.then(std::time::Instant::now);
        match rd.read(&mut buf) {
            Ok(0) => break,
            Ok(n) => {
                if let Some(t) = t {
                    let elapsed = t.elapsed();
                    trace_reads += 1;
                    trace_bytes += n as u64;
                    let bucket = match n {
                        0..=1023 => 0,
                        1024..=4095 => 1,
                        4096..=16383 => 2,
                        16384..=32767 => 3,
                        _ => 4,
                    };
                    trace_sizes[bucket] += 1;
                    if bucket == 0 {
                        trace_tiny_bytes += n as u64;
                    }
                    trace_read_us += elapsed.as_micros();
                    if elapsed > std::time::Duration::from_millis(200) {
                        eprintln!("[pump] read-stall {:?} after {}b", elapsed, n);
                    }
                }
                let w = trace.then(std::time::Instant::now);
                if wr.write_all(&buf[..n]).is_err() {
                    let _ = wr.kill();
                    let _ = rd.kill();
                    done!("write error");
                }
                if let Some(w) = w {
                    let elapsed = w.elapsed();
                    trace_write_us += elapsed.as_micros();
                    if elapsed > std::time::Duration::from_millis(200) {
                        eprintln!("[pump] write-stall {:?} on {}b", elapsed, n);
                    }
                }
            }
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(ref e) => {
                // A reset is a flow-level death, not a half-close: kill both
                // sockets so the sibling pump parked in `rd.read` on the peer
                // socket wakes instead of waiting out the stream forever.
                let _ = wr.kill();
                let _ = rd.kill();
                done!(&format!("read {:?}", e.kind()));
            }
        }
    }
    if trace {
        eprintln!("[pump] eof");
    }
    let _ = wr.flush();
    let _ = wr.shutdown_write();
    if trace {
        eprintln!("[pump] fin sent");
    }
    trace_totals!();
}

/// Copy bytes both ways until either side closes (half-close on shutdown).
///
/// Both streams must `dup` a read half; one that cannot is handed back so the
/// caller can fall through to the polled pump instead of relaying nothing.
pub fn pipe(
    a: Box<dyn Stream>,
    b: Box<dyn Stream>,
) -> Result<(), (Box<dyn Stream>, Box<dyn Stream>)> {
    let (mut a_rd, mut b_rd) = match (a.dup(), b.dup()) {
        (Ok(x), Ok(y)) => (x, y),
        _ => return Err((a, b)),
    };
    let mut a_wr = a;
    let mut b_wr = b;
    let t = thread::spawn(move || pump(&mut *a_rd, &mut *b_wr));
    pump(&mut *b_rd, &mut *a_wr);
    let _ = t.join();
    Ok(())
}

/// One direction of the poll relay: bytes taken from the source that the sink
/// has not accepted yet, plus how far that direction has got.
///
/// The residue is what makes waiting-for-writability meaningful: without it the
/// loop would have to ask for `POLLOUT` unconditionally, and a socket that is
/// almost always writable would spin.
#[derive(Debug)]
struct RelayFailure {
    error: io::Error,
    remote: bool,
    operation: &'static str,
}

/// A no-error peer stop closes only our send direction. A relay must still
/// read the peer's response/FIN, and must preserve any later read failure.
#[derive(Debug)]
struct PeerClosedWrite(String);
impl std::fmt::Display for PeerClosedWrite {
    fn fmt(&self, out: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        out.write_str(&self.0)
    }
}
impl std::error::Error for PeerClosedWrite {}
pub(crate) fn peer_closed_write(reason: String) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, PeerClosedWrite(reason))
}
fn is_peer_closed_write(error: &io::Error) -> bool {
    error.get_ref().is_some_and(|e| e.is::<PeerClosedWrite>())
}

impl std::fmt::Display for RelayFailure {
    fn fmt(&self, out: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        self.error.fmt(out)
    }
}
impl std::error::Error for RelayFailure {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        Some(&self.error)
    }
}
fn relay_failure(error: io::Error, remote: bool, operation: &'static str) -> io::Error {
    io::Error::new(
        error.kind(),
        RelayFailure {
            error,
            remote,
            operation,
        },
    )
}
pub(crate) fn relay_error_location(error: &io::Error) -> (&'static str, &'static str) {
    error
        .get_ref()
        .and_then(|e| e.downcast_ref::<RelayFailure>())
        .map(|e| (if e.remote { "remote" } else { "local" }, e.operation))
        .unwrap_or(("driver", "setup/control"))
}
pub(crate) fn relay_error_is_remote(error: &io::Error) -> bool {
    error
        .get_ref()
        .and_then(|e| e.downcast_ref::<RelayFailure>())
        .is_some_and(|e| e.remote)
}

struct Half {
    pending: Vec<u8>,
    off: usize,
    /// The source ended. Nothing more arrives on this direction.
    eof: bool,
    /// The sink was already told about that end (FIN or close_notify).
    ended: bool,
    error: Option<(io::Error, &'static str)>,
}

impl Half {
    fn new() -> Self {
        Half {
            pending: Vec::new(),
            off: 0,
            eof: false,
            ended: false,
            error: None,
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
    let mut fresh = 0;

    if !h.eof && h.leftover() < buf.len() {
        match src.read(buf) {
            Ok(0) => h.eof = true,
            Ok(n) => {
                if h.leftover() == 0 {
                    // `processLocalData:` submits the current block directly
                    // when no older data is queued. Borrow the relay scratch
                    // for this pass; only a refused suffix needs ownership.
                    h.pending.clear();
                    h.off = 0;
                    fresh = n;
                } else {
                    h.pending.extend_from_slice(&buf[..n]);
                }
                moved = true;
            }
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => {}
            Err(error) => {
                h.error = Some((error, "read"));
                return true;
            }
        }
    }

    let data = if fresh > 0 {
        &buf[..fresh]
    } else {
        &h.pending[..]
    };
    let mut off = if fresh > 0 { 0 } else { h.off };
    let mut failed = None;
    while off < data.len() {
        match dst.write(&data[off..]) {
            // Legacy wrappers can report zero acceptance under backpressure.
            // Retain those bytes just as for WouldBlock.
            Ok(0) => break,
            Ok(n) => {
                off += n;
                moved = true;
            }
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(error) => {
                failed = Some(error);
                break;
            }
        }
    }
    if let Some(error) = failed {
        h.error = Some((error, "write"));
        return true;
    } else if fresh > 0 {
        h.pending.extend_from_slice(&buf[off..fresh]);
        h.off = 0;
    } else {
        h.off = off;
    }
    if h.off == h.pending.len() {
        h.pending.clear();
        h.off = 0;
    } else if h.off >= 4096 && h.off * 2 >= h.pending.len() {
        // Under sustained partial writes the consumed prefix would otherwise
        // sit in front of the live tail forever, so the Vec grows without
        // bound even though the logical backlog stays capped. Reclaim it once
        // it is both meaningful in size and at least half the buffer.
        h.pending.drain(..h.off);
        h.off = 0;
    }

    // Forward the end of a direction only once everything read has been
    // written, so the peer sees the same byte stream before the FIN. A sink
    // whose own queue still holds bytes (a pending SS eof record, a TLS
    // close_notify) reports WouldBlock and the step is retried after the
    // queue drains - marking the direction ended early would cut it off.
    if h.eof && !h.ended && h.leftover() == 0 {
        if let Err(error) = dst.flush() {
            if !matches!(
                error.kind(),
                io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
            ) {
                h.error = Some((error, "flush"));
                return true;
            }
        }
        match dst.shutdown_write() {
            Ok(()) => {
                h.ended = true;
                moved = true;
            }
            Err(ref e)
                if e.kind() == io::ErrorKind::WouldBlock
                    || e.kind() == io::ErrorKind::Interrupted => {}
            Err(ref e) if is_peer_closed_write(e) => {
                h.ended = true;
                moved = true;
            }
            Err(error) => {
                h.error = Some((error, "shutdown"));
                return true;
            }
        }
    }
    moved
}

/// Events worth waiting for on one descriptor: readable until the direction
/// reading from it has ended, writable while the direction writing to it still
/// holds bytes.
fn interest(src: &Half, sink: &Half, s: &dyn Stream, out: &mut Vec<PollFd>) -> io::Result<()> {
    s.poll_stream_set(
        out,
        !src.eof && src.leftover() < RELAY_BUF,
        sink.leftover() > 0 || (sink.eof && !sink.ended),
    )
}

/// A pair of streams being relayed on one thread.
///
/// This state used to live inline in `poll_pipe`; it is a type of its own so the
/// same machine can be driven by something other than its own loop - a worker
/// servicing many connections at once, which is the shape that stops the thread
/// count from growing with the connection count.
pub struct Relay {
    a: Box<dyn Stream>,
    b: Box<dyn Stream>,
    fd_a: Socket,
    fd_b: Socket,
    /// a -> b.
    fwd: Half,
    /// b -> a.
    back: Half,
    error: Option<io::Error>,
}

impl Relay {
    /// Take ownership of a pair whose two ends both expose a descriptor.
    ///
    /// Both ends go non-blocking for as long as the relay lives, and `Drop`
    /// puts them back, so a stream handed to a caller that assumes blocking
    /// behaves predictably. A stream with no descriptor is refused here rather
    /// than half-driven.
    pub fn new(a: Box<dyn Stream>, b: Box<dyn Stream>) -> io::Result<Relay> {
        Self::prepare(a, b).map_err(|(_, _, error)| error)
    }

    /// Failed setup returns both owners so the caller can use the blocking
    /// relay when that is supported. Descriptor availability alone does not
    /// promise that read/write operations are nonblocking.
    pub(crate) fn prepare(
        a: Box<dyn Stream>,
        b: Box<dyn Stream>,
    ) -> Result<Relay, (Box<dyn Stream>, Box<dyn Stream>, io::Error)> {
        let (Some(fd_a), Some(fd_b)) = (a.poll_socket(), b.poll_socket()) else {
            return Err((a, b, io::ErrorKind::Unsupported.into()));
        };
        if let Err(error) = a.set_nonblocking(true) {
            let _ = a.set_nonblocking(false);
            return Err((a, b, error));
        }
        if let Err(e) = b.set_nonblocking(true) {
            let _ = a.set_nonblocking(false);
            let _ = b.set_nonblocking(false);
            return Err((a, b, e));
        }
        Ok(Relay {
            a,
            b,
            fd_a,
            fd_b,
            fwd: Half::new(),
            back: Half::new(),
            error: None,
        })
    }

    /// Move whatever each direction can move without waiting, and let each end
    /// flush what it holds. Returns whether anything changed - bytes moved, or
    /// the end of a direction observed - because that is the signal that
    /// another pass is worth making before waiting.
    #[cfg(test)]
    pub fn advance(&mut self) -> bool {
        self.advance_with(&mut [0; RELAY_BUF])
    }

    pub(crate) fn advance_with(&mut self, scratch: &mut [u8; RELAY_BUF]) -> bool {
        if self.error.is_some() {
            return false;
        }
        let fwd = step(&mut *self.a, &mut *self.b, &mut self.fwd, scratch);
        if let Some((error, operation)) = self.fwd.error.take() {
            self.abort(relay_failure(error, operation != "read", operation));
            return true;
        }
        let back = step(&mut *self.b, &mut *self.a, &mut self.back, scratch);
        if let Some((error, operation)) = self.back.error.take() {
            self.abort(relay_failure(error, operation == "read", operation));
            return true;
        }
        // A session may hold output the socket would not take; give it another
        // chance, and wait for writability only if it still holds some.
        for (remote, result) in [(false, self.a.flush()), (true, self.b.flush())] {
            if let Err(error) = result {
                if !matches!(
                    error.kind(),
                    io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                ) {
                    self.abort(relay_failure(error, remote, "flush"));
                    return true;
                }
            }
        }
        fwd | back
    }

    pub(crate) fn abort(&mut self, error: io::Error) {
        if self.error.is_none() {
            self.error = Some(error);
            let _ = self.a.kill();
            let _ = self.b.kill();
            self.fwd.pending = Vec::new();
            self.fwd.off = 0;
            self.back.pending = Vec::new();
            self.back.off = 0;
        }
    }

    pub(crate) fn into_result(mut self) -> io::Result<()> {
        if !self.done() {
            self.abort(io::Error::new(
                io::ErrorKind::UnexpectedEof,
                "relay stopped before completion",
            ));
        }
        self.error.take().map_or(Ok(()), Err)
    }

    /// Both directions have ended and both ends were told about it.
    pub fn done(&self) -> bool {
        self.error.is_some()
            || (self.fwd.ended && self.back.ended && !self.a.wants_write() && !self.b.wants_write())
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
            "fd_a={} fd_b={} fwd{{eof={} ended={} left={}}} back{{eof={} ended={} left={}}} a_wants={} b_wants={}",
            self.fd_a,
            self.fd_b,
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
    /// The number of descriptors can change as a virtual stream starts or
    /// finishes waiting for write capacity.
    pub fn poll_set(&mut self, out: &mut Vec<PollFd>) -> io::Result<bool> {
        let start = out.len();
        interest(&self.fwd, &self.back, &*self.a, out)
            .map_err(|e| relay_failure(e, false, "poll"))?;
        interest(&self.back, &self.fwd, &*self.b, out)
            .map_err(|e| relay_failure(e, true, "poll"))?;
        Ok(out.len() != start)
    }
}

/// Put both ends back to blocking, so a finished relay leaves nothing behind.
impl Drop for Relay {
    fn drop(&mut self) {
        let _ = self.a.set_nonblocking(false);
        let _ = self.b.set_nonblocking(false);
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
pub fn poll_pipe(a: Box<dyn Stream>, b: Box<dyn Stream>) -> io::Result<()> {
    let mut relay = Relay::new(a, b)?;
    // Reused across passes rather than rebuilt, so a steady-state relay stops
    // allocating once it has run its first pass.
    let mut fds: Vec<PollFd> = Vec::with_capacity(2);
    let mut scratch = [0; RELAY_BUF];

    loop {
        let moved = relay.advance_with(&mut scratch);
        if relay.done() {
            break;
        }
        if moved {
            continue;
        }

        fds.clear();
        if !relay.poll_set(&mut fds)? {
            // Neither direction can make progress, so nothing will change.
            break;
        }
        poller::poll(&mut fds, 1000)?;
        if fds.iter().any(|p| p.revents & poller::POLLNVAL != 0) {
            return Err(io::ErrorKind::InvalidInput.into());
        }
    }

    relay.into_result()
}

/// Controlled buffered carrier for ownership/flush regressions. No network
/// timing decides when writes or physical delivery are permitted.
#[cfg(test)]
pub(crate) mod buffered_probe {
    use super::*;
    use std::collections::VecDeque;
    use std::sync::{Arc, Mutex};

    pub(crate) struct State {
        pub allowance: usize,
        pub flush_allowed: bool,
        pub staged: Vec<u8>,
        pub delivered: Vec<u8>,
        pub incoming: VecDeque<u8>,
        pub writes: Vec<(usize, usize)>,
        pub reads: usize,
        pub flushes: usize,
    }

    impl State {
        pub fn wire(&self) -> Vec<u8> {
            [self.delivered.as_slice(), self.staged.as_slice()].concat()
        }
    }

    struct Carrier(Arc<Mutex<State>>);

    pub(crate) fn carrier() -> (Box<dyn Stream>, Arc<Mutex<State>>) {
        let state = Arc::new(Mutex::new(State {
            allowance: usize::MAX,
            flush_allowed: true,
            staged: Vec::new(),
            delivered: Vec::new(),
            incoming: VecDeque::new(),
            writes: Vec::new(),
            reads: 0,
            flushes: 0,
        }));
        (Box::new(Carrier(Arc::clone(&state))), state)
    }

    impl Read for Carrier {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            if out.is_empty() {
                return Ok(0);
            }
            let mut state = self.0.lock().unwrap();
            state.reads += 1;
            if state.incoming.is_empty() {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            let n = out.len().min(state.incoming.len());
            for byte in &mut out[..n] {
                *byte = state.incoming.pop_front().unwrap();
            }
            Ok(n)
        }
    }

    impl Write for Carrier {
        fn write(&mut self, data: &[u8]) -> io::Result<usize> {
            if data.is_empty() {
                return Ok(0);
            }
            let mut state = self.0.lock().unwrap();
            if state.allowance == 0 {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            let n = data.len().min(state.allowance);
            state.allowance -= n;
            state.writes.push((data.as_ptr() as usize, n));
            state.staged.extend_from_slice(&data[..n]);
            Ok(n)
        }
        fn flush(&mut self) -> io::Result<()> {
            let mut state = self.0.lock().unwrap();
            state.flushes += 1;
            if !state.flush_allowed {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            let staged = std::mem::take(&mut state.staged);
            state.delivered.extend_from_slice(&staged);
            Ok(())
        }
    }

    impl Stream for Carrier {
        fn set_nonblocking(&self, _: bool) -> io::Result<()> {
            Ok(())
        }
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Carrier(Arc::clone(&self.0))))
        }
        fn wants_write(&self) -> bool {
            !self.0.lock().unwrap().staged.is_empty()
        }
        fn poll_events(&self, readable: bool, writable: bool) -> i16 {
            if readable || writable || self.wants_write() {
                poller::POLLIN
            } else {
                0
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::TcpListener;

    #[test]
    fn relay_completion_reports_fatal_io_and_cancels_both_sides() {
        use std::sync::{
            atomic::{AtomicUsize, Ordering},
            Arc,
        };
        struct End {
            fail_read: bool,
            fail_flush: bool,
            killed: Arc<AtomicUsize>,
        }
        impl Read for End {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                if self.fail_read {
                    Err(io::ErrorKind::ConnectionReset.into())
                } else {
                    Ok(0)
                }
            }
        }
        impl Write for End {
            fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
                Ok(bytes.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                if self.fail_flush {
                    Err(io::ErrorKind::BrokenPipe.into())
                } else {
                    Ok(())
                }
            }
        }
        impl Stream for End {
            fn set_nonblocking(&self, _: bool) -> io::Result<()> {
                Ok(())
            }
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn poll_socket(&self) -> Option<Socket> {
                Some(1 as Socket)
            }
            fn kill(&self) -> io::Result<()> {
                self.killed.fetch_add(1, Ordering::Relaxed);
                Ok(())
            }
        }
        for (flush, remote) in [(false, false), (true, false), (false, true), (true, true)] {
            let killed = Arc::new(AtomicUsize::new(0));
            let a = End {
                fail_read: !flush && !remote,
                fail_flush: flush && !remote,
                killed: killed.clone(),
            };
            let b = End {
                fail_read: !flush && remote,
                fail_flush: flush && remote,
                killed: killed.clone(),
            };
            let error = poll_pipe(Box::new(a), Box::new(b)).unwrap_err();
            assert_eq!(relay_error_is_remote(&error), remote);
            assert_eq!(
                error.kind(),
                if flush {
                    io::ErrorKind::BrokenPipe
                } else {
                    io::ErrorKind::ConnectionReset
                }
            );
            assert_eq!(killed.load(Ordering::Relaxed), 2);
        }
    }

    #[test]
    fn relay_completion_state_does_not_embed_per_flow_scratch() {
        assert!(
            std::mem::size_of::<Relay>() < 512,
            "relay embeds {} bytes",
            std::mem::size_of::<Relay>()
        );
    }

    #[test]
    fn relay_completion_peer_stop_keeps_read_side_and_its_errors() {
        use std::sync::{Arc, Mutex};
        struct Endpoint {
            response: std::io::Cursor<Vec<u8>>,
            stop: bool,
            reset: bool,
            received: Arc<Mutex<Vec<u8>>>,
        }
        impl Read for Endpoint {
            fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
                if self.reset {
                    return Err(io::ErrorKind::ConnectionReset.into());
                }
                self.response.read(out)
            }
        }
        impl Write for Endpoint {
            fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
                self.received.lock().unwrap().extend_from_slice(bytes);
                Ok(bytes.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Endpoint {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn set_nonblocking(&self, _: bool) -> io::Result<()> {
                Ok(())
            }
            fn poll_socket(&self) -> Option<Socket> {
                Some(1 as Socket)
            }
            fn shutdown_write(&self) -> io::Result<()> {
                if self.stop {
                    Err(peer_closed_write("peer finished reading".into()))
                } else {
                    Ok(())
                }
            }
        }
        for reset in [false, true] {
            let received = Arc::new(Mutex::new(Vec::new()));
            let client = Endpoint {
                response: std::io::Cursor::new(Vec::new()),
                stop: false,
                reset: false,
                received: received.clone(),
            };
            let server = Endpoint {
                response: std::io::Cursor::new(b"complete response".to_vec()),
                stop: true,
                reset,
                received: Arc::new(Mutex::new(Vec::new())),
            };
            let result = poll_pipe(Box::new(client), Box::new(server));
            if reset {
                let error = result.unwrap_err();
                assert_eq!(error.kind(), io::ErrorKind::ConnectionReset);
                assert!(relay_error_is_remote(&error));
            } else {
                result.unwrap();
                assert_eq!(*received.lock().unwrap(), b"complete response");
            }
        }
    }

    #[test]
    fn relay_completion_nonblocking_refusal_keeps_both_stream_owners() {
        use std::sync::{
            atomic::{AtomicBool, Ordering},
            Arc,
        };
        struct Mode {
            data: std::io::Cursor<Vec<u8>>,
            accepts: bool,
            mode: Arc<AtomicBool>,
        }
        impl Read for Mode {
            fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
                self.data.read(out)
            }
        }
        impl Write for Mode {
            fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
                Ok(bytes.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Mode {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn poll_socket(&self) -> Option<Socket> {
                Some(1 as Socket)
            }
            fn set_nonblocking(&self, on: bool) -> io::Result<()> {
                if on && !self.accepts {
                    return Err(io::ErrorKind::Unsupported.into());
                }
                self.mode.store(on, Ordering::Release);
                Ok(())
            }
        }
        let mode = Arc::new(AtomicBool::new(false));
        let a = Mode {
            data: std::io::Cursor::new(b"left".to_vec()),
            accepts: true,
            mode: mode.clone(),
        };
        let b = Mode {
            data: std::io::Cursor::new(b"right".to_vec()),
            accepts: false,
            mode: Arc::new(AtomicBool::new(false)),
        };
        let (mut a, mut b, error) = match Relay::prepare(Box::new(a), Box::new(b)) {
            Ok(_) => panic!("unsupported nonblocking stream was admitted"),
            Err(owners) => owners,
        };
        assert_eq!(error.kind(), io::ErrorKind::Unsupported);
        assert!(!mode.load(Ordering::Acquire));
        let mut left = Vec::new();
        let mut right = Vec::new();
        a.read_to_end(&mut left).unwrap();
        b.read_to_end(&mut right).unwrap();
        assert_eq!(left, b"left");
        assert_eq!(right, b"right");
    }

    #[test]
    fn write_readiness_uses_virtual_stream_events() {
        use std::sync::{
            atomic::{AtomicBool, Ordering},
            Arc, Mutex,
        };
        struct Gated {
            wake: std::net::UdpSocket,
            ready: Arc<AtomicBool>,
            accepted: Arc<Mutex<Vec<u8>>>,
        }
        impl Read for Gated {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                while self.wake.recv(&mut [0u8; 8]).is_ok() {}
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for Gated {
            fn write(&mut self, data: &[u8]) -> io::Result<usize> {
                if !self.ready.load(Ordering::Acquire) {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                self.accepted.lock().unwrap().extend_from_slice(data);
                Ok(data.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Gated {
            fn set_nonblocking(&self, _: bool) -> io::Result<()> {
                Ok(())
            }
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn poll_socket(&self) -> Option<Socket> {
                Some(poller::socket(&self.wake))
            }
            fn poll_events(&self, readable: bool, writable: bool) -> i16 {
                if readable || writable {
                    poller::POLLIN
                } else {
                    0
                }
            }
        }
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut client = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (socket, _) = listener.accept().unwrap();
        let source = TcpStreamBox::new(socket);
        client.write_all(b"held").unwrap();
        client.shutdown(std::net::Shutdown::Write).unwrap();
        poller::poll_one(source.poll_socket().unwrap(), poller::POLLIN, 1000).unwrap();
        let (wake, signal) = crate::mux_cool::wake_pair().unwrap();
        let ready = Arc::new(AtomicBool::new(false));
        let accepted = Arc::new(Mutex::new(Vec::new()));
        let sink = Gated {
            wake,
            ready: Arc::clone(&ready),
            accepted: Arc::clone(&accepted),
        };
        let mut relay = Relay::new(Box::new(source), Box::new(sink)).unwrap();
        relay.advance();
        assert_eq!(relay.fwd.leftover(), 4);
        let mut fds = Vec::new();
        assert!(relay.poll_set(&mut fds).unwrap());
        assert_eq!(
            fds[1].events,
            poller::POLLIN,
            "wait for capacity, not an always-writable UDP socket"
        );
        poller::poll(&mut fds[1..], 20).unwrap();
        assert_eq!(
            fds[1].revents, 0,
            "a blocked virtual writer must be able to sleep"
        );
        ready.store(true, Ordering::Release);
        signal.send(&[1]).unwrap();
        poller::poll(&mut fds[1..], 1000).unwrap();
        assert_ne!(fds[1].revents & poller::POLLIN, 0);
        relay.advance();
        assert_eq!(&*accepted.lock().unwrap(), b"held");
        assert_eq!(relay.fwd.leftover(), 0);
    }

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

        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let cl_addr = cl.local_addr().unwrap();
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let ol_addr = ol.local_addr().unwrap();

        let mut client = TcpStream::connect(cl_addr).unwrap();
        let (client_side, _) = cl.accept().unwrap();
        let origin_side = TcpStream::connect(ol_addr).unwrap();
        let (mut origin, _) = ol.accept().unwrap();

        client
            .set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();

        let h = thread::spawn(move || {
            pipe(
                Box::new(TcpStreamBox::new(client_side)),
                Box::new(TcpStreamBox::new(origin_side)),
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
    #[test]
    fn poll_pipe_carries_both_directions_and_half_closes() {
        use std::net::Shutdown;

        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let cl_addr = cl.local_addr().unwrap();
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let ol_addr = ol.local_addr().unwrap();

        let mut client = TcpStream::connect(cl_addr).unwrap();
        let (client_side, _) = cl.accept().unwrap();
        let origin_side = TcpStream::connect(ol_addr).unwrap();
        let (mut origin, _) = ol.accept().unwrap();

        client
            .set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();

        let h = thread::spawn(move || {
            poll_pipe(
                Box::new(TcpStreamBox::new(client_side)),
                Box::new(TcpStreamBox::new(origin_side)),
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

    /// A scripted source: serves each queued chunk once, then ends.
    struct Source {
        chunks: std::collections::VecDeque<Vec<u8>>,
    }

    impl Source {
        fn of(chunks: &[&[u8]]) -> Source {
            Source {
                chunks: chunks.iter().map(|c| c.to_vec()).collect(),
            }
        }
    }

    impl Read for Source {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            match self.chunks.pop_front() {
                None => Ok(0),
                Some(c) => {
                    let n = c.len().min(out.len());
                    out[..n].copy_from_slice(&c[..n]);
                    if n < c.len() {
                        self.chunks.push_front(c[n..].to_vec());
                    }
                    Ok(n)
                }
            }
        }
    }
    impl Write for Source {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            Ok(b.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Stream for Source {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Err(io::ErrorKind::Unsupported.into())
        }
    }

    #[derive(Clone, Copy)]
    enum WriteAction {
        Take(usize),
        Block,
        Zero,
        Interrupt,
    }

    struct CheckedSink {
        got: Vec<u8>,
        actions: std::collections::VecDeque<WriteAction>,
        max_write: usize,
        read_buffer: Option<(usize, usize)>,
        all_borrowed: bool,
        shutdowns: std::cell::Cell<usize>,
    }

    impl CheckedSink {
        fn new(actions: &[WriteAction], capacity: usize) -> Self {
            Self {
                got: Vec::with_capacity(capacity),
                actions: actions.iter().copied().collect(),
                max_write: usize::MAX,
                read_buffer: None,
                all_borrowed: true,
                shutdowns: std::cell::Cell::new(0),
            }
        }
    }

    impl Read for CheckedSink {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::WouldBlock.into())
        }
    }
    impl Write for CheckedSink {
        fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
            if let Some((start, end)) = self.read_buffer {
                let ptr = bytes.as_ptr() as usize;
                self.all_borrowed &= ptr >= start && ptr + bytes.len() <= end;
            }
            let limit = match self.actions.pop_front() {
                Some(WriteAction::Take(n)) => n,
                Some(WriteAction::Block) => return Err(io::ErrorKind::WouldBlock.into()),
                Some(WriteAction::Zero) => return Ok(0),
                Some(WriteAction::Interrupt) => return Err(io::ErrorKind::Interrupted.into()),
                None => self.max_write,
            };
            let n = bytes.len().min(limit);
            self.got.extend_from_slice(&bytes[..n]);
            Ok(n)
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Stream for CheckedSink {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Err(io::ErrorKind::Unsupported.into())
        }
        fn shutdown_write(&self) -> io::Result<()> {
            self.shutdowns.set(self.shutdowns.get() + 1);
            Ok(())
        }
    }

    #[test]
    fn relay_writable_sink_uses_read_buffer_without_queue_allocation() {
        const CHUNKS: usize = 32;
        let payload = vec![0x6b; RELAY_BUF];
        let chunks = vec![payload.as_slice(); CHUNKS];
        let mut src = Source::of(&chunks);
        let mut dst = CheckedSink::new(&[], CHUNKS * RELAY_BUF);
        dst.max_write = 4096; // positive short writes still need no queue
        let mut h = Half::new();
        let mut buf = [0u8; RELAY_BUF];
        dst.read_buffer = Some((buf.as_ptr() as usize, buf.as_ptr() as usize + buf.len()));
        let before = crate::alloc_count::count();
        for _ in 0..=CHUNKS {
            step(&mut src, &mut dst, &mut h, &mut buf);
        }
        let allocations = crate::alloc_count::count() - before;
        assert_eq!(dst.got.len(), CHUNKS * RELAY_BUF);
        assert!(dst.got.chunks_exact(RELAY_BUF).all(|b| b == payload));
        assert!(h.ended && h.leftover() == 0);
        assert_eq!(dst.shutdowns.get(), 1);
        eprintln!("RELAY_COPY_PROBE bytes={} allocations={allocations} pending_capacity={} direct_buffer={}", dst.got.len(), h.pending.capacity(), dst.all_borrowed);
        assert_eq!(
            (allocations, h.pending.capacity(), dst.all_borrowed),
            (0, 0, true)
        );
    }

    #[test]
    fn relay_partial_write_owns_only_unsent_tail_and_preserves_order() {
        for stop in [WriteAction::Block, WriteAction::Zero] {
            let mut src = Source::of(&[b"0123456789ABCD", b"NEXT"]);
            let mut dst = CheckedSink::new(
                &[
                    WriteAction::Take(5),
                    WriteAction::Interrupt,
                    WriteAction::Take(2),
                    stop,
                ],
                18,
            );
            let mut h = Half::new();
            let mut buf = [0u8; RELAY_BUF];
            step(&mut src, &mut dst, &mut h, &mut buf);
            assert_eq!(dst.got, b"0123456");
            assert_eq!(&h.pending[h.off..], b"789ABCD");
            assert_eq!(h.pending.len(), 7, "only the unsent suffix needs ownership");
            buf.fill(0xee); // the opposite relay direction reuses this storage
            step(&mut src, &mut dst, &mut h, &mut buf);
            step(&mut src, &mut dst, &mut h, &mut buf);
            assert_eq!(dst.got, b"0123456789ABCDNEXT");
            assert!(h.ended && h.leftover() == 0);
            assert_eq!(dst.shutdowns.get(), 1);
        }
    }

    /// A sink that accepts into its own tail queue - the shape of an SS or TLS
    /// session - and only pushes that queue to the wire while `open`. Its end
    /// record rides the same queue, so a FIN before the queue drains would cut
    /// it off, which is exactly the ordering this test pins down. The queue is
    /// behind a RefCell because `shutdown_write` takes `&self`.
    struct SessionSink {
        inner: std::cell::RefCell<SessionInner>,
    }

    struct SessionInner {
        got: Vec<u8>,
        out: Vec<u8>,
        fin: bool,
        open: bool,
        end_queued: bool,
        shutdown_calls: usize,
    }

    impl SessionSink {
        fn new() -> SessionSink {
            SessionSink {
                inner: std::cell::RefCell::new(SessionInner {
                    got: Vec::new(),
                    out: Vec::new(),
                    fin: false,
                    open: true,
                    end_queued: false,
                    shutdown_calls: 0,
                }),
            }
        }
    }

    impl Read for SessionSink {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::WouldBlock.into())
        }
    }
    impl Write for SessionSink {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            let mut s = self.inner.borrow_mut();
            s.out.extend_from_slice(b);
            if s.open {
                let mut out = std::mem::take(&mut s.out);
                s.got.append(&mut out);
            }
            Ok(b.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            let mut s = self.inner.borrow_mut();
            if s.open {
                let mut out = std::mem::take(&mut s.out);
                s.got.append(&mut out);
            }
            Ok(())
        }
    }
    impl Stream for SessionSink {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Err(io::ErrorKind::Unsupported.into())
        }
        fn wants_write(&self) -> bool {
            !self.inner.borrow().out.is_empty()
        }
        fn shutdown_write(&self) -> io::Result<()> {
            let mut s = self.inner.borrow_mut();
            s.shutdown_calls += 1;
            if !s.end_queued {
                s.out.extend_from_slice(b"END");
                s.end_queued = true;
            }
            if s.open {
                let mut out = std::mem::take(&mut s.out);
                s.got.append(&mut out);
            }
            if !s.out.is_empty() {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            s.fin = true;
            Ok(())
        }
    }

    /// F05: the end record must reach the wire before the FIN, and the
    /// direction must not be marked ended while it is still queued. Drives
    /// `step` directly so the retry passes are deterministic.
    #[test]
    fn end_marker_reaches_the_wire_before_the_fin() {
        let mut src = Source::of(&[&b"data"[..]]);
        let mut dst = SessionSink::new();
        let mut h = Half::new();
        let mut buf = [0u8; RELAY_BUF];

        // First pass moves the data; the second observes EOF and lands the end
        // marker on the wire with it.
        assert!(step(&mut src, &mut dst, &mut h, &mut buf));
        assert!(!h.eof, "the source's end is only visible on the next read");
        step(&mut src, &mut dst, &mut h, &mut buf);
        assert!(h.eof && h.ended);
        assert_eq!(dst.inner.borrow().got, b"dataEND");
        assert!(dst.inner.borrow().fin);

        // Now the harder path: the sink's queue cannot drain. The end marker
        // is queued but must not be followed by a FIN while it sits there.
        let mut src = Source::of(&[&b"data"[..]]);
        let mut dst = SessionSink::new();
        let mut h = Half::new();
        dst.inner.borrow_mut().open = false;
        step(&mut src, &mut dst, &mut h, &mut buf);
        step(&mut src, &mut dst, &mut h, &mut buf);
        assert!(h.eof, "source ended");
        assert!(!h.ended, "end marker is queued, not sent");
        assert!(
            !dst.inner.borrow().fin,
            "FIN would cut the queued end marker"
        );
        assert!(dst.inner.borrow().got.is_empty());
        assert!(dst.wants_write(), "the queued end must keep interest alive");

        // Reopening lets the queued bytes out; only then may the FIN fire.
        dst.inner.borrow_mut().open = true;
        step(&mut src, &mut dst, &mut h, &mut buf);
        assert!(h.ended);
        let s = dst.inner.borrow();
        assert_eq!(s.got, b"dataEND", "payload then end marker, in order");
        assert!(s.fin);
        assert!(
            s.shutdown_calls >= 2,
            "the refused shutdown was retried, not dropped"
        );
    }

    /// F06: a consumed prefix must not accumulate in front of the live tail.
    /// One large burst that the sink drains a slice at a time leaves
    /// `pending` holding mostly dead bytes; the reclaim keeps its length
    /// within a small multiple of what is actually still owed.
    #[test]
    fn consumed_prefixes_are_reclaimed() {
        /// Accepts at most `budget` bytes per pass, then would-blocks; the test
        /// resets the budget between steps, which models a socket that takes a
        /// slice of the backlog each time it is polled.
        struct Trickle {
            got: Vec<u8>,
            budget: usize,
        }
        impl Read for Trickle {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for Trickle {
            fn write(&mut self, b: &[u8]) -> io::Result<usize> {
                if self.budget == 0 {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                let n = b.len().min(self.budget);
                self.budget -= n;
                self.got.extend_from_slice(&b[..n]);
                Ok(n)
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Trickle {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
        }

        let burst = vec![0xABu8; 24 * 1024];
        let mut src = Source::of(&[&burst[..]]);
        let mut dst = Trickle {
            got: Vec::new(),
            budget: 64,
        };
        let mut h = Half::new();
        let mut buf = [0u8; RELAY_BUF];

        let mut initial_owned = None;
        let mut len_when_half_drained = None;
        for _ in 0..2000 {
            dst.budget = 64;
            step(&mut src, &mut dst, &mut h, &mut buf);
            // A directly accepted prefix never enters pending. Measure
            // reclamation against the bytes the queue actually owned.
            let owned = *initial_owned.get_or_insert(h.pending.len());
            if h.leftover() <= owned / 2 && len_when_half_drained.is_none() {
                len_when_half_drained = Some(h.pending.len());
            }
            if h.leftover() == 0 && h.eof {
                break;
            }
        }
        assert_eq!(h.leftover(), 0, "the sink never finished the burst");
        assert_eq!(dst.got, burst);
        // Half the payload is already on the wire: without reclamation the Vec
        // still holds the whole 24 KiB; with it the dead prefix is dropped and
        // the buffer tracks the live tail.
        let len = len_when_half_drained.expect("burst drained at all");
        assert!(
            len <= 16 * 1024,
            "dead prefix kept the buffer at {len} bytes with half the data gone"
        );
    }

    /// F03 at the relay layer: bytes refused by the sink are retried ahead of
    /// newer input, so the stream on the wire is the stream that was read.
    #[test]
    fn refused_blocks_are_replayed_before_newer_input() {
        struct Gate {
            got: Vec<u8>,
            open: bool,
        }
        impl Read for Gate {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for Gate {
            fn write(&mut self, b: &[u8]) -> io::Result<usize> {
                if !self.open {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                self.got.extend_from_slice(b);
                Ok(b.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Gate {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
        }

        let mut src = Source::of(&[&b"first"[..], &b"second"[..], &b"third"[..]]);
        let mut dst = Gate {
            got: Vec::new(),
            open: false,
        };
        let mut h = Half::new();
        let mut buf = [0u8; RELAY_BUF];

        // Two blocks arrive while the sink refuses: they must queue in order,
        // not overwrite each other.
        step(&mut src, &mut dst, &mut h, &mut buf);
        step(&mut src, &mut dst, &mut h, &mut buf);
        assert!(h.leftover() >= "firstsecond".len());
        assert!(dst.got.is_empty());
        dst.open = true;
        step(&mut src, &mut dst, &mut h, &mut buf);
        assert_eq!(dst.got, b"firstsecondthird");
    }

    /// A stream with no descriptor cannot be driven by the poll relay, and the
    /// relay must say so rather than returning as if it had worked.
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

    /// Whole-flow teardown must release the sibling read, including an
    /// already-submitted Windows OVERLAPPED receive.
    #[test]
    fn kill_wakes_a_parked_sibling_read_promptly() {
        use std::time::{Duration, Instant};
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let sock = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (_peer, _) = listener.accept().unwrap();
        let bx = TcpStreamBox::new(sock);
        let mut rd = bx.dup().unwrap();
        let parked = thread::spawn(move || {
            let t0 = Instant::now();
            let mut b = [0u8; 16];
            let r = rd.read(&mut b);
            (r, t0.elapsed())
        });
        thread::sleep(Duration::from_millis(150));
        bx.kill().unwrap();
        let (r, dt) = parked.join().unwrap();
        // Either local-shutdown report ends the pump — EOF lets it forward
        // the FIN, an error is the abort path. What must not happen is a
        // read that keeps parking or returns real data.
        assert!(
            matches!(r, Ok(0) | Err(_)),
            "parked read must end the flow: {r:?}"
        );
        assert!(
            dt < Duration::from_secs(5),
            "kill wakeup took {dt:?} — the emulation regressed to a parked recv"
        );
        // A read issued after the kill ends at once as well.
        let mut b = [0u8; 4];
        let mut bx = bx;
        assert!(matches!(bx.read(&mut b), Ok(0) | Err(_)));
    }

    /// `set_nonblocking(true)` keeps returning WouldBlock raw; the emulated
    /// `set_read_timeout` still bounds a blocking read.
    #[test]
    fn emulated_blocking_honours_raw_mode_and_read_timeout() {
        use std::time::{Duration, Instant};
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let sock = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (_peer, _) = listener.accept().unwrap();
        let mut bx = TcpStreamBox::new(sock);
        let mut b = [0u8; 8];
        // Caller non-blocking intent: WouldBlock propagates immediately.
        bx.set_nonblocking(true).unwrap();
        assert_eq!(
            bx.read(&mut b).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        // A dup used as the read half must keep that intent too. Keep a
        // deadline on the socket so a regression fails instead of hanging.
        bx.set_read_timeout(Some(crate::testscale::dur_ms(120)))
            .unwrap();
        let mut duplicate = bx.dup().unwrap();
        assert_eq!(
            duplicate.read(&mut b).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        // Emulated blocking with a read deadline bounds the wait.
        bx.set_nonblocking(false).unwrap();
        let t0 = Instant::now();
        let e = bx.read(&mut b).unwrap_err();
        // A real blocking recv reports an elapsed SO_RCVTIMEO as TimedOut —
        // the emulation must not degrade it into WouldBlock.
        assert_eq!(e.kind(), io::ErrorKind::TimedOut, "kind: {e:?}");
        let dt = t0.elapsed();
        assert!(
            dt >= Duration::from_millis(90) && dt < Duration::from_secs(3),
            "timeout was {dt:?}"
        );
    }

    #[cfg(windows)]
    #[test]
    fn overlapped_timeout_is_drained_before_the_next_read() {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let client = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (mut peer, _) = listener.accept().unwrap();
        let mut stream = TcpStreamBox::new(client);
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(20)))
            .unwrap();
        let mut old = [0xA5u8; 16];
        assert_eq!(
            stream.read(&mut old).unwrap_err().kind(),
            io::ErrorKind::TimedOut
        );
        // A timed-out receive must not remain registered on `old` and steal
        // the next record after the caller has reused/dropped that buffer.
        stream
            .set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        peer.write_all(b"next").unwrap();
        peer.shutdown(std::net::Shutdown::Write).unwrap();
        let mut next = [0u8; 4];
        stream.read_exact(&mut next).unwrap();
        assert_eq!(&next, b"next");
        assert_eq!(old, [0xA5; 16]);
        assert_eq!(stream.read(&mut next).unwrap(), 0);
    }

    #[cfg(windows)]
    #[test]
    fn duplicated_reader_observes_timeout_updates_and_cancellation() {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let client = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (_peer, _) = listener.accept().unwrap();
        let stream = TcpStreamBox::new(client);
        let mut read_half = stream.dup().unwrap();
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(20)))
            .unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        let worker = thread::spawn(move || {
            let _ = tx.send(read_half.read(&mut [0u8; 1]).map_err(|e| e.kind()));
        });
        let result = rx.recv_timeout(crate::testscale::dur_secs(1));
        // Always release the worker before asserting, even if the shared
        // timeout contract regresses to a permanently parked read.
        let _ = stream.kill();
        worker.join().unwrap();
        assert_eq!(result.unwrap(), Err(io::ErrorKind::TimedOut));
        let mut stream = stream;
        assert_eq!(
            stream.read(&mut [0u8; 1]).unwrap_err().kind(),
            io::ErrorKind::ConnectionAborted
        );
    }

    /// Winsock probe: a `recv` parked on a duplicated handle — which
    /// primitive aborts it promptly? A sibling `closesocket` (per-socket
    /// cancel) or `CancelSynchronousIo` on the parked thread. `shutdown`
    /// is already measured to wake ~120 s late, so neither is assumed.
    #[cfg(windows)]
    #[test]
    fn probe_windows_sibling_wakeup_primitives() {
        use std::sync::mpsc;
        use std::time::{Duration, Instant};

        fn pair() -> (TcpStream, TcpStream) {
            let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
            let a = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
            let (b, _) = listener.accept().unwrap();
            (a, b)
        }

        // A) sibling closesocket on a third handle.
        let (sock, _peer) = pair();
        let mut rd = sock.try_clone().unwrap();
        let spare = sock.try_clone().unwrap();
        let (tx, rx) = mpsc::channel();
        thread::spawn(move || {
            let t0 = Instant::now();
            let mut b = [0u8; 8];
            let r = rd.read(&mut b);
            let _ = tx.send((r.map_err(|e| e.raw_os_error()), t0.elapsed()));
        });
        thread::sleep(Duration::from_millis(150));
        drop(spare);
        match rx.recv_timeout(crate::testscale::dur_secs(3 as u64)) {
            Ok((r, dt)) => eprintln!("closesocket(sibling): {r:?} after {dt:?}"),
            Err(_) => eprintln!("closesocket(sibling): recv still parked after 3s"),
        }

        // B) CancelSynchronousIo on the parked thread's handle.
        use windows_sys::Win32::Foundation::CloseHandle;
        use windows_sys::Win32::System::Threading::{GetCurrentThreadId, OpenThread};
        use windows_sys::Win32::System::IO::CancelSynchronousIo;
        const THREAD_TERMINATE: u32 = 0x0001;
        let (sock, _peer) = pair();
        let mut rd = sock.try_clone().unwrap();
        let (tid_tx, tid_rx) = mpsc::channel();
        let (tx, rx) = mpsc::channel();
        thread::spawn(move || {
            let _ = tid_tx.send(unsafe { GetCurrentThreadId() });
            let t0 = Instant::now();
            let mut b = [0u8; 8];
            let r = rd.read(&mut b);
            let _ = tx.send((r.map_err(|e| e.raw_os_error()), t0.elapsed()));
        });
        let tid = tid_rx.recv().unwrap();
        thread::sleep(Duration::from_millis(150));
        let h = unsafe { OpenThread(THREAD_TERMINATE, 0, tid) };
        assert!(!h.is_null(), "OpenThread failed");
        let ok = unsafe { CancelSynchronousIo(h) };
        let last = unsafe { windows_sys::Win32::Networking::WinSock::WSAGetLastError() };
        eprintln!("CancelSynchronousIo -> {ok} last={last}");
        unsafe { CloseHandle(h) };
        match rx.recv_timeout(crate::testscale::dur_secs(3 as u64)) {
            Ok((r, dt)) => eprintln!("CancelSynchronousIo: {r:?} after {dt:?}"),
            Err(_) => eprintln!("CancelSynchronousIo: recv still parked after 3s"),
        }
    }
}
