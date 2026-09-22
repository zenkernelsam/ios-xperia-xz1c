//! Snell's obfuscation, as a transport wrapper: `obfs=http` and `obfs=tls`.
//!
//! Snell's records are already AEAD-framed; what these modes add is a *look*: the connection opens
//! with something a middlebox recognises - a WebSocket upgrade, or a TLS handshake - and every byte
//! after it travels in the same shape. The wrapper sits **under** the record layer (the salt and every
//! record are inside it), which is the order `sing-snell` builds too: `obfs.ClientConn(conn)` first,
//! and `snellv5`'s records on top.
//!
//! The evidence is the same pair as the record layer's:
//!
//! - **`sing-snell/obfs.go`**, whose constants are quoted from Surge's own helpers (`SNObfsHelperHTTP`,
//!   `SGObfsHelperTLS`): the ClientHello's first payload rides in the session-ticket extension at
//!   `0x8e`, its later writes are `17 03 03 | length` application-data records of at most `0x4000`
//!   bytes, and the *server's* hello carries its first payload at `0x6b`;
//! - **the engine's own code**: `-[DLWBackend httpRequstWrap:host:]` for the request and
//!   `sub_10014E168` for the ClientHello, which agree on the layout and differ only in the fingerprint
//!   they present (Surge sends a Firefox user agent, the engine a curl one - neither is read by the
//!   peer, which discards everything up to the end of the head).
//!
//! What is *not* here: the server side. A client is what a node's obfs has to be read by, and the peer
//! for both modes is sing-box's `snell` inbound (see `scripts/interop.sh`).

use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

use super::Server;
use crate::io_util::Stream;

/// The defaults Surge's helpers substitute when the policy carries no `obfs-host` / `obfs-uri`.
const DEFAULT_HTTP_HOST: &str = "bing.com";
const DEFAULT_HTTP_URI: &str = "/";
const DEFAULT_TLS_HOST: &str = "cloudfront.net";

/// How much of the first write the ClientHello's session ticket can carry.
const TLS_HELLO_PAYLOAD_MAX: usize = 0x400;
/// How much one later application-data record carries.
const TLS_RECORD_PAYLOAD_MAX: usize = 0x4000;
/// Where the client's first payload lands in its own hello - the offset the peer skips to.
const TLS_HELLO_PAYLOAD_AT: usize = 0x8e;
/// Where the server's first payload lands in its hello, which is what *this* side skips to.
const TLS_SERVER_HELLO_PAYLOAD_AT: usize = 0x6b;
/// `type(1) | version(2) | length(2)`.
const TLS_RECORD_HEADER: usize = 5;

/// The cipher suites and the trailing extensions of the ClientHello template: fixed bytes, which is
/// the whole point of a template (a real handshake would negotiate; this only has to look like one).
const TLS_CIPHER_SUITES: [u8; 56] = [
    0xc0, 0x2c, 0xc0, 0x30, 0x00, 0x9f, 0xcc, 0xa9, 0xcc, 0xa8, 0xcc, 0xaa, 0xc0, 0x2b, 0xc0, 0x2f,
    0x00, 0x9e, 0xc0, 0x24, 0xc0, 0x28, 0x00, 0x6b, 0xc0, 0x23, 0xc0, 0x27, 0x00, 0x67, 0xc0, 0x0a,
    0xc0, 0x14, 0x00, 0x39, 0xc0, 0x09, 0xc0, 0x13, 0x00, 0x33, 0x00, 0x9d, 0x00, 0x9c, 0x00, 0x3d,
    0x00, 0x3c, 0x00, 0x35, 0x00, 0x2f, 0x00, 0xff,
];

const TLS_EXTENSIONS_TAIL: [u8; 44] = [
    0x00, 0x0b, 0x00, 0x04, 0x03, 0x01, 0x00, 0x02, 0x00, 0x0a, 0x00, 0x0a, 0x00, 0x08, 0x00, 0x1d,
    0x00, 0x17, 0x00, 0x19, 0x00, 0x18, 0x00, 0x0d, 0x00, 0x20, 0x00, 0x1e, 0x06, 0x01, 0x06, 0x02,
    0x06, 0x03, 0x05, 0x01, 0x05, 0x02, 0x05, 0x03, 0x04, 0x01, 0x04, 0x02,
];

const TLS_EXTENSIONS_TAIL_MORE: [u8; 22] = [
    0x04, 0x03, 0x03, 0x01, 0x03, 0x02, 0x03, 0x03, 0x02, 0x01, 0x02, 0x02, 0x02, 0x03, 0x00, 0x16,
    0x00, 0x00, 0x00, 0x17, 0x00, 0x00,
];

/// Which look a node asked for.
#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) enum Mode {
    Http { host: String, uri: String },
    Tls { host: String },
}

/// The obfuscation a node's settings ask for, or `None` for the plain records.
pub(super) fn mode_of(srv: &Server) -> Result<Option<Mode>, String> {
    let host = if srv.obfs_host.is_empty() {
        None
    } else {
        Some(srv.obfs_host.clone())
    };
    match srv.obfs.trim().to_ascii_lowercase().as_str() {
        "" | "none" => Ok(None),
        "http" => Ok(Some(Mode::Http {
            host: host.unwrap_or_else(|| DEFAULT_HTTP_HOST.to_string()),
            uri: if srv.path.is_empty() {
                DEFAULT_HTTP_URI.to_string()
            } else {
                srv.path.clone()
            },
        })),
        "tls" => Ok(Some(Mode::Tls {
            host: host.unwrap_or_else(|| DEFAULT_TLS_HOST.to_string()),
        })),
        other => Err(format!(
            "Snell obfs={other} is not a mode: the two are http and tls"
        )),
    }
}

impl Mode {
    /// The name a log or an error would use.
    pub(super) fn name(&self) -> &'static str {
        match self {
            Mode::Http { .. } => "http",
            Mode::Tls { .. } => "tls",
        }
    }
}

/// One direction's write state: the hello goes out once, and what the transport would not take is
/// kept rather than lost (the relay above calls back for it).
struct WriteState {
    out: Vec<u8>,
    off: usize,
    hello: bool,
}

/// One direction's read state. The two modes differ in what the peer's first bytes look like, and
/// both are read a piece at a time: the transport underneath is non-blocking, so a skip, a length and
/// a payload can each end in the middle.
struct ReadState {
    /// Plaintext read ahead of the caller - the tail of the chunk that carried the end of the head.
    plain: Vec<u8>,
    plain_off: usize,
    /// The TLS side: how many bytes of the peer's hello preamble are still to be skipped, whether the
    /// two length bytes are in hand, and how much of the current record is still to come.
    step: Step,
    /// The HTTP side: how much of the terminator has matched.
    matched: usize,
    head_done: bool,
}

#[derive(Clone, Copy)]
enum Step {
    /// Skipping the peer's first message before its payload - a TLS hello's fixed prefix.
    Skip(usize),
    /// Reading the two length bytes: how many are in hand, and the first one.
    Length(u8, u8),
    /// Reading a record's payload: how many bytes are still to come.
    Payload(usize),
}

/// A connection whose first bytes look like something else, with the record layer running inside it.
pub(super) struct Obfs {
    transport: Box<dyn Stream>,
    mode: Mode,
    w: Arc<Mutex<WriteState>>,
    r: Arc<Mutex<ReadState>>,
}

impl Obfs {
    pub(super) fn new(transport: Box<dyn Stream>, mode: Mode) -> Obfs {
        // The TLS side's first record is the peer's hello, whose payload sits behind a fixed prefix;
        // every record after it starts with the usual five-byte header.
        let first_step = match mode {
            Mode::Tls { .. } => Step::Skip(TLS_SERVER_HELLO_PAYLOAD_AT - 2),
            Mode::Http { .. } => Step::Skip(0),
        };
        Obfs {
            transport,
            mode,
            w: Arc::new(Mutex::new(WriteState {
                out: Vec::new(),
                off: 0,
                hello: false,
            })),
            r: Arc::new(Mutex::new(ReadState {
                plain: Vec::new(),
                plain_off: 0,
                step: first_step,
                matched: 0,
                head_done: false,
            })),
        }
    }

    /// Put everything queued on the wire, keeping whatever the transport would not take.
    fn push(transport: &mut dyn Stream, state: &mut WriteState) -> io::Result<()> {
        while state.off < state.out.len() {
            match transport.write(&state.out[state.off..]) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::WriteZero,
                        "snell: the node closed during an obfuscated write",
                    ))
                }
                Ok(n) => state.off += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
                Err(e) => return Err(e),
            }
        }
        state.out.clear();
        state.off = 0;
        Ok(())
    }
}

impl Read for Obfs {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        loop {
            if r.plain_off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.plain_off);
                out[..n].copy_from_slice(&r.plain[r.plain_off..r.plain_off + n]);
                r.plain_off += n;
                if r.plain_off == r.plain.len() {
                    r.plain.clear();
                    r.plain_off = 0;
                }
                return Ok(n);
            }
            match &self.mode {
                // The request's answer has a head of its own: it is scanned for its end and dropped,
                // and everything after it is the stream as it is.
                Mode::Http { .. } => {
                    if r.head_done {
                        return self.transport.read(out);
                    }
                    let mut chunk = [0u8; 512];
                    let n = self.transport.read(&mut chunk)?;
                    if n == 0 {
                        return Ok(0);
                    }
                    // Walk the chunk, counting the terminator: what is left of it once the head ends
                    // is payload, so the scan cannot be thrown away with the head.
                    let mut end = None;
                    for (index, byte) in chunk[..n].iter().enumerate() {
                        if *byte == b"\r\n\r\n"[r.matched.min(3)] {
                            r.matched += 1;
                            if r.matched == 4 {
                                end = Some(index + 1);
                                break;
                            }
                        } else if *byte == b'\r' {
                            r.matched = 1;
                        } else {
                            r.matched = 0;
                        }
                    }
                    if let Some(end) = end {
                        r.head_done = true;
                        r.plain.extend_from_slice(&chunk[end..n]);
                    }
                }
                Mode::Tls { .. } => {
                    // A TLS record: skip to the length, then take the payload.
                    let step = r.step;
                    match step {
                        Step::Skip(mut left) => {
                            if left == 0 {
                                r.step = Step::Length(0, 0);
                                continue;
                            }
                            let mut scratch = [0u8; 256];
                            let want = left.min(scratch.len());
                            let n = self.transport.read(&mut scratch[..want])?;
                            if n == 0 {
                                return Ok(0);
                            }
                            left -= n;
                            // The progress is recorded before the next read, because that one can
                            // come back `WouldBlock` and the caller resumes from where this left off.
                            r.step = if left == 0 {
                                Step::Length(0, 0)
                            } else {
                                Step::Skip(left)
                            };
                        }
                        Step::Length(have, first) => {
                            let mut one = [0u8; 1];
                            if have == 0 {
                                let n = self.transport.read(&mut one)?;
                                if n == 0 {
                                    return Ok(0);
                                }
                                r.step = Step::Length(1, one[0]);
                            } else {
                                let n = self.transport.read(&mut one)?;
                                if n == 0 {
                                    return Ok(0);
                                }
                                let length = u16::from_be_bytes([first, one[0]]) as usize;
                                r.step = if length == 0 {
                                    Step::Skip(TLS_RECORD_HEADER - 2)
                                } else {
                                    Step::Payload(length)
                                };
                            }
                        }
                        Step::Payload(mut left) => {
                            let want = left.min(out.len());
                            let n = self.transport.read(&mut out[..want])?;
                            if n == 0 && left > 0 {
                                return Ok(0);
                            }
                            left -= n;
                            r.step = if left == 0 {
                                Step::Skip(TLS_RECORD_HEADER - 2)
                            } else {
                                Step::Payload(left)
                            };
                            if n > 0 {
                                return Ok(n);
                            }
                        }
                    }
                }
            }
        }
    }
}

impl Write for Obfs {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut w = self.w.lock().expect("write side");
        if !w.out.is_empty() {
            Self::push(&mut *self.transport, &mut w)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        let mode = self.mode.clone();
        if !w.hello {
            w.hello = true;
            let first = match mode {
                Mode::Http { host, uri } => {
                    // One request, with the whole first packet as its body, and nothing after it.
                    let head = format!(
                        "GET {uri} HTTP/1.1\r\nHost: {host}\r\nUser-Agent: {}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nContent-Length: {}\r\nSec-WebSocket-Key: {}\r\n\r\n",
                        user_agent(),
                        buf.len(),
                        websocket_key(),
                    );
                    let mut all = head.into_bytes();
                    all.extend_from_slice(buf);
                    w.out = all;
                    w.off = 0;
                    Self::push(&mut *self.transport, &mut w)?;
                    return Ok(buf.len());
                }
                Mode::Tls { host } => client_hello(&host, buf),
            };
            w.out = first;
            w.off = 0;
            Self::push(&mut *self.transport, &mut w)?;
            return Ok(buf.len());
        }
        // Everything after the hello: the TLS side wraps it in application-data records, and the
        // HTTP side sends it as it is - the request's body was the whole first packet, and that is
        // what `Content-Length` said.
        if matches!(self.mode, Mode::Http { .. }) {
            return self.transport.write(buf);
        }
        let mut all = Vec::with_capacity(buf.len() + 5 * (buf.len() / TLS_RECORD_PAYLOAD_MAX + 1));
        let mut rest = buf;
        while !rest.is_empty() {
            let n = rest.len().min(TLS_RECORD_PAYLOAD_MAX);
            all.extend_from_slice(&[0x17, 0x03, 0x03]);
            all.extend_from_slice(&(n as u16).to_be_bytes());
            all.extend_from_slice(&rest[..n]);
            rest = &rest[n..];
        }
        w.out = all;
        w.off = 0;
        Self::push(&mut *self.transport, &mut w)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut w = self.w.lock().expect("write side");
        Self::push(&mut *self.transport, &mut w)
    }
}

/// The ClientHello template, filled in for one connection: the current time, fresh randomness, the
/// obfs hostname as the server name, and the first `0x400` bytes of the stream as a session ticket -
/// which is where the peer reads them from.
fn client_hello(host: &str, buf: &[u8]) -> Vec<u8> {
    let first = &buf[..buf.len().min(TLS_HELLO_PAYLOAD_MAX)];
    let mut random = [0u8; 28];
    let mut session_id = [0u8; 32];
    getrandom::fill(&mut random).ok();
    getrandom::fill(&mut session_id).ok();
    let mut out = Vec::with_capacity(TLS_HELLO_PAYLOAD_AT + host.len() + first.len() + 64);
    out.extend_from_slice(&[0x16, 0x03, 0x01]);
    out.extend_from_slice(&((0xd4 + host.len() + first.len()) as u16).to_be_bytes());
    out.extend_from_slice(&[0x01, 0x00]);
    out.extend_from_slice(&((0xd0 + host.len() + first.len()) as u16).to_be_bytes());
    out.extend_from_slice(&[0x03, 0x03]);
    out.extend_from_slice(&(now_secs() as u32).to_be_bytes());
    out.extend_from_slice(&random);
    out.push(0x20);
    out.extend_from_slice(&session_id);
    out.extend_from_slice(&0x0038u16.to_be_bytes());
    out.extend_from_slice(&TLS_CIPHER_SUITES);
    out.extend_from_slice(&[0x01, 0x00]);
    out.extend_from_slice(&((0x4f + host.len() + first.len()) as u16).to_be_bytes());
    // The session ticket extension, which is the payload's own carriage.
    out.extend_from_slice(&0x0023u16.to_be_bytes());
    out.extend_from_slice(&(first.len() as u16).to_be_bytes());
    out.extend_from_slice(first);
    // The server name, which is the name the connection pretends to ask for.
    out.extend_from_slice(&0x0000u16.to_be_bytes());
    out.extend_from_slice(&((host.len() + 5) as u16).to_be_bytes());
    out.extend_from_slice(&((host.len() + 3) as u16).to_be_bytes());
    out.push(0x00);
    out.extend_from_slice(&(host.len() as u16).to_be_bytes());
    out.extend_from_slice(host.as_bytes());
    out.extend_from_slice(&TLS_EXTENSIONS_TAIL);
    out.extend_from_slice(&TLS_EXTENSIONS_TAIL_MORE);
    // And the rest of the first write as ordinary records.
    let mut rest = &buf[first.len()..];
    while !rest.is_empty() {
        let n = rest.len().min(TLS_RECORD_PAYLOAD_MAX);
        out.extend_from_slice(&[0x17, 0x03, 0x03]);
        out.extend_from_slice(&(n as u16).to_be_bytes());
        out.extend_from_slice(&rest[..n]);
        rest = &rest[n..];
    }
    out
}

/// The user agent the request presents. Surge sends a Firefox one and the engine a curl one; neither
/// is read by the peer, which discards the head without looking at it, so what matters is only that it
/// looks like a browser.
fn user_agent() -> String {
    let mut pick = [0u8; 2];
    getrandom::fill(&mut pick).ok();
    format!(
        "Mozilla/5.0 (Macintosh; Intel Mac OS X 10.{}; rv:64.0) Gecko/20100101 Firefox/{}.0",
        9 + pick[0] % 6,
        22 + pick[1] % 43
    )
}

/// The one header a real upgrade carries that has to look random: 16 bytes, base64.
fn websocket_key() -> String {
    let mut key = [0u8; 16];
    getrandom::fill(&mut key).ok();
    base64(&key)
}

/// Base64, standard alphabet with padding - the one place in this tree that needs it, so it is ten
/// lines here rather than a dependency.
fn base64(data: &[u8]) -> String {
    const ALPHABET: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::with_capacity(data.len().div_ceil(3) * 4);
    for chunk in data.chunks(3) {
        let b = [
            chunk[0],
            *chunk.get(1).unwrap_or(&0),
            *chunk.get(2).unwrap_or(&0),
        ];
        let triple = ((b[0] as u32) << 16) | ((b[1] as u32) << 8) | b[2] as u32;
        out.push(ALPHABET[(triple >> 18) as usize & 0x3f] as char);
        out.push(ALPHABET[(triple >> 12) as usize & 0x3f] as char);
        out.push(if chunk.len() > 1 {
            ALPHABET[(triple >> 6) as usize & 0x3f] as char
        } else {
            '='
        });
        out.push(if chunk.len() > 2 {
            ALPHABET[triple as usize & 0x3f] as char
        } else {
            '='
        });
    }
    out
}

fn now_secs() -> u64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

impl Stream for Obfs {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Obfs {
            transport: self.transport.dup()?,
            mode: self.mode.clone(),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.transport.set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // The two directions have a lock each, so the transport underneath decides - as it does for
        // the record layer on top.
        self.transport.shareable_across_threads()
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        self.transport.socket()
    }

    fn wants_write(&self) -> bool {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        queued || self.transport.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // Blocking first, so anything still queued goes out before the socket is shut rather than
        // behind it. The push needs a duplicate because this method only has `&self`.
        let _ = self.transport.set_nonblocking(false);
        if let Ok(mut guard) = self.w.lock() {
            let w: &mut WriteState = &mut guard;
            if let Ok(mut transport) = self.transport.dup() {
                let _ = Self::push(&mut *transport, w);
            }
        }
        self.transport.shutdown_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A transport that keeps what is written and hands back what it is given, in pieces: the partial
    /// paths are where a state machine like this one goes wrong, so the tests can make every step
    /// straddle a read.
    #[derive(Default)]
    struct WireState {
        written: Vec<u8>,
        read: Vec<u8>,
        /// Whether to answer `WouldBlock` once before each hand-back.
        stall: bool,
        stalled: bool,
    }

    struct Wire(Arc<Mutex<WireState>>, usize);

    impl Read for Wire {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            let mut state = self.0.lock().expect("test wire");
            if state.stall && !state.stalled {
                state.stalled = true;
                return Err(io::ErrorKind::WouldBlock.into());
            }
            state.stalled = false;
            let n = out.len().min(self.1.max(1)).min(state.read.len());
            out[..n].copy_from_slice(&state.read[..n]);
            state.read.drain(..n);
            Ok(n)
        }
    }

    impl Write for Wire {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.0
                .lock()
                .expect("test wire")
                .written
                .extend_from_slice(buf);
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    impl Stream for Wire {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Wire(Arc::clone(&self.0), self.1)))
        }
    }

    fn http_mode() -> Mode {
        Mode::Http {
            host: DEFAULT_HTTP_HOST.into(),
            uri: DEFAULT_HTTP_URI.into(),
        }
    }

    fn tls_mode() -> Mode {
        Mode::Tls {
            host: DEFAULT_TLS_HOST.into(),
        }
    }

    fn obfs(mode: Mode, chunk: usize, feed: &[u8]) -> (Obfs, Arc<Mutex<WireState>>) {
        let state = Arc::new(Mutex::new(WireState {
            read: feed.to_vec(),
            ..WireState::default()
        }));
        let wrapper = Obfs::new(Box::new(Wire(Arc::clone(&state), chunk)), mode);
        (wrapper, state)
    }

    /// The request is the one Surge writes: one GET whose body is the whole first packet, and nothing
    /// after it is wrapped - `Content-Length` is what says where the body ends.
    #[test]
    fn the_http_request_carries_the_first_packet_as_its_body() {
        let (mut wrapper, state) = obfs(http_mode(), 64, &[]);
        let first = b"salt-and-a-record";
        assert_eq!(wrapper.write(first).expect("write"), first.len());
        wrapper.write_all(b"second").expect("write");
        let written = state.lock().expect("wire").written.clone();

        let head_end = written
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .expect("the blank line")
            + 4;
        let head = String::from_utf8(written[..head_end].to_vec()).expect("ascii");
        assert!(head.starts_with("GET / HTTP/1.1\r\n"), "got: {head}");
        assert!(head.contains("Host: bing.com\r\n"), "got: {head}");
        assert!(
            head.contains(&format!("Content-Length: {}", first.len())),
            "the body is the first packet: {head}"
        );
        assert_eq!(
            &written[head_end..],
            b"salt-and-a-recordsecond",
            "nothing after it is wrapped"
        );
    }

    /// The ClientHello puts the first payload exactly where the peer looks for it: the session
    /// ticket's length at 0x8c and the payload at 0x8e. A later write is an application-data record.
    #[test]
    fn the_tls_hello_puts_the_payload_where_the_peer_reads_it() {
        let (mut wrapper, state) = obfs(tls_mode(), 64, &[]);
        let first = b"salt!";
        assert_eq!(wrapper.write(first).expect("write"), first.len());
        wrapper.write_all(b"later").expect("write");
        let written = state.lock().expect("wire").written.clone();

        assert_eq!(written[0], 0x16, "a handshake record");
        assert_eq!(&written[..3], &[0x16, 0x03, 0x01]);
        assert_eq!(written[5], 0x01, "a ClientHello");
        assert_eq!(
            &written[TLS_HELLO_PAYLOAD_AT - 2..TLS_HELLO_PAYLOAD_AT],
            &(first.len() as u16).to_be_bytes(),
            "the session ticket says how much it carries"
        );
        assert_eq!(
            &written[TLS_HELLO_PAYLOAD_AT..TLS_HELLO_PAYLOAD_AT + first.len()],
            first
        );
        // What follows the hello is the next write, as application data. The hello's own length is in
        // its record header, so where it ends is known rather than searched for.
        let hello_end = 5 + u16::from_be_bytes([written[3], written[4]]) as usize;
        let after = &written[hello_end..];
        assert_eq!(
            &after[..3],
            &[0x17, 0x03, 0x03],
            "an application-data record"
        );
        assert_eq!(
            u16::from_be_bytes([after[3], after[4]]) as usize,
            b"later".len()
        );
        assert_eq!(&after[5..5 + b"later".len()], b"later");
    }

    /// The head the peer answers with is dropped whatever it says, and the stream starts right after
    /// its blank line - including when the terminator straddles two reads.
    #[test]
    fn the_http_head_is_skipped_wherever_it_ends() {
        let mut feed = Vec::new();
        feed.extend_from_slice(b"HTTP/1.1 101 Switching Protocols\r\nServer: nginx\r\n");
        feed.extend_from_slice(b"\r\n");
        feed.extend_from_slice(b"the-node's-first-record");
        for chunk in [1, 3, 64] {
            let (mut wrapper, _state) = obfs(http_mode(), chunk, &feed);
            let mut got = Vec::new();
            let mut buf = [0u8; 8];
            loop {
                let n = wrapper.read(&mut buf).expect("read");
                if n == 0 {
                    break;
                }
                got.extend_from_slice(&buf[..n]);
            }
            assert_eq!(got, b"the-node's-first-record", "in {chunk}-byte reads");
        }
    }

    /// The server's hello is skipped to its payload, and every record after it is a header and a
    /// payload - with reads that do not line up with either.
    #[test]
    fn the_tls_records_are_read_out_of_a_stream_that_does_not_line_up() {
        let mut feed = vec![0u8; TLS_SERVER_HELLO_PAYLOAD_AT - 2];
        let first = b"the-node's-first-record";
        feed.extend_from_slice(&(first.len() as u16).to_be_bytes());
        feed.extend_from_slice(first);
        let second = b"and the second one";
        feed.extend_from_slice(&[0x17, 0x03, 0x03]);
        feed.extend_from_slice(&(second.len() as u16).to_be_bytes());
        feed.extend_from_slice(second);

        for chunk in [1, 5, 64] {
            let (mut wrapper, _state) = obfs(tls_mode(), chunk, &feed);
            let mut got = Vec::new();
            let mut buf = [0u8; 7];
            loop {
                let n = wrapper.read(&mut buf).expect("read");
                if n == 0 {
                    break;
                }
                got.extend_from_slice(&buf[..n]);
            }
            assert_eq!(
                got, b"the-node's-first-recordand the second one",
                "in {chunk}-byte reads"
            );
        }
    }

    /// A transport that says `WouldBlock` between pieces leaves the state machine where it was, and
    /// the next call carries on rather than losing its place.
    #[test]
    fn a_stalled_transport_does_not_lose_the_state() {
        let mut feed = vec![0u8; TLS_SERVER_HELLO_PAYLOAD_AT - 2];
        feed.extend_from_slice(&5u16.to_be_bytes());
        feed.extend_from_slice(b"hello");
        let (mut wrapper, state) = obfs(tls_mode(), 3, &feed);
        state.lock().expect("wire").stall = true;
        let mut got = Vec::new();
        let mut buf = [0u8; 8];
        // A transport that stalls before every hand-back means one call makes one step, so the budget
        // is per byte skipped rather than per byte returned.
        for _ in 0..500 {
            match wrapper.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => continue,
                Err(e) => panic!("read: {e}"),
            }
        }
        assert_eq!(got, b"hello");
    }

    /// Only two modes exist, and both defaults are Surge's own.
    #[test]
    fn the_modes_are_the_two_surge_has_and_the_rest_is_refused() {
        let mut srv = Server::default();
        assert!(mode_of(&srv).expect("none").is_none());
        srv.obfs = "http".into();
        assert_eq!(
            mode_of(&srv).expect("http"),
            Some(Mode::Http {
                host: DEFAULT_HTTP_HOST.into(),
                uri: DEFAULT_HTTP_URI.into()
            })
        );
        srv.obfs = "TLS".into();
        assert_eq!(
            mode_of(&srv).expect("tls"),
            Some(Mode::Tls {
                host: DEFAULT_TLS_HOST.into()
            }),
            "the keyword is read the way a config writes it"
        );
        srv.obfs_host = "www.example.com".into();
        srv.path = "/ws".into();
        assert_eq!(
            mode_of(&srv).expect("tls"),
            Some(Mode::Tls {
                host: "www.example.com".into()
            })
        );
        srv.obfs = "http".into();
        assert_eq!(
            mode_of(&srv).expect("http"),
            Some(Mode::Http {
                host: "www.example.com".into(),
                uri: "/ws".into()
            })
        );
        srv.obfs = "quic".into();
        assert!(mode_of(&srv).is_err(), "there are only two");
    }
}
