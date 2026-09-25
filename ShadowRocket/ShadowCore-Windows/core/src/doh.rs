//! DNS over HTTPS — `DLWDohSocket`'s two negotiated paths.
//!
//! The original offers ALPN `["h2", "http/1.1"]` and lets the handshake
//! choose: `h2` runs an nghttp2 session; anything else runs a hand-rolled
//! HTTP/1.1 POST. `socketDidHandshake:` clears the bit that did not
//! negotiate, which is what the `h2` argument below is.
//!
//! The HTTP/1.1 request is verbatim:
//!
//! ```text
//! POST <path> HTTP/1.1
//! Host: <peer>
//! Content-Type: application/dns-message
//! Accept: application/dns-message
//! Content-Length: <n>
//!
//! <dns message>
//! ```
//!
//! and its reader is llhttp's share of the original: status line, headers,
//! then the body by content-length or chunked coding.
//!
//! The h2 path is a minimal client for exactly the socket's job — one request
//! at a time on stream 1, no multiplexing needed because the resolver asks
//! sequentially. It speaks the real protocol: client preface, SETTINGS ack,
//! PING ack, WINDOW_UPDATE for every DATA byte it accepts, HPACK-encoded
//! request headers and a full HPACK decoder (dynamic table, Huffman) for the
//! response. GET is the default — `:path` is `<path>?dns=<base64url>` — and
//! the `post` fragment flips to POST with a DATA body, `isPOST`'s branch.
//!
//! `h3://` (DoH3) is a different socket entirely — `DLWDoqSocket` over QUIC —
//! and stays a named error until QUIC is ported.

use crate::dns_server::DnsServer;
use std::io::{self, Read, Write};

/// What a DoH exchange yields. `body` is the DNS answer; `h3_advertised`
/// records the `on_header` callback's `alt-svc` arm — a response whose
/// `alt-svc` value opens with `h3=` (or a draft `h3-` token) makes the
/// socket spawn its h3 channel, which `shouldUseHTTP3` then prefers.
#[derive(Debug)]
pub struct Answer {
    pub body: Vec<u8>,
    /// `alt-svc` value begins `h3=` or `h3-` — the binary's byte test:
    /// `len >= 4`, `'h'`, `'3'`, then a byte that is `=` or `-`.
    pub h3_advertised: bool,
}

/// The `alt-svc` value test, byte-for-byte: `a6 >= 4 && v[0] == 'h' &&
/// v[1] == '3' && (v[2] | 0x10) == '='` — `h3=` plain or an `h3-29`-style
/// draft token.
pub(crate) fn alt_svc_offers_h3(value: &str) -> bool {
    let b = value.as_bytes();
    b.len() >= 4 && b[0] == b'h' && b[1] == b'3' && (b[2] | 0x10) == b'='
}

/// One query/answer exchange over a connected stream — TLS with ALPN
/// negotiated, exactly as `tcpSocketDidSecure:` leaves it.
pub fn exchange<S: Read + Write>(
    stream: &mut S,
    h2: bool,
    server: &DnsServer,
    query: &[u8],
) -> io::Result<Answer> {
    if h2 {
        http2::exchange(stream, server, query)
    } else {
        http1(stream, server, query)
    }
}

/// `base64UrlEncodedString` — URL-safe alphabet, no padding, which is what a
/// DoH `?dns=` parameter carries.
pub(crate) fn base64url(data: &[u8]) -> String {
    const ALPHA: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    let mut out = String::with_capacity(data.len() * 4 / 3 + 4);
    for chunk in data.chunks(3) {
        let b = [
            chunk[0],
            *chunk.get(1).unwrap_or(&0),
            *chunk.get(2).unwrap_or(&0),
        ];
        let n = (b[0] as u32) << 16 | (b[1] as u32) << 8 | b[2] as u32;
        out.push(ALPHA[(n >> 18) as usize & 63] as char);
        out.push(ALPHA[(n >> 12) as usize & 63] as char);
        if chunk.len() > 1 {
            out.push(ALPHA[(n >> 6) as usize & 63] as char);
        }
        if chunk.len() > 2 {
            out.push(ALPHA[n as usize & 63] as char);
        }
    }
    out
}

/// The `flags & 1` path: one HTTP/1.1 POST, verbatim the format string the
/// original writes — `Host:` is `peer` (no port decoration), matching the
/// argument order in `submitRequest:`.
fn http1<S: Read + Write>(s: &mut S, server: &DnsServer, query: &[u8]) -> io::Result<Answer> {
    let head = format!(
        "POST {} HTTP/1.1\r\nHost: {}\r\nContent-Type: application/dns-message\r\n\
         Accept: application/dns-message\r\nContent-Length: {}\r\n\r\n",
        server.path(),
        server.peer(),
        query.len()
    );
    s.write_all(head.as_bytes())?;
    s.write_all(query)?;
    s.flush()?;
    read_http1(s)
}

/// llhttp's share: consume the status line and headers, then the body by
/// `Content-Length`, `Transfer-Encoding: chunked`, or connection close. A
/// status that is not 200 is reported as itself — returning the body would
/// only have `dns::parse` fail on markup with a less truthful error.
fn read_http1<S: Read>(s: &mut S) -> io::Result<Answer> {
    let mut buf = Vec::with_capacity(1024);
    let mut tmp = [0u8; 8192];
    // Headers first: read until the blank line arrives.
    let head_end = loop {
        if let Some(i) = find(&buf, b"\r\n\r\n") {
            break i + 4;
        }
        let n = s.read(&mut tmp)?;
        if n == 0 {
            return Err(io::Error::new(
                io::ErrorKind::UnexpectedEof,
                "doh: the peer closed before the response headers",
            ));
        }
        buf.extend_from_slice(&tmp[..n]);
        if buf.len() > 65536 {
            // llhttp's HPE_HEADER_OVERFLOW → `response error => %s`.
            return Err(invalid_data("response error => header overflow"));
        }
    };
    let head = String::from_utf8_lossy(&buf[..head_end]).into_owned();
    let mut lines = head.split("\r\n");
    let status: u16 = lines
        .next()
        .and_then(|l| l.split_whitespace().nth(1))
        .and_then(|c| c.parse().ok())
        // llhttp's status-line failure → `response error => %s`.
        .ok_or_else(|| invalid_data("response error => invalid status line"))?;
    let mut content_length = None;
    let mut chunked = false;
    let mut h3_advertised = false;
    for line in lines {
        if let Some((name, value)) = line.split_once(':') {
            match name.trim().to_ascii_lowercase().as_str() {
                "content-length" => content_length = value.trim().parse::<usize>().ok(),
                "transfer-encoding" => chunked = value.to_ascii_lowercase().contains("chunked"),
                "alt-svc" => h3_advertised |= alt_svc_offers_h3(value.trim()),
                _ => {}
            }
        }
    }
    if status != 200 {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            format!("doh: the server answered HTTP {status}"),
        ));
    }
    // The body begins wherever the headers ended; what is already buffered
    // counts against the framing.
    let mut body = buf.split_off(head_end);
    let answer = |body| Answer {
        body,
        h3_advertised,
    };
    if let Some(len) = content_length {
        while body.len() < len {
            let n = s.read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "doh: the peer closed mid-body",
                ));
            }
            body.extend_from_slice(&tmp[..n]);
        }
        body.truncate(len);
        return Ok(answer(body));
    }
    if chunked {
        return read_chunked(s, &mut body).map(answer);
    }
    // No framing declared: HTTP/1.0 style, the body is what arrives until
    // close. DoH servers on HTTP/1.1 always declare a length, so reaching
    // here is the degenerate case.
    loop {
        let n = s.read(&mut tmp)?;
        if n == 0 {
            return Ok(answer(body));
        }
        body.extend_from_slice(&tmp[..n]);
    }
}

/// The chunked coding: `hexlen CRLF data CRLF` until a zero-length chunk.
fn read_chunked<S: Read>(s: &mut S, buf: &mut Vec<u8>) -> io::Result<Vec<u8>> {
    let mut tmp = [0u8; 8192];
    let mut out = Vec::new();
    loop {
        // A chunk header line within `buf`.
        let line_end = loop {
            if let Some(i) = find(buf, b"\r\n") {
                break i;
            }
            let n = s.read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "doh: the peer closed inside a chunked body",
                ));
            }
            buf.extend_from_slice(&tmp[..n]);
        };
        let line = String::from_utf8_lossy(&buf[..line_end]).into_owned();
        buf.drain(..line_end + 2);
        let len = usize::from_str_radix(line.trim().split(';').next().unwrap_or(""), 16)
            // llhttp's chunked-length failure → `response error => %s`.
            .map_err(|_| invalid_data("response error => bad chunk length"))?;
        if len == 0 {
            // The trailer is consumed up to the blank line, then done.
            loop {
                if find(buf, b"\r\n") == Some(0) {
                    return Ok(out);
                }
                if let Some(i) = find(buf, b"\r\n") {
                    buf.drain(..i + 2);
                    if buf.starts_with(b"\r\n") {
                        return Ok(out);
                    }
                    continue;
                }
                let n = s.read(&mut tmp)?;
                if n == 0 {
                    return Ok(out);
                }
                buf.extend_from_slice(&tmp[..n]);
            }
        }
        while buf.len() < len + 2 {
            let n = s.read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "doh: the peer closed mid-chunk",
                ));
            }
            buf.extend_from_slice(&tmp[..n]);
        }
        out.extend_from_slice(&buf[..len]);
        buf.drain(..len + 2);
    }
}

fn find(hay: &[u8], needle: &[u8]) -> Option<usize> {
    hay.windows(needle.len()).position(|w| w == needle)
}

fn invalid_data(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.to_string())
}

/// The minimal HTTP/2 client: preface, SETTINGS, one request on stream 1,
/// frames until END_STREAM. nghttp2 does all of this for the original; the
/// DNS-only scope is what makes a small client honest — sequential queries
/// mean no stream multiplexing, and a DNS answer fits inside any peer's
/// initial window.
mod http2 {
    use super::{base64url, invalid_data};
    use crate::dns_server::DnsServer;
    use crate::h2::{self, hpack};
    pub use crate::h2::{
        CONTINUATION, DATA, FLAG_ACK, FLAG_END_HEADERS, FLAG_END_STREAM, FLAG_PADDED,
        FLAG_PRIORITY, GOAWAY, HEADERS, PING, PREFACE, PRIORITY, PUSH_PROMISE, RST_STREAM,
        SETTINGS, WINDOW_UPDATE,
    };
    use std::io::{self, Read, Write};

    pub fn exchange<S: Read + Write>(
        s: &mut S,
        server: &DnsServer,
        query: &[u8],
    ) -> io::Result<super::Answer> {
        s.write_all(PREFACE)?;
        h2::send_frame(s, SETTINGS, 0, 0, &[])?;
        let post = server.is_post();
        let authority = server.authority();
        let path = if post {
            server.path().to_string()
        } else {
            format!("{}?dns={}", server.path(), base64url(query))
        };
        let length = query.len().to_string();
        let mut fields: Vec<(&str, &str)> = vec![
            (":method", if post { "POST" } else { "GET" }),
            (":scheme", "https"),
            (":authority", &authority),
            (":path", &path),
            ("accept", "application/dns-message"),
            ("content-type", "application/dns-message"),
        ];
        if post {
            fields.push(("content-length", &length));
        }
        let block = hpack::encode(&fields);
        h2::send_frame(
            s,
            HEADERS,
            FLAG_END_HEADERS | if post { 0 } else { FLAG_END_STREAM },
            1,
            &block,
        )?;
        if post {
            h2::send_frame(s, DATA, FLAG_END_STREAM, 1, query)?;
        }
        s.flush()?;

        let mut body = Vec::new();
        let mut frag = Vec::new(); // HEADERS/CONTINUATION block in flight
        let mut status = None;
        let mut h3_advertised = false;
        let mut decoder = hpack::Decoder::new();
        loop {
            let (typ, flags, sid, mut payload) = h2::read_frame(s)?;
            // RFC 7540's shared frame surgery: PADDED trims, PRIORITY skips.
            if flags & FLAG_PADDED != 0 && !payload.is_empty() {
                let pad = payload[0] as usize;
                let end = payload.len().saturating_sub(1 + pad);
                payload = payload[1..=end.min(payload.len() - 1)].to_vec();
            }
            match typ {
                SETTINGS => {
                    if flags & FLAG_ACK == 0 {
                        h2::send_frame(s, SETTINGS, FLAG_ACK, 0, &[])?;
                        s.flush()?;
                    }
                }
                PING => {
                    if flags & FLAG_ACK == 0 {
                        h2::send_frame(s, PING, FLAG_ACK, 0, &payload)?;
                        s.flush()?;
                    }
                }
                WINDOW_UPDATE | PRIORITY => {}
                HEADERS | CONTINUATION => {
                    if typ == HEADERS && flags & FLAG_PRIORITY != 0 && payload.len() >= 5 {
                        payload.drain(..5);
                    }
                    frag.extend_from_slice(&payload);
                    if flags & FLAG_END_HEADERS != 0 {
                        for (name, value) in decoder.decode(&frag)? {
                            match name.as_str() {
                                ":status" => status = value.parse::<u16>().ok(),
                                "alt-svc" => h3_advertised |= super::alt_svc_offers_h3(&value),
                                _ => {}
                            }
                        }
                        frag.clear();
                    }
                }
                DATA => {
                    if sid == 1 {
                        // Keep the flow-control windows honest: every DATA
                        // byte accepted is credited back, connection and
                        // stream, so a long-lived socket never stalls.
                        h2::send_frame(
                            s,
                            WINDOW_UPDATE,
                            0,
                            0,
                            &(payload.len() as u32).to_be_bytes(),
                        )?;
                        h2::send_frame(
                            s,
                            WINDOW_UPDATE,
                            0,
                            1,
                            &(payload.len() as u32).to_be_bytes(),
                        )?;
                        s.flush()?;
                        body.extend_from_slice(&payload);
                    }
                }
                RST_STREAM if sid == 1 => {
                    let code = payload
                        .get(..4)
                        .map(|b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]))
                        .unwrap_or(0);
                    return Err(invalid_data(&format!(
                        "doh h2: the stream was reset (error {code})"
                    )));
                }
                GOAWAY => {
                    return Err(invalid_data("doh h2: the peer sent GOAWAY"));
                }
                PUSH_PROMISE => {
                    return Err(invalid_data("doh h2: unexpected PUSH_PROMISE"));
                }
                _ => {}
            }
            if sid == 1 && flags & FLAG_END_STREAM != 0 {
                break;
            }
        }
        match status {
            Some(200) => Ok(super::Answer {
                body,
                h3_advertised,
            }),
            Some(code) => Err(invalid_data(&format!(
                "doh h2: the server answered :status {code}"
            ))),
            None => Err(invalid_data("doh h2: the response carried no :status")),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A request/response pair over an in-memory pipe: what the client writes
    /// the test inspects, and the reply is scripted up front.
    struct Mock {
        written: std::sync::Arc<std::sync::Mutex<Vec<u8>>>,
        reads: std::collections::VecDeque<u8>,
    }

    impl Read for Mock {
        fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
            if self.reads.is_empty() {
                return Ok(0);
            }
            let n = buf.len().min(self.reads.len());
            for b in buf.iter_mut().take(n) {
                *b = self.reads.pop_front().unwrap();
            }
            Ok(n)
        }
    }
    impl Write for Mock {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.written.lock().unwrap().extend_from_slice(buf);
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    fn server() -> DnsServer {
        DnsServer::parse("https://doh.test/dns-query").expect("parse")
    }

    /// The H1 request is byte-for-byte the format string the original writes.
    #[test]
    fn the_h1_request_is_the_verbatim_format() {
        let written = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let reply = b"HTTP/1.1 200 OK\r\nContent-Type: application/dns-message\r\nContent-Length: 3\r\n\r\nabc";
        let mut s = Mock {
            written: written.clone(),
            reads: reply.iter().cloned().collect(),
        };
        let body = http1(&mut s, &server(), b"QRY").expect("exchange");
        assert_eq!(body.body, b"abc");
        let req = String::from_utf8(written.lock().unwrap().clone()).unwrap();
        assert!(req.starts_with("POST /dns-query HTTP/1.1\r\n"), "{req}");
        assert!(req.contains("Host: doh.test\r\n"), "{req}");
        assert!(req.contains("Content-Type: application/dns-message\r\n"));
        assert!(req.contains("Accept: application/dns-message\r\n"));
        assert!(req.contains("Content-Length: 3\r\n\r\nQRY"), "{req}");
    }

    /// A chunked reply decodes to the same body a content-length reply would.
    #[test]
    fn the_h1_reader_accepts_a_chunked_body() {
        let written = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let reply = b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n";
        let mut s = Mock {
            written,
            reads: reply.iter().cloned().collect(),
        };
        let body = http1(&mut s, &server(), b"QRY").expect("exchange");
        assert_eq!(body.body, b"abcde");
    }

    /// A non-200 answer is an error with the status in it, not a body the DNS
    /// parser would choke on with a vaguer message.
    #[test]
    fn a_non_200_h1_answer_is_the_status_error() {
        let written = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let reply = b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n";
        let mut s = Mock {
            written,
            reads: reply.iter().cloned().collect(),
        };
        let e = http1(&mut s, &server(), b"QRY").expect_err("404");
        assert!(e.to_string().contains("404"), "{e}");
    }

    /// The h2 leg against a scripted peer: the client must send the preface,
    /// an empty SETTINGS, a HEADERS frame with the GET `:path`, and answer
    /// the peer's SETTINGS with an ACK. The reply carries :status 200 via an
    /// indexed field and one DATA frame.
    #[test]
    fn the_h2_exchange_runs_the_real_frame_dance() {
        let mut reply = Vec::new();
        // Server SETTINGS (empty), then HEADERS on stream 1: 0x88 = :status 200
        // indexed; then DATA with END_STREAM.
        reply.extend_from_slice(&[0, 0, 0, 4, 0, 0, 0, 0, 0]); // SETTINGS empty
        reply.extend_from_slice(&[0, 0, 1, 1, 0x4, 0, 0, 0, 1, 0x88]); // HEADERS :status 200
        let payload = b"DNS!";
        let mut data = vec![0, 0, payload.len() as u8, 0, 0x1, 0, 0, 0, 1];
        data.extend_from_slice(payload);
        reply.extend_from_slice(&data);

        let written = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let mut s = Mock {
            written: written.clone(),
            reads: reply.iter().cloned().collect(),
        };
        let body = http2::exchange(&mut s, &server(), b"QRY").expect("exchange");
        assert_eq!(body.body, b"DNS!");

        let w = written.lock().unwrap().clone();
        assert!(w.starts_with(http2::PREFACE), "client preface first");
        // A HEADERS frame on stream 1 exists with END_HEADERS|END_STREAM.
        assert!(w.windows(9).any(|f| f[3] == 1 && f[4] & 0x5 == 0x5));
        // The peer's SETTINGS got an ACK: a zero-length SETTINGS with flag 1.
        assert!(w
            .windows(9)
            .any(|f| f[0..3] == [0, 0, 0] && f[3] == 4 && f[4] == 1));
        // DATA on stream 1 was flow-controlled: a WINDOW_UPDATE for it.
        assert!(w.windows(9).any(|f| f[3] == 8));
    }
}
