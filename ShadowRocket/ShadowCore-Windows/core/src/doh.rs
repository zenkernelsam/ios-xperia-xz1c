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
//! PING ack, batched receive-window credit including DATA padding, HPACK-encoded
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
        CONTINUATION, DATA, FLAG_ACK, FLAG_END_HEADERS, FLAG_END_STREAM, FLAG_PRIORITY, GOAWAY,
        HEADERS, PING, PREFACE, RST_STREAM, SETTINGS, WINDOW_UPDATE,
    };
    use std::io::{self, Read, Write};

    pub fn exchange<S: Read + Write>(
        s: &mut S,
        server: &DnsServer,
        query: &[u8],
    ) -> io::Result<super::Answer> {
        // RFC 8484: a DNS message is at most 65535 octets.
        if query.len() > 65_535 {
            return Err(invalid_data("doh h2: query exceeds DNS message limit"));
        }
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
        // The peer starts with a 16KiB maximum frame size and a 65535-byte
        // connection/stream window. Large DNS requests still obey both.
        let count = block.len().div_ceil(16_384);
        for (index, chunk) in block.chunks(16_384).enumerate() {
            h2::send_frame(
                s,
                if index == 0 { HEADERS } else { CONTINUATION },
                (if index + 1 == count {
                    FLAG_END_HEADERS
                } else {
                    0
                }) | if index == 0 && !post {
                    FLAG_END_STREAM
                } else {
                    0
                },
                1,
                chunk,
            )?;
        }
        if post {
            if query.is_empty() {
                h2::send_frame(s, DATA, FLAG_END_STREAM, 1, &[])?;
            } else {
                let count = query.len().div_ceil(16_384);
                for (index, chunk) in query.chunks(16_384).enumerate() {
                    h2::send_frame(
                        s,
                        DATA,
                        if index + 1 == count {
                            FLAG_END_STREAM
                        } else {
                            0
                        },
                        1,
                        chunk,
                    )?;
                }
            }
        }
        s.flush()?;

        let mut body = Vec::new();
        let mut frag = Vec::new();
        let mut header_ends = false;
        let mut status = None;
        let mut h3_advertised = false;
        let mut headers = hpack::Decoder::new();
        // Unlike the mux clients, this one-shot request sent empty SETTINGS.
        let mut inbound = h2::receive::Decoder::with_max_frame(16_384);
        let mut connection = h2::receive::Window::new(65_535);
        let mut stream = h2::receive::Window::new(65_535);
        let sent = if post { query.len() as i64 } else { 0 };
        let mut send_connection = 65_535 - sent;
        let mut send_stream = 65_535 - sent;
        let mut peer_initial = 65_535;
        let mut done = false;
        let mut replies = Vec::new();
        let mut input = [0u8; 16_384];
        while !done {
            let n = match s.read(&mut input) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "doh h2: response ended before END_STREAM",
                    ))
                }
                Ok(n) => n,
                Err(error) if error.kind() == io::ErrorKind::Interrupted => continue,
                Err(error) => return Err(error),
            };
            let result = inbound.feed(&input[..n], |event| {
                match event {
                    h2::receive::Event::Data {
                        sid,
                        payload,
                        flow_bytes,
                        end_stream,
                        frame_end,
                    } => {
                        if sid != 1 || done {
                            return Err(h2::receive::fail(1, "doh DATA on an inactive stream"));
                        }
                        connection.receive(flow_bytes, true)?;
                        stream.receive(flow_bytes, !end_stream)?;
                        if payload.len() > 65_535 - body.len() {
                            return Err(h2::receive::fail(1, "DoH body exceeds DNS message limit"));
                        }
                        body.extend_from_slice(payload);
                        if let Some(n) = connection.queue_update(0) {
                            h2::frame_into(&mut replies, WINDOW_UPDATE, 0, 0, &n.to_be_bytes());
                        }
                        if let Some(n) = stream.queue_update(0) {
                            h2::frame_into(&mut replies, WINDOW_UPDATE, 0, 1, &n.to_be_bytes());
                        }
                        done |= end_stream && frame_end;
                    }
                    h2::receive::Event::Frame {
                        typ,
                        flags,
                        sid,
                        payload,
                    } => {
                        let mut payload = h2::receive::unpad(typ, flags, payload)?;
                        match typ {
                            SETTINGS if flags & FLAG_ACK == 0 => {
                                for kv in payload.chunks_exact(6) {
                                    let id = u16::from_be_bytes([kv[0], kv[1]]);
                                    let value =
                                        u32::from_be_bytes(kv[2..6].try_into().unwrap()) as i64;
                                    match id {
                                        4 => {
                                            let delta = value - peer_initial;
                                            if value > i32::MAX as i64
                                                || send_stream + delta > i32::MAX as i64
                                            {
                                                return Err(h2::receive::fail(
                                                    3,
                                                    "DoH SETTINGS window overflow",
                                                ));
                                            }
                                            send_stream += delta;
                                            peer_initial = value;
                                        }
                                        5 if !(16_384..=0x00ff_ffff).contains(&value) => {
                                            return Err(h2::receive::fail(
                                                1,
                                                "invalid DoH peer maximum frame size",
                                            ));
                                        }
                                        _ => {}
                                    }
                                }
                                h2::frame_into(&mut replies, SETTINGS, FLAG_ACK, 0, &[]);
                            }
                            PING if flags & FLAG_ACK == 0 => {
                                h2::frame_into(&mut replies, PING, FLAG_ACK, 0, payload)
                            }
                            WINDOW_UPDATE => {
                                if sid == 0 {
                                    h2::receive::add_send_credit(&mut send_connection, payload)?;
                                } else if sid == 1 {
                                    h2::receive::add_send_credit(&mut send_stream, payload)?;
                                } else {
                                    return Err(h2::receive::fail(
                                        1,
                                        "DoH WINDOW_UPDATE on an idle stream",
                                    ));
                                }
                            }
                            HEADERS | CONTINUATION => {
                                if sid != 1 {
                                    return Err(h2::receive::fail(
                                        1,
                                        "DoH HEADERS on an idle stream",
                                    ));
                                }
                                if typ == HEADERS {
                                    header_ends = flags & FLAG_END_STREAM != 0;
                                    frag.clear();
                                    if flags & FLAG_PRIORITY != 0 {
                                        if payload.len() < 5 {
                                            return Err(h2::receive::fail(
                                                6,
                                                "short DoH HEADERS priority",
                                            ));
                                        }
                                        if u32::from_be_bytes(payload[..4].try_into().unwrap())
                                            & 0x7fff_ffff
                                            == sid
                                        {
                                            return Err(h2::receive::fail(
                                                1,
                                                "self-dependent DoH HEADERS priority",
                                            ));
                                        }
                                        payload = &payload[5..];
                                    }
                                }
                                frag.extend_from_slice(payload);
                                if flags & FLAG_END_HEADERS != 0 {
                                    for (name, value) in headers.decode(&frag).map_err(|_| {
                                        h2::receive::fail(9, "invalid DoH HPACK block")
                                    })? {
                                        match name.as_str() {
                                            ":status" => status = value.parse::<u16>().ok(),
                                            "alt-svc" => {
                                                h3_advertised |= super::alt_svc_offers_h3(&value)
                                            }
                                            _ => {}
                                        }
                                    }
                                    frag.clear();
                                    done |= header_ends;
                                }
                            }
                            RST_STREAM if sid == 1 => {
                                return Err(invalid_data(&format!(
                                    "doh h2: the stream was reset (error {})",
                                    u32::from_be_bytes(payload.try_into().unwrap())
                                )))
                            }
                            GOAWAY => return Err(invalid_data("doh h2: the peer sent GOAWAY")),
                            _ => {}
                        }
                    }
                }
                Ok(())
            });
            if let Err(error) = result {
                if error
                    .get_ref()
                    .is_some_and(|e| e.is::<h2::receive::Failure>())
                {
                    let payload = [
                        0u32.to_be_bytes(),
                        h2::receive::error_code(&error).to_be_bytes(),
                    ]
                    .concat();
                    let _ = h2::send_frame(s, GOAWAY, 0, 0, &payload).and_then(|()| s.flush());
                }
                return Err(error);
            }
            if !replies.is_empty() {
                s.write_all(&replies)?;
                s.flush()?;
                connection.confirm(u64::MAX);
                stream.confirm(u64::MAX);
                replies.clear();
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

    type WireFrame = (u8, u8, u32, Vec<u8>);

    fn run_h2_reply(
        reply: Vec<u8>,
        query: &[u8],
        post: bool,
        read_limit: usize,
    ) -> (io::Result<Answer>, Vec<WireFrame>) {
        struct Limited {
            inner: Mock,
            limit: usize,
        }
        impl Read for Limited {
            fn read(&mut self, output: &mut [u8]) -> io::Result<usize> {
                let size = output.len().min(self.limit);
                self.inner.read(&mut output[..size])
            }
        }
        impl Write for Limited {
            fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
                self.inner.write(bytes)
            }
            fn flush(&mut self) -> io::Result<()> {
                self.inner.flush()
            }
        }
        let written = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let mut io = Limited {
            inner: Mock {
                written: written.clone(),
                reads: reply.into(),
            },
            limit: read_limit,
        };
        let server = DnsServer::parse(if post {
            "https://doh.test/dns-query#post=true"
        } else {
            "https://doh.test/dns-query"
        })
        .unwrap();
        let result = http2::exchange(&mut io, &server, query);
        let wire = written.lock().unwrap().clone();
        let mut frames = Vec::new();
        if !wire.is_empty() {
            assert!(wire.starts_with(crate::h2::PREFACE));
            let mut input = std::io::Cursor::new(&wire[crate::h2::PREFACE.len()..]);
            while input.position() < input.get_ref().len() as u64 {
                frames.push(crate::h2::read_frame(&mut input).unwrap());
            }
        }
        (result, frames)
    }

    fn h2_response(body: &[u8]) -> Vec<u8> {
        use crate::h2::*;
        let mut wire = frame(SETTINGS, 0, 0, &[]);
        wire.extend(frame(HEADERS, FLAG_END_HEADERS, 1, &[0x88]));
        if body.is_empty() {
            wire.extend(frame(DATA, FLAG_END_STREAM, 1, &[]));
        }
        let count = body.len().div_ceil(16_384);
        for (index, chunk) in body.chunks(16_384).enumerate() {
            wire.extend(frame(
                DATA,
                if index + 1 == count {
                    FLAG_END_STREAM
                } else {
                    0
                },
                1,
                chunk,
            ));
        }
        wire
    }

    #[test]
    fn receive_flow_doh_empty_end_emits_no_zero_window_update() {
        let (answer, frames) = run_h2_reply(h2_response(&[]), b"query", false, usize::MAX);
        assert!(answer.unwrap().body.is_empty());
        assert!(frames
            .iter()
            .all(|frame| frame.0 != crate::h2::WINDOW_UPDATE));
    }

    #[test]
    fn receive_flow_doh_unknown_control_flags_do_not_strip_settings_or_ping() {
        use crate::h2::*;
        let mut wire = frame(SETTINGS, FLAG_PADDED, 0, &[0, 5, 0, 0, 0x80, 0]);
        wire.extend(frame(PING, FLAG_PADDED, 0, &[0x5a; 8]));
        wire.extend(h2_response(b"DNS!"));
        let (answer, frames) = run_h2_reply(wire, b"query", false, usize::MAX);
        assert_eq!(answer.unwrap().body, b"DNS!");
        assert!(frames.contains(&(PING, FLAG_ACK, 0, vec![0x5a; 8])));
        assert_eq!(
            frames
                .iter()
                .filter(|f| f.0 == SETTINGS && f.1 == FLAG_ACK)
                .count(),
            2
        );
    }

    #[test]
    fn receive_flow_doh_padding_survives_one_byte_input_fragments() {
        use crate::h2::*;
        let mut wire = frame(HEADERS, FLAG_END_HEADERS, 1, &[0x88]);
        wire.extend(frame(
            DATA,
            FLAG_PADDED | FLAG_END_STREAM,
            1,
            &[2, b'a', b'b', b'c', 0, 0],
        ));
        let (answer, frames) = run_h2_reply(wire, b"query", false, 1);
        assert_eq!(answer.unwrap().body, b"abc");
        assert!(frames.iter().all(|f| f.0 != WINDOW_UPDATE));
    }

    #[test]
    fn receive_flow_doh_padding_only_frames_still_consume_flow_credit() {
        use crate::h2::*;
        let mut wire = frame(HEADERS, FLAG_END_HEADERS, 1, &[0x88]);
        let mut padding = [0u8; 256];
        padding[0] = 255;
        for _ in 0..128 {
            wire.extend(frame(DATA, FLAG_PADDED, 1, &padding));
        }
        wire.extend(frame(DATA, FLAG_END_STREAM, 1, &[]));
        let (answer, frames) = run_h2_reply(wire, b"query", false, usize::MAX);
        assert!(answer.unwrap().body.is_empty());
        let updates = frames
            .into_iter()
            .filter(|f| f.0 == WINDOW_UPDATE)
            .map(|f| (f.2, u32::from_be_bytes(f.3.try_into().unwrap())))
            .collect::<Vec<_>>();
        assert_eq!(updates, [(0, 32768), (1, 32768)]);
    }

    #[test]
    fn receive_flow_doh_rejects_malformed_frames_and_unadvertised_frame_sizes() {
        use crate::h2::*;
        for bad in [
            frame(WINDOW_UPDATE, 0, 0, &[0; 4]),
            frame(WINDOW_UPDATE, 0, 0, &[0; 3]),
            frame(DATA, FLAG_PADDED, 1, &[]),
            frame(DATA, FLAG_PADDED, 1, &[2, 0]),
            frame(CONTINUATION, FLAG_END_HEADERS, 1, &[0x88]),
            frame(DATA, FLAG_END_STREAM, 1, &vec![0x5a; 16_385]),
        ] {
            let (answer, frames) = run_h2_reply(bad, b"query", false, usize::MAX);
            assert!(answer.is_err());
            assert_eq!(frames.last().unwrap().0, GOAWAY);
        }
    }

    #[test]
    fn receive_flow_doh_fragmented_headers_keep_end_stream_on_the_headers_frame() {
        use crate::h2::*;
        let block = hpack::encode(&[(":status", "200"), ("alt-svc", "h3=\":443\"")]);
        for header_end in [false, true] {
            let mut wire = frame(
                HEADERS,
                if header_end { FLAG_END_STREAM } else { 0 },
                1,
                &block[..3],
            );
            wire.extend(frame(
                CONTINUATION,
                FLAG_END_HEADERS | FLAG_END_STREAM,
                1,
                &block[3..],
            ));
            if !header_end {
                wire.extend(frame(DATA, FLAG_END_STREAM, 1, b"DNS!"));
            }
            let (answer, _) = run_h2_reply(wire, b"query", false, 1);
            let answer = answer.unwrap();
            assert_eq!(
                answer.body,
                if header_end {
                    b"".as_slice()
                } else {
                    b"DNS!".as_slice()
                }
            );
            assert!(answer.h3_advertised);
        }
    }

    #[test]
    fn receive_flow_doh_enforces_the_dns_message_boundary() {
        let valid = (0..65_535).map(|i| (i % 251) as u8).collect::<Vec<_>>();
        let (answer, _) = run_h2_reply(h2_response(&valid), b"query", false, usize::MAX);
        assert_eq!(answer.unwrap().body, valid);
        let (answer, _) = run_h2_reply(h2_response(&vec![0; 65_536]), b"query", false, usize::MAX);
        assert!(answer
            .unwrap_err()
            .to_string()
            .contains("DNS message limit"));
        let (answer, frames) = run_h2_reply(Vec::new(), &vec![0; 65_536], false, usize::MAX);
        assert!(answer
            .unwrap_err()
            .to_string()
            .contains("DNS message limit"));
        assert!(frames.is_empty());
    }

    #[test]
    fn receive_flow_doh_large_get_and_post_respect_initial_frame_limits() {
        use crate::h2::*;
        let query = (0..65_535).map(|i| (i % 251) as u8).collect::<Vec<_>>();
        for post in [false, true] {
            let (answer, frames) = run_h2_reply(h2_response(b"DNS!"), &query, post, usize::MAX);
            assert_eq!(answer.unwrap().body, b"DNS!");
            assert!(frames.iter().all(|f| f.3.len() <= 16_384));
            if post {
                let data = frames.iter().filter(|f| f.0 == DATA).collect::<Vec<_>>();
                assert_eq!(data.len(), 4);
                assert_eq!(
                    data.iter().filter(|f| f.1 & FLAG_END_STREAM != 0).count(),
                    1
                );
                assert_eq!(data.last().unwrap().1, FLAG_END_STREAM);
                assert_eq!(
                    data.iter()
                        .flat_map(|f| f.3.iter().copied())
                        .collect::<Vec<_>>(),
                    query
                );
            } else {
                let headers = frames
                    .iter()
                    .filter(|f| matches!(f.0, HEADERS | CONTINUATION))
                    .collect::<Vec<_>>();
                assert!(headers.len() > 1);
                assert_eq!(headers[0].1, FLAG_END_STREAM);
                assert_eq!(headers.last().unwrap().1, FLAG_END_HEADERS);
                assert!(headers[1..].iter().all(|f| f.1 & FLAG_END_STREAM == 0));
            }
        }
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
        // This tiny terminal body does not need a WINDOW_UPDATE.
        let mut frames = std::io::Cursor::new(&w[http2::PREFACE.len()..]);
        while (frames.position() as usize) < w.len() - http2::PREFACE.len() {
            assert_ne!(
                crate::h2::read_frame(&mut frames).unwrap().0,
                http2::WINDOW_UPDATE
            );
        }
    }
}
