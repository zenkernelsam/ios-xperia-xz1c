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

pub(crate) mod receive;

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
    frame_header_into(out, typ, flags, sid, payload.len());
    out.extend_from_slice(payload);
}

pub(crate) fn frame_header_into(out: &mut Vec<u8>, typ: u8, flags: u8, sid: u32, len: usize) {
    out.reserve(9 + len);
    out.extend_from_slice(&(len as u32).to_be_bytes()[1..]);
    out.push(typ);
    out.push(flags);
    out.extend_from_slice(&(sid & 0x7fff_ffff).to_be_bytes());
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
    /// Header/control reassembly; DATA borrows the transport read buffer.
    inbound: receive::Decoder,
    /// A HEADERS/CONTINUATION block in flight for our stream.
    frag: Vec<u8>,
    frag_end: bool,
    /// Response `:status` once the reply HEADERS block completes.
    status: Option<u16>,
    /// END_STREAM or RST_STREAM seen on our stream — reads drain then EOF.
    closed: bool,
    rst_error: Option<u32>,
    recv_error: Option<(io::ErrorKind, String)>,
    goaway: bool,
    decoder: hpack::Decoder,
    /// Inbound DATA payload bytes ready for the reader.
    data: VecDeque<u8>,
    /// Serialized egress not yet flushed to the transport.
    out: Vec<u8>,
    out_off: usize,
    /// Payload waiting on send window.
    pending: VecDeque<Vec<u8>>,
    pending_off: usize,
    send_win_stream: i64,
    send_win_conn: i64,
    peer_init_win: i64,
    recv_win_conn: receive::Window,
    recv_win_stream: receive::Window,
    /// Peer's SETTINGS_MAX_FRAME_SIZE for our DATA writes.
    max_frame: usize,
    end_sent: bool,
    end_requested: bool,
    nonblocking: std::cell::Cell<bool>,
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
            inbound: receive::Decoder::default(),
            frag: Vec::new(),
            frag_end: false,
            status: None,
            closed: false,
            rst_error: None,
            recv_error: None,
            goaway: false,
            decoder: hpack::Decoder::new(),
            data: VecDeque::new(),
            out: Vec::new(),
            out_off: 0,
            pending: VecDeque::new(),
            pending_off: 0,
            send_win_stream: 65_535,
            send_win_conn: 65_535,
            peer_init_win: 65_535,
            recv_win_conn: receive::Window::new(receive::CONNECTION_WINDOW),
            recv_win_stream: receive::Window::new(receive::STREAM_WINDOW),
            max_frame: 16_384,
            end_sent: false,
            end_requested: false,
            nonblocking: std::cell::Cell::new(false),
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

    /// A higher-layer tunnel parser found a terminal error. Stop the carrier
    /// and release undeliverable input/output; callers retain their own valid
    /// packet prefix. This does not implement a normal stream half-close.
    pub(crate) fn abort(&mut self) {
        self.closed = true;
        self.end_requested = true;
        self.end_sent = false;
        self.data = VecDeque::new();
        self.pending = VecDeque::new();
        self.pending_off = 0;
        self.out = Vec::new();
        self.out_off = 0;
        self.frag = Vec::new();
        self.inbound = receive::Decoder::default();
        let _ = self.io.kill();
    }

    /// Queue payload bytes for DATA frames; `end` sets END_STREAM on the
    /// last byte going out. What fits the send windows serializes now; the
    /// rest waits for WINDOW_UPDATE.
    pub fn queue_data(&mut self, payload: &[u8], end: bool) {
        if end {
            self.end_requested = true;
            self.end_sent = true;
        }
        let mut used = 0;
        // If no older application bytes are waiting, serialize directly from
        // the caller's slice. Only the unframed tail needs a separate owner.
        if self.pending.is_empty() {
            while used < payload.len() {
                let win = self
                    .send_win_stream
                    .min(self.send_win_conn)
                    .min(self.max_frame as i64);
                if win <= 0 {
                    break;
                }
                let n = (payload.len() - used).min(win as usize);
                let last = used + n == payload.len() && self.end_sent;
                frame_into(
                    &mut self.out,
                    DATA,
                    if last { FLAG_END_STREAM } else { 0 },
                    self.sid,
                    &payload[used..used + n],
                );
                self.send_win_stream -= n as i64;
                self.send_win_conn -= n as i64;
                used += n;
                if last {
                    self.end_sent = false;
                }
            }
        }
        if used < payload.len() {
            self.pending.push_back(payload[used..].to_vec());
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
            let n = ((front.len() - self.pending_off) as i64).min(win) as usize;
            let complete = self.pending_off + n == front.len();
            let last = complete && self.pending.len() == 1 && self.end_sent;
            let flags = if last { FLAG_END_STREAM } else { 0 };
            frame_into(
                &mut self.out,
                DATA,
                flags,
                self.sid,
                &front[self.pending_off..self.pending_off + n],
            );
            self.send_win_stream -= n as i64;
            self.send_win_conn -= n as i64;
            if complete {
                self.pending.pop_front();
                self.pending_off = 0;
                if last {
                    self.end_sent = false; // consumed: END_STREAM emitted
                }
            } else {
                self.pending_off += n;
            }
        }
        // An end-of-stream with no payload at all is an empty DATA+END_STREAM.
        if self.end_sent && self.pending.is_empty() {
            frame_into(&mut self.out, DATA, FLAG_END_STREAM, self.sid, &[]);
            self.end_sent = false;
        }
    }

    /// Push serialized egress at the transport; a `WouldBlock` keeps the
    /// remainder queued for `wants_write`.
    pub fn flush(&mut self) -> io::Result<()> {
        loop {
            if (self.closed || self.goaway) && (!self.pending.is_empty() || self.end_sent) {
                self.pending.clear();
                self.pending_off = 0;
                self.end_sent = false;
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    "h2: closed before queued output could complete",
                ));
            }
            while self.out_off < self.out.len() {
                match self.io.write(&self.out[self.out_off..]) {
                    Ok(0) => return Err(io::Error::new(io::ErrorKind::WriteZero, "h2 transport")),
                    Ok(n) => self.out_off += n,
                    Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                    Err(e) => return Err(e),
                }
            }
            self.out.clear();
            self.out_off = 0;
            // Acceptance by a buffered carrier is not its write completion.
            self.io.flush()?;
            if !self.io.wants_write() {
                self.recv_win_conn.confirm(u64::MAX);
                self.recv_win_stream.confirm(u64::MAX);
                self.queue_receive_updates();
                if !self.out.is_empty() {
                    continue;
                }
            }
            if self.pending.is_empty() && !self.end_sent {
                return Ok(());
            }
            // A blocking protocol carrier must itself receive WINDOW_UPDATE
            // rather than fail a TLS/other handshake layered over it. Keep
            // bounded read-ahead; a full queue requires application reads.
            const FLUSH_READ_AHEAD: usize = 2 * 1024 * 1024;
            if self.nonblocking.get()
                || self.data.len() + self.inbound.buffered_len() + self.frag.len()
                    >= FLUSH_READ_AHEAD
            {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            let mut input = [0u8; 16 * 1024];
            match self.io.read(&mut input) {
                Ok(0) => self.receive_eof(),
                Ok(n) => self.feed(&input[..n])?,
                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
    }

    /// Egress waiting on the transport — acks, window updates, data.
    pub fn wants_write(&self) -> bool {
        self.out_off < self.out.len() || self.io.wants_write()
    }

    /// Feed freshly-read transport bytes; returns every complete frame's
    /// effect immediately. Connection-level work (SETTINGS/PING ack,
    /// WINDOW_UPDATE credit) is answered inline; stream bytes land on
    /// `data`.
    pub fn feed(&mut self, bytes: &[u8]) -> io::Result<()> {
        let mut inbound = std::mem::take(&mut self.inbound);
        let result = inbound.feed(bytes, |event| match event {
            receive::Event::Frame {
                typ,
                flags,
                sid,
                payload,
            } => self.handle_frame(typ, flags, sid, payload),
            receive::Event::Data {
                sid,
                payload,
                flow_bytes,
                end_stream,
                frame_end,
            } => self.receive_data(sid, payload, flow_bytes, end_stream, frame_end),
        });
        self.inbound = inbound;
        if let Err(error) = &result {
            let code = receive::error_code(error);
            let _ = receive::send_goaway(&mut *self.io, &self.out[self.out_off..], code);
            self.recv_error = Some((error.kind(), error.to_string()));
            self.closed = true;
            self.goaway = true;
            self.pending.clear();
            self.pending_off = 0;
            self.end_sent = false;
            self.out.clear();
            self.out_off = 0;
        }
        result
    }

    fn receive_eof(&mut self) {
        if self.inbound.is_partial() {
            self.recv_error = Some((
                io::ErrorKind::UnexpectedEof,
                "h2: truncated inbound frame or header block".into(),
            ));
        }
        self.closed = true;
    }

    fn queue_receive_updates(&mut self) {
        if let Some(n) = self.recv_win_conn.queue_update(0) {
            frame_into(&mut self.out, WINDOW_UPDATE, 0, 0, &n.to_be_bytes());
        }
        if !self.closed {
            if let Some(n) = self.recv_win_stream.queue_update(0) {
                frame_into(&mut self.out, WINDOW_UPDATE, 0, self.sid, &n.to_be_bytes());
            }
        }
    }

    fn receive_data(
        &mut self,
        sid: u32,
        payload: &[u8],
        flow_bytes: usize,
        end_stream: bool,
        frame_end: bool,
    ) -> io::Result<()> {
        if sid != self.sid {
            return Err(receive::fail(1, "DATA on an idle stream"));
        }
        self.recv_win_conn.receive(flow_bytes, true)?;
        if !self.closed {
            self.recv_win_stream.receive(flow_bytes, !end_stream)?;
            self.data.extend(payload.iter().copied());
            if end_stream && frame_end {
                self.closed = true;
            }
        }
        self.queue_receive_updates();
        Ok(())
    }

    fn handle_frame(&mut self, typ: u8, flags: u8, sid: u32, payload: &[u8]) -> io::Result<()> {
        receive::validate_header(typ, flags, sid, payload.len())?;
        let mut payload = receive::unpad(typ, flags, payload)?;
        match typ {
            SETTINGS => {
                if sid != 0
                    || payload.len() % 6 != 0
                    || (flags & FLAG_ACK != 0 && !payload.is_empty())
                {
                    return Err(invalid_data("h2: invalid SETTINGS frame"));
                }
                if flags & FLAG_ACK == 0 {
                    // Apply what we can: peer's stream window + frame cap.
                    for kv in payload.chunks_exact(6) {
                        let id = u16::from_be_bytes([kv[0], kv[1]]);
                        let val = u32::from_be_bytes([kv[2], kv[3], kv[4], kv[5]]);
                        match id {
                            4 => {
                                // RFC 7540 §6.9.2: existing stream
                                // windows shift by the delta.
                                let delta = val as i64 - self.peer_init_win;
                                if val > i32::MAX as u32
                                    || (!self.closed
                                        && self.send_win_stream + delta > i32::MAX as i64)
                                {
                                    return Err(invalid_data("h2: SETTINGS flow-control overflow"));
                                }
                                if !self.closed {
                                    self.send_win_stream += delta;
                                }
                                self.peer_init_win = val as i64;
                            }
                            5 => {
                                if !(16_384..=0x00ff_ffff).contains(&val) {
                                    return Err(invalid_data("h2: invalid maximum frame size"));
                                }
                                self.max_frame = val as usize;
                            }
                            _ => {}
                        }
                    }
                    frame_into(&mut self.out, SETTINGS, FLAG_ACK, 0, &[]);
                    self.drain_pending();
                }
            }
            PING => {
                if flags & FLAG_ACK == 0 {
                    frame_into(&mut self.out, PING, FLAG_ACK, 0, payload);
                }
            }
            WINDOW_UPDATE => {
                if sid == 0 {
                    receive::add_send_credit(&mut self.send_win_conn, payload)?;
                } else if sid != self.sid {
                    return Err(receive::fail(1, "WINDOW_UPDATE on an idle stream"));
                } else if !self.closed {
                    receive::add_send_credit(&mut self.send_win_stream, payload)?;
                }
                self.drain_pending();
            }
            PRIORITY => {}
            HEADERS | CONTINUATION => {
                if sid == self.sid {
                    if typ == HEADERS && flags & FLAG_PRIORITY != 0 {
                        if payload.len() < 5 {
                            return Err(receive::fail(6, "short HEADERS priority"));
                        }
                        if u32::from_be_bytes(payload[..4].try_into().unwrap()) & 0x7fff_ffff == sid
                        {
                            return Err(receive::fail(1, "self-dependent HEADERS priority"));
                        }
                        payload = &payload[5..];
                    }
                    if typ == HEADERS {
                        self.frag.clear();
                        self.frag_end = flags & FLAG_END_STREAM != 0;
                    }
                    self.frag.extend_from_slice(payload);
                    if flags & FLAG_END_HEADERS != 0 {
                        for (name, value) in self
                            .decoder
                            .decode(&self.frag)
                            .map_err(|_| receive::fail(9, "invalid HPACK block"))?
                        {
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
        if buf.is_empty() {
            return Ok(0);
        }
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
                if let Some((kind, reason)) = &self.recv_error {
                    return Err(io::Error::new(*kind, reason.clone()));
                }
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
                    self.receive_eof();
                }
                Ok(n) => {
                    self.last_ping = Instant::now();
                    if let Err(error) = self.feed(&tmp[..n]) {
                        if self.data.is_empty() {
                            return Err(error);
                        }
                    }
                }
                Err(e) => return Err(e),
            }
        }
    }

    /// Queue payload + flush what the transport takes. `Write` semantics:
    /// bytes are accepted into `pending` even when the window is shut.
    pub fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        if self.closed || self.goaway || self.end_requested {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "h2: the stream is closed",
            ));
        }
        self.maybe_ping();
        self.queue_data(data, false);
        match self.flush() {
            Ok(()) => {}
            Err(e)
                if matches!(
                    e.kind(),
                    io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                ) => {}
            Err(e) => return Err(e),
        }
        Ok(data.len())
    }

    /// END_STREAM on the next egress boundary — `submitEndStreamWithStreamId:`.
    pub fn shutdown_write(&mut self) -> io::Result<()> {
        if !self.end_requested {
            self.end_requested = true;
            self.end_sent = true;
            self.drain_pending();
        }
        self.flush()
    }

    pub fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }

    pub fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let needs_credit = !self.pending.is_empty() || self.end_sent;
        self.io.poll_events(
            readable || needs_credit,
            (writable && !needs_credit) || self.out_off < self.out.len(),
        )
    }

    pub fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let needs_credit = !self.pending.is_empty() || self.end_sent;
        self.io.poll_stream_set(
            out,
            readable || needs_credit,
            (writable && !needs_credit) || self.out_off < self.out.len(),
        )
    }

    pub fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.set_nonblocking(on)?;
        self.nonblocking.set(on);
        Ok(())
    }
}

#[cfg(test)]
mod session_tests {
    use super::*;
    use crate::io_util::buffered_probe;
    use std::sync::{Arc, Mutex};

    fn buffered_session() -> (Session, Arc<Mutex<buffered_probe::State>>) {
        let (io, state) = buffered_probe::carrier();
        let mut session = Session::open_fields(
            io,
            &[(":method", "CONNECT"), (":authority", "example.test:80")],
        )
        .unwrap();
        session.set_nonblocking(true).unwrap();
        session
            .feed(&frame(
                HEADERS,
                FLAG_END_HEADERS,
                1,
                &hpack::encode(&[(":status", "200")]),
            ))
            .unwrap();
        {
            let mut s = state.lock().unwrap();
            s.delivered.clear();
            s.staged.clear();
            s.writes.clear();
            s.flushes = 0;
        }
        (session, state)
    }

    fn receive_updates(wire: &[u8]) -> Vec<(u32, u32)> {
        let mut input = std::io::Cursor::new(wire);
        let mut updates = Vec::new();
        while input.position() < wire.len() as u64 {
            let (typ, _, sid, body) = read_frame(&mut input).unwrap();
            assert_eq!(typ, WINDOW_UPDATE);
            updates.push((sid, u32::from_be_bytes(body.try_into().unwrap())));
        }
        updates
    }

    #[test]
    fn receive_flow_rejects_zero_overflow_and_malformed_window_updates() {
        for sid in [0, 1] {
            for body in [
                vec![],
                vec![0; 3],
                vec![0; 4],
                vec![0; 5],
                0x7fff_ffffu32.to_be_bytes().to_vec(),
            ] {
                let (mut session, _) = buffered_session();
                let before = (session.send_win_conn, session.send_win_stream);
                assert!(
                    session.feed(&frame(WINDOW_UPDATE, 0, sid, &body)).is_err(),
                    "sid={sid} body={body:?}"
                );
                assert_eq!((session.send_win_conn, session.send_win_stream), before);
            }
        }
    }

    #[test]
    fn receive_flow_rejects_idle_window_update_and_ignores_closed_stream() {
        let (mut session, _) = buffered_session();
        assert!(session
            .feed(&frame(WINDOW_UPDATE, 0, 3, &1u32.to_be_bytes()))
            .is_err());
        let (mut session, _) = buffered_session();
        session.feed(&frame(DATA, FLAG_END_STREAM, 1, &[])).unwrap();
        let before = session.send_win_stream;
        session
            .feed(&frame(WINDOW_UPDATE, 0, 1, &0u32.to_be_bytes()))
            .unwrap();
        assert_eq!(session.send_win_stream, before);
    }

    #[test]
    fn receive_flow_rejects_bad_padding_without_delivering_payload() {
        for typ in [DATA, HEADERS] {
            for payload in [vec![], vec![2, 0]] {
                let (mut session, _) = buffered_session();
                assert!(session
                    .feed(&frame(typ, FLAG_PADDED | FLAG_END_HEADERS, 1, &payload))
                    .is_err());
                assert!(session.data.is_empty());
            }
        }
    }

    #[test]
    fn receive_flow_batches_credit_at_the_native_half_window() {
        let (mut session, carrier) = buffered_session();
        let packet = frame(DATA, 0, 1, &vec![0x5a; 16384]);
        for index in 1..=130 {
            session.feed(&packet).unwrap();
            session.data.clear();
            if index < 128 {
                assert!(session.out.is_empty(), "premature update at frame {index}");
            }
            session.flush().unwrap();
        }
        assert_eq!(
            receive_updates(&carrier.lock().unwrap().wire()),
            [(1, 2097152), (0, 2129920)]
        );
    }

    #[test]
    fn receive_flow_counts_padding_and_terminal_connection_bytes() {
        let (mut session, _) = buffered_session();
        let mut padded = vec![0x5a; 2097152];
        padded[0] = 255;
        session.feed(&frame(DATA, FLAG_PADDED, 1, &padded)).unwrap();
        assert_eq!(session.data.len(), padded.len() - 256);
        assert_eq!(receive_updates(&session.out), [(1, 2097152)]);
        session
            .feed(&frame(DATA, FLAG_END_STREAM, 1, &vec![0x66; 32767]))
            .unwrap();
        assert_eq!(receive_updates(&session.out), [(1, 2097152), (0, 2129919)]);
        assert!(session.closed);
    }

    #[test]
    fn receive_flow_delivers_data_before_the_frame_is_complete() {
        let (mut session, _) = buffered_session();
        let wire = frame(DATA, FLAG_END_STREAM, 1, &vec![0x5a; 32768]);
        session.feed(&wire[..109]).unwrap();
        assert_eq!(session.data.len(), 100);
        assert!(!session.closed);
        session.feed(&wire[109..]).unwrap();
        assert_eq!(session.data.len(), 32768);
        assert!(session.closed);
    }

    #[test]
    fn receive_flow_rejects_invalid_control_header_before_buffering_body() {
        let (mut session, _) = buffered_session();
        assert!(session
            .feed(&[0xff, 0xff, 0xff, PING, 0, 0, 0, 0, 0])
            .is_err());
    }

    #[test]
    fn receive_flow_continuation_requires_an_uninterrupted_header_block() {
        let (mut session, _) = buffered_session();
        assert!(session
            .feed(&frame(CONTINUATION, FLAG_END_HEADERS, 1, b"\x88"))
            .is_err());
        let (mut session, _) = buffered_session();
        session.feed(&frame(HEADERS, 0, 1, &[])).unwrap();
        assert!(session.feed(&frame(PING, 0, 0, &[0; 8])).is_err());
    }

    #[test]
    fn receive_flow_data_batch_needs_no_intermediate_allocations() {
        let (mut session, _) = buffered_session();
        let wire = frame(DATA, 0, 1, &[0x5a; 128]).repeat(64);
        session.data.reserve(8192);
        let before = crate::alloc_count::count();
        session.feed(&wire).unwrap();
        assert_eq!(crate::alloc_count::count() - before, 0);
        assert_eq!(session.data.len(), 8192);
    }

    #[test]
    fn receive_flow_unflushed_credit_cannot_expand_the_peer_window() {
        let (mut session, carrier) = buffered_session();
        carrier.lock().unwrap().flush_allowed = false;
        let packet = frame(DATA, 0, 1, &vec![0x5a; 2 * 1024 * 1024]);
        session.feed(&packet).unwrap();
        assert_eq!(
            session.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        session.feed(&packet).unwrap();
        assert!(session.feed(&frame(DATA, 0, 1, b"x")).is_err());
        assert_eq!(session.data.len(), 4 * 1024 * 1024);

        let (mut session, _) = buffered_session();
        session.feed(&packet).unwrap();
        session.flush().unwrap();
        session.feed(&packet).unwrap();
        session.feed(&frame(DATA, 0, 1, b"x")).unwrap();
        assert_eq!(session.data.len(), 4 * 1024 * 1024 + 1);
    }

    #[test]
    fn receive_flow_continuation_end_stream_flag_is_ignored() {
        let (mut session, _) = buffered_session();
        session.feed(&frame(HEADERS, 0, 1, &[])).unwrap();
        session
            .feed(&frame(
                CONTINUATION,
                FLAG_END_HEADERS | FLAG_END_STREAM,
                1,
                b"\x88",
            ))
            .unwrap();
        assert!(!session.closed);
        assert_eq!(session.status(), Some(200));
    }

    #[test]
    fn receive_flow_protocol_error_sends_goaway_after_preserving_valid_prefix() {
        let (mut session, carrier) = buffered_session();
        let mut input = frame(DATA, 0, 1, b"valid prefix");
        input.extend_from_slice(&[0xff, 0xff, 0xff, PING, 0, 0, 0, 0, 0]);
        carrier.lock().unwrap().incoming.extend(input);
        let mut output = [0u8; 32];
        assert_eq!(session.read(&mut output).unwrap(), 12);
        assert_eq!(&output[..12], b"valid prefix");
        assert_eq!(
            session.read(&mut output).unwrap_err().kind(),
            io::ErrorKind::InvalidData
        );
        let wire = carrier.lock().unwrap().delivered.clone();
        let (typ, _, sid, payload) = read_frame(&mut std::io::Cursor::new(wire)).unwrap();
        assert_eq!((typ, sid), (GOAWAY, 0));
        assert_eq!(payload, [0u32.to_be_bytes(), 6u32.to_be_bytes()].concat());
        assert!(session.write(b"after error").is_err());
    }

    #[test]
    fn receive_flow_goaway_reports_protocol_flow_size_and_compression_errors() {
        let cases = [
            (frame(WINDOW_UPDATE, 0, 0, &[0; 4]), 1),
            (frame(WINDOW_UPDATE, 0, 1, &0x7fff_ffffu32.to_be_bytes()), 3),
            (frame(PING, 0, 0, &[0; 7]), 6),
            (frame(HEADERS, FLAG_END_HEADERS, 1, &[0x80]), 9),
        ];
        for (bad, code) in cases {
            let (mut session, carrier) = buffered_session();
            assert!(session.feed(&bad).is_err());
            let wire = carrier.lock().unwrap().delivered.clone();
            let (typ, _, _, payload) = read_frame(&mut std::io::Cursor::new(wire)).unwrap();
            assert_eq!(typ, GOAWAY);
            assert_eq!(u32::from_be_bytes(payload[4..8].try_into().unwrap()), code);
        }
    }

    #[test]
    fn receive_flow_eof_in_data_or_headers_is_not_clean_end_of_stream() {
        let (mut session, _) = buffered_session();
        let wire = frame(DATA, FLAG_END_STREAM, 1, b"unfinished");
        session.feed(&wire[..12]).unwrap();
        session.receive_eof();
        let mut output = [0; 32];
        assert_eq!(session.read(&mut output).unwrap(), 3);
        assert_eq!(&output[..3], b"unf");
        assert_eq!(
            session.read(&mut output).unwrap_err().kind(),
            io::ErrorKind::UnexpectedEof
        );
        let (mut session, _) = buffered_session();
        session.feed(&frame(HEADERS, 0, 1, b"\x88")).unwrap();
        session.receive_eof();
        assert_eq!(
            session.read(&mut output).unwrap_err().kind(),
            io::ErrorKind::UnexpectedEof
        );
    }

    #[test]
    fn flush_ownership_keeps_accepted_data_on_write_block() {
        let (mut session, state) = buffered_session();
        state.lock().unwrap().allowance = 0;
        assert_eq!(
            session.write(b"owned").unwrap(),
            5,
            "owned bytes must not be offered for resending"
        );
        state.lock().unwrap().allowance = usize::MAX;
        session.flush().unwrap();
        assert_eq!(
            state.lock().unwrap().wire(),
            [vec![0, 0, 5, 0, 0, 0, 0, 0, 1], b"owned".to_vec()].concat()
        );
    }

    #[test]
    fn flush_ownership_reaches_a_buffered_carrier() {
        let (mut session, state) = buffered_session();
        {
            let mut s = state.lock().unwrap();
            s.staged.extend_from_slice(b"already accepted");
            s.flush_allowed = false;
        }
        assert_eq!(
            session.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert!(session.wants_write());
        state.lock().unwrap().flush_allowed = true;
        session.flush().unwrap();
        let s = state.lock().unwrap();
        assert_eq!(s.delivered, b"already accepted");
        assert!(s.staged.is_empty());
    }

    #[test]
    fn flush_ownership_advances_partial_write_without_shifting_bytes() {
        let (mut session, state) = buffered_session();
        session.queue_data(b"abcdef", false);
        for _ in 0..2 {
            state.lock().unwrap().allowance = 3;
            let _ = session.flush();
        }
        {
            let s = state.lock().unwrap();
            assert_eq!(s.writes.len(), 2);
            assert_eq!(
                s.writes[1].0,
                s.writes[0].0 + 3,
                "retry must borrow the unsent suffix instead of moving it"
            );
        }
        state.lock().unwrap().allowance = usize::MAX;
        session.flush().unwrap();
        assert_eq!(
            state.lock().unwrap().wire(),
            [vec![0, 0, 6, 0, 0, 0, 0, 0, 1], b"abcdef".to_vec()].concat()
        );
    }

    #[test]
    fn flush_ownership_waits_for_credit_and_emits_end_once() {
        let (mut session, state) = buffered_session();
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 0]))
            .unwrap();
        session.flush().unwrap();
        state.lock().unwrap().delivered.clear();
        assert_eq!(session.write(b"hello").unwrap(), 5);
        assert_eq!(
            session.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert_eq!(session.poll_events(false, false), crate::poller::POLLIN);
        for _ in 0..2 {
            assert_eq!(
                session.shutdown_write().unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
        }
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 5]))
            .unwrap();
        session.flush().unwrap();
        session.shutdown_write().unwrap();
        assert_eq!(
            session.write(b"late").unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        let expected = [
            vec![0, 0, 0, 4, 1, 0, 0, 0, 0],
            vec![0, 0, 5, 0, 1, 0, 0, 0, 1],
            b"hello".to_vec(),
        ]
        .concat();
        assert_eq!(state.lock().unwrap().wire(), expected);
    }

    #[test]
    fn flush_ownership_backpressured_close_is_idempotent() {
        let (mut session, state) = buffered_session();
        state.lock().unwrap().allowance = 0;
        for _ in 0..3 {
            assert_eq!(
                session.shutdown_write().unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
        }
        state.lock().unwrap().allowance = usize::MAX;
        session.flush().unwrap();
        assert_eq!(
            state.lock().unwrap().wire(),
            vec![0, 0, 0, 0, 1, 0, 0, 0, 1]
        );
    }

    #[test]
    fn flush_ownership_blocked_output_does_not_gate_input() {
        let (mut session, state) = buffered_session();
        session.queue_data(b"held", false);
        {
            let mut s = state.lock().unwrap();
            s.allowance = 0;
            s.incoming.extend(frame(DATA, 0, 1, b"reply"));
        }
        let mut out = [0u8; 5];
        assert_eq!(session.read(&mut out).unwrap(), 5);
        assert_eq!(&out, b"reply");
    }

    #[test]
    fn flush_ownership_zero_read_leaves_transport_untouched() {
        let (mut session, state) = buffered_session();
        state
            .lock()
            .unwrap()
            .incoming
            .extend(frame(DATA, 0, 1, b"reply"));
        assert_eq!(session.read(&mut []).unwrap(), 0);
        assert_eq!(state.lock().unwrap().reads, 0);
    }

    #[test]
    fn flush_ownership_empty_data_does_not_emit_zero_credit() {
        let (mut session, state) = buffered_session();
        session.feed(&frame(DATA, FLAG_END_STREAM, 1, &[])).unwrap();
        session.flush().unwrap();
        assert!(state.lock().unwrap().wire().is_empty());
    }

    #[test]
    fn flush_ownership_partial_credit_keeps_submission_order() {
        let (mut session, state) = buffered_session();
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 3]))
            .unwrap();
        session.flush().unwrap();
        state.lock().unwrap().delivered.clear();
        assert_eq!(session.write(b"abcdef").unwrap(), 6);
        assert_eq!(session.write(b"GHI").unwrap(), 3);
        session
            .feed(&frame(WINDOW_UPDATE, 0, 1, &6u32.to_be_bytes()))
            .unwrap();
        session.flush().unwrap();
        let wire = state.lock().unwrap().wire();
        let mut input = wire.as_slice();
        let mut payload = Vec::new();
        while !input.is_empty() {
            let (kind, _, sid, bytes) = read_frame(&mut input).unwrap();
            if kind == DATA {
                assert_eq!(sid, 1);
                payload.extend(bytes);
            }
        }
        assert_eq!(payload, b"abcdefGHI");
        assert!(session.pending.is_empty());
    }

    #[test]
    fn flush_ownership_direct_framing_has_no_intermediate_allocations() {
        let (mut session, _) = buffered_session();
        let data = vec![0x5a; 48 * 1024];
        session.out.reserve(data.len() + 3 * 9);
        let before = crate::alloc_count::count();
        session.queue_data(&data, false);
        let allocations = crate::alloc_count::count() - before;
        assert_eq!(
            allocations, 0,
            "available-window framing needs only the reusable egress buffer"
        );
        assert!(session.pending.is_empty());
        let mut input = session.out.as_slice();
        for _ in 0..3 {
            let (kind, flags, sid, bytes) = read_frame(&mut input).unwrap();
            assert_eq!((kind, flags, sid), (DATA, 0, 1));
            assert_eq!(bytes, vec![0x5a; 16 * 1024]);
        }
        assert!(input.is_empty());
    }

    #[test]
    fn flush_ownership_unknown_settings_flags_do_not_strip_payload() {
        let (mut session, _) = buffered_session();
        session
            .feed(&frame(SETTINGS, FLAG_PADDED, 0, &[0, 4, 0, 0, 0, 32]))
            .unwrap();
        assert_eq!(session.send_win_stream, 32);
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 64]))
            .unwrap();
        assert_eq!(session.send_win_stream, 64);
    }

    #[test]
    fn flush_ownership_terminal_stream_does_not_wait_for_credit() {
        let (mut session, _) = buffered_session();
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 0]))
            .unwrap();
        session.write(b"pending").unwrap();
        session
            .feed(&frame(RST_STREAM, 0, 1, &8u32.to_be_bytes()))
            .unwrap();
        assert_eq!(
            session.flush().unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        assert!(session.pending.is_empty());
        assert_eq!(
            session.write(b"later").unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
    }

    #[test]
    fn flush_ownership_blocking_mode_drives_window_updates() {
        let (mut session, state) = buffered_session();
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 0]))
            .unwrap();
        session.flush().unwrap();
        state.lock().unwrap().delivered.clear();
        session.queue_data(b"ready", false);
        state
            .lock()
            .unwrap()
            .incoming
            .extend(frame(WINDOW_UPDATE, 0, 1, &5u32.to_be_bytes()));
        session.set_nonblocking(false).unwrap();
        session.flush().unwrap();
        let s = state.lock().unwrap();
        assert!(s.reads > 0);
        assert_eq!(
            s.delivered,
            [vec![0, 0, 5, 0, 0, 0, 0, 0, 1], b"ready".to_vec()].concat()
        );
    }

    #[test]
    fn flush_ownership_blocking_read_ahead_is_bounded() {
        let (mut session, state) = buffered_session();
        session
            .feed(&frame(SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 0]))
            .unwrap();
        session.flush().unwrap();
        session.queue_data(b"waiting for credit", false);
        let packet = frame(DATA, 0, 1, &vec![0x5a; 16 * 1024]);
        {
            let mut s = state.lock().unwrap();
            for _ in 0..160 {
                s.incoming.extend(&packet);
            }
        }
        session.set_nonblocking(false).unwrap();
        assert_eq!(
            session.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let retained = session.data.len() + session.inbound.buffered_len() + session.frag.len();
        assert!((2 * 1024 * 1024..=2 * 1024 * 1024 + 16 * 1024).contains(&retained));
        assert!(!state.lock().unwrap().incoming.is_empty());
        let mut prefix = [0u8; 32];
        assert_eq!(session.read(&mut prefix).unwrap(), prefix.len());
        assert_eq!(prefix, [0x5a; 32]);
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
