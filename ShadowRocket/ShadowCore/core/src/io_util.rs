use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::thread;

/// A bidirectional byte stream the backends return. `dup` lets us split it
/// for the two copy directions without unsafe.
pub trait Stream: Read + Write + Send {
    fn dup(&self) -> io::Result<Box<dyn Stream>>;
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
}

/// Copy bytes both ways until either side closes (half-close on shutdown).
pub fn pipe(a: Box<dyn Stream>, b: Box<dyn Stream>) {
    let (mut a_rd, mut b_rd) = match (a.dup(), b.dup()) {
        (Ok(x), Ok(y)) => (x, y),
        _ => return,
    };
    let mut a_wr = a;
    let mut b_wr = b;
    let t = thread::spawn(move || {
        let _ = io::copy(&mut a_rd, &mut b_wr);
        let _ = b_wr.flush();
    });
    let _ = io::copy(&mut b_rd, &mut a_wr);
    let _ = a_wr.flush();
    let _ = t.join();
}

/// Read+Write on one handle, so a handshake can read a request and write a reply.
pub trait Duplex: Read + Write {}
impl<T: Read + Write> Duplex for T {}

/// A reader/writer that first yields a one-byte prefix (for inbound sniffing).
pub struct Prefixed<T> {
    pre: [u8; 1],
    used: bool,
    inner: T,
}

impl<T> Prefixed<T> {
    pub fn new(byte: u8, inner: T) -> Self {
        Prefixed { pre: [byte], used: false, inner }
    }
    pub fn into_inner(self) -> T {
        self.inner
    }
}

impl<T: Read> Read for Prefixed<T> {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if !self.used && !buf.is_empty() {
            buf[0] = self.pre[0];
            self.used = true;
            return Ok(1);
        }
        self.inner.read(buf)
    }
}

impl<T: Write> Write for Prefixed<T> {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.inner.flush()
    }
}
