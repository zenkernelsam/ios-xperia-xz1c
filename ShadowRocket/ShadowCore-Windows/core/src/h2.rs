//! The shared HTTP/2 client core — RFC 7540 frame layer + RFC 7541 HPACK +
//! the persistent CONNECT session `DLWHTTP2Session`/`DLWHTTP2FrameCodec`
//! build on nghttp2. Two consumers: `doh`'s one-shot request exchange and
//! `backend::http2`'s CONNECT tunnel.
//!
//! Wire contract lifted from PacketTunnel (`muxSessionDidHandshake`,
//! `submitProxyPayload:withStreamId:`):
//!   client preface → SETTINGS[ENABLE_PUSH=0, MAX_CONCURRENT_STREAMS=inf,
//!   INITIAL_WINDOW_SIZE=4MiB, MAX_FRAME_SIZE=0xffffff] →
//!   WINDOW_UPDATE(conn, +4MiB) → CONNECT HEADERS → DATA frames both ways.
//!   A dispatch timer pings every 30s; in this port the ping fires lazily
//!   from the pump when the channel has been idle that long.

use crate::io_util::Stream;
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::time::{Duration, Instant};

pub(crate) fn invalid_data(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.to_string())
}

pub const PREFACE: &[u8] = b"PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n";
pub const DATA: u8 = 0x0;
pub const HEADERS: u8 = 0x1;
pub const PRIORITY: u8 = 0x2;
pub const RST_STREAM: u8 = 0x3;
pub const SETTINGS: u8 = 0x4;
pub const PUSH_PROMISE: u8 = 0x5;
pub const PING: u8 = 0x6;
pub const GOAWAY: u8 = 0x7;
pub const WINDOW_UPDATE: u8 = 0x8;
pub const CONTINUATION: u8 = 0x9;

pub const FLAG_END_STREAM: u8 = 0x1;
pub const FLAG_ACK: u8 = 0x1;
pub const FLAG_END_HEADERS: u8 = 0x4;
pub const FLAG_PADDED: u8 = 0x8;
pub const FLAG_PRIORITY: u8 = 0x20;

/// `muxSessionDidHandshake`'s `nghttp2_submit_settings` iv: push off,
/// streams unbounded, 4MiB stream window, max-size frames.
const OUR_SETTINGS: [(u32, u32); 4] = [
    (2, 0),           // ENABLE_PUSH = 0
    (3, 0x7fff_ffff), // MAX_CONCURRENT_STREAMS
    (4, 0x40_0000),   // INITIAL_WINDOW_SIZE = 4 MiB
    (5, 0xff_ffff),   // MAX_FRAME_SIZE
];
/// `nghttp2_submit_window_update(session, 0, 0, 0x400000)` — the connection
/// window bump submitted right after SETTINGS.
const CONN_WINDOW_BUMP: u32 = 0x40_0000;
/// `startPingTimer`'s `repeatInterval: 30000000000` — 30s of nanoseconds.
const PING_EVERY: Duration = Duration::from_secs(30);

/// Serialize one frame — `pub` so backend tests script peer responses.
pub fn frame(typ: u8, flags: u8, sid: u32, payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(9 + payload.len());
    frame_into(&mut out, typ, flags, sid, payload);
    out
}

/// Append directly to an owned egress buffer. Callers that already queue
/// frames need neither a temporary frame allocation nor a second payload copy.
pub(crate) fn frame_into(out: &mut Vec<u8>, typ: u8, flags: u8, sid: u32, payload: &[u8]) {
    out.reserve(9 + payload.len());
    out.extend_from_slice(&(payload.len() as u32).to_be_bytes()[1..]);
    out.push(typ);
    out.push(flags);
    out.extend_from_slice(&(sid & 0x7fff_ffff).to_be_bytes());
    out.extend_from_slice(payload);
}

pub fn send_frame<S: Write>(
    s: &mut S,
    typ: u8,
    flags: u8,
    sid: u32,
    payload: &[u8],
) -> io::Result<()> {
    s.write_all(&frame(typ, flags, sid, payload))
}

pub fn read_frame<S: Read>(s: &mut S) -> io::Result<(u8, u8, u32, Vec<u8>)> {
    let mut head = [0u8; 9];
    s.read_exact(&mut head)?;
    let len = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
    let mut payload = vec![0u8; len];
    s.read_exact(&mut payload)?;
    let sid = u32::from_be_bytes([head[5], head[6], head[7], head[8]]) & 0x7fff_ffff;
    Ok((head[3], head[4], sid, payload))
}

/// The CONNECT tunnel session: one request stream over the connection, its
/// ingress parsed incrementally so a `WouldBlock` transport never loses a
/// partial frame. `submitProxyPayload:` maps the backend's
/// `[authority][auth]` blob to `:method CONNECT` + `:authority` +
/// `accept-encoding: identity` + `user-agent` + optional
/// `proxy-authorization` — that header set is what `open` emits.
pub struct Session {
    io: Box<dyn Stream>,
    /// The CONNECT stream id — always the first client stream (1).
    sid: u32,
    /// Ingress bytes not yet forming a whole frame.
    in_buf: Vec<u8>,
    /// A HEADERS/CONTINUATION block in flight for our stream.
    frag: Vec<u8>,
    frag_end: bool,
    /// Response `:status` once the reply HEADERS block completes.
    status: Option<u16>,
    /// END_STREAM or RST_STREAM seen on our stream — reads drain then EOF.
    closed: bool,
    rst_error: Option<u32>,
    goaway: bool,
    decoder: hpack::Decoder,
    /// Inbound DATA payload bytes ready for the reader.
    data: VecDeque<u8>,
    /// Serialized egress not yet flushed to the transport.
    out: Vec<u8>,
    /// Payload waiting on send window.
    pending: VecDeque<Vec<u8>>,
    send_win_stream: i64,
    send_win_conn: i64,
    /// Peer's SETTINGS_MAX_FRAME_SIZE for our DATA writes.
    max_frame: usize,
    end_sent: bool,
    last_ping: Instant,
}

impl Session {
    /// Preface + SETTINGS + conn WINDOW_UPDATE + CONNECT HEADERS, written
    /// before the socket goes nonblocking — `submitProxyPayload:`'s exact
    /// header order.
    pub fn open(
        io: Box<dyn Stream>,
        authority: &str,
        auth: Option<&str>,
        user_agent: &str,
        padding: Option<&str>,
    ) -> io::Result<Session> {
        let mut fields: Vec<(&str, &str)> = vec![
            (":method", "CONNECT"),
            (":authority", authority),
            ("accept-encoding", "identity"),
            ("user-agent", user_agent),
        ];
        if let Some(a) = auth {
            fields.push(("proxy-authorization", a));
        }
        if let Some(p) = padding {
            fields.push(("padding", p));
        }
        Self::open_fields(io, &fields)
    }

    /// `open` with a caller-chosen header block — MASQUE's H2 CONNECT sends a
    /// different field set (`cf-connect-proto`, `pq-enabled`) than the plain
    /// HTTP CONNECT proxy, and nghttp2's `submit_request` takes the caller's
    /// nva verbatim the same way.
    pub fn open_fields(io: Box<dyn Stream>, fields: &[(&str, &str)]) -> io::Result<Session> {
        let mut s = Session {
            io,
            sid: 1,
            in_buf: Vec::new(),
            frag: Vec::new(),
            frag_end: false,
            status: None,
            closed: false,
            rst_error: None,
            goaway: false,
            decoder: hpack::Decoder::new(),
            data: VecDeque::new(),
            out: Vec::new(),
            pending: VecDeque::new(),
            send_win_stream: 65_535,
            send_win_conn: 65_535,
            max_frame: 16_384,
            end_sent: false,
            last_ping: Instant::now(),
        };
        let mut hello = Vec::new();
        hello.extend_from_slice(PREFACE);
        let mut iv = Vec::with_capacity(OUR_SETTINGS.len() * 6);
        for (id, val) in OUR_SETTINGS {
            iv.extend_from_slice(&(id as u16).to_be_bytes());
            iv.extend_from_slice(&val.to_be_bytes());
        }
        hello.extend_from_slice(&frame(SETTINGS, 0, 0, &iv));
        hello.extend_from_slice(&frame(WINDOW_UPDATE, 0, 0, &CONN_WINDOW_BUMP.to_be_bytes()));
        let block = hpack::encode(fields);
        hello.extend_from_slice(&frame(HEADERS, FLAG_END_HEADERS, s.sid, &block));
        s.io.write_all(&hello)?;
        s.io.flush()?;
        Ok(s)
    }

    /// The response `:status` once HEADERS arrived — `None` while they
    /// haven't. Anything but 200 means the tunnel was refused.
    pub fn status(&self) -> Option<u16> {
        self.status
    }

    /// The stream hit END_STREAM/RST or the connection died — remaining
    /// queued bytes still read out, then EOF.
    pub fn closed(&self) -> bool {
        self.closed || self.goaway
    }

    /// Queue payload bytes for DATA frames; `end` sets END_STREAM on the
    /// last byte going out. What fits the send windows serializes now; the
    /// rest waits for WINDOW_UPDATE.
    pub fn queue_data(&mut self, payload: &[u8], end: bool) {
        if !payload.is_empty() {
            self.pending.push_back(payload.to_vec());
        }
        if end {
            self.end_sent = true;
        }
        self.drain_pending();
    }

    fn drain_pending(&mut self) {
        while let Some(front) = self.pending.front() {
            let win = self
                .send_win_stream
                .min(self.send_win_conn)
                .min(self.max_frame as i64);
            if win <= 0 {
                break;
            }
            let n = (front.len() as i64).min(win) as usize;
            let last = n == front.len() && self.pending.len() == 1 && self.end_sent;
            let flags = if last { FLAG_END_STREAM } else { 0 };
            let chunk = front[..n].to_vec();
            self.out
                .extend_from_slice(&frame(DATA, flags, self.sid, &chunk));
            self.send_win_stream -= n as i64;
            self.send_win_conn -= n as i64;
            if n == front.len() {
                self.pending.pop_front();
                if last {
                    self.end_sent = false; // consumed: END_STREAM emitted
                }
            } else {
                self.pending.front_mut().expect("front").drain(..n);
            }
        }
        // An end-of-stream with no payload at all is an empty DATA+END_STREAM.
        if self.end_sent && self.pending.is_empty() {
            self.out
                .extend_from_slice(&frame(DATA, FLAG_END_STREAM, self.sid, &[]));
            self.end_sent = false;
        }
    }

    /// Push serialized egress at the transport; a `WouldBlock` keeps the
    /// remainder queued for `wants_write`.
    pub fn flush(&mut self) -> io::Result<()> {
        if self.out.is_empty() {
            return Ok(());
        }
        match self.io.write(&self.out) {
            Ok(0) => Err(io::Error::new(io::ErrorKind::WriteZero, "h2 transport")),
            Ok(n) => {
                self.out.drain(..n);
                Ok(())
            }
            Err(e) => Err(e),
        }
    }

    /// Egress waiting on the transport — acks, window updates, data.
    pub fn wants_write(&self) -> bool {
        !self.out.is_empty()
    }

    /// Feed freshly-read transport bytes; returns every complete frame's
    /// effect immediately. Connection-level work (SETTINGS/PING ack,
    /// WINDOW_UPDATE credit) is answered inline; stream bytes land on
    /// `data`.
    pub fn feed(&mut self, bytes: &[u8]) -> io::Result<()> {
        self.in_buf.extend_from_slice(bytes);
        loop {
            if self.in_buf.len() < 9 {
                break;
            }
            let len =
                u32::from_be_bytes([0, self.in_buf[0], self.in_buf[1], self.in_buf[2]]) as usize;
            if self.in_buf.len() < 9 + len {
                break;
            }
            let typ = self.in_buf[3];
            let flags = self.in_buf[4];
            let sid = u32::from_be_bytes([
                self.in_buf[5],
                self.in_buf[6],
                self.in_buf[7],
                self.in_buf[8],
            ]) & 0x7fff_ffff;
            let mut payload = self.in_buf[9..9 + len].to_vec();
            self.in_buf.drain(..9 + len);

            // RFC 7540's shared frame surgery: PADDED trims, PRIORITY skips.
            if flags & FLAG_PADDED != 0 && !payload.is_empty() {
                let pad = payload[0] as usize;
                let end = payload.len().saturating_sub(1 + pad);
                payload = payload[1..=end.min(payload.len() - 1)].to_vec();
            }
            match typ {
                SETTINGS => {
                    if flags & FLAG_ACK == 0 {
                        // Apply what we can: peer's stream window + frame cap.
                        for kv in payload.chunks_exact(6) {
                            let id = u16::from_be_bytes([kv[0], kv[1]]);
                            let val = u32::from_be_bytes([kv[2], kv[3], kv[4], kv[5]]);
                            match id {
                                4 => {
                                    // RFC 7540 §6.9.2: existing stream
                                    // windows shift by the delta.
                                    self.send_win_stream += val as i64 - 65_535;
                                }
                                5 => self.max_frame = val.max(16_384) as usize,
                                _ => {}
                            }
                        }
                        self.out
                            .extend_from_slice(&frame(SETTINGS, FLAG_ACK, 0, &[]));
                    }
                }
                PING => {
                    if flags & FLAG_ACK == 0 {
                        self.out
                            .extend_from_slice(&frame(PING, FLAG_ACK, 0, &payload));
                    }
                }
                WINDOW_UPDATE => {
                    if payload.len() >= 4 {
                        let inc =
                            u32::from_be_bytes([payload[0], payload[1], payload[2], payload[3]])
                                & 0x7fff_ffff;
                        if sid == 0 {
                            self.send_win_conn += inc as i64;
                        } else if sid == self.sid {
                            self.send_win_stream += inc as i64;
                        }
                        self.drain_pending();
                    }
                }
                PRIORITY => {}
                HEADERS | CONTINUATION => {
                    if sid == self.sid {
                        if typ == HEADERS && flags & FLAG_PRIORITY != 0 && payload.len() >= 5 {
                            payload.drain(..5);
                        }
                        self.frag.extend_from_slice(&payload);
                        if flags & FLAG_END_STREAM != 0 {
                            self.frag_end = true;
                        }
                        if flags & FLAG_END_HEADERS != 0 {
                            for (name, value) in self.decoder.decode(&self.frag)? {
                                if name == ":status" {
                                    self.status = value.parse::<u16>().ok();
                                }
                            }
                            self.frag.clear();
                            if self.frag_end {
                                self.closed = true;
                            }
                        }
                    }
                }
                DATA => {
                    if sid == self.sid {
                        let n = payload.len() as u32;
                        // Credit every accepted byte back on both windows —
                        // the `doh` exchange's pattern, matching nghttp2's
                        // auto-consume.
                        self.out
                            .extend_from_slice(&frame(WINDOW_UPDATE, 0, 0, &n.to_be_bytes()));
                        self.out.extend_from_slice(&frame(
                            WINDOW_UPDATE,
                            0,
                            self.sid,
                            &n.to_be_bytes(),
                        ));
                        self.data.extend(payload.iter().copied());
                        if flags & FLAG_END_STREAM != 0 {
                            self.closed = true;
                        }
                    }
                }
                RST_STREAM if sid == self.sid => {
                    self.rst_error = payload
                        .get(..4)
                        .map(|b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]));
                    self.closed = true;
                }
                GOAWAY => self.goaway = true,
                PUSH_PROMISE => {
                    return Err(invalid_data("h2: unexpected PUSH_PROMISE"));
                }
                _ => {}
            }
        }
        Ok(())
    }

    /// The lazy keep-alive: `startPingTimer` fires every 30s; here a pump
    /// touching the session after that idle span queues the same PING.
    fn maybe_ping(&mut self) {
        if self.last_ping.elapsed() >= PING_EVERY {
            self.out.extend_from_slice(&frame(PING, 0, 0, &[0u8; 8]));
            self.last_ping = Instant::now();
        }
    }

    /// Pull inbound bytes into `buf` — `Ok(0)` only at a real close.
    pub fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.maybe_ping();
        loop {
            if !self.data.is_empty() {
                let n = buf.len().min(self.data.len());
                for slot in &mut buf[..n] {
                    *slot = self.data.pop_front().expect("data");
                }
                return Ok(n);
            }
            if self.closed || self.goaway {
                if let Some(code) = self.rst_error.take() {
                    return Err(invalid_data(&format!("h2: stream reset (error {code})")));
                }
                if self.status.is_some_and(|s| s != 200) {
                    return Err(invalid_data(&format!(
                        "h2: CONNECT refused (:status {})",
                        self.status.unwrap_or(0)
                    )));
                }
                return Ok(0);
            }
            self.flush().ok(); // acks/window updates shouldn't stall a read
            let mut tmp = [0u8; 16384];
            match self.io.read(&mut tmp) {
                Ok(0) => {
                    self.closed = true;
                }
                Ok(n) => {
                    self.last_ping = Instant::now();
                    self.feed(&tmp[..n])?;
                }
                Err(e) => return Err(e),
            }
        }
    }

    /// Queue payload + flush what the transport takes. `Write` semantics:
    /// bytes are accepted into `pending` even when the window is shut.
    pub fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        if self.closed || self.goaway {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "h2: the stream is closed",
            ));
        }
        self.maybe_ping();
        self.queue_data(data, false);
        self.flush()?;
        Ok(data.len())
    }

    /// END_STREAM on the next egress boundary — `submitEndStreamWithStreamId:`.
    pub fn shutdown_write(&mut self) -> io::Result<()> {
        if !self.end_sent {
            self.end_sent = true;
            self.drain_pending();
        }
        self.flush()
    }

    pub fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }

    pub fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.io
            .poll_events(readable, writable || !self.out.is_empty())
    }

    pub fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.set_nonblocking(on)
    }
}

/// HPACK: requests go out as literal-without-indexing (legal everywhere,
/// a few bytes larger than indexed), responses come back through a real
/// decoder — indexed fields, the dynamic table, and Huffman strings.
pub mod hpack {
    use super::invalid_data;
    use std::collections::HashMap;
    use std::io;
    use std::sync::OnceLock;

    /// RFC 7541 Appendix A: the static table, index minus one.
    const STATIC: &[(&str, &str)] = &[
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

    /// Every request field as `literal without indexing, new name` — the
    /// encoding that needs no table state and every peer must accept.
    pub fn encode(fields: &[(&str, &str)]) -> Vec<u8> {
        let mut out = Vec::new();
        for (name, value) in fields {
            out.push(0x00);
            put_str(&mut out, name);
            put_str(&mut out, value);
        }
        out
    }

    fn put_int(out: &mut Vec<u8>, prefix: u8, mask: u8, mut value: u32) {
        let max = mask as u32;
        if value < max {
            out.push(prefix | value as u8);
            return;
        }
        out.push(prefix | mask);
        value -= max;
        while value >= 128 {
            out.push((value as u8 & 0x7f) | 0x80);
            value >>= 7;
        }
        out.push(value as u8);
    }

    fn put_str(out: &mut Vec<u8>, s: &str) {
        put_int(out, 0, 0x7f, s.len() as u32);
        out.extend_from_slice(s.as_bytes());
    }

    fn get_int(buf: &[u8], off: &mut usize, mask: u8) -> io::Result<u32> {
        let first = *buf
            .get(*off)
            .ok_or_else(|| invalid_data("hpack: truncated integer"))?;
        *off += 1;
        let mut value = (first & mask) as u32;
        if value < mask as u32 {
            return Ok(value);
        }
        let mut shift = 0u32;
        loop {
            let b = *buf
                .get(*off)
                .ok_or_else(|| invalid_data("hpack: truncated integer"))?;
            *off += 1;
            value += ((b & 0x7f) as u32) << shift;
            shift += 7;
            if b & 0x80 == 0 {
                return Ok(value);
            }
            if shift > 28 {
                return Err(invalid_data("hpack: integer overflow"));
            }
        }
    }

    fn get_str<'a>(buf: &'a [u8], off: &mut usize) -> io::Result<String> {
        let huff = *buf
            .get(*off)
            .ok_or_else(|| invalid_data("hpack: truncated string"))?
            & 0x80
            != 0;
        let len = get_int(buf, off, 0x7f)? as usize;
        let raw = buf
            .get(*off..*off + len)
            .ok_or_else(|| invalid_data("hpack: truncated string body"))?;
        *off += len;
        let bytes = if huff {
            huffman_decode(raw)?
        } else {
            raw.to_vec()
        };
        String::from_utf8(bytes).map_err(|_| invalid_data("hpack: a header is not valid UTF-8"))
    }

    /// The response decoder: indexed, literal-with-indexing (which feeds
    /// the dynamic table), literal-without, and size updates.
    pub struct Decoder {
        dynamic: Vec<(String, String)>,
    }

    impl Decoder {
        pub fn new() -> Decoder {
            Decoder {
                dynamic: Vec::new(),
            }
        }

        fn lookup(&self, idx: u32) -> io::Result<(String, String)> {
            let idx = idx as usize;
            if idx == 0 {
                return Err(invalid_data("hpack: index zero is not a field"));
            }
            if idx <= STATIC.len() {
                let (n, v) = STATIC[idx - 1];
                return Ok((n.to_string(), v.to_string()));
            }
            self.dynamic
                .get(idx - STATIC.len() - 1)
                .cloned()
                .ok_or_else(|| invalid_data("hpack: index beyond the dynamic table"))
        }

        pub fn decode(&mut self, block: &[u8]) -> io::Result<Vec<(String, String)>> {
            let mut out = Vec::new();
            let mut off = 0usize;
            while off < block.len() {
                let tag = block[off];
                if tag & 0x80 != 0 {
                    let idx = get_int(block, &mut off, 0x7f)?;
                    out.push(self.lookup(idx)?);
                } else if tag & 0xe0 == 0x20 {
                    let size = get_int(block, &mut off, 0x1f)?;
                    if size > 4096 {
                        return Err(invalid_data("hpack: table size update above 4096"));
                    }
                    self.dynamic.truncate(0);
                } else {
                    let incremental = tag & 0xc0 == 0x40;
                    let idx = get_int(block, &mut off, if incremental { 0x3f } else { 0x0f })?;
                    let name = if idx == 0 {
                        get_str(block, &mut off)?
                    } else {
                        self.lookup(idx)?.0
                    };
                    let value = get_str(block, &mut off)?;
                    if incremental {
                        self.dynamic.insert(0, (name.clone(), value.clone()));
                        self.dynamic.truncate(64);
                    }
                    out.push((name, value));
                }
            }
            Ok(out)
        }
    }

    include!("huff_table.txt");

    /// Bit-walk the code tree. The map keys on (length, code) — an O(1)
    /// hit per bit — and the padding rule is RFC 7541 §5.2: at most seven
    /// trailing 1-bits, EOS itself never a symbol.
    /// QPACK (RFC 9204) shares this code table — `crate::h3::qpack` reuses it.
    pub(crate) fn huffman_decode(input: &[u8]) -> io::Result<Vec<u8>> {
        static TABLE: OnceLock<HashMap<(u8, u32), u16>> = OnceLock::new();
        let table = TABLE.get_or_init(|| {
            HUFFMAN
                .iter()
                .enumerate()
                .map(|(sym, &(code, len))| ((len, code), sym as u16))
                .collect()
        });
        let mut out = Vec::with_capacity(input.len() * 2);
        let mut code = 0u32;
        let mut len = 0u8;
        for &byte in input {
            for bit in (0..8).rev() {
                code = (code << 1) | ((byte >> bit) as u32 & 1);
                len += 1;
                if let Some(&sym) = table.get(&(len, code)) {
                    if sym == 256 {
                        return Err(invalid_data("hpack huffman: EOS in a string"));
                    }
                    out.push(sym as u8);
                    code = 0;
                    len = 0;
                } else if len > 30 {
                    return Err(invalid_data("hpack huffman: undecodable code"));
                }
            }
        }
        // Leftover bits must be a prefix of EOS — all ones, seven or fewer.
        if len > 7 || code != (1 << len) - 1 {
            return Err(invalid_data("hpack huffman: bad end padding"));
        }
        Ok(out)
    }

    #[cfg(test)]
    mod tests {
        use super::*;

        /// RFC 7541 §C.4.1: "www.example.com" has a canonical Huffman
        /// encoding, and the request/response examples decode to known
        /// fields.
        #[test]
        fn huffman_matches_the_rfc_example() {
            let enc = [
                0xf1, 0xe3, 0xc2, 0xe5, 0xf2, 0x3a, 0x6b, 0xa0, 0xab, 0x90, 0xf4, 0xff,
            ];
            assert_eq!(huffman_decode(&enc).unwrap(), b"www.example.com");
            // RFC 7541 §C.4.2, the complete response block: Huffman-coded
            // strings, incremental indexing, and an indexed field, in one.
            let blk = [
                0x48, 0x82, 0x64, 0x02, 0x58, 0x85, 0xae, 0xc3, 0x77, 0x1a, 0x4b, 0x61, 0x96, 0xd0,
                0x7a, 0xbe, 0x94, 0x10, 0x54, 0xd4, 0x44, 0xa8, 0x20, 0x05, 0x95, 0x04, 0x0b, 0x81,
                0x66, 0xe0, 0x82, 0xa6, 0x2d, 0x1b, 0xff, 0x6e, 0x91, 0x9d, 0x29, 0xad, 0x17, 0x18,
                0x63, 0xc7, 0x8f, 0x0b, 0x97, 0xc8, 0xe9, 0xae, 0x82, 0xae, 0x43, 0xd3,
            ];
            let mut dec = Decoder::new();
            let f = dec.decode(&blk).unwrap();
            assert_eq!(f[0], (":status".to_string(), "302".to_string()));
            assert_eq!(f[1].0, "cache-control");
            assert_eq!(f[2].0, "date");
            assert_eq!(f[3].0, "location");
            assert_eq!(f[3].1, "https://www.example.com");
        }

        #[test]
        fn indexed_fields_and_the_dynamic_table() {
            let mut dec = Decoder::new();
            // 0x82 = indexed field 2 → :method GET.
            let f = dec.decode(&[0x82]).unwrap();
            assert_eq!(f, vec![(":method".to_string(), "GET".to_string())]);
            // Literal inc-idx with a new name, then indexed by the dynamic
            // table slot it just created.
            let mut blk = vec![0x40];
            blk.extend_from_slice(&[4, b'x', b'-', b'a', b'b', 4, b'v', b'a', b'l', b'1']);
            blk.push(0xbe); // index 62 → the entry just added
            let f = dec.decode(&blk).unwrap();
            assert_eq!(f[1], ("x-ab".to_string(), "val1".to_string()));
        }

        #[test]
        fn the_encoder_emits_literal_fields_a_decoder_reads_back() {
            let fields = [
                (":method", "GET"),
                (":path", "/dns-query?dns=AA"),
                ("accept", "application/dns-message"),
            ];
            let block = encode(&fields);
            let mut dec = Decoder::new();
            let got = dec.decode(&block).unwrap();
            let got: Vec<(&str, &str)> =
                got.iter().map(|(a, b)| (a.as_str(), b.as_str())).collect();
            assert_eq!(got, fields);
        }
    }
}
