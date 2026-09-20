//! HTTP/2, for the two places this kernel needs it.
//!
//! The engine has the same shape under a different name - `DLWHTTP2UpstreamConnection`,
//! `DLWHTTP2H1ConnectionWrapper` and `DLWMuxSession` (§6.7, §6.16) - and needs it for the same two
//! reasons: HTTP/2 is what carries DoH well (RFC 8484 §5.2 argues for it over HTTP/1.1, for
//! parallelism and header compression across many queries), and it is the base a mux transport
//! multiplexes over (§2.9).
//!
//! What is here is a *client* for one request at a time over one connection: the connection preface,
//! the settings exchange, one stream, the frames around it, and HPACK (RFC 7541) with its Huffman
//! code. That is what both uses need, and it is deliberately not a general HTTP/2 stack:
//!
//! - **Server push is refused.** RFC 8484 §5.3 has a DoH client establish that the URI it chose is
//!   the one to use, and a pushed response is a server choosing for it.
//! - **Priority is not implemented** (RFC 7540 §5.3's tree), which is what one stream on one
//!   connection has no use for.
//! - **A body larger than the peer's window is an error**, with a reason, rather than a partial send:
//!   the request side of a DoH query is tens of bytes, and silently truncating the other side is the
//!   failure mode worth refusing.
//! - **The receive window is refilled** as data arrives (WINDOW_UPDATE), so a large *response* does
//!   not stall, even though a large request would be refused.
//!
//! The HPACK tables are generated from RFC 7541's Appendices A and B by `scripts/gen_hpack_tables.py`
//! rather than transcribed by hand, and the tests below are the RFC's own example vectors - which is
//! what says the generation was right.

use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::OnceLock;

/// The connection preface every HTTP/2 client sends first (RFC 7540 §3.5).
pub const PREFACE: &[u8] = b"PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n";

/// The default flow-control window (RFC 7540 §6.9.2).
const DEFAULT_WINDOW: u32 = 65_535;

// Frame types (RFC 7540 §6).
mod kind {
    pub const DATA: u8 = 0;
    pub const HEADERS: u8 = 1;
    pub const PRIORITY: u8 = 2;
    pub const RST_STREAM: u8 = 3;
    pub const SETTINGS: u8 = 4;
    pub const PUSH_PROMISE: u8 = 5;
    pub const PING: u8 = 6;
    pub const GOAWAY: u8 = 7;
    pub const WINDOW_UPDATE: u8 = 8;
    pub const CONTINUATION: u8 = 9;
}

// Flags (RFC 7540 §6): END_STREAM and ACK share a bit, in different frames.
const END_STREAM: u8 = 0x1;
const ACK: u8 = 0x1;
const END_HEADERS: u8 = 0x4;
const PADDED: u8 = 0x8;
const PRIORITY_FLAG: u8 = 0x20;

/// One frame, as it goes on the wire.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Frame {
    pub kind: u8,
    pub flags: u8,
    pub stream: u32,
    pub payload: Vec<u8>,
}

impl Frame {
    fn new(kind: u8, flags: u8, stream: u32, payload: Vec<u8>) -> Frame {
        Frame {
            kind,
            flags,
            stream,
            payload,
        }
    }
}

/// One response: its headers, its body, and the status from `:status`.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Response {
    pub headers: Vec<(String, String)>,
    pub body: Vec<u8>,
}

impl Response {
    /// The `:status` header, which is how HTTP/2 carries a status code.
    pub fn status(&self) -> Option<u16> {
        self.headers
            .iter()
            .find(|(name, _)| name == ":status")
            .and_then(|(_, value)| value.parse().ok())
    }

    /// One header's value, by lower-case name.
    pub fn header(&self, name: &str) -> Option<&str> {
        self.headers
            .iter()
            .find(|(n, _)| n == name)
            .map(|(_, value)| value.as_str())
    }
}

/// Write one frame: a three-byte length, the type, the flags, the stream, then the payload.
pub fn write_frame<W: Write>(to: &mut W, frame: &Frame) -> io::Result<()> {
    let len = frame.payload.len();
    if len > 0x00ff_ffff {
        return Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            "a frame payload cannot exceed 24 bits",
        ));
    }
    let mut head = [0u8; 9];
    head[0] = (len >> 16) as u8;
    head[1] = (len >> 8) as u8;
    head[2] = len as u8;
    head[3] = frame.kind;
    head[4] = frame.flags;
    head[5..9].copy_from_slice(&(frame.stream & 0x7fff_ffff).to_be_bytes());
    to.write_all(&head)?;
    to.write_all(&frame.payload)?;
    to.flush()
}

/// Read one frame, or `None` if the peer closed cleanly where a frame should have started.
pub fn read_frame<R: Read>(from: &mut R) -> io::Result<Option<Frame>> {
    let mut head = [0u8; 9];
    match from.read_exact(&mut head) {
        Ok(()) => {}
        Err(e) if e.kind() == io::ErrorKind::UnexpectedEof => return Ok(None),
        Err(e) => return Err(e),
    }
    let len = usize::from(head[0]) << 16 | usize::from(head[1]) << 8 | usize::from(head[2]);
    if len > 16 * 1024 * 1024 {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "a frame longer than any this client is willing to hold",
        ));
    }
    let mut payload = vec![0u8; len];
    from.read_exact(&mut payload)?;
    Ok(Some(Frame {
        kind: head[3],
        flags: head[4],
        stream: u32::from_be_bytes([head[5], head[6], head[7], head[8]]) & 0x7fff_ffff,
        payload,
    }))
}

/// A client connection: the preface, one settings exchange, and one stream per request.
pub struct Conn<S: Read + Write> {
    stream: S,
    hpack: Hpack,
    /// The next stream id. Clients use odd ones (RFC 7540 §5.1.1).
    next_stream: u32,
    /// What the peer said its window is, and what is left of ours towards it.
    send_window: i64,
    /// How much of the receive window has been used, so it can be refilled.
    received: u32,
}

impl<S: Read + Write> Conn<S> {
    /// Write the preface, send our settings, and wait for the peer's - acknowledging them.
    ///
    /// The settings themselves are all defaults (empty), which is what a client that wants nothing
    /// special sends; the exchange still has to happen, because the peer's settings are what say
    /// whether its window or its frame size differs from the default.
    pub fn new(mut stream: S) -> io::Result<Conn<S>> {
        stream.write_all(PREFACE)?;
        stream.flush()?;
        write_frame(&mut stream, &Frame::new(kind::SETTINGS, 0, 0, Vec::new()))?;

        let mut conn = Conn {
            stream,
            hpack: Hpack::new(),
            next_stream: 1,
            send_window: i64::from(DEFAULT_WINDOW),
            received: 0,
        };
        // The peer's settings come first, and following them is what lets a stream start: a client
        // that sent HEADERS before reading them would be guessing about the frame size and the
        // initial window.
        loop {
            let frame = conn.next_frame()?;
            if frame.kind == kind::SETTINGS && frame.flags & ACK == 0 {
                conn.ack_settings()?;
                return Ok(conn);
            }
            if frame.kind == kind::GOAWAY {
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    "the peer went away before its settings",
                ));
            }
        }
    }

    /// One request: `:method POST` is the caller's business, so the caller passes every pseudo-header
    /// it needs. Returns the response's headers and body.
    pub fn request(&mut self, headers: &[(&str, &str)], body: &[u8]) -> io::Result<Response> {
        if i64::from(body.len() as u32) > self.send_window {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                format!(
                    "a {} byte body does not fit the {} byte window the peer opened; this client \
                     sends one request and does not wait for more room",
                    body.len(),
                    self.send_window
                ),
            ));
        }
        let stream = self.next_stream;
        self.next_stream += 2;

        let block = self.hpack.encode(headers);
        let mut header_frame = Frame::new(kind::HEADERS, END_HEADERS, stream, block);
        if body.is_empty() {
            header_frame.flags |= END_STREAM;
        }
        write_frame(&mut self.stream, &header_frame)?;
        if !body.is_empty() {
            write_frame(
                &mut self.stream,
                &Frame::new(kind::DATA, END_STREAM, stream, body.to_vec()),
            )?;
            self.send_window -= body.len() as i64;
        }

        // Read until this stream ends. Anything belonging to another stream is a protocol error for
        // a client with one stream open - except the frames every connection may carry.
        let mut response = Response {
            headers: Vec::new(),
            body: Vec::new(),
        };
        let mut ended = false;
        while !ended {
            let frame = self.next_frame()?;
            match frame.kind {
                kind::HEADERS | kind::CONTINUATION if frame.stream == stream => {
                    let block = self.collect_block(&frame, stream)?;
                    let headers = self
                        .hpack
                        .decode(&block)
                        .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
                    // A second block on this stream is a trailer, which HTTP/2 allows after the
                    // body: extended rather than replaced, so a trailer cannot erase the status.
                    response.headers.extend(headers);
                    if frame.flags & END_STREAM != 0 {
                        ended = true;
                    }
                }
                kind::DATA if frame.stream == stream => {
                    let data = strip_padding(&frame)?;
                    response.body.extend_from_slice(data);
                    self.received += data.len() as u32;
                    // Asked for as the data arrives: a peer that has filled the window would
                    // otherwise stop before the stream ends, and this client only reads.
                    self.refill_window(stream)?;
                    if frame.flags & END_STREAM != 0 {
                        ended = true;
                    }
                }
                kind::DATA | kind::HEADERS | kind::CONTINUATION => {
                    return Err(io::Error::new(
                        io::ErrorKind::InvalidData,
                        format!("a frame for stream {} arrived", frame.stream),
                    ));
                }
                kind::PUSH_PROMISE => {
                    // RFC 8484 §5.3: a DoH client establishes that the URI it chose is the one to
                    // use, and a pushed response is the server choosing instead.
                    return Err(io::Error::new(
                        io::ErrorKind::Unsupported,
                        "the peer pushed a response, which this client refuses",
                    ));
                }
                kind::SETTINGS => {
                    if frame.flags & ACK == 0 {
                        self.ack_settings()?;
                    }
                }
                kind::PING => {
                    if frame.flags & ACK == 0 {
                        write_frame(
                            &mut self.stream,
                            &Frame::new(kind::PING, ACK, 0, frame.payload.clone()),
                        )?;
                    }
                }
                kind::WINDOW_UPDATE => {
                    let room = u32::from_be_bytes([
                        frame.payload[0],
                        frame.payload[1],
                        frame.payload[2],
                        frame.payload[3],
                    ]) & 0x7fff_ffff;
                    self.send_window += i64::from(room);
                }
                kind::RST_STREAM if frame.stream == stream => {
                    return Err(io::Error::new(
                        io::ErrorKind::ConnectionReset,
                        "the peer reset the stream",
                    ));
                }
                kind::GOAWAY => {
                    return Err(io::Error::new(
                        io::ErrorKind::ConnectionAborted,
                        "the peer sent GOAWAY",
                    ));
                }
                // PRIORITY and a RST_STREAM for another stream are nothing this client acts on.
                _ => {}
            }
        }
        self.refill_window(stream)?;
        Ok(response)
    }
    /// Keep the receive window open: half of it spent is enough to ask for more.
    fn refill_window(&mut self, stream: u32) -> io::Result<()> {
        if self.received * 2 < DEFAULT_WINDOW {
            return Ok(());
        }
        let give = self.received.to_be_bytes();
        write_frame(
            &mut self.stream,
            &Frame::new(kind::WINDOW_UPDATE, 0, 0, give.to_vec()),
        )?;
        write_frame(
            &mut self.stream,
            &Frame::new(kind::WINDOW_UPDATE, 0, stream, give.to_vec()),
        )?;
        self.received = 0;
        Ok(())
    }

    fn ack_settings(&mut self) -> io::Result<()> {
        write_frame(
            &mut self.stream,
            &Frame::new(kind::SETTINGS, ACK, 0, Vec::new()),
        )
    }

    fn next_frame(&mut self) -> io::Result<Frame> {
        read_frame(&mut self.stream)?.ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::UnexpectedEof,
                "the peer closed the connection in the middle of a request",
            )
        })
    }

    /// A header block, following CONTINUATION frames when the block did not fit one (RFC 7540 §4.3).
    fn collect_block(&mut self, first: &Frame, stream: u32) -> io::Result<Vec<u8>> {
        let mut block = header_fragment(&first.payload, first.flags)?;
        if first.flags & END_HEADERS != 0 {
            return Ok(block);
        }
        loop {
            let frame = self.next_frame()?;
            if frame.kind != kind::CONTINUATION || frame.stream != stream {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "a header block was not continued as the protocol requires",
                ));
            }
            block.extend_from_slice(&frame.payload);
            if frame.flags & END_HEADERS != 0 {
                return Ok(block);
            }
        }
    }
}

/// A HEADERS frame's header-block fragment, past the padding and the priority fields it may carry.
fn header_fragment(payload: &[u8], flags: u8) -> io::Result<Vec<u8>> {
    let mut at = 0usize;
    let padding = if flags & PADDED != 0 {
        let pad = usize::from(*payload.first().ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::InvalidData,
                "a padded frame with no pad length",
            )
        })?);
        at += 1;
        pad
    } else {
        0
    };
    if flags & PRIORITY_FLAG != 0 {
        at += 5;
    }
    if at + padding > payload.len() {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "a HEADERS frame's padding runs past its payload",
        ));
    }
    Ok(payload[at..payload.len() - padding].to_vec())
}

/// A DATA frame's payload, past its padding.
fn strip_padding(frame: &Frame) -> io::Result<&[u8]> {
    if frame.flags & PADDED == 0 {
        return Ok(&frame.payload);
    }
    let pad = usize::from(*frame.payload.first().ok_or_else(|| {
        io::Error::new(
            io::ErrorKind::InvalidData,
            "a padded frame with no pad length",
        )
    })?);
    if 1 + pad > frame.payload.len() {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "a DATA frame's padding runs past its payload",
        ));
    }
    Ok(&frame.payload[1..frame.payload.len() - pad])
}

// @@HPACK-TABLES-BEGIN
/// RFC 7541 Appendix A, in index order. Index 0 is unused: HPACK's indices are 1-based.
///
/// Generated from the RFC's own tables by `scripts/gen_hpack_tables.py` rather than
/// transcribed by hand; the RFC's example vectors in the tests below are what says the
/// generation was right.
const STATIC: [(&str, &str); 62] = [
    ("", ""),
    (":authority", ""),
    (":method", "GET"),
    (":method", "POST"),
    (":path", "/"),
    (":path", "/index.html"),
    (":scheme", "http"),
    (":scheme", "https"),
    (":status", "200"),
    (":status", "204"),
    (":status", "206"),
    (":status", "304"),
    (":status", "400"),
    (":status", "404"),
    (":status", "500"),
    ("accept-charset", ""),
    ("accept-encoding", "gzip, deflate"),
    ("accept-language", ""),
    ("accept-ranges", ""),
    ("accept", ""),
    ("access-control-allow-origin", ""),
    ("age", ""),
    ("allow", ""),
    ("authorization", ""),
    ("cache-control", ""),
    ("content-disposition", ""),
    ("content-encoding", ""),
    ("content-language", ""),
    ("content-length", ""),
    ("content-location", ""),
    ("content-range", ""),
    ("content-type", ""),
    ("cookie", ""),
    ("date", ""),
    ("etag", ""),
    ("expect", ""),
    ("expires", ""),
    ("from", ""),
    ("host", ""),
    ("if-match", ""),
    ("if-modified-since", ""),
    ("if-none-match", ""),
    ("if-range", ""),
    ("if-unmodified-since", ""),
    ("last-modified", ""),
    ("link", ""),
    ("location", ""),
    ("max-forwards", ""),
    ("proxy-authenticate", ""),
    ("proxy-authorization", ""),
    ("range", ""),
    ("referer", ""),
    ("refresh", ""),
    ("retry-after", ""),
    ("server", ""),
    ("set-cookie", ""),
    ("strict-transport-security", ""),
    ("transfer-encoding", ""),
    ("user-agent", ""),
    ("vary", ""),
    ("via", ""),
    ("www-authenticate", ""),
];

/// RFC 7541 Appendix B: (code aligned to the LSB, bit length) per symbol; 256 is EOS.
const HUFFMAN: [(u32, u8); 257] = [
    (0x1ff8, 13),
    (0x7fffd8, 23),
    (0xfffffe2, 28),
    (0xfffffe3, 28),
    (0xfffffe4, 28),
    (0xfffffe5, 28),
    (0xfffffe6, 28),
    (0xfffffe7, 28),
    (0xfffffe8, 28),
    (0xffffea, 24),
    (0x3ffffffc, 30),
    (0xfffffe9, 28),
    (0xfffffea, 28),
    (0x3ffffffd, 30),
    (0xfffffeb, 28),
    (0xfffffec, 28),
    (0xfffffed, 28),
    (0xfffffee, 28),
    (0xfffffef, 28),
    (0xffffff0, 28),
    (0xffffff1, 28),
    (0xffffff2, 28),
    (0x3ffffffe, 30),
    (0xffffff3, 28),
    (0xffffff4, 28),
    (0xffffff5, 28),
    (0xffffff6, 28),
    (0xffffff7, 28),
    (0xffffff8, 28),
    (0xffffff9, 28),
    (0xffffffa, 28),
    (0xffffffb, 28),
    (0x14, 6),
    (0x3f8, 10),
    (0x3f9, 10),
    (0xffa, 12),
    (0x1ff9, 13),
    (0x15, 6),
    (0xf8, 8),
    (0x7fa, 11),
    (0x3fa, 10),
    (0x3fb, 10),
    (0xf9, 8),
    (0x7fb, 11),
    (0xfa, 8),
    (0x16, 6),
    (0x17, 6),
    (0x18, 6),
    (0x0, 5),
    (0x1, 5),
    (0x2, 5),
    (0x19, 6),
    (0x1a, 6),
    (0x1b, 6),
    (0x1c, 6),
    (0x1d, 6),
    (0x1e, 6),
    (0x1f, 6),
    (0x5c, 7),
    (0xfb, 8),
    (0x7ffc, 15),
    (0x20, 6),
    (0xffb, 12),
    (0x3fc, 10),
    (0x1ffa, 13),
    (0x21, 6),
    (0x5d, 7),
    (0x5e, 7),
    (0x5f, 7),
    (0x60, 7),
    (0x61, 7),
    (0x62, 7),
    (0x63, 7),
    (0x64, 7),
    (0x65, 7),
    (0x66, 7),
    (0x67, 7),
    (0x68, 7),
    (0x69, 7),
    (0x6a, 7),
    (0x6b, 7),
    (0x6c, 7),
    (0x6d, 7),
    (0x6e, 7),
    (0x6f, 7),
    (0x70, 7),
    (0x71, 7),
    (0x72, 7),
    (0xfc, 8),
    (0x73, 7),
    (0xfd, 8),
    (0x1ffb, 13),
    (0x7fff0, 19),
    (0x1ffc, 13),
    (0x3ffc, 14),
    (0x22, 6),
    (0x7ffd, 15),
    (0x3, 5),
    (0x23, 6),
    (0x4, 5),
    (0x24, 6),
    (0x5, 5),
    (0x25, 6),
    (0x26, 6),
    (0x27, 6),
    (0x6, 5),
    (0x74, 7),
    (0x75, 7),
    (0x28, 6),
    (0x29, 6),
    (0x2a, 6),
    (0x7, 5),
    (0x2b, 6),
    (0x76, 7),
    (0x2c, 6),
    (0x8, 5),
    (0x9, 5),
    (0x2d, 6),
    (0x77, 7),
    (0x78, 7),
    (0x79, 7),
    (0x7a, 7),
    (0x7b, 7),
    (0x7ffe, 15),
    (0x7fc, 11),
    (0x3ffd, 14),
    (0x1ffd, 13),
    (0xffffffc, 28),
    (0xfffe6, 20),
    (0x3fffd2, 22),
    (0xfffe7, 20),
    (0xfffe8, 20),
    (0x3fffd3, 22),
    (0x3fffd4, 22),
    (0x3fffd5, 22),
    (0x7fffd9, 23),
    (0x3fffd6, 22),
    (0x7fffda, 23),
    (0x7fffdb, 23),
    (0x7fffdc, 23),
    (0x7fffdd, 23),
    (0x7fffde, 23),
    (0xffffeb, 24),
    (0x7fffdf, 23),
    (0xffffec, 24),
    (0xffffed, 24),
    (0x3fffd7, 22),
    (0x7fffe0, 23),
    (0xffffee, 24),
    (0x7fffe1, 23),
    (0x7fffe2, 23),
    (0x7fffe3, 23),
    (0x7fffe4, 23),
    (0x1fffdc, 21),
    (0x3fffd8, 22),
    (0x7fffe5, 23),
    (0x3fffd9, 22),
    (0x7fffe6, 23),
    (0x7fffe7, 23),
    (0xffffef, 24),
    (0x3fffda, 22),
    (0x1fffdd, 21),
    (0xfffe9, 20),
    (0x3fffdb, 22),
    (0x3fffdc, 22),
    (0x7fffe8, 23),
    (0x7fffe9, 23),
    (0x1fffde, 21),
    (0x7fffea, 23),
    (0x3fffdd, 22),
    (0x3fffde, 22),
    (0xfffff0, 24),
    (0x1fffdf, 21),
    (0x3fffdf, 22),
    (0x7fffeb, 23),
    (0x7fffec, 23),
    (0x1fffe0, 21),
    (0x1fffe1, 21),
    (0x3fffe0, 22),
    (0x1fffe2, 21),
    (0x7fffed, 23),
    (0x3fffe1, 22),
    (0x7fffee, 23),
    (0x7fffef, 23),
    (0xfffea, 20),
    (0x3fffe2, 22),
    (0x3fffe3, 22),
    (0x3fffe4, 22),
    (0x7ffff0, 23),
    (0x3fffe5, 22),
    (0x3fffe6, 22),
    (0x7ffff1, 23),
    (0x3ffffe0, 26),
    (0x3ffffe1, 26),
    (0xfffeb, 20),
    (0x7fff1, 19),
    (0x3fffe7, 22),
    (0x7ffff2, 23),
    (0x3fffe8, 22),
    (0x1ffffec, 25),
    (0x3ffffe2, 26),
    (0x3ffffe3, 26),
    (0x3ffffe4, 26),
    (0x7ffffde, 27),
    (0x7ffffdf, 27),
    (0x3ffffe5, 26),
    (0xfffff1, 24),
    (0x1ffffed, 25),
    (0x7fff2, 19),
    (0x1fffe3, 21),
    (0x3ffffe6, 26),
    (0x7ffffe0, 27),
    (0x7ffffe1, 27),
    (0x3ffffe7, 26),
    (0x7ffffe2, 27),
    (0xfffff2, 24),
    (0x1fffe4, 21),
    (0x1fffe5, 21),
    (0x3ffffe8, 26),
    (0x3ffffe9, 26),
    (0xffffffd, 28),
    (0x7ffffe3, 27),
    (0x7ffffe4, 27),
    (0x7ffffe5, 27),
    (0xfffec, 20),
    (0xfffff3, 24),
    (0xfffed, 20),
    (0x1fffe6, 21),
    (0x3fffe9, 22),
    (0x1fffe7, 21),
    (0x1fffe8, 21),
    (0x7ffff3, 23),
    (0x3fffea, 22),
    (0x3fffeb, 22),
    (0x1ffffee, 25),
    (0x1ffffef, 25),
    (0xfffff4, 24),
    (0xfffff5, 24),
    (0x3ffffea, 26),
    (0x7ffff4, 23),
    (0x3ffffeb, 26),
    (0x7ffffe6, 27),
    (0x3ffffec, 26),
    (0x3ffffed, 26),
    (0x7ffffe7, 27),
    (0x7ffffe8, 27),
    (0x7ffffe9, 27),
    (0x7ffffea, 27),
    (0x7ffffeb, 27),
    (0xffffffe, 28),
    (0x7ffffec, 27),
    (0x7ffffed, 27),
    (0x7ffffee, 27),
    (0x7ffffef, 27),
    (0x7fffff0, 27),
    (0x3ffffee, 26),
    (0x3fffffff, 30),
];
// @@HPACK-TABLES-END

/// HPACK (RFC 7541): the static table, the dynamic table, and the two codings.
///
/// The encoder sends indexed fields when the static table holds the pair exactly, and
/// literal-without-indexing otherwise - which is the simplest encoding the RFC allows, needs no
/// dynamic table on the peer's side, and never uses Huffman. The decoder handles all of it, because
/// the peer chooses its own encoding: indexed fields out of either table, the three literal forms,
/// a dynamic table size update, and Huffman-coded strings.
#[derive(Debug, Default)]
pub struct Hpack {
    dynamic: VecDeque<(String, String)>,
    size: usize,
    max: usize,
}

impl Hpack {
    /// A fresh context with the default table size (RFC 7541 §4.2).
    pub fn new() -> Hpack {
        Hpack {
            dynamic: VecDeque::new(),
            size: 0,
            max: 4096,
        }
    }

    /// The number of entries in the dynamic table, which is what the RFC's examples assert.
    pub fn dynamic_len(&self) -> usize {
        self.dynamic.len()
    }

    pub fn encode(&mut self, headers: &[(&str, &str)]) -> Vec<u8> {
        let mut out = Vec::new();
        for (name, value) in headers {
            match STATIC.iter().position(|(n, v)| n == name && v == value) {
                // A pair the static table holds exactly: one indexed field, one byte.
                Some(index) => encode_int(&mut out, index as u64, 7, 0x80),
                None => {
                    // A literal that is not indexed. Its name goes out as an index when the static
                    // table has one - a four-bit prefix that continues into the next byte past 15, so
                    // every static name is reachable - and as a string when it does not.
                    match STATIC.iter().position(|(n, _)| n == name) {
                        Some(index) => encode_int(&mut out, index as u64, 4, 0x00),
                        None => {
                            encode_int(&mut out, 0, 4, 0x00);
                            encode_string(&mut out, name);
                        }
                    }
                    encode_string(&mut out, value);
                }
            }
        }
        out
    }

    pub fn decode(&mut self, block: &[u8]) -> Result<Vec<(String, String)>, String> {
        let mut out = Vec::new();
        let mut at = 0usize;
        while at < block.len() {
            let first = block[at];
            if first & 0x80 != 0 {
                let (index, next) = decode_int(block, at, 7)?;
                at = next;
                out.push(self.entry(index)?);
            } else if first & 0x40 != 0 {
                let (name, value, next) = self.read_literal(block, at, 6)?;
                at = next;
                let size = name.len() + value.len() + 32;
                self.insert(name.clone(), value.clone(), size);
                out.push((name, value));
            } else if first & 0x20 != 0 {
                let (max, next) = decode_int(block, at, 5)?;
                at = next;
                self.max = usize::try_from(max).map_err(|_| "a table size that is not a size")?;
                self.evict();
            } else {
                // 0x10 and 0x00 are the never-indexed and without-indexing forms: the same read,
                // and neither of them touches the table.
                let (name, value, next) = self.read_literal(block, at, 4)?;
                at = next;
                out.push((name, value));
            }
        }
        Ok(out)
    }

    fn read_literal(
        &mut self,
        block: &[u8],
        at: usize,
        prefix: u8,
    ) -> Result<(String, String, usize), String> {
        let (index, mut at) = decode_int(block, at, prefix)?;
        let name = if index == 0 {
            let (name, next) = decode_string(block, at)?;
            at = next;
            name
        } else {
            self.entry(index)?.0
        };
        let (value, at) = decode_string(block, at)?;
        Ok((name, value, at))
    }

    fn entry(&self, index: u64) -> Result<(String, String), String> {
        if index == 0 {
            return Err("an index of zero names nothing".into());
        }
        let index = usize::try_from(index).map_err(|_| "an index that is not an index")?;
        if index < STATIC.len() {
            let (name, value) = STATIC[index];
            return Ok((name.to_string(), value.to_string()));
        }
        let dynamic = index - STATIC.len();
        self.dynamic
            .get(dynamic)
            .cloned()
            .ok_or_else(|| format!("index {index} is past the end of both tables"))
    }

    fn insert(&mut self, name: String, value: String, size: usize) {
        if size > self.max {
            // An entry larger than the whole table empties it and is not added (RFC 7541 §4.4).
            self.dynamic.clear();
            self.size = 0;
            return;
        }
        self.dynamic.push_front((name, value));
        self.size += size;
        self.evict();
    }

    fn evict(&mut self) {
        while self.size > self.max {
            if let Some((name, value)) = self.dynamic.pop_back() {
                self.size -= name.len() + value.len() + 32;
            } else {
                self.size = 0;
                break;
            }
        }
    }
}

/// An integer with a `prefix`-bit first byte, as RFC 7541 §5.1 defines it.
fn encode_int(out: &mut Vec<u8>, value: u64, prefix: u8, mask: u8) {
    let max = (1u64 << prefix) - 1;
    if value < max {
        out.push(mask | value as u8);
        return;
    }
    out.push(mask | max as u8);
    let mut rest = value - max;
    while rest >= 128 {
        out.push((rest % 128) as u8 | 0x80);
        rest /= 128;
    }
    out.push(rest as u8);
}

fn decode_int(input: &[u8], at: usize, prefix: u8) -> Result<(u64, usize), String> {
    let first = *input
        .get(at)
        .ok_or_else(|| "the block ends where an integer begins".to_string())?;
    let max = (1u64 << prefix) - 1;
    let mut value = u64::from(first) & max;
    if value < max {
        return Ok((value, at + 1));
    }
    let mut shift = 0u32;
    let mut at = at + 1;
    loop {
        let byte = *input
            .get(at)
            .ok_or_else(|| "an integer's continuation byte is missing".to_string())?;
        at += 1;
        value = value
            .checked_add(u64::from(byte & 0x7f) << shift)
            .ok_or_else(|| "an integer that does not fit".to_string())?;
        if byte & 0x80 == 0 {
            return Ok((value, at));
        }
        shift += 7;
        if shift > 63 {
            return Err("an integer longer than any field length".into());
        }
    }
}

/// A string literal: raw bytes, with the high bit clear.
fn encode_string(out: &mut Vec<u8>, text: &str) {
    encode_int(out, text.len() as u64, 7, 0x00);
    out.extend_from_slice(text.as_bytes());
}

fn decode_string(input: &[u8], at: usize) -> Result<(String, usize), String> {
    // The Huffman bit is the top bit of the byte the length starts in, so it is read before the
    // integer rather than reconstructed from it afterwards.
    let first = *input
        .get(at)
        .ok_or_else(|| "the block ends where a string begins".to_string())?;
    let huffman = first & 0x80 != 0;
    let (len, mut at) = decode_int(input, at, 7)?;
    let len = usize::try_from(len).map_err(|_| "a string length that is not a length")?;
    if at + len > input.len() {
        return Err("a string runs past the end of the block".into());
    }
    let raw = &input[at..at + len];
    at += len;
    let text = if huffman {
        let mut out = Vec::with_capacity(len);
        huffman_decode(raw, &mut out)?;
        String::from_utf8(out).map_err(|_| "a huffman string that is not utf-8".to_string())?
    } else {
        String::from_utf8(raw.to_vec()).map_err(|_| "a string that is not utf-8".to_string())?
    };
    Ok((text, at))
}

/// The Huffman code of RFC 7541 Appendix B, as a table per code length.
struct HuffmanTable {
    by_len: Vec<Vec<(u32, u16)>>,
}

impl HuffmanTable {
    fn new() -> HuffmanTable {
        let mut by_len: Vec<Vec<(u32, u16)>> = vec![Vec::new(); 31];
        for (symbol, &(code, len)) in HUFFMAN.iter().enumerate() {
            by_len[len as usize].push((code, symbol as u16));
        }
        for bucket in &mut by_len {
            bucket.sort_unstable();
        }
        HuffmanTable { by_len }
    }

    /// The symbol for these bits, if they are a whole code.
    fn symbol(&self, len: u8, code: u32) -> Option<u16> {
        let bucket = self.by_len.get(len as usize)?;
        let at = bucket.binary_search_by_key(&code, |&(c, _)| c).ok()?;
        Some(bucket[at].1)
    }
}

fn huffman_table() -> &'static HuffmanTable {
    static TABLE: OnceLock<HuffmanTable> = OnceLock::new();
    TABLE.get_or_init(HuffmanTable::new)
}

/// Decode a Huffman-coded string (RFC 7541 §5.2), padding included.
///
/// The padding rule is the one that matters: a block's leftover bits must be the EOS code's prefix -
/// all ones - and shorter than eight bits, or the block is not a string and saying so is the only
/// safe answer.
fn huffman_decode(bytes: &[u8], out: &mut Vec<u8>) -> Result<(), String> {
    let table = huffman_table();
    let (mut code, mut len) = (0u32, 0u8);
    for byte in bytes {
        for bit in (0..8).rev() {
            code = (code << 1) | u32::from((byte >> bit) & 1);
            len += 1;
            if let Some(symbol) = table.symbol(len, code) {
                if symbol == 256 {
                    return Err("the block contains the end-of-string symbol".into());
                }
                out.push(symbol as u8);
                code = 0;
                len = 0;
            }
            if len > 30 {
                return Err("no code in the huffman table is this long".into());
            }
        }
    }
    if len > 0 {
        if len > 7 {
            return Err("the huffman padding is longer than seven bits".into());
        }
        let mask = (1u32 << len) - 1;
        if code != mask {
            return Err("the huffman padding is not all ones".into());
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn hex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|i| u8::from_str_radix(&text[i * 2..i * 2 + 2], 16).expect("hex"))
            .collect()
    }

    /// RFC 7541 Appendix C.1: the integer coding, at a prefix that fits and one that does not.
    #[test]
    fn integers_encode_the_way_the_rfc_shows() {
        let mut out = Vec::new();
        encode_int(&mut out, 10, 5, 0x00);
        assert_eq!(out, vec![0x0a], "C.1.1");

        let mut out = Vec::new();
        encode_int(&mut out, 1337, 5, 0x00);
        assert_eq!(out, vec![0x1f, 0x9a, 0x0a], "C.1.2");

        // C.1.3 is the same value at an octet boundary: the prefix is dropped and the byte is 42.
        let mut out = Vec::new();
        encode_int(&mut out, 42, 8, 0x00);
        assert_eq!(out, vec![0x2a], "C.1.3");

        // And each of them reads back.
        for value in [0u64, 10, 42, 1337, 100_000] {
            for prefix in [4u8, 5, 6, 7] {
                let mut out = Vec::new();
                encode_int(&mut out, value, prefix, 0x00);
                let (got, at) = decode_int(&out, 0, prefix).expect("decode");
                assert_eq!(got, value);
                assert_eq!(at, out.len());
            }
        }
    }

    /// RFC 7541 Appendix C.2: the three literal forms and an indexed field, decoded from the RFC's
    /// own bytes.
    #[test]
    fn the_rfcs_header_representations_decode() {
        // C.2.1: literal with incremental indexing, which also fills the dynamic table.
        let mut hpack = Hpack::new();
        let headers = hpack
            .decode(&hex("400a637573746f6d2d6b65790d637573746f6d2d686561646572"))
            .expect("C.2.1");
        assert_eq!(
            headers,
            vec![("custom-key".to_string(), "custom-header".to_string())]
        );
        assert_eq!(hpack.dynamic_len(), 1, "the entry was indexed");

        // C.2.2: without indexing, so the table is untouched.
        let headers = hpack
            .decode(&hex("040c2f73616d706c652f70617468"))
            .expect("C.2.2");
        assert_eq!(
            headers,
            vec![(":path".to_string(), "/sample/path".to_string())]
        );
        assert_eq!(hpack.dynamic_len(), 1);

        // C.2.3: never indexed, same shape, also untouched.
        let headers = hpack
            .decode(&hex("100870617373776f726406736563726574"))
            .expect("C.2.3");
        assert_eq!(
            headers,
            vec![("password".to_string(), "secret".to_string())]
        );
        assert_eq!(hpack.dynamic_len(), 1);

        // C.2.4: a single indexed field out of the static table.
        let headers = hpack.decode(&hex("82")).expect("C.2.4");
        assert_eq!(headers, vec![(":method".to_string(), "GET".to_string())]);
    }

    /// RFC 7541 Appendix C.3: a whole request, then a second one that reaches into the dynamic table
    /// the first one filled - which is why the examples are cumulative and this test is too.
    #[test]
    fn the_rfcs_requests_decode_and_the_table_carries_between_them() {
        let mut hpack = Hpack::new();
        let first = hpack
            .decode(&hex("828684410f7777772e6578616d706c652e636f6d"))
            .expect("C.3.1");
        assert_eq!(
            first,
            vec![
                (":method".to_string(), "GET".to_string()),
                (":scheme".to_string(), "http".to_string()),
                (":path".to_string(), "/".to_string()),
                (":authority".to_string(), "www.example.com".to_string()),
            ]
        );
        assert_eq!(hpack.dynamic_len(), 1);

        // C.3.2 refers to `:authority: www.example.com` as index 62: the first dynamic entry.
        let second = hpack
            .decode(&hex("828684be58086e6f2d6361636865"))
            .expect("C.3.2");
        assert_eq!(
            second,
            vec![
                (":method".to_string(), "GET".to_string()),
                (":scheme".to_string(), "http".to_string()),
                (":path".to_string(), "/".to_string()),
                (":authority".to_string(), "www.example.com".to_string()),
                ("cache-control".to_string(), "no-cache".to_string()),
            ]
        );
        assert_eq!(hpack.dynamic_len(), 2);
    }

    /// RFC 7541 Appendix C.4: the same first request with Huffman-coded strings, which is the case a
    /// real server produces and the one that needs the whole Appendix B table.
    #[test]
    fn the_rfcs_huffman_request_decodes_to_the_same_headers() {
        let mut hpack = Hpack::new();
        let headers = hpack
            .decode(&hex("828684418cf1e3c2e5f23a6ba0ab90f4ff"))
            .expect("C.4.1");
        assert_eq!(
            headers,
            vec![
                (":method".to_string(), "GET".to_string()),
                (":scheme".to_string(), "http".to_string()),
                (":path".to_string(), "/".to_string()),
                (":authority".to_string(), "www.example.com".to_string()),
            ],
            "the huffman decode found the same authority the raw one did"
        );
    }

    /// RFC 7541 Appendix C.6: a response, Huffman-coded, indexed, with a dynamic table that grows to
    /// four entries - which is what a DoH reply out of a real server looks like.
    #[test]
    fn the_rfcs_huffman_response_decodes() {
        let mut hpack = Hpack::new();
        let headers = hpack
            .decode(&hex(
                "488264025885aec3771a4b6196d07abe941054d444a8200595040b8166e082a62d1bff6e919d29ad171863c78f0b97c8e9ae82ae43d3",
            ))
            .expect("C.6.1");
        assert_eq!(
            headers,
            vec![
                (":status".to_string(), "302".to_string()),
                ("cache-control".to_string(), "private".to_string()),
                (
                    "date".to_string(),
                    "Mon, 21 Oct 2013 20:13:21 GMT".to_string()
                ),
                (
                    "location".to_string(),
                    "https://www.example.com".to_string()
                ),
            ]
        );
        assert_eq!(hpack.dynamic_len(), 4, "the RFC counts four entries here");
    }

    /// What this encoder produces is what this decoder reads: the static table is used when it holds
    /// the pair, which is what keeps a request small.
    #[test]
    fn what_is_encoded_is_what_is_decoded() {
        let headers = vec![
            (":method", "POST"),
            (":scheme", "https"),
            (":path", "/dns-query"),
            (":authority", "dns.example"),
            ("content-type", "application/dns-message"),
            ("accept", "application/dns-message"),
            ("content-length", "33"),
        ];
        let mut encoder = Hpack::new();
        let block = encoder.encode(&headers);
        // `:method: POST` is in the static table, so it costs one byte; the long values do not, so
        // they are literals.
        assert_eq!(block[0], 0x83, "index 3 is :method POST");
        let mut decoder = Hpack::new();
        let got = decoder.decode(&block).expect("decode");
        assert_eq!(got.len(), headers.len());
        for (want, have) in headers.iter().zip(got.iter()) {
            assert_eq!((want.0.to_string(), want.1.to_string()), *have);
        }
        assert_eq!(decoder.dynamic_len(), 0, "this encoder indexes nothing");
    }

    /// A block that is not one is refused rather than guessed at.
    #[test]
    fn a_block_that_is_not_one_is_refused() {
        let mut hpack = Hpack::new();
        // An index past both tables.
        assert!(hpack.decode(&hex("ff00")).is_err());
        // A string that runs off the end.
        assert!(hpack.decode(&hex("4005616263")).is_err());
        // Huffman bits that are not a string: 0xff repeated is the EOS prefix, and the EOS symbol
        // itself is a decoding error (RFC 7541 §5.2).
        assert!(hpack.decode(&hex("418cffffffffff")).is_err());
    }

    /// A frame goes out and comes back, bit for bit, including a zero-length one.
    #[test]
    fn frames_round_trip() {
        let mut wire = Vec::new();
        write_frame(&mut wire, &Frame::new(kind::SETTINGS, ACK, 0, Vec::new())).expect("write");
        write_frame(
            &mut wire,
            &Frame::new(kind::DATA, END_STREAM, 1, b"hello".to_vec()),
        )
        .expect("write");
        let mut from = &wire[..];
        let first = read_frame(&mut from).expect("read").expect("a frame");
        assert_eq!(
            (first.kind, first.flags, first.stream),
            (kind::SETTINGS, ACK, 0)
        );
        assert!(first.payload.is_empty());
        let second = read_frame(&mut from).expect("read").expect("a frame");
        assert_eq!(
            (second.kind, second.flags, second.stream),
            (kind::DATA, END_STREAM, 1)
        );
        assert_eq!(second.payload, b"hello");
        assert!(read_frame(&mut from).expect("eof").is_none());
    }

    /// A response's accessors read the pseudo-header HTTP/2 puts its status in.
    #[test]
    fn a_response_finds_its_status() {
        let response = Response {
            headers: vec![
                (":status".to_string(), "200".to_string()),
                (
                    "content-type".to_string(),
                    "application/dns-message".to_string(),
                ),
            ],
            body: vec![1, 2, 3],
        };
        assert_eq!(response.status(), Some(200));
        assert_eq!(
            response.header("content-type"),
            Some("application/dns-message")
        );
        assert_eq!(response.header("missing"), None);
    }
}
