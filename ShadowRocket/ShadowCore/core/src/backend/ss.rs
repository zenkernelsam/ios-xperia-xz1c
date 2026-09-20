//! U1: the Shadowsocks AEAD backend (§2.7's registry entry, §2.8's hot path).
//!
//! `dial` opens the node, derives the per-connection subkey from a fresh salt,
//! and writes the address header as the first record. From then on the stream
//! seals and opens records transparently, so the relay and the client see a
//! plain byte stream - the same shape as the author's `DLWSSBackend`, where
//! `backendWriteData:` encrypts and `backendReadData:state:` decrypts and hides
//! the framing from everything above.
//!
//! The stream works on a non-blocking socket, because the poll loop drives many
//! flows on one thread. That has two consequences the code makes explicit: a
//! record is only decoded once all of its bytes are in hand, so a short read
//! cannot desynchronise the frame, and ciphertext that does not fit the send
//! buffer is queued rather than lost or re-sealed.

use super::{Backend, Server};
use crate::cipher::{self, ss, Dispatch};
use crate::io_util::Stream;
use crate::socks::encode_addr;
use std::io::{self, Read, Write};
use std::net::{Shutdown, TcpStream};
use std::sync::{Arc, Mutex};
use std::time::Duration;

/// Plaintext one record carries: one maximum-size segment, so a record never
/// spans two segments.
const MAX_RECORD: usize = ss::MAX_CHUNK;

/// How much one read may pull off the socket.
const READ_CHUNK: usize = 16 * 1024;

/// The write direction: a sealer, whether its salt has gone out, and the
/// ciphertext that has not reached the socket yet.
struct WriteSide {
    sealer: ss::Sealer,
    salt_sent: bool,
    out: Vec<u8>,
    out_off: usize,
}

/// The read direction. The opener cannot be built until the peer's salt
/// arrives, so the master key and method are kept until then - each direction
/// is keyed by its own salt.
struct ReadSide {
    master: Vec<u8>,
    method: String,
    key_len: usize,
    opener: Option<ss::Opener>,
    /// Bytes read but not yet consumed as a whole record.
    wire: Vec<u8>,
    wire_off: usize,
    /// Set once a length record is decoded, so a payload split across reads is
    /// reassembled instead of a second length record being expected.
    awaiting: Option<usize>,
    /// Decrypted bytes not yet handed to the caller.
    plain: Vec<u8>,
    off: usize,
}

/// A Shadowsocks AEAD connection. `dup` shares the state because a relay uses
/// each half in one direction only, so the locks are uncontended.
pub struct SsStream {
    tcp: TcpStream,
    w: Arc<Mutex<WriteSide>>,
    r: Arc<Mutex<ReadSide>>,
}

struct Shadowsocks {
    host: String,
    port: u16,
    master: Vec<u8>,
    method: String,
    key_len: usize,
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    let method = if srv.method.is_empty() {
        "aes-256-gcm".to_string()
    } else {
        srv.method.clone()
    };
    let key_len = cipher::key_len_for(&method)
        .ok_or_else(|| format!("unsupported Shadowsocks method {method:?}"))?;
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Shadowsocks needs a host and a port".into());
    }
    Ok(Box::new(Shadowsocks {
        host: srv.host.clone(),
        port: srv.port,
        master: ss::evp_bytes_to_key(srv.password.as_bytes(), key_len),
        method,
        key_len,
    }))
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

impl Backend for Shadowsocks {
    fn name(&self) -> &str {
        "Shadowsocks"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        let header =
            encode_addr(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        // Still blocking here: the tunnel switches the socket to non-blocking
        // once the header is on its way, so a slow node does not stall the poll
        // loop during the handshake.
        let at = format!("{}:{}", self.host, self.port);
        let tcp = crate::backend::connect_within(&at, timeout)?;
        tcp.set_nodelay(true).ok();
        tcp.set_write_timeout(Some(timeout)).ok();

        // A fresh salt per connection; the key is derived from it.
        let mut salt = vec![0u8; self.key_len];
        getrandom::fill(&mut salt).map_err(|e| io::Error::other(e.to_string()))?;
        let subkey = ss::subkey(&self.master, &salt, self.key_len).map_err(invalid)?;
        let sealer = ss::Sealer::new(
            Dispatch::by_name(&self.method, &subkey).map_err(invalid)?,
            salt,
        );

        let mut stream = SsStream {
            tcp,
            w: Arc::new(Mutex::new(WriteSide {
                sealer,
                salt_sent: false,
                out: Vec::new(),
                out_off: 0,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                master: self.master.clone(),
                method: self.method.clone(),
                key_len: self.key_len,
                opener: None,
                wire: Vec::new(),
                wire_off: 0,
                awaiting: None,
                plain: Vec::new(),
                off: 0,
            })),
        };
        // The address header rides in the first record, which is how SS
        // carries the request line.
        stream.write_all(&header)?;
        stream.flush()?;
        Ok(Box::new(stream))
    }
}

/// Drop consumed bytes once nothing ahead of the cursor is needed.
fn compact(r: &mut ReadSide) {
    if r.wire_off == 0 {
        return;
    }
    if r.wire_off == r.wire.len() {
        r.wire.clear();
    } else {
        r.wire.drain(..r.wire_off);
    }
    r.wire_off = 0;
}

/// Pull one chunk from the socket into `wire`. Returns bytes read, 0 at EOF.
fn fill(r: &mut ReadSide, tcp: &mut TcpStream) -> io::Result<usize> {
    // Only compact when no half-decoded record is in flight, or the compact
    // would move bytes still needed.
    if r.awaiting.is_none() {
        compact(r);
    }
    let mut buf = [0u8; READ_CHUNK];
    let n = tcp.read(&mut buf)?;
    r.wire.extend_from_slice(&buf[..n]);
    Ok(n)
}

/// Decode one record from `wire` if a whole one is there.
///
/// `Ok(Some(true))` decoded a payload into `plain`, `Ok(Some(false))` is a
/// clean end of stream, `Ok(None)` needs more bytes.
fn try_decode(r: &mut ReadSide) -> Result<Option<bool>, String> {
    if r.opener.is_none() {
        if r.wire.len() - r.wire_off < r.key_len {
            return Ok(None);
        }
        let salt = r.wire[r.wire_off..r.wire_off + r.key_len].to_vec();
        r.wire_off += r.key_len;
        let subkey = ss::subkey(&r.master, &salt, r.key_len)?;
        r.opener = Some(ss::Opener::new(Dispatch::by_name(&r.method, &subkey)?));
    }
    let opener = r.opener.as_mut().expect("opener just built");

    let n = match r.awaiting {
        Some(n) => n,
        None => {
            let len_len = opener.length_record_len();
            if r.wire.len() - r.wire_off < len_len {
                compact(r);
                return Ok(None);
            }
            // A stack buffer: the length record is at most 2 + 16 bytes, so
            // there is no reason to allocate one per record.
            let mut len_rec = [0u8; 32];
            if len_len > len_rec.len() {
                return Err(format!("length record of {len_len} bytes is too large"));
            }
            len_rec[..len_len].copy_from_slice(&r.wire[r.wire_off..r.wire_off + len_len]);
            r.wire_off += len_len;
            match opener.payload_len(&len_rec[..len_len])? {
                ss::Record::Eof => return Ok(Some(false)),
                ss::Record::Payload(n) => {
                    r.awaiting = Some(n);
                    n
                }
            }
        }
    };

    let pay_len = opener.payload_record_len(n);
    if r.wire.len() - r.wire_off < pay_len {
        compact(r);
        return Ok(None);
    }
    // Move the record into the buffer that will hold its plaintext and decrypt
    // it there: one copy into reused capacity, and no per-record allocation.
    r.plain.clear();
    r.plain
        .extend_from_slice(&r.wire[r.wire_off..r.wire_off + pay_len]);
    r.wire_off += pay_len;
    match opener.payload_in_place(&mut r.plain)? {
        true => {}
        false => return Err("payload record failed authentication".into()),
    }
    r.off = 0;
    r.awaiting = None;
    compact(r);
    Ok(Some(true))
}

impl Read for SsStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        loop {
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                return Ok(n);
            }
            match try_decode(&mut r).map_err(invalid)? {
                Some(true) => continue,
                Some(false) => return Ok(0),
                None => {}
            }
            match fill(&mut r, &mut self.tcp) {
                Ok(0) => {
                    // Clean only if nothing is half-read.
                    if r.wire.len() == r.wire_off {
                        return Ok(0);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

/// Push queued ciphertext. A partial write keeps the tail rather than losing a
/// record that only half fits.
fn write_pending(tcp: &mut TcpStream, out: &mut Vec<u8>, off: &mut usize) -> io::Result<()> {
    while *off < out.len() {
        match tcp.write(&out[*off..]) {
            Ok(0) => return Err(io::Error::new(io::ErrorKind::WriteZero, "peer closed")),
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

impl Write for SsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        // Through a direct reference so the sealer and the queue can be
        // borrowed at the same time.
        let w: &mut WriteSide = &mut guard;
        // Anything still queued goes first. If it cannot, the caller keeps its
        // plaintext (the F5 layer retains it) and the order is preserved.
        if !w.out.is_empty() {
            write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        if !w.salt_sent {
            let salt = w.sealer.salt().to_vec();
            w.out.extend_from_slice(&salt);
            w.salt_sent = true;
        }
        let n = buf.len().min(MAX_RECORD);
        // Sealed straight into the queue, so a record costs no allocation.
        w.sealer
            .seal_record_into(&buf[..n], &mut w.out)
            .map_err(invalid)?;
        write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)?;
        // The plaintext is ours now: the ciphertext is queued or already gone.
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)
    }
}

impl Stream for SsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SsStream {
            tcp: self.tcp.try_clone()?,
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.tcp.set_nonblocking(on)
    }

    #[cfg(unix)]
    fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
        use std::os::fd::AsRawFd;
        // The framing is ours; the descriptor is the node's socket, and that is
        // what a poll loop has to watch.
        Some(self.tcp.as_raw_fd())
    }

    fn wants_write(&self) -> bool {
        // A record that only half fitted the send buffer is queued here, so the
        // poll loop must keep asking for writability until it drains.
        match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        }
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // Tell the peer this is a clean end rather than a cut: a zero-length
        // record, then the FIN. Only if the salt went out, or the peer would
        // read a record before the key that decrypts it.
        if let Ok(mut guard) = self.w.lock() {
            let w: &mut WriteSide = &mut guard;
            if w.salt_sent {
                if let Ok(eof) = w.sealer.seal_eof() {
                    w.out.extend_from_slice(&eof);
                }
                if let Ok(mut tcp) = self.tcp.try_clone() {
                    let _ = write_pending(&mut tcp, &mut w.out, &mut w.out_off);
                }
            }
        }
        // Blocking for the shutdown, so the end marker is not left queued.
        let _ = self.tcp.set_nonblocking(false);
        self.tcp.shutdown(Shutdown::Write)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::{SocketAddr, TcpListener};
    use std::time::Duration;

    fn node(host: &str, port: u16) -> Server {
        Server {
            name: String::new(),
            kind: "Shadowsocks".into(),
            host: host.into(),
            port,
            user: String::new(),
            password: "shadowcore-interop".into(),
            // The script runs this per cipher family.
            method: std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into()),
            forward: false,
            tls: false,
            sni: String::new(),
            cert: String::new(),
        }
    }

    #[test]
    fn the_registry_builds_it_and_refuses_bad_configurations() {
        let b = new(&node("127.0.0.1", 8388)).expect("build");
        assert_eq!(b.name(), "Shadowsocks");

        // An unknown method is a configuration error, not a silent default.
        let mut s = node("127.0.0.1", 8388);
        s.method = "rc4-md5".into();
        assert!(new(&s).err().expect("refused").contains("unsupported"));

        // Missing host or port is refused up front rather than at dial time.
        assert!(new(&node("", 8388)).is_err());
        assert!(new(&node("127.0.0.1", 0)).is_err());

        // An empty method means the SS default.
        let mut s = node("127.0.0.1", 8388);
        s.method = String::new();
        assert!(new(&s).is_ok());
    }

    fn connected_pair() -> (TcpStream, TcpStream) {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind");
        let addr: SocketAddr = l.local_addr().unwrap();
        let c = TcpStream::connect(addr).unwrap();
        let (s, _) = l.accept().unwrap();
        (c, s)
    }

    /// A record delivered a few bytes at a time must still be decoded, and the
    /// reader must report "nothing yet" rather than a frame error: this is the
    /// non-blocking contract the poll loop depends on, and it is what a short
    /// read on a real socket looks like.
    #[test]
    fn a_record_split_across_reads_is_reassembled() {
        let (client, server) = connected_pair();
        let key: Vec<u8> = (0..32).collect();
        let salt = vec![0x11u8; 32];
        let subkey = ss::subkey(&key, &salt, 32).unwrap();
        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut wire = Vec::new();
        wire.extend_from_slice(sealer.salt());
        wire.extend_from_slice(&sealer.seal_record(b"a split record").unwrap());

        // Feed it in 5-byte pieces from another thread.
        let mut peer = server;
        let feeder = std::thread::spawn(move || {
            for piece in wire.chunks(5) {
                let _ = peer.write_all(piece);
                let _ = peer.flush();
                std::thread::sleep(Duration::from_millis(2));
            }
        });

        let mut r = ReadSide {
            master: key,
            method: "aes-256-gcm".into(),
            key_len: 32,
            opener: None,
            wire: Vec::new(),
            wire_off: 0,
            awaiting: None,
            plain: Vec::new(),
            off: 0,
        };
        let mut sock = client;
        sock.set_nonblocking(true).unwrap();

        let mut got = Vec::new();
        let deadline = std::time::Instant::now() + Duration::from_secs(5);
        while got.len() < b"a split record".len() {
            assert!(std::time::Instant::now() < deadline, "record never arrived");
            match try_decode(&mut r).map_err(invalid).unwrap() {
                Some(true) => {
                    got.extend_from_slice(&r.plain[r.off..]);
                    break;
                }
                Some(false) => panic!("unexpected end of stream"),
                None => {}
            }
            match fill(&mut r, &mut sock) {
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(1));
                }
                Err(e) => panic!("fill: {e}"),
            }
        }
        assert_eq!(got, b"a split record");
        feeder.join().unwrap();
    }

    /// The U1 gate that needs no real node: our backend, with its own salt
    /// generation, subkey derivation, framing and address header, against a
    /// server written in Go. Run by scripts/interop.sh.
    #[test]
    #[ignore = "needs the Go server: run scripts/interop.sh"]
    fn ss_backend_reaches_the_go_server() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let backend = new(&node(host, port.parse().expect("port"))).expect("backend");

        let mut conn = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        // The server acknowledges the header, then echoes each payload. The
        // banner carries no newline, so read exactly its length rather than
        // waiting for a line that never ends.
        const BANNER: &[u8] = b"SHADOWCORE-SS-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner");
        assert_eq!(&banner, BANNER);

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo");
        assert_eq!(&echo, b"ping");
    }
}
