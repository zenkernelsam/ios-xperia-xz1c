//! A8: the HTTP/HTTPS backend (`DLWHTTPBackend` clone, evidence-driven).
//!
//! Two modes, chosen at connect exactly as `backendConnectWithHost:` does:
//!
//! - **CONNECT mode** (`isConnect`): `CONNECT host:port HTTP/1.1` +
//!   `Host:` + optional `Proxy-Authorization: Basic b64(user:pass)` +
//!   `User-Agent: curl/7.54.0` + optional `Padding:` line + `Proxy-Connection:
//!   Keep-Alive`. The reply is an llhttp-parsed HTTP response whose status
//!   must be 200 or 101 (the message-complete callback sets flag 0x10
//!   otherwise). `isConnect` is forced by `isConnect` arg, `server.padding`,
//!   or `method=connect`; without those it is picked per-destination — a
//!   literal IP gets CONNECT, a domain gets the plugin mode.
//! - **Plugin mode** (`isConnect=0`, the http-obfs path): each written chunk
//!   is rewritten into an HTTP request — the request-target is absolutized to
//!   `http://host[:port]/` when it isn't already absolute, and
//!   `\r\nProxy-Authorization: Basic <b64>\r\nProxy-Connection: Keep-Alive`
//!   is injected before the first CRLF. Inbound, when `server.padding` set,
//!   the peer's fake `HTTP/1.1 200 OK\r\nServer: Caddy\r\nContent-Length: 0
//!   \r\n\r\n` (53B) is matched and stripped once; everything after flows.
//!
//! `HTTPS` wraps the whole exchange in TLS (`supportsSelfTLS`'s type list).
//! `usesUDPTransport` returns false — `dial_udp` is a named error.

use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::tls;
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::sync::Arc;

/// The fake response the obfs peer sends before tunneled bytes — 53 bytes,
/// `MEMORY[0x10055FD88]` verbatim.
const FAKE_RESPONSE: &[u8] = b"HTTP/1.1 200 OK\r\nServer: Caddy\r\nContent-Length: 0\r\n\r\n";

fn invalid(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, format!("http: {msg}"))
}

fn refused(msg: String) -> io::Error {
    io::Error::new(io::ErrorKind::ConnectionRefused, format!("http: {msg}"))
}

/// `settings->var0` — `base64(user:password)`, only when both are non-empty
/// (`parseSettings` requires both before it builds the credential).
fn basic_auth(user: &str, pass: &str) -> Option<String> {
    if user.is_empty() || pass.is_empty() {
        return None;
    }
    Some(base64(&format!("{user}:{pass}").into_bytes()))
}

/// RFC 4648 standard base64 — `base64EncodedDataWithOptions:0` semantics.
fn base64(data: &[u8]) -> String {
    const TBL: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::with_capacity(data.len().div_ceil(3) * 4);
    for chunk in data.chunks(3) {
        let b0 = chunk[0] as u32;
        let b1 = *chunk.get(1).unwrap_or(&0) as u32;
        let b2 = *chunk.get(2).unwrap_or(&0) as u32;
        let n = b0 << 16 | b1 << 8 | b2;
        out.push(TBL[(n >> 18) as usize & 63] as char);
        out.push(TBL[(n >> 12) as usize & 63] as char);
        out.push(if chunk.len() > 1 {
            TBL[(n >> 6) as usize & 63] as char
        } else {
            '='
        });
        out.push(if chunk.len() > 2 {
            TBL[n as usize & 63] as char
        } else {
            '='
        });
    }
    out
}

/// `generatePaddingString` — `Padding:` + 16 charset chars (nibble-indexed
/// from `arc4random()`) + `arc4random_uniform(16)` `~` bytes + `\r\n`.
/// Charset is `asc_100680DB9` verbatim.
fn padding_line() -> String {
    const CHARSET: &[u8; 16] = b"!#$()+<>?@[]^`{}";
    let mut rnd = [0u8; 8];
    let _ = getrandom::fill(&mut rnd);
    let mut out = String::from("Padding:");
    let mut v = u32::from_le_bytes(rnd[4..8].try_into().unwrap());
    for _ in 0..16 {
        out.push(CHARSET[(v & 0xF) as usize] as char);
        v >>= 4;
    }
    let extra = ((u32::from_le_bytes(rnd[0..4].try_into().unwrap()) as u64) * 16 >> 32) as usize;
    out.extend(std::iter::repeat_n('~', extra));
    out.push_str("\r\n");
    out
}

/// `backendHandshake` — the CONNECT request text.
fn connect_request(host: &str, port: u16, auth: Option<&str>, padding: bool) -> String {
    // Literal IPv6 hosts go in brackets (`containsString:@":"` check).
    let h = if host.contains(':') {
        format!("[{host}]")
    } else {
        host.to_string()
    };
    let auth = match auth {
        Some(b64) => format!("Proxy-Authorization: Basic {b64}\r\n"),
        None => String::new(),
    };
    let pad = if padding {
        padding_line()
    } else {
        String::new()
    };
    format!(
        "CONNECT {h}:{port} HTTP/1.1\r\nHost: {h}:{port}\r\n{auth}User-Agent: \
         curl/7.54.0\r\n{pad}Proxy-Connection: Keep-Alive\r\n\r\n"
    )
}

/// `backendWritePlainData:` — plugin-mode request rewrite, byte-faithful:
/// the request-target (text after the first SP/TAB run) is absolutized to
/// `http://host[:port]/` unless it already starts with `http://` — the
/// original's `v21 = url.len() - (*i == 47)` means a leading `/` target
/// replaces the URL's own trailing slash. Then the auth/keep-alive blob is
/// inserted at the first `\r\n\r\n` else first `\r\n`.
fn wrap_plain(data: &[u8], host: &str, port: u16, auth: Option<&str>) -> Vec<u8> {
    let mut url = if port == 80 {
        format!("http://{host}/")
    } else {
        format!("http://{host}:{port}/")
    }
    .into_bytes();
    let inject = match auth {
        Some(b64) => {
            format!("\r\nProxy-Authorization: Basic {b64}\r\nProxy-Connection: Keep-Alive")
        }
        None => "\r\nProxy-Connection: Keep-Alive".to_string(),
    };
    let mut out = data.to_vec();
    // Request-target start: first non-blank byte after the first blank run.
    let mut i = 0;
    while i < out.len() && out[i] != b' ' && out[i] != b'\t' {
        i += 1;
    }
    while i < out.len() && (out[i] == b' ' || out[i] == b'\t') {
        i += 1;
    }
    if i < out.len() && !out[i..].starts_with(b"http://") {
        if out[i] == b'/' {
            url.pop(); // `*i == 47` — the target supplies its own slash.
        }
        splice(&mut out, i, 0, &url);
    }
    // Inject the auth blob before the header terminator (or first CRLF).
    let pos = find(&out, b"\r\n\r\n").or_else(|| find(&out, b"\r\n"));
    match pos {
        Some(p) => splice(&mut out, p, 0, inject.as_bytes()),
        None => out.extend_from_slice(inject.as_bytes()),
    }
    out
}

fn find(hay: &[u8], needle: &[u8]) -> Option<usize> {
    hay.windows(needle.len()).position(|w| w == needle)
}

fn splice(v: &mut Vec<u8>, at: usize, del: usize, ins: &[u8]) {
    v.splice(at..at + del, ins.iter().copied());
}

/// Read an HTTP response head (through `\r\n\r\n`) on a blocking stream and
/// return its status code — the llhttp message-complete check's stand-in.
fn read_response_status(s: &mut dyn Stream) -> io::Result<u16> {
    let mut head = Vec::with_capacity(512);
    let mut b = [0u8; 1];
    while head.len() < 8192 {
        match s.read(&mut b) {
            Ok(0) => return Err(io::Error::new(io::ErrorKind::UnexpectedEof, "http: eof")),
            Ok(_) => head.push(b[0]),
            Err(e) => return Err(e),
        }
        if head.len() >= 4 && &head[head.len() - 4..] == b"\r\n\r\n" {
            break;
        }
    }
    let text = String::from_utf8_lossy(&head);
    let code = text
        .split_whitespace()
        .nth(1)
        .and_then(|c| c.parse::<u16>().ok())
        .ok_or_else(|| invalid("no status in response"))?;
    Ok(code)
}

struct Http {
    host: String,
    port: u16,
    user: String,
    password: String,
    method: String,
    padding: bool,
    tls: Option<(
        String,
        Option<crate::tls::ClientAuth>,
        bool,
        crate::fragment::FragCfg,
        Option<[u8; 32]>,
    )>,
    /// `socket_kind != Plain` — a mux/L3-classified server bypasses the
    /// global chain proxy (`connectToAddress:server:`'s `type <= 1` gate).
    exempt: bool,
    /// `supportsTFO` — the `setFastOpenEnabled:` the socket takes.
    tfo: bool,
    /// `plugin=shadow-tls` — `supportsPluginForward`'s socket-level wrap.
    stls: Option<crate::shadowtls::ShadowTlsCfg>,
    /// `finalHost:finalPort` — the node address `connect` dials.
    dial: super::DialAddr,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
    srv: Server,
}

/// Registry entry for `HTTP` and `HTTPS`.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // request then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("HTTP needs a host and a port".into());
    }
    let tls = if srv.tls || srv.kind == "HTTPS" {
        let sni = if srv.sni.is_empty() {
            srv.host.clone()
        } else {
            srv.sni.clone()
        };
        Some((
            sni,
            srv.client_auth(),
            srv.allow_insecure,
            srv.fragment_cfg(),
            srv.pin_sha256(),
        ))
    } else {
        None
    };
    Ok(Box::new(Http {
        host: srv.host.clone(),
        port: srv.port,
        dial: srv.dial_addr(),
        user: srv.user.clone(),
        password: srv.password.clone(),
        method: srv.method.clone(),
        padding: srv.padding,
        tls,
        exempt: srv.socket_kind(false) != super::SocketKind::Plain,
        tfo: srv.socket_fast_open(),
        stls: srv.shadow_tls_cfg(),
        h2_pool: super::H2Pool::new(srv),
        srv: srv.clone(),
    }))
}

impl Http {
    fn connect(&self) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`;
        // the request exchange rides a member stream.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.conn(&self.srv)?;
            return Ok(Box::new(sess.open()?));
        }
        let stream = crate::chain_proxy::connect_gated_tfo(
            self.dial.host(),
            self.dial.port(),
            self.exempt,
            self.tfo,
        )?;
        self.connect_over(Some(stream))
    }

    /// `connect` parameterised on the transport — a chained `dial_over`
    /// hands in the forward hop's pipe (already TLS'd when this is an
    /// HTTPS exit) instead of a fresh `TcpStream`.
    fn connect_over(&self, transport: Option<TcpStream>) -> io::Result<Box<dyn Stream>> {
        let base: Box<dyn Stream> = match transport {
            Some(tcp) => match &self.stls {
                Some(cfg) => Box::new(crate::shadowtls::connect(tcp, cfg)?),
                None => Box::new(TcpStreamBox::new(tcp)),
            },
            None => return Err(io::Error::new(io::ErrorKind::InvalidInput, "no transport")),
        };
        match &self.tls {
            Some((sni, auth, insecure, frag, pin)) => {
                let roots = Arc::new(tls::public_roots());
                Ok(Box::new(tls::connect_over_resolved(
                    base,
                    sni,
                    &self.host,
                    roots,
                    &self.srv.alpns(),
                    *insecure,
                    frag,
                    *pin,
                    auth.clone(),
                )?))
            }
            None => Ok(base),
        }
    }
}

impl Backend for Http {
    fn name(&self) -> &str {
        "http"
    }

    /// `backendConnectWithHost:isConnect:` — `isConnect` when the arg says so
    /// (our `method=connect`), `server.padding` is set, or the destination is
    /// a literal IP; otherwise the plugin/obfs path.
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(None, target)
    }

    /// The chain leg — CONNECT/request bytes ride the forward hop's pipe
    /// verbatim.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(Some(transport), target)
    }
}

impl Http {
    fn dial_inner(
        &self,
        transport: Option<Box<dyn Stream>>,
        target: &str,
    ) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid("bad target"))?;
        let host = host
            .strip_prefix('[')
            .and_then(|h| h.strip_suffix(']'))
            .unwrap_or(host);
        let port: u16 = port.parse().map_err(|_| invalid("bad port"))?;
        let is_connect = self.padding
            || self.method.eq_ignore_ascii_case("connect")
            || host.parse::<std::net::IpAddr>().is_ok();
        // A chained pipe already carries TLS for an HTTPS exit — the wrap
        // ran it — so the transport is used verbatim. A promoted/`h2` exit
        // re-parents the pipe into a pooled h2 member stream instead.
        let mut s = match transport {
            Some(t) if self.srv.supports_http2() => {
                let sess = self.h2_pool.attach(t, &self.srv)?;
                Box::new(sess.open()?)
            }
            Some(t) => t,
            None => self.connect()?,
        };
        let auth = basic_auth(&self.user, &self.password);
        if is_connect {
            let req = connect_request(host, port, auth.as_deref(), self.padding);
            s.write_all(req.as_bytes())?;
            s.flush()?;
            // Status must be 200 or 101 — flag 0x10 on anything else.
            match read_response_status(&mut *s)? {
                200 | 101 => Ok(s),
                code => Err(refused(format!("CONNECT refused: {code}"))),
            }
        } else {
            Ok(Box::new(HttpObfs {
                inner: s,
                host: host.to_string(),
                port,
                auth,
                strip: if self.padding {
                    Some(FAKE_RESPONSE.to_vec())
                } else {
                    None
                },
                matched: 0,
            }))
        }
    }
}

/// Plugin-mode stream: writes are re-wrapped as HTTP requests; inbound strips
/// the fake-response prefix once when `server.padding` enabled it.
struct HttpObfs {
    inner: Box<dyn Stream>,
    host: String,
    port: u16,
    auth: Option<String>,
    /// Remaining fake-response bytes to match (None = pass raw).
    strip: Option<Vec<u8>>,
    matched: usize,
}

impl Read for HttpObfs {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let n = self.inner.read(buf)?;
        if n == 0 || self.strip.is_none() {
            return Ok(n);
        }
        let fake_len = self.strip.as_ref().unwrap().len();
        // Match FAKE_RESPONSE byte-wise across calls (`lastLocation` in the
        // original). Mismatch ends stripping and the rest flows raw.
        let mut src = 0;
        while src < n && self.matched < fake_len {
            if buf[src] == self.strip.as_ref().unwrap()[self.matched] {
                self.matched += 1;
                src += 1;
            } else {
                self.strip = None;
                break;
            }
        }
        if self.matched >= fake_len {
            self.strip = None; // flags |= 0x80 — everything after flows.
        }
        let mut dst = 0;
        while src < n {
            buf[dst] = buf[src];
            dst += 1;
            src += 1;
        }
        if dst == 0 {
            // This read was entirely fake-head — pull the next chunk rather
            // than reporting EOF.
            return self.read(buf);
        }
        Ok(dst)
    }
}

impl Write for HttpObfs {
    fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        let wrapped = wrap_plain(data, &self.host, self.port, self.auth.as_deref());
        self.inner.write(&wrapped)?;
        Ok(data.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        self.inner.flush()
    }
}

impl Stream for HttpObfs {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.inner.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(HttpObfs {
            inner: self.inner.dup()?,
            host: self.host.clone(),
            port: self.port,
            auth: self.auth.clone(),
            strip: self.strip.clone(),
            matched: self.matched,
        }))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.shutdown_write()
    }

    fn kill(&self) -> io::Result<()> {
        self.inner.kill()
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.inner.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.inner.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn base64_matches_rfc4648() {
        assert_eq!(base64(b""), "");
        assert_eq!(base64(b"f"), "Zg==");
        assert_eq!(base64(b"fo"), "Zm8=");
        assert_eq!(base64(b"foo"), "Zm9v");
        assert_eq!(base64(b"foob"), "Zm9vYg==");
        assert_eq!(base64(b"alice:hunter2"), "YWxpY2U6aHVudGVyMg==");
    }

    #[test]
    fn basic_auth_needs_both_fields() {
        assert_eq!(
            basic_auth("alice", "hunter2").unwrap(),
            "YWxpY2U6aHVudGVyMg=="
        );
        assert!(basic_auth("", "x").is_none());
        assert!(basic_auth("x", "").is_none());
    }

    #[test]
    fn padding_line_shape() {
        let p = padding_line();
        assert!(p.starts_with("Padding:"));
        assert!(p.ends_with("\r\n"));
        let body = &p[8..p.len() - 2];
        assert!(body.len() >= 16 && body.len() <= 31, "len {}", body.len());
        // First 16 chars are from the punctuation charset, tail is `~`s.
        let (head, tail) = body.split_at(16);
        assert!(head.bytes().all(|b| b"!#$()+<>?@[]^`{}".contains(&b)));
        assert!(tail.bytes().all(|b| b == b'~'));
    }

    #[test]
    fn connect_request_matches_the_format_string() {
        let r = connect_request("example.com", 443, Some("YWJj"), false);
        assert_eq!(
            r,
            "CONNECT example.com:443 HTTP/1.1\r\nHost: example.com:443\r\n\
             Proxy-Authorization: Basic YWJj\r\nUser-Agent: curl/7.54.0\r\n\
             Proxy-Connection: Keep-Alive\r\n\r\n"
        );
        // No auth line when there are no credentials; IPv6 is bracketed.
        let r = connect_request("::1", 80, None, false);
        assert!(r.starts_with("CONNECT [::1]:80 HTTP/1.1\r\nHost: [::1]:80\r\nUser-Agent:"));
        assert!(!r.contains("Proxy-Authorization"));
        // Padding inserts its line before Proxy-Connection.
        let r = connect_request("h", 1, None, true);
        assert!(r.contains("Padding:"));
        assert!(r.contains("\r\nProxy-Connection: Keep-Alive\r\n\r\n"));
    }

    #[test]
    fn wrap_plain_absolutizes_and_injects() {
        // A plain `GET /x HTTP/1.1` chunk becomes `GET http://host/x HTTP/1.1`
        // with the auth blob before the first CRLF.
        let w = wrap_plain(
            b"GET /x HTTP/1.1\r\nFoo: 1\r\n\r\nbody",
            "dest.example",
            8080,
            Some("YWJj"),
        );
        let s = String::from_utf8(w).unwrap();
        assert!(s.starts_with("GET http://dest.example:8080/x HTTP/1.1"));
        // The blob lands at the first \r\n\r\n — after Foo: 1, before the
        // terminator, exactly where the original's strstr points.
        assert!(s.contains(
            "Foo: 1\r\nProxy-Authorization: Basic YWJj\r\nProxy-Connection: Keep-Alive\r\n\r\nbody"
        ));
        // Port 80 elides the port.
        let w = wrap_plain(b"GET / HTTP/1.1\r\n\r\n", "h", 80, None);
        let s = String::from_utf8(w).unwrap();
        assert!(s.starts_with("GET http://h/ HTTP/1.1"));
        assert!(s.contains("\r\nProxy-Connection: Keep-Alive\r\n\r\n"));
        // An already-absolute target is left alone.
        let w = wrap_plain(b"GET http://x/ HTTP/1.1\r\n\r\n", "h", 80, None);
        let s = String::from_utf8(w).unwrap();
        assert!(s.starts_with("GET http://x/ HTTP/1.1"));
    }

    /// The plugin-mode reader strips the 53-byte fake response once, even
    /// split across reads, and passes everything after.
    #[test]
    fn httpobfs_strips_the_fake_response() {
        struct Fake(Vec<u8>, usize);
        impl Read for Fake {
            fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
                let n = (self.0.len() - self.1).min(buf.len().min(20));
                if n == 0 {
                    return Ok(0);
                }
                buf[..n].copy_from_slice(&self.0[self.1..self.1 + n]);
                self.1 += n;
                Ok(n)
            }
        }
        impl Write for Fake {
            fn write(&mut self, d: &[u8]) -> io::Result<usize> {
                Ok(d.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Fake {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                unimplemented!()
            }
        }
        let mut wire = FAKE_RESPONSE.to_vec();
        wire.extend_from_slice(b"real-payload");
        let mut s = HttpObfs {
            inner: Box::new(Fake(wire, 0)),
            host: "h".into(),
            port: 80,
            auth: None,
            strip: Some(FAKE_RESPONSE.to_vec()),
            matched: 0,
        };
        // Fake caps each read at 20B, so the payload arrives in pieces —
        // accumulate until EOF like a real consumer.
        let mut buf = [0u8; 64];
        let mut got = Vec::new();
        loop {
            let n = s.read(&mut buf).unwrap();
            if n == 0 {
                break;
            }
            got.extend_from_slice(&buf[..n]);
        }
        assert_eq!(&got, b"real-payload");
        // Without padding nothing is stripped.
        let mut s = HttpObfs {
            inner: Box::new(Fake(FAKE_RESPONSE.to_vec(), 0)),
            host: "h".into(),
            port: 80,
            auth: None,
            strip: None,
            matched: 0,
        };
        let n = s.read(&mut buf).unwrap();
        assert_eq!(n, 20); // raw passthrough
    }
}

#[cfg(test)]
mod interop {
    use super::*;
    use crate::backend::Server;
    use std::io::{Read, Write};

    fn env_addr(name: &str) -> (String, u16) {
        let v = std::env::var(name).unwrap_or_else(|_| panic!("{name} not set"));
        let (h, p) = v.rsplit_once(':').unwrap();
        (h.to_string(), p.parse().unwrap())
    }

    fn tcp_round_trip(kind: &str) {
        let (host, port) = env_addr(if kind == "HTTPS" {
            "SHADOWCORE_HTTPS_INTEROP"
        } else {
            "SHADOWCORE_HTTP_INTEROP"
        });
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&Server {
            kind: kind.into(),
            host: host.into(),
            port,
            method: "connect".into(), // force CONNECT even for domain targets
            sni: if kind == "HTTPS" {
                "https-connect.test".into()
            } else {
                String::new()
            },
            hpkp: std::env::var("SHADOWCORE_HTTPS_CERT")
                .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
                .unwrap_or_default(),
            ..Default::default()
        })
        .expect("backend");
        let mut s = backend.dial(&format!("{thost}:{tport}")).expect("dial");
        s.write_all(b"GET / HTTP/1.0\r\nHost: x\r\n\r\n")
            .expect("request");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        loop {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        return;
                    }
                }
                Err(e) => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "{kind} tcp: stalled waiting for the origin: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        panic!("{kind} tcp: origin never answered: {got:?}");
    }

    /// HTTP CONNECT against the independent Go proxy: `CONNECT`, a 200-class
    /// reply, then a plain tunnel to the origin.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn http_connect_tcp_round_trips_through_the_go_node() {
        tcp_round_trip("HTTP");
    }

    /// HTTPS CONNECT: the same exchange inside pinned-cert TLS.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn https_connect_tcp_round_trips_over_tls() {
        tcp_round_trip("HTTPS");
    }
}
