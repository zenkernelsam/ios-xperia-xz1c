//! The shared HTTP-request obfs layer — `-[DLWBackend httpRequstWrap:]` and
//! `httpResponseParse:` cloned once for every backend whose `obfs` name is
//! `ws`, `websocket`, `wss`, or `httpupgrade`.
//!
//! Wire contract (from the decompiled writer and the llhttp callback
//! `sub_1000AF2DC`):
//!
//! - The request is a `GET` upgrade — for `ws`/`websocket`/`wss` with the
//!   full WebSocket handshake block, for `httpupgrade` the bare two-line
//!   upgrade:
//!   ```text
//!   GET {path|/} HTTP/1.1\r\n
//!   Host: {randomHost}{:port}\r\n
//!   {K: V\r\n}*                                   obfsParams.headers
//!   User-Agent: curl/7.{r0}.{r1}\r\n              unless a UA header exists
//!   Content-Length: {n}\r\n                       only when a payload rides along
//!   Upgrade: websocket\r\nConnection: Upgrade\r\n
//!   Sec-WebSocket-Key: {b64(16B)}\r\nSec-WebSocket-Version: 13\r\n
//!   \r\n
//!   ```
//! - The `Host` line omits `:port` when the port is 80, or 443 under backend
//!   TLS — the author's `finalPort`/`supportsBackendTLS` branch — and when a
//!   global skip rule is set (not exposed here, always false today).
//! - The response is llhttp-parsed: status 101 or 200 accepts (VMess accepts
//!   anything), anything else or a parse error rejects. Bytes after the
//!   header terminator stay in the buffer — they already belong to the
//!   encrypted stream.

use super::Server;
use std::sync::OnceLock;

/// The parsed response verdict — `httpResponseParse:`'s 1/0/2.
pub enum Response {
    /// Accepted; `consumed` counts header bytes, the tail belongs to the
    /// encrypted stream.
    Done { consumed: usize },
    /// Headers incomplete — feed more bytes.
    Need,
    /// Malformed response or a status the backend does not accept.
    Reject,
}

/// `randomHost`: a pick from the server's random-host list when it has one,
/// else `peer`, else the node address.
pub(crate) fn random_host(srv: &Server) -> String {
    if !srv.random_hosts.is_empty() {
        let i = (getrandom::u32().unwrap_or(0) as usize) % srv.random_hosts.len();
        srv.random_hosts[i].clone()
    } else if !srv.peer.is_empty() {
        srv.peer.clone()
    } else {
        srv.host.clone()
    }
}

/// `obfsParams.headers` — `Server::obfs_headers` resolves the
/// `parseDictionary:` arms: structured `headers`, or a flat dict on an
/// HTTP-family obfs. `Host` never appears here — it promoted to `obfsHost`.
pub(crate) fn headers(srv: &Server) -> Vec<(String, String)> {
    srv.obfs_headers()
}

/// Build the HTTP upgrade request — `httpRequstWrap:host:` verbatim.
///
/// `payload_len` mirrors the `a3` argument: `Some(n)` emits
/// `Content-Length: n` (payload rides inside the request), `None` leaves the
/// header out (the bare handshake Brook sends before its stream).
/// `httpupgrade` selects the two-line upgrade block; `tls` is
/// `supportsBackendTLS` for the 443 port-elision rule.
pub fn request_wrap(
    srv: &Server,
    tls: bool,
    httpupgrade: bool,
    payload_len: Option<usize>,
) -> Vec<u8> {
    request_wrap_skip(
        srv,
        tls,
        httpupgrade,
        payload_len,
        crate::rules::skip_http_host_port(),
    )
}

/// `request_wrap` with the `skipHTTPHostPort` arm made explicit — the
/// production read is the `[DLWRuleManager shared]` flag; tests pin it
/// here rather than race on the process singleton.
fn request_wrap_skip(
    srv: &Server,
    tls: bool,
    httpupgrade: bool,
    payload_len: Option<usize>,
    skip_port: bool,
) -> Vec<u8> {
    // Path: the server's, forced to start with '/', defaulting to '/'.
    let mut path = if srv.path.is_empty() {
        "/".to_string()
    } else if srv.path.starts_with('/') {
        srv.path.clone()
    } else {
        format!("/{}", srv.path)
    };
    // Host header: randomHost, then the port suffix rules — a host string
    // containing ':' is bracketed verbatim (the binary applies no
    // is-an-IP check); the port rides unless the `skip-http-host-port`
    // rule says no (default true), it is 443 under backend TLS, or 80
    // without it.
    let mut host = random_host(srv);
    if host.contains(':') {
        host = format!("[{host}]");
    }
    let bare = if tls { srv.port == 443 } else { srv.port == 80 };
    if !bare && !skip_port {
        host = format!("{host}:{}", srv.port);
    }

    let mut out = String::new();
    out.push_str(&format!("GET {path} HTTP/1.1\r\nHost: {host}\r\n"));
    let hs = headers(srv);
    // `sub_1000AD438`: empty keys and any `Host` entry are dropped (the
    // template's own Host line already ran); `User-Agent` detection is a
    // case-insensitive compare.
    let mut has_ua = false;
    for (k, v) in &hs {
        if k.is_empty() || k.eq_ignore_ascii_case("Host") {
            continue;
        }
        out.push_str(&format!("{k}: {v}\r\n"));
        has_ua |= k.eq_ignore_ascii_case("User-Agent");
    }
    if !has_ua {
        // `dword_100801550`/`dword_100801554`: rolled once per process, then
        // sticky for every wrap that follows.
        static DICE: OnceLock<(u32, u32)> = OnceLock::new();
        let (a, b) = *DICE.get_or_init(|| {
            (
                getrandom::u32().unwrap_or(0) % 0x43,
                getrandom::u32().unwrap_or(0) % 2,
            )
        });
        out.push_str(&format!("User-Agent: curl/7.{a}.{b}\r\n"));
    }
    if let Some(n) = payload_len {
        out.push_str(&format!("Content-Length: {n}\r\n"));
    }
    if httpupgrade {
        out.push_str("Upgrade: websocket\r\nConnection: Upgrade\r\n\r\n");
    } else {
        let mut key = [0u8; 16];
        let _ = getrandom::fill(&mut key);
        out.push_str(&format!(
            "Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: {}\r\nSec-WebSocket-Version: 13\r\n\r\n",
            base64_encode(&key)
        ));
    }
    path.shrink_to_fit();
    out.into_bytes()
}

/// Minimal base64 for the 16-byte WebSocket key — the same alphabet and
/// padding `base64EncodedStringWithOptions:0` produces.
pub(crate) fn base64_encode(b: &[u8]) -> String {
    const A: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::new();
    for c in b.chunks(3) {
        let n = c.len();
        let w = c.iter().fold(0u32, |w, &x| (w << 8) | x as u32) << (8 * (3 - n));
        for i in 0..4 {
            out.push(if i <= n {
                A[((w >> (18 - 6 * i)) & 63) as usize] as char
            } else {
                '='
            });
        }
    }
    out
}

/// `base64_encode_common(…, variant=1, pad=0)` — the URL-safe alphabet with no
/// padding. The ws early-data channel encodes the first request bytes with it
/// (`?ed=` path append or the `Sec-WebSocket-Protocol` header value).
pub(crate) fn base64url_nopad(b: &[u8]) -> String {
    const A: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    let mut out = String::new();
    for c in b.chunks(3) {
        let n = c.len();
        let w = c.iter().fold(0u32, |w, &x| (w << 8) | x as u32) << (8 * (3 - n));
        for i in 0..=n {
            out.push(A[((w >> (18 - 6 * i)) & 63) as usize] as char);
        }
    }
    out
}

/// Parse an obfs HTTP response — `httpResponseParse:length:processed:`.
///
/// `accept_any` is the VMess branch (`objc_opt_isKindOfClass DLWVmessBackend`
/// makes status-anything a 2): every other backend takes only 101/200.
pub fn response_parse(buf: &[u8], accept_any: bool) -> Response {
    // llhttp rejects a response that does not start an HTTP version; a short
    // prefix that could still become one is just incomplete.
    const PRE: &[u8] = b"HTTP/";
    if buf.len() < PRE.len() {
        return if PRE.starts_with(buf) {
            Response::Need
        } else {
            Response::Reject
        };
    }
    if !buf.starts_with(PRE) {
        return Response::Reject;
    }
    // The status line must complete before the code is known.
    let Some(eol) = find(buf, b"\r\n") else {
        return Response::Need;
    };
    let line = &buf[..eol];
    let mut it = line.split(|&b| b == b' ');
    let _version = it.next();
    let code: u32 = match it.next().and_then(|s| std::str::from_utf8(s).ok()) {
        Some(s) => match s.parse() {
            Ok(c) => c,
            Err(_) => return Response::Reject,
        },
        None => return Response::Reject,
    };
    if !(accept_any || code == 101 || code == 200) {
        return Response::Reject;
    }
    // Headers complete at the empty line; everything past it is stream bytes.
    match find(buf, b"\r\n\r\n") {
        Some(i) => Response::Done { consumed: i + 4 },
        None => Response::Need,
    }
}

fn find(hay: &[u8], needle: &[u8]) -> Option<usize> {
    hay.windows(needle.len()).position(|w| w == needle)
}

/// The `backendHandshake` flag-0x20/0x40000 prologue: `httpRequstWrap(0)`
/// out, then `httpResponseParse` until the response completes. The bytes
/// that followed the headers come back so the caller can keep them on the
/// stream. `accept_any` is the `isKindOfClass DLWVmessBackend` rule — VMess
/// and VLESS take any status, everyone else takes 101/200 only.
pub(crate) fn handshake(
    io: Box<dyn crate::io_util::Stream>,
    srv: &Server,
    tls: bool,
    accept_any: bool,
) -> std::io::Result<(Box<dyn crate::io_util::Stream>, Vec<u8>)> {
    handshake_with(io, &request_wrap(srv, tls, true, None), accept_any)
}

/// `handshake` with caller-built request bytes — the `httpRequstWrap:&buf`
/// form where the protocol head rides as the request body (VMess `obfs=http`)
/// is the same prologue with a different wrap.
pub(crate) fn handshake_with(
    mut io: Box<dyn crate::io_util::Stream>,
    wrap: &[u8],
    accept_any: bool,
) -> std::io::Result<(Box<dyn crate::io_util::Stream>, Vec<u8>)> {
    use std::io::{Read, Write};
    io.write_all(wrap)?;
    io.flush()?;
    let mut buf = Vec::with_capacity(1024);
    let mut tmp = [0u8; 8192];
    loop {
        match response_parse(&buf, accept_any) {
            Response::Done { consumed } => {
                buf.drain(..consumed);
                return Ok((io, buf));
            }
            Response::Reject => {
                return Err(std::io::Error::new(
                    std::io::ErrorKind::InvalidData,
                    "obfs: http response rejected",
                ));
            }
            Response::Need => {}
        }
        if buf.len() >= 65536 {
            return Err(std::io::Error::new(
                std::io::ErrorKind::InvalidData,
                "obfs: response headers too long",
            ));
        }
        match io.read(&mut tmp) {
            Ok(0) => {
                return Err(std::io::Error::new(
                    std::io::ErrorKind::InvalidData,
                    "obfs: connection closed inside the http handshake",
                ));
            }
            Ok(n) => buf.extend_from_slice(&tmp[..n]),
            Err(e) => return Err(e),
        }
    }
}

/// The `obfs=http` read side — `backendParseData`'s lazy `httpResponseParse`
/// under `flags & 8 && !(flags & 4)`. The server prepends its response
/// headers to the first upstream data rather than answering the request
/// eagerly, so the strip cannot block at dial time: it consumes the
/// prologue whenever bytes arrive (flag 4 — "response consumed"), and the
/// stream is raw from then on. Writes pass through — the one wrap this
/// transport emits is the request head's, done before the stream exists.
pub(crate) struct ResponseStrip {
    io: Box<dyn crate::io_util::Stream>,
    accept_any: bool,
    strip: ResponseStripState,
}

impl ResponseStrip {
    pub(crate) fn new(io: Box<dyn crate::io_util::Stream>, accept_any: bool) -> ResponseStrip {
        ResponseStrip {
            io,
            accept_any,
            strip: ResponseStripState::new(),
        }
    }
}

impl std::io::Read for ResponseStrip {
    fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
        strip_read(&mut self.io, &mut self.strip, self.accept_any, out)
    }
}

impl std::io::Write for ResponseStrip {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        self.io.write(buf)
    }
    fn flush(&mut self) -> std::io::Result<()> {
        self.io.flush()
    }
}

impl crate::io_util::Stream for ResponseStrip {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io.shareable_across_threads()
    }

    fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
        let mut d = ResponseStrip::new(self.io.dup()?, self.accept_any);
        d.strip.buf = self.strip.buf[self.strip.off..].to_vec();
        d.strip.done = self.strip.done;
        Ok(Box::new(d))
    }
    fn set_nonblocking(&self, on: bool) -> std::io::Result<()> {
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
    ) -> std::io::Result<()> {
        self.io.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.io.wants_write()
    }
    fn shutdown_write(&self) -> std::io::Result<()> {
        self.io.shutdown_write()
    }
    fn kill(&self) -> std::io::Result<()> {
        self.io.kill()
    }
}

/// `obfs=http` on `DLWSSBackend` — flag 4: the FIRST ciphertext (the
/// handshake buffer: encrypted address + pending data) is wrapped in
/// `httpRequstWrap:host:` as the GET body, flag 2 marks it sent, and every
/// write after that is raw (`backendWriteData` has no flag-4 branch). The
/// read side is the same lazy `httpResponseParse` strip as `ResponseStrip`,
/// but `accept_any` is false — `DLWSSBackend` is not the VMess class, so
/// only status 101/200 passes.
pub(crate) struct HttpWrap {
    io: Box<dyn crate::io_util::Stream>,
    srv: Server,
    tls: bool,
    accept_any: bool,
    wrote: bool,
    /// The wrapped request not yet fully on the wire — same queue as
    /// `TlsObfs`'s, for the same nonblocking reason.
    out: Vec<u8>,
    out_off: usize,
    strip: ResponseStripState,
}

/// The strip fields `ResponseStrip` and `HttpWrap` share — one state
/// machine, two owners.
struct ResponseStripState {
    buf: Vec<u8>,
    off: usize,
    done: bool,
}

impl ResponseStripState {
    fn new() -> ResponseStripState {
        ResponseStripState {
            buf: Vec::with_capacity(1024),
            off: 0,
            done: false,
        }
    }
}

impl HttpWrap {
    pub(crate) fn new(
        io: Box<dyn crate::io_util::Stream>,
        srv: &Server,
        tls: bool,
        accept_any: bool,
    ) -> HttpWrap {
        HttpWrap {
            io,
            srv: srv.clone(),
            tls,
            accept_any,
            wrote: false,
            out: Vec::new(),
            out_off: 0,
            strip: ResponseStripState::new(),
        }
    }
}

impl std::io::Read for HttpWrap {
    fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
        strip_read(&mut self.io, &mut self.strip, self.accept_any, out)
    }
}

impl std::io::Write for HttpWrap {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        use std::io::ErrorKind::WouldBlock;
        if buf.is_empty() {
            return Ok(0);
        }
        if !self.out.is_empty() {
            drain(&mut *self.io, &mut self.out, &mut self.out_off)?;
        }
        if !self.out.is_empty() {
            return Err(WouldBlock.into());
        }
        if !self.wrote {
            self.wrote = true;
            let mut wrap = request_wrap(&self.srv, self.tls, false, Some(buf.len()));
            wrap.extend_from_slice(buf);
            self.out.extend_from_slice(&wrap);
            drain(&mut *self.io, &mut self.out, &mut self.out_off)?;
            return Ok(buf.len());
        }
        self.io.write(buf)
    }
    fn flush(&mut self) -> std::io::Result<()> {
        drain(&mut *self.io, &mut self.out, &mut self.out_off)?;
        self.io.flush()
    }
}

impl crate::io_util::Stream for HttpWrap {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io.shareable_across_threads()
    }

    fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
        let mut d = HttpWrap::new(self.io.dup()?, &self.srv, self.tls, self.accept_any);
        d.wrote = self.wrote;
        d.strip.buf = self.strip.buf[self.strip.off..].to_vec();
        d.strip.done = self.strip.done;
        Ok(Box::new(d))
    }
    fn set_nonblocking(&self, on: bool) -> std::io::Result<()> {
        self.io.set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.io
            .poll_events(readable, writable || !self.out.is_empty())
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> std::io::Result<()> {
        self.io
            .poll_stream_set(out, readable, writable || !self.out.is_empty())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }
    fn wants_write(&self) -> bool {
        !self.out.is_empty() || self.io.wants_write()
    }
    fn shutdown_write(&self) -> std::io::Result<()> {
        self.io.shutdown_write()
    }
    fn kill(&self) -> std::io::Result<()> {
        self.io.kill()
    }
}

/// `write_pending` for the disguise wrappers: send what is queued, keep
/// the unsent tail compacted, and report `WouldBlock` so the layer above
/// keeps its own plaintext queued — the delegate-send-queue semantics the
/// original gets from its socket layer.
fn drain(
    io: &mut (dyn crate::io_util::Stream + 'static),
    out: &mut Vec<u8>,
    off: &mut usize,
) -> std::io::Result<()> {
    while *off < out.len() {
        match io.write(&out[*off..]) {
            Ok(0) => {
                return Err(std::io::Error::new(
                    std::io::ErrorKind::WriteZero,
                    "obfs: peer closed mid-frame",
                ))
            }
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == std::io::ErrorKind::Interrupted => continue,
            Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                out.drain(..*off);
                *off = 0;
                return Err(e.kind().into());
            }
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

/// `obfs=tls` on `DLWSSBackend` — flag 8, the `wa_obfs_s` disguise from
/// `sub_10014E168`/`sub_10014E3F4`. The first write embeds the ciphertext
/// inside a fake ClientHello (payload as `session_ticket` extension data,
/// `server_name` extension with the random host); every write after that
/// is `17 03 03` application-data records of at most 0x4000 bytes. The
/// reader is the byte-state machine: the peer's fake ServerHello is a
/// 91-byte record skipped whole, then handshake/app-data records are
/// de-framed in place.
pub(crate) struct TlsObfs {
    io: Box<dyn crate::io_util::Stream>,
    host: String,
    wrote_hello: bool,
    /// The frame not yet fully on the wire — a partial nonblocking send
    /// keeps its tail here rather than re-framing the plaintext.
    out: Vec<u8>,
    out_off: usize,
    /// `var1` — false while the fake ServerHello is still being consumed.
    data_phase: bool,
    /// `var4` — the byte-state machine's state, 0..5.
    state: u8,
    /// `var5` — the record content type under the header being read.
    content_type: u8,
    /// `var6` — payload bytes left in the current record.
    record_left: u16,
    /// De-framed payload not yet handed out.
    wire: Vec<u8>,
    off: usize,
}

/// The 138-byte ClientHello template `sub_10014E168` stamps before it
/// patches the length fields, time, randoms, session id, and extensions —
/// a TLS 1.2 hello with 28 cipher suites, straight off the wire.
const HELLO_TEMPLATE: [u8; 138] = [
    0x16, 0x03, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0xc0, 0x2c,
    0xc0, 0x30, 0x00, 0x9f, 0xcc, 0xa9, 0xcc, 0xa8, 0xcc, 0xaa, 0xc0, 0x2b, 0xc0, 0x2f, 0x00, 0x9e,
    0xc0, 0x24, 0xc0, 0x28, 0x00, 0x6b, 0xc0, 0x23, 0xc0, 0x27, 0x00, 0x67, 0xc0, 0x0a, 0xc0, 0x14,
    0x00, 0x39, 0xc0, 0x09, 0xc0, 0x13, 0x00, 0x33, 0x00, 0x9d, 0x00, 0x9c, 0x00, 0x3d, 0x00, 0x3c,
    0x00, 0x35, 0x00, 0x2f, 0x00, 0xff, 0x01, 0x00, 0x00, 0x00,
];

/// The 66-byte extension tail written after the host string: ec_point_
/// formats, supported_groups, signature_algorithms, encrypt_then_mac and
/// extended_master_secret — `00 17` plus the `00 00` the writer appends
/// separately (`*((_WORD *)v12 + 32) = 0`).
const HELLO_TAIL: [u8; 66] = [
    0x00, 0x0b, 0x00, 0x04, 0x03, 0x01, 0x00, 0x02, 0x00, 0x0a, 0x00, 0x0a, 0x00, 0x08, 0x00, 0x1d,
    0x00, 0x17, 0x00, 0x19, 0x00, 0x18, 0x00, 0x0d, 0x00, 0x20, 0x00, 0x1e, 0x06, 0x01, 0x06, 0x02,
    0x06, 0x03, 0x05, 0x01, 0x05, 0x02, 0x05, 0x03, 0x04, 0x01, 0x04, 0x02, 0x04, 0x03, 0x03, 0x01,
    0x03, 0x02, 0x03, 0x03, 0x02, 0x01, 0x02, 0x02, 0x02, 0x03, 0x00, 0x16, 0x00, 0x00, 0x00, 0x17,
    0x00, 0x00,
];

impl TlsObfs {
    /// `host` is the `randomHost` the caller picked — `sub_10014E168`'s
    /// `__s` argument, which becomes the server_name in the disguise.
    pub(crate) fn new(io: Box<dyn crate::io_util::Stream>, host: String) -> TlsObfs {
        TlsObfs {
            io,
            host,
            wrote_hello: false,
            out: Vec::new(),
            out_off: 0,
            data_phase: false,
            state: 0,
            content_type: 0,
            record_left: 0,
            wire: Vec::new(),
            off: 0,
        }
    }

    /// The first-write frame: ClientHello with `buf` inside the ticket
    /// extension — `sub_10014E168`'s `*result == 0` branch, byte for byte.
    fn hello_frame(&self, buf: &[u8]) -> Vec<u8> {
        let host = self.host.as_bytes();
        let p = buf.len();
        let h = host.len();
        let mut out = Vec::with_capacity(p + h + 217);
        out.extend_from_slice(&HELLO_TEMPLATE);
        // Record + handshake lengths cover everything after the 5-byte
        // record header / 4-byte handshake header.
        out[3..5].copy_from_slice(&((p + h + 212) as u16).to_be_bytes());
        out[7..9].copy_from_slice(&((p + h + 208) as u16).to_be_bytes());
        // Client random: gmt_unix_time then 28 random bytes; session id is
        // 32 more random bytes.
        let t = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_secs() as u32)
            .unwrap_or(0);
        out[11..15].copy_from_slice(&t.to_be_bytes());
        let _ = getrandom::fill(&mut out[15..43]);
        let _ = getrandom::fill(&mut out[44..76]);
        out[136..138].copy_from_slice(&((p + h + 79) as u16).to_be_bytes());
        // session_ticket extension: the ciphertext hides as ticket data.
        out.extend_from_slice(&[0x00, 0x23]);
        out.extend_from_slice(&(p as u16).to_be_bytes());
        out.extend_from_slice(buf);
        // server_name extension.
        out.extend_from_slice(&[0x00, 0x00]);
        out.extend_from_slice(&((h + 5) as u16).to_be_bytes());
        out.extend_from_slice(&((h + 3) as u16).to_be_bytes());
        out.push(0x00);
        out.extend_from_slice(&(h as u16).to_be_bytes());
        out.extend_from_slice(host);
        out.extend_from_slice(&HELLO_TAIL);
        out
    }

    /// The steady-state frame: `17 03 03` records of at most 0x4000 bytes
    /// each — `sub_10014E168`'s `*result == 1` branch.
    fn record_frame(&self, buf: &[u8]) -> Vec<u8> {
        let mut out = Vec::with_capacity(buf.len() + 5 * (buf.len() / 0x4000 + 1));
        for chunk in buf.chunks(0x4000) {
            out.extend_from_slice(&[0x17, 0x03, 0x03]);
            out.extend_from_slice(&(chunk.len() as u16).to_be_bytes());
            out.extend_from_slice(chunk);
        }
        out
    }
}

impl std::io::Read for TlsObfs {
    fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
        loop {
            // Hand out de-framed payload first.
            if self.off < self.wire.len() {
                let n = out.len().min(self.wire.len() - self.off);
                out[..n].copy_from_slice(&self.wire[self.off..self.off + n]);
                self.off += n;
                if self.off == self.wire.len() {
                    self.wire = Vec::new();
                    self.off = 0;
                }
                return Ok(n);
            }
            // Feed the byte-state machine — `sub_10014E3F4`.
            let mut tmp = [0u8; 8192];
            let n = self.io.read(&mut tmp)?;
            if n == 0 {
                return Ok(0);
            }
            for &b in &tmp[..n] {
                match self.state {
                    0 => {
                        // Content type must be >= 21 — change_cipher_spec (20)
                        // and anything lower is rejected (-1 in the original).
                        if b < 21 {
                            return Err(std::io::Error::new(
                                std::io::ErrorKind::InvalidData,
                                "obfs tls: bad record content type",
                            ));
                        }
                        self.content_type = b;
                        self.state = 1;
                    }
                    1 => {
                        if b != 3 {
                            return Err(std::io::Error::new(
                                std::io::ErrorKind::InvalidData,
                                "obfs tls: bad record version",
                            ));
                        }
                        self.state = 2;
                    }
                    2 => self.state = 3,
                    3 => {
                        self.record_left = (b as u16) << 8;
                        self.state = 4;
                    }
                    4 => {
                        self.record_left |= b as u16;
                        // The fake ServerHello is a 91-byte record while the
                        // disguise is still in its handshake phase.
                        if !self.data_phase {
                            self.record_left = 91;
                        }
                        self.state = if self.record_left == 0 { 0 } else { 5 };
                    }
                    _ => {
                        // Payload: kept only in the data phase for handshake
                        // (0x16) and app-data (0x17) types — `(type & 0xFE)
                        // == 0x16` — everything else is discarded.
                        if self.data_phase && (self.content_type & 0xFE) == 0x16 {
                            self.wire.push(b);
                        }
                        self.record_left -= 1;
                        if self.record_left == 0 {
                            self.state = 0;
                            self.data_phase = true;
                        }
                    }
                }
            }
            // Loop: hand out whatever this segment de-framed, or read again
            // when it carried headers only.
        }
    }
}

impl std::io::Write for TlsObfs {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        use std::io::ErrorKind::WouldBlock;
        if buf.is_empty() {
            return Ok(0);
        }
        // A prior frame still draining comes first — the caller's plaintext
        // stays queued above it (WouldBlock), so wire order is preserved.
        if !self.out.is_empty() {
            drain(&mut *self.io, &mut self.out, &mut self.out_off)?;
        }
        if !self.out.is_empty() {
            return Err(WouldBlock.into());
        }
        let frame = if self.wrote_hello {
            self.record_frame(buf)
        } else {
            self.hello_frame(buf)
        };
        // The frame is generated once; a short nonblocking send leaves the
        // tail queued here — the original's delegate queue is this layer.
        self.out.extend_from_slice(&frame);
        self.wrote_hello = true;
        drain(&mut *self.io, &mut self.out, &mut self.out_off)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> std::io::Result<()> {
        drain(&mut *self.io, &mut self.out, &mut self.out_off)?;
        self.io.flush()
    }
}

impl crate::io_util::Stream for TlsObfs {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io.shareable_across_threads()
    }

    fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
        let mut d = TlsObfs::new(self.io.dup()?, self.host.clone());
        // The hello-sent flag carries over (a second hello would corrupt
        // the wire); a frame still draining stays the original's to send —
        // the dup's own queue starts empty, like the read halves' state.
        d.wrote_hello = self.wrote_hello;
        d.data_phase = self.data_phase;
        d.state = self.state;
        d.content_type = self.content_type;
        d.record_left = self.record_left;
        d.wire = self.wire[self.off..].to_vec();
        Ok(Box::new(d))
    }
    fn set_nonblocking(&self, on: bool) -> std::io::Result<()> {
        self.io.set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.io
            .poll_events(readable, writable || !self.out.is_empty())
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> std::io::Result<()> {
        self.io
            .poll_stream_set(out, readable, writable || !self.out.is_empty())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }
    fn wants_write(&self) -> bool {
        !self.out.is_empty() || self.io.wants_write()
    }
    fn shutdown_write(&self) -> std::io::Result<()> {
        self.io.shutdown_write()
    }
    fn kill(&self) -> std::io::Result<()> {
        self.io.kill()
    }
}

/// The `httpResponseParse` read half shared by `ResponseStrip` (whole
/// stream) and `HttpWrap` (read side only).
fn strip_read(
    io: &mut Box<dyn crate::io_util::Stream>,
    st: &mut ResponseStripState,
    accept_any: bool,
    out: &mut [u8],
) -> std::io::Result<usize> {
    loop {
        if st.done {
            if st.off < st.buf.len() {
                let n = out.len().min(st.buf.len() - st.off);
                out[..n].copy_from_slice(&st.buf[st.off..st.off + n]);
                st.off += n;
                if st.off == st.buf.len() {
                    st.buf = Vec::new();
                    st.off = 0;
                }
                return Ok(n);
            }
            return io.read(out);
        }
        match response_parse(&st.buf[st.off..], accept_any) {
            Response::Done { consumed } => {
                st.off += consumed;
                st.done = true;
            }
            Response::Reject => {
                return Err(std::io::Error::new(
                    std::io::ErrorKind::InvalidData,
                    "obfs: http response rejected",
                ));
            }
            Response::Need => {
                if st.buf.len() - st.off >= 65536 {
                    return Err(std::io::Error::new(
                        std::io::ErrorKind::InvalidData,
                        "obfs: response headers too long",
                    ));
                }
                let mut tmp = [0u8; 8192];
                match io.read(&mut tmp) {
                    Ok(0) => {
                        return Err(std::io::Error::new(
                            std::io::ErrorKind::UnexpectedEof,
                            "obfs: connection closed inside the http response",
                        ));
                    }
                    Ok(n) => st.buf.extend_from_slice(&tmp[..n]),
                    Err(e) => return Err(e),
                }
            }
        }
    }
}

/// A `Stream` that yields already-received bytes before delegating — the
/// tail of the HTTP response that arrived in the same read as the header
/// terminator. The raw-stream obfs paths (httpupgrade) have no record layer
/// to seed, so the prefix rides a wrapper instead.
pub(crate) struct SeedStream {
    head: Vec<u8>,
    off: usize,
    io: Box<dyn crate::io_util::Stream>,
}

impl SeedStream {
    pub(crate) fn new(head: Vec<u8>, io: Box<dyn crate::io_util::Stream>) -> SeedStream {
        SeedStream { head, off: 0, io }
    }
}

impl std::io::Read for SeedStream {
    fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
        if self.off < self.head.len() {
            let n = out.len().min(self.head.len() - self.off);
            out[..n].copy_from_slice(&self.head[self.off..self.off + n]);
            self.off += n;
            if self.off == self.head.len() {
                self.head = Vec::new();
                self.off = 0;
            }
            return Ok(n);
        }
        self.io.read(out)
    }
}

impl std::io::Write for SeedStream {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        self.io.write(buf)
    }
    fn flush(&mut self) -> std::io::Result<()> {
        self.io.flush()
    }
}

impl crate::io_util::Stream for SeedStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io.shareable_across_threads()
    }

    fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
        Ok(Box::new(SeedStream::new(
            self.head[self.off..].to_vec(),
            self.io.dup()?,
        )))
    }
    fn set_nonblocking(&self, on: bool) -> std::io::Result<()> {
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
    ) -> std::io::Result<()> {
        self.io.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.io.wants_write()
    }
    fn shutdown_write(&self) -> std::io::Result<()> {
        self.io.shutdown_write()
    }
    fn kill(&self) -> std::io::Result<()> {
        self.io.kill()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A scripted stream: each `read` hands back at most one queued
    /// segment, so tests control exactly how the response prologue is
    /// fragmented on the wire.
    struct Segs {
        segs: Vec<Vec<u8>>,
    }
    impl std::io::Read for Segs {
        fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
            match self.segs.first_mut() {
                None => Ok(0),
                Some(s) => {
                    let n = out.len().min(s.len());
                    out[..n].copy_from_slice(&s[..n]);
                    s.drain(..n);
                    if s.is_empty() {
                        self.segs.remove(0);
                    }
                    Ok(n)
                }
            }
        }
    }
    impl std::io::Write for Segs {
        fn write(&mut self, b: &[u8]) -> std::io::Result<usize> {
            Ok(b.len())
        }
        fn flush(&mut self) -> std::io::Result<()> {
            Ok(())
        }
    }
    impl crate::io_util::Stream for Segs {
        fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
            Ok(Box::new(Segs {
                segs: self.segs.clone(),
            }))
        }
    }

    /// A write-capturing `Segs` — each `write` call lands as one entry so
    /// tests see the frame boundaries the disguise emitted.
    struct Spy {
        segs: Vec<Vec<u8>>,
        writes: std::sync::Arc<std::sync::Mutex<Vec<Vec<u8>>>>,
    }
    impl std::io::Read for Spy {
        fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
            match self.segs.first_mut() {
                None => Ok(0),
                Some(s) => {
                    let n = out.len().min(s.len());
                    out[..n].copy_from_slice(&s[..n]);
                    s.drain(..n);
                    if s.is_empty() {
                        self.segs.remove(0);
                    }
                    Ok(n)
                }
            }
        }
    }
    impl std::io::Write for Spy {
        fn write(&mut self, b: &[u8]) -> std::io::Result<usize> {
            self.writes.lock().unwrap().push(b.to_vec());
            Ok(b.len())
        }
        fn flush(&mut self) -> std::io::Result<()> {
            Ok(())
        }
    }
    impl crate::io_util::Stream for Spy {
        fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
            Ok(Box::new(Spy {
                segs: self.segs.clone(),
                writes: self.writes.clone(),
            }))
        }
    }

    fn spy(writes: &std::sync::Arc<std::sync::Mutex<Vec<Vec<u8>>>>) -> Spy {
        Spy {
            segs: Vec::new(),
            writes: writes.clone(),
        }
    }

    fn srv() -> Server {
        Server {
            host: "node.test".into(),
            port: 443,
            ..Default::default()
        }
    }

    /// The request line, Host rules, upgrade blocks, UA fallback, and the
    /// headers dict — the byte shape `httpRequstWrap:host:` emits. Port
    /// suffix arms go through `request_wrap_skip` — `skip-http-host-port`
    /// is a process-global the test cannot pin under parallel load.
    #[test]
    fn request_wrap_has_the_author_shape() {
        let mut s = srv();
        s.port = 443;
        let got = String::from_utf8(request_wrap_skip(&s, true, false, None, false)).unwrap();
        assert!(
            got.starts_with("GET / HTTP/1.1\r\nHost: node.test\r\n"),
            "{got}"
        );
        assert!(got.contains("User-Agent: curl/7."), "{got}");
        assert!(
            got.ends_with("Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ")
                || got.contains("Sec-WebSocket-Key:"),
            "{got}"
        );
        assert!(got.contains("Sec-WebSocket-Version: 13\r\n\r\n"), "{got}");
        assert!(!got.contains("Content-Length"), "{got}");

        // Port 443 under TLS elides the port; plain 443 keeps it.
        assert!(got.contains("Host: node.test\r\n"), "{got}");
        let mut s2 = srv();
        s2.port = 8443;
        let got2 = String::from_utf8(request_wrap_skip(&s2, false, false, None, false)).unwrap();
        assert!(got2.contains("Host: node.test:8443\r\n"), "{got2}");
        // Port 80 elides too.
        s2.port = 80;
        let got3 = String::from_utf8(request_wrap_skip(&s2, false, false, None, false)).unwrap();
        assert!(got3.contains("Host: node.test\r\n"), "{got3}");

        // httpupgrade drops the key/version lines.
        let got4 = String::from_utf8(request_wrap_skip(&s, true, true, None, false)).unwrap();
        assert!(got4.ends_with("Upgrade: websocket\r\nConnection: Upgrade\r\n\r\n"));
        assert!(!got4.contains("Sec-WebSocket-Key"), "{got4}");

        // Content-Length only when a payload rides along.
        let got5 = String::from_utf8(request_wrap_skip(&s, true, false, Some(42), false)).unwrap();
        assert!(got5.contains("Content-Length: 42\r\n"), "{got5}");

        // Headers dict + custom UA suppression + path + random hosts.
        let mut s3 = srv();
        s3.path = "chat".into();
        s3.obfs_param = r#"{"headers":{"X-A":"1","User-Agent":"mine"}}"#.into();
        let got6 = String::from_utf8(request_wrap_skip(&s3, true, false, None, false)).unwrap();
        assert!(got6.starts_with("GET /chat HTTP/1.1\r\n"), "{got6}");
        assert!(got6.contains("X-A: 1\r\n"), "{got6}");
        assert!(got6.contains("User-Agent: mine\r\n"), "{got6}");
        assert!(!got6.contains("curl/7"), "{got6}");

        let mut s4 = srv();
        s4.random_hosts = vec!["a.test".into(), "b.test".into()];
        let got7 = String::from_utf8(request_wrap_skip(&s4, true, false, None, false)).unwrap();
        assert!(
            got7.contains("Host: a.test\r\n") || got7.contains("Host: b.test\r\n"),
            "{got7}"
        );
        s4.random_hosts.clear();
        s4.peer = "peer.test".into();
        let got8 = String::from_utf8(request_wrap_skip(&s4, true, false, None, false)).unwrap();
        assert!(got8.contains("Host: peer.test\r\n"), "{got8}");

        // TLS on port 80 is not a default-port elision — the binary only
        // drops 443/TLS and 80/plain.
        let mut s5 = srv();
        s5.port = 80;
        let got9 = String::from_utf8(request_wrap_skip(&s5, true, false, None, false)).unwrap();
        assert!(got9.contains("Host: node.test:80\r\n"), "{got9}");

        // A host already carrying ':' is bracketed verbatim — the binary
        // does not test whether it parses as an IP.
        let mut s6 = srv();
        s6.random_hosts = vec!["cdn.test:8080".into()];
        s6.port = 443;
        let got10 = String::from_utf8(request_wrap_skip(&s6, true, false, None, false)).unwrap();
        assert!(got10.contains("Host: [cdn.test:8080]\r\n"), "{got10}");

        // `-[DLWServer upgrade]`'s tail: a Vmess `obfs=http` node with no
        // hosts seeds `randomHosts = @[""]` — the pick is the empty string,
        // so the Host line is bare `:port` (or empty on a default port).
        let mut s7 = srv();
        s7.kind = "Vmess".into();
        s7.obfs = "http".into();
        s7.port = 8443;
        s7.derive_random_hosts();
        let got11 = String::from_utf8(request_wrap_skip(&s7, false, false, None, false)).unwrap();
        assert!(got11.contains("Host: :8443\r\n"), "{got11}");

        // `parseGeneral`'s default: `skip-http-host-port` absent means true,
        // so the port suffix is suppressed even on a non-default port —
        // the binary's `v20 = 1` arm. `false` re-arms it (checked above).
        let mut s8 = srv();
        s8.port = 8443;
        let got12 = String::from_utf8(request_wrap_skip(&s8, false, false, None, true)).unwrap();
        assert!(got12.contains("Host: node.test\r\n"), "{got12}");
        assert!(!got12.contains(":8443"), "{got12}");

        // `sub_1000AD438`: a custom `Host` header is dropped (the template's
        // own Host line already ran) and `User-Agent` detection is
        // case-insensitive.
        let mut s9 = srv();
        s9.obfs_param = r#"{"headers":{"Host":"evil.test","user-agent":"mine2","X-B":"2"}}"#.into();
        let got13 = String::from_utf8(request_wrap_skip(&s9, true, false, None, false)).unwrap();
        assert!(got13.contains("Host: node.test\r\n"), "{got13}");
        assert!(!got13.contains("evil.test"), "{got13}");
        assert!(got13.contains("user-agent: mine2\r\n"), "{got13}");
        assert!(!got13.contains("curl/7"), "{got13}");
        assert!(got13.contains("X-B: 2\r\n"), "{got13}");
    }

    /// The response verdicts: 101/200 accept at the header terminator with
    /// the tail preserved, everything else rejects, partial headers wait.
    #[test]
    fn response_parse_matches_the_callback_table() {
        let good = b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\nTAIL";
        match response_parse(good, false) {
            Response::Done { consumed } => {
                assert_eq!(consumed, good.len() - 4, "tail must stay");
                assert_eq!(&good[consumed..], b"TAIL");
            }
            _ => panic!("101 rejected"),
        }
        let ok = b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\nrest";
        match response_parse(ok, false) {
            Response::Done { consumed } => assert_eq!(&ok[consumed..], b"rest"),
            _ => panic!("200 rejected"),
        }
        // Rejected status and garbage.
        assert!(matches!(
            response_parse(b"HTTP/1.1 403 No\r\n\r\n", false),
            Response::Reject
        ));
        assert!(matches!(
            response_parse(b"garbage\r\n\r\n", false),
            Response::Reject
        ));
        // ... but a VMess peer takes any status.
        assert!(matches!(
            response_parse(b"HTTP/1.1 403 No\r\n\r\n", true),
            Response::Done { .. }
        ));
        // Incomplete input waits.
        assert!(matches!(
            response_parse(b"HTTP/1.1 101", false),
            Response::Need
        ));
        assert!(matches!(response_parse(b"HT", false), Response::Need));
        assert!(matches!(response_parse(b"XX", false), Response::Reject));
        assert!(matches!(
            response_parse(b"HTTP/1.1 101 Up\r\nFoo: 1\r\n", false),
            Response::Need
        ));
    }

    /// `obfs=http` is the lazy strip: the response headers surface only
    /// when the first upstream bytes do, in whatever segmentation they
    /// arrive, and the stream after them is raw — `flags & 8 && !(flags
    /// & 4)` in `backendParseData`.
    #[test]
    fn response_strip_waits_for_the_prologue_then_runs_raw() {
        use std::io::Read;

        // The response header split across two segments, the vmess
        // response head riding the same read as the terminator, and the
        // body coming later — Xray's `oneTimeWriter` segmentation.
        let segs = Segs {
            segs: vec![
                b"HTTP/1.1 200 OK\r\nContent-Type:".to_vec(),
                b" text/html\r\n\r\nHEADBYTES".to_vec(),
                b"BODY".to_vec(),
            ],
        };
        let mut s = ResponseStrip::new(Box::new(segs), true);
        let mut got = Vec::new();
        let mut tmp = [0u8; 4];
        loop {
            match s.read(&mut tmp) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&tmp[..n]),
                Err(e) => panic!("strip: {e}"),
            }
        }
        assert_eq!(
            got, b"HEADBYTESBODY",
            "the prologue must be gone, the tail kept"
        );
    }

    /// A rejected response fails the stream instead of feeding ciphertext
    /// the header bytes — `httpResponseParse` returning 2 raises flag
    /// 0x100.
    #[test]
    fn response_strip_rejects_garbage() {
        use std::io::Read;

        let segs = Segs {
            segs: vec![b"garbage\r\n\r\nrest".to_vec()],
        };
        let mut s = ResponseStrip::new(Box::new(segs), true);
        let mut tmp = [0u8; 64];
        assert!(s.read(&mut tmp).is_err());
    }

    /// `DLWSSBackend`'s `obfs=http`: the first ciphertext rides inside the
    /// one GET the transport ever emits (`flags |= 2` — the wrap is
    /// one-time), every write after that is raw, and the response prologue
    /// is stripped lazily on the read side.
    #[test]
    fn http_wrap_emits_one_request_then_runs_raw() {
        use std::io::{Read, Write};

        let writes = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let mut s = srv();
        s.port = 80;
        let mut w = HttpWrap::new(Box::new(spy(&writes)), &s, false, false);
        w.write_all(b"CIPHER1").unwrap();
        w.write_all(b"CIPHER2").unwrap();
        let got = writes.lock().unwrap();
        assert_eq!(got.len(), 2, "one wrap + one raw write: {got:?}");
        let head = String::from_utf8_lossy(&got[0]);
        assert!(head.starts_with("GET / HTTP/1.1\r\n"), "{head}");
        assert!(head.contains("Content-Length: 7\r\n"), "{head}");
        assert!(got[0].ends_with(b"CIPHER1"), "{head}");
        assert_eq!(got[1], b"CIPHER2", "later writes stay raw");
        drop(got);

        // The read side is the same lazy strip, with SS's 101/200-only
        // acceptance (not the VMess class's any-status).
        let segs = Spy {
            segs: vec![b"HTTP/1.1 200 OK\r\n\r\nRECORD".to_vec()],
            writes: writes.clone(),
        };
        let mut r = HttpWrap::new(Box::new(segs), &s, false, false);
        let mut out = [0u8; 32];
        let n = r.read(&mut out).unwrap();
        assert_eq!(&out[..n], b"RECORD");
    }

    /// The fake ClientHello `sub_10014E168` stamps: TLS 1.2 hello, the
    /// ciphertext hidden in the session_ticket extension, the random host
    /// in server_name, and the recovered 66-byte extension tail — every
    /// length field internally consistent.
    #[test]
    fn tls_obfs_hello_matches_the_recovered_layout() {
        use std::io::Write;

        let writes = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let mut w = TlsObfs::new(Box::new(spy(&writes)), "cdn.example.com".into());
        w.write_all(b"PAYLOAD").unwrap();
        let frame = writes.lock().unwrap()[0].clone();

        // Record + handshake framing.
        assert_eq!(&frame[..3], &[0x16, 0x03, 0x01]);
        let rlen = u16::from_be_bytes([frame[3], frame[4]]) as usize;
        assert_eq!(rlen, frame.len() - 5, "record length must cover the rest");
        assert_eq!(frame[5], 0x01, "ClientHello");
        let hlen = u32::from_be_bytes([0, frame[6], frame[7], frame[8]]) as usize;
        assert_eq!(hlen, frame.len() - 9);
        assert_eq!(&frame[9..11], &[0x03, 0x03]);
        // gmt_unix_time is plausible, the random/session fields are filled.
        let t = u32::from_be_bytes([frame[11], frame[12], frame[13], frame[14]]);
        assert!(t > 1_700_000_000, "time field must be current-ish");
        assert!(frame[15..43].iter().any(|&b| b != 0), "28B random filled");
        assert_eq!(frame[43], 0x20, "session id len");
        assert!(
            frame[44..76].iter().any(|&b| b != 0),
            "32B session id filled"
        );
        // 28 cipher suites, one compression method, extension total.
        assert_eq!(&frame[76..78], &[0x00, 0x38]);
        assert_eq!(&frame[134..136], &[0x01, 0x00]);
        let ext = u16::from_be_bytes([frame[136], frame[137]]) as usize;
        assert_eq!(ext, frame.len() - 138, "extensions fill the frame");

        // session_ticket carries the ciphertext.
        assert_eq!(&frame[138..140], &[0x00, 0x23]);
        let plen = u16::from_be_bytes([frame[140], frame[141]]) as usize;
        assert_eq!(&frame[142..142 + plen], b"PAYLOAD");
        // server_name carries the random host.
        let sni = 142 + plen;
        assert_eq!(&frame[sni..sni + 2], &[0x00, 0x00]);
        let elen = u16::from_be_bytes([frame[sni + 2], frame[sni + 3]]) as usize;
        let llen = u16::from_be_bytes([frame[sni + 4], frame[sni + 5]]) as usize;
        assert_eq!(elen, llen + 2, "ext len wraps the name list");
        assert_eq!(frame[sni + 6], 0x00, "host_name entry");
        let nlen = u16::from_be_bytes([frame[sni + 7], frame[sni + 8]]) as usize;
        assert_eq!(&frame[sni + 9..sni + 9 + nlen], b"cdn.example.com");
        // The recovered extension tail ends the hello.
        assert_eq!(frame.len() - (sni + 9 + nlen), HELLO_TAIL.len());
    }

    /// After the hello, writes are `17 03 03` records of at most 0x4000 —
    /// and the reader de-frames the peer's records after skipping the fake
    /// ServerHello (a 91-byte record whose declared length is ignored).
    #[test]
    fn tls_obfs_frames_records_and_deframes() {
        use std::io::{Read, Write};

        let writes = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let mut w = TlsObfs::new(Box::new(spy(&writes)), "h".into());
        w.write_all(b"HEAD").unwrap();
        w.write_all(&vec![7u8; 0x4000 + 10]).unwrap();
        let got = writes.lock().unwrap();
        let rec = &got[1];
        assert_eq!(&rec[..3], &[0x17, 0x03, 0x03]);
        assert_eq!(u16::from_be_bytes([rec[3], rec[4]]), 0x4000);
        assert_eq!(&rec[0x4005..0x4008], &[0x17, 0x03, 0x03]);
        assert_eq!(u16::from_be_bytes([rec[0x4008], rec[0x4009]]), 10);
        assert_eq!(rec.len(), 0x4000 + 15 + 5);
        drop(got);

        // Read side: the fake ServerHello declares a different length but is
        // consumed as exactly 91 bytes (the forced var), then a data record,
        // an alert (discarded — not 0x16/0x17), and a handshake record.
        let mut sh = vec![0x16, 0x03, 0x03, 0x12, 0x34];
        sh.extend([0u8; 91]);
        let segs = Spy {
            segs: vec![
                sh,
                vec![0x17, 0x03, 0x03, 0x00, 0x04, b'D', b'A', b'T', b'A'],
                vec![0x15, 0x03, 0x03, 0x00, 0x02, 0x01, 0x20],
                vec![0x16, 0x03, 0x03, 0x00, 0x03, b'X', b'Y', b'Z'],
            ],
            writes: writes.clone(),
        };
        let mut r = TlsObfs::new(Box::new(segs), "h".into());
        let mut all = Vec::new();
        let mut tmp = [0u8; 4];
        loop {
            match r.read(&mut tmp) {
                Ok(0) => break,
                Ok(n) => all.extend_from_slice(&tmp[..n]),
                Err(e) => panic!("deframe: {e}"),
            }
        }
        assert_eq!(all, b"DATAXYZ", "only 0x16/0x17 payload survives");
    }

    /// The state machine's hard rejects: content types below 21 and record
    /// versions other than 3 — `sub_10014E3F4`'s -1 returns.
    #[test]
    fn tls_obfs_rejects_bad_records() {
        use std::io::Read;

        for head in [
            vec![0x14, 0x03, 0x03, 0x00, 0x01, 0x00],
            vec![0x16, 0x02, 0x03, 0x00, 0x01, 0x00],
        ] {
            let writes = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
            let segs = Spy {
                segs: vec![head.clone()],
                writes,
            };
            let mut r = TlsObfs::new(Box::new(segs), "h".into());
            let mut tmp = [0u8; 8];
            assert!(r.read(&mut tmp).is_err(), "{head:?} must reject");
        }
    }
}
