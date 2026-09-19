//! Stream plumbing: the `Stream` contract backends hand back, plus `Conn`,
//! the buffered client connection the inbound handshakes read from.
//!
//! `Conn` owns its read-ahead buffer, so a handshake consumes exactly the
//! bytes of its request: anything the peer sent early stays queued and is
//! replayed into the data path instead of being dropped.

use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::thread;

const CHUNK: usize = 4096;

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
    /// by the poll loop, which interleaves both directions on one thread.
    fn shareable_across_threads(&self) -> bool {
        true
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
        Conn { stream, buf, off: 0 }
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
            Box::new(Conn {
                stream,
                buf,
                off,
            })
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
            s.write_all(b"GET / HTTP/1.1\r\nHost: x\r\n\r\nBODY").unwrap();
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

        client.set_read_timeout(Some(Duration::from_secs(5))).unwrap();
        origin.set_read_timeout(Some(Duration::from_secs(5))).unwrap();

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
}
