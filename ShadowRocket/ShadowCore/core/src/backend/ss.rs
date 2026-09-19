//! U1: the Shadowsocks AEAD backend (§2.7's registry entry, §2.8's hot path).
//!
//! `dial` opens the node, derives the per-connection subkey from a fresh salt,
//! and writes the address header as the first record. From then on the stream
//! seals and opens records transparently, so the relay and the client see a
//! plain byte stream - the same shape as the author's `DLWSSBackend`, where
//! `backendWriteData:` encrypts and `backendReadData:state:` decrypts and hides
//! the framing from everything above.

use super::{Backend, Server};
use crate::cipher::{self, ss, Dispatch};
use crate::io_util::Stream;
use crate::socks::encode_addr;
use std::io::{self, Read, Write};
use std::net::{Shutdown, TcpStream};
use std::sync::{Arc, Mutex};

/// Plaintext one record carries: one maximum-size segment, so a record never
/// spans two segments.
const MAX_RECORD: usize = ss::MAX_CHUNK;

/// The write direction: a sealer plus whether its salt has gone out yet.
struct WriteSide {
    sealer: ss::Sealer,
    salt_sent: bool,
}

/// The read direction. The opener cannot be built until the peer's salt
/// arrives, so the master key and method are kept until then - each direction
/// is keyed by its own salt.
struct ReadSide {
    master: Vec<u8>,
    method: String,
    key_len: usize,
    opener: Option<ss::Opener>,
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

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let header =
            encode_addr(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut tcp = TcpStream::connect((self.host.as_str(), self.port))?;
        tcp.set_nodelay(true).ok();

        // A fresh salt per connection; the key is derived from it.
        let mut salt = vec![0u8; self.key_len];
        getrandom::fill(&mut salt).map_err(|e| io::Error::other(e.to_string()))?;
        let subkey = ss::subkey(&self.master, &salt, self.key_len).map_err(invalid)?;
        let sealer = ss::Sealer::new(Dispatch::by_name(&self.method, &subkey).map_err(invalid)?, salt);

        let mut stream = SsStream {
            tcp,
            w: Arc::new(Mutex::new(WriteSide {
                sealer,
                salt_sent: false,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                master: self.master.clone(),
                method: self.method.clone(),
                key_len: self.key_len,
                opener: None,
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

/// Read one record into `r.plain`. Returns false at a clean end of stream.
fn read_record(tcp: &mut TcpStream, r: &mut ReadSide) -> io::Result<bool> {
    if r.opener.is_none() {
        let mut salt = vec![0u8; r.key_len];
        tcp.read_exact(&mut salt)?;
        let subkey = ss::subkey(&r.master, &salt, r.key_len).map_err(invalid)?;
        r.opener = Some(ss::Opener::new(
            Dispatch::by_name(&r.method, &subkey).map_err(invalid)?,
        ));
    }
    let plain = {
        let opener = r.opener.as_mut().expect("opener just built");
        let mut len_rec = vec![0u8; opener.length_record_len()];
        tcp.read_exact(&mut len_rec)?;
        match opener.payload_len(&len_rec).map_err(invalid)? {
            ss::Record::Eof => return Ok(false),
            ss::Record::Payload(n) => {
                if n > MAX_RECORD {
                    return Err(invalid(format!("record of {n} bytes is too large")));
                }
                let mut record = vec![0u8; opener.payload_record_len(n)];
                tcp.read_exact(&mut record)?;
                opener.payload(&record).map_err(invalid)?
            }
        }
    };
    r.plain = plain;
    r.off = 0;
    Ok(!r.plain.is_empty())
}

impl Read for SsStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        if r.off >= r.plain.len() {
            r.plain.clear();
            r.off = 0;
            if !read_record(&mut self.tcp, &mut r)? {
                return Ok(0);
            }
        }
        let n = out.len().min(r.plain.len() - r.off);
        out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
        r.off += n;
        Ok(n)
    }
}

impl Write for SsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        // One record per call, capped at a segment so a record never spans two.
        let n = buf.len().min(MAX_RECORD);
        let mut w = self.w.lock().expect("write side");
        if !w.salt_sent {
            let salt = w.sealer.salt().to_vec();
            self.tcp.write_all(&salt)?;
            w.salt_sent = true;
        }
        let record = w.sealer.seal_record(&buf[..n]).map_err(invalid)?;
        drop(w);
        self.tcp.write_all(&record)?;
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        self.tcp.flush()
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

    fn shutdown_write(&self) -> io::Result<()> {
        // Tell the peer this is a clean end rather than a cut: a zero-length
        // record, then the FIN. Only if the salt went out, or the peer would
        // read a record before the key that decrypts it.
        if let Ok(mut w) = self.w.lock() {
            if w.salt_sent {
                if let Ok(eof) = w.sealer.seal_eof() {
                    if let Ok(mut tcp) = self.tcp.try_clone() {
                        let _ = tcp.write_all(&eof);
                        let _ = tcp.flush();
                    }
                }
            }
        }
        self.tcp.shutdown(Shutdown::Write)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn node(host: &str, port: u16) -> Server {
        Server {
            kind: "Shadowsocks".into(),
            host: host.into(),
            port,
            password: "shadowcore-interop".into(),
            // The script runs this per cipher family.
            method: std::env::var("SHADOWCORE_SS_METHOD")
                .unwrap_or_else(|_| "aes-256-gcm".into()),
            forward: false,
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

        let mut conn = backend.dial("example.com:443").expect("dial");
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
