//! `DLWXHTTP2Socket` — the shared nghttp2 transport `obfs=xhttp` uses when
//! `DLWXHTTPConfig.httpVersion == 2`. Unlike `DLWXHTTP1Socket` (one conn
//! pair per member), every member of an `XhttpSession` binds to a pooled
//! `Xhttp2Socket`: one TCP/TLS conn carrying the member's upload+download
//! HTTP/2 streams, plus an optional paired download-side conn when the
//! config's `download*` endpoint knobs are set.
//!
//! Wire contract recovered from the binary:
//!
//!   - `start` (0x1000bf384): ChainSocket dial (5s) of the session address
//!     (`downloadAddress` for the download side); a non-download socket
//!     then creates+starts its download-side child when
//!     `hasDownloadEndpoint && !isStreamOne`, sharing the entry `map`.
//!   - `didHandshake` (0x1000bdee0): nghttp2 client session; SETTINGS =
//!     [ENABLE_PUSH=0, MAX_CONCURRENT_STREAMS=0x7fffffff,
//!     INITIAL_WINDOW_SIZE=0x400000, MAX_FRAME_SIZE=0xffffff]; conn
//!     WINDOW_UPDATE +0x400000; `h2Ready=1`; 30s ping timer;
//!     `maybeHandshakeQueueStreams` opens `queueStreamIds` once the
//!     upload side (and the download side, when split) is ready.
//!   - `openWithStreamId:` → `openPacketWithStreamId:` /
//!     `openStreamWithStreamId:`: `DLWXHTTPMapEntry` +
//!     `generateSessionId` uuid; `submitDownloadRequestForEntry:` (GET,
//!     `sessionId=uuid`, END_STREAM, `:authority=downloadAuthority`) on
//!     `downloadSocket ?? self`; then for stream modes a POST headers
//!     block (`sessionId=uuid`, no seq, `grpcHeader=1`; stream-one sends
//!     no sessionId/seq) → `uploadId`; stream-one also sets
//!     `downloadId = uploadId`.
//!   - `submitPacket:withStreamId:` (0x1000c04b4): `sequence++` →
//!     `requestWithMethod:`(uplinkMethod, uuid, seq, body) → HEADERS
//!     [:method, :scheme https, :authority, :path, content-length] +
//!     request headers; END_STREAM on HEADERS iff the body is empty;
//!     `uploadId=sid`, `uploadCount+=1`; a non-empty body goes through
//!     `submitPayload:` → `nghttp2_submit_data(flags=END_STREAM,…)` —
//!     raw payload DATA frames, no grpc wrap.
//!   - `writeData:streamId:number:` (0x1000c0f18): packet-up →
//!     `packetBodiesForData:` → one `submitPacket` per body; other modes
//!     → `submitPayload:` on `entry.uploadId` (no pacing — the h1 queue
//!     is a `DLWXHTTP1Socket` feature).
//!   - `closeWithStreamId:` (0x1000c1078): packet-up marks
//!     `uploadClosing` (`uploadClosed` when `uploadCount` drained);
//!     stream modes append an empty END_STREAM DATA on `uploadId`. A
//!     fully-closed upload resets the download stream (`RST_STREAM`,
//!     error 0) when it is a different stream; `isClosed` removes the
//!     entry and disconnects the member.
//!   - `DLWXHTTPMapEntry closeStreamId:` (0x100032eac): downloadId match
//!     → `downloadClosed`; otherwise an outstanding packet POST drains
//!     `uploadCount` (`uploadClosed` only when closing and drained);
//!     otherwise `uploadId` match (or unset) → `uploadClosed`.
//!   - Callbacks: `:status` must be "200" else member disconnect;
//!     DATA delivers only when `sid == entry.downloadId` on a
//!     download-serving socket (`downloadSide || downloadSocket==nil`);
//!     `error_callback2`/recv/submit failures kill the socket with
//!     `xhttp h2 session <%@> …` reasons; any transport death
//!     disconnects the whole session (`muxSessionDidDisconnect:`).
//!   - Ping: `isH2HealthyForReuse` = ingress seen < 24s and no ping
//!     outstanding; the 30s timer pings after 24s ingress idle and
//!     kills on 30s unanswered (`"ping timeout"`).
//!   - `isAvailable` (0x1000bf2a4/0x100035454): `count < maxConcurrency`
//!     (`map.count` — shared across the pair), `reuseTimes` under
//!     `cMaxReuseTimes`/`hMaxRequestTimes`, lifetime under
//!     `hMaxReusableSecs`; packet-up additionally requires
//!     `isH2HealthyForReuse` on self and the download socket.
//!     `socketWithStreamId:` picks the first available `lmap` socket or
//!     starts a new one.

use crate::h2::{self, hpack};
use crate::io_util::Stream;
use crate::xhttp::{dial, packet_bodies, request_with, Member, XhttpRequest, XhttpSession};
use std::cell::Cell;
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex, OnceLock, Weak};
use std::time::{Duration, Instant};

mod send;

/// `nghttp2_submit_settings` iv — identical to `h2mux`'s.
const OUR_SETTINGS: [(u32, u32); 4] = [
    (2, 0),           // ENABLE_PUSH = 0
    (3, 0x7fff_ffff), // MAX_CONCURRENT_STREAMS
    (4, 0x40_0000),   // INITIAL_WINDOW_SIZE = 4 MiB
    (5, 0xff_ffff),   // MAX_FRAME_SIZE
];
/// `nghttp2_submit_window_update(session, 0, 0, 0x400000)` after SETTINGS.
const CONN_WINDOW_BUMP: u32 = 0x40_0000;
/// `isH2HealthyForReuse`/ping timer ingress-idle threshold (24.0s).
const PING_IDLE: Duration = Duration::from_secs(24);
/// `pingOutstanding` kill deadline (`lastPingSent + 30.0`).
const PING_TIMEOUT: Duration = Duration::from_secs(30);

// ---------------------------------------------------------------------------
// `H2Pool` — the `DLWXHTTPSession`'s `lmap` (ordered transport list), the
// `map` member→socket binding, and `queueStreamIds`.
// ---------------------------------------------------------------------------

pub(crate) struct H2Pool {
    /// `lmap` — transports in creation order; `socketWithStreamId:` picks
    /// the first `isAvailable` entry.
    pub sockets: VecDeque<Arc<Xhttp2Socket>>,
    /// `map` — member id → owning transport.
    pub sock_of: HashMap<u32, Arc<Xhttp2Socket>>,
    /// `queueStreamIds` — members waiting for their socket's handshake.
    pub queued: Vec<u32>,
    /// `nextSocketId`.
    next_socket_id: u16,
}

impl H2Pool {
    pub fn new() -> Self {
        H2Pool {
            sockets: VecDeque::new(),
            sock_of: HashMap::new(),
            queued: Vec::new(),
            next_socket_id: 0,
        }
    }
}

// ---------------------------------------------------------------------------
// `DLWXHTTPMapEntry` — per-member upload/download stream bookkeeping.
// ---------------------------------------------------------------------------

struct Entry {
    uuid: String,
    seq: u32,
    upload_id: i32,
    download_id: i32,
    upload_count: u32,
    upload_closing: bool,
    half_closed: bool,
    upload_closed: bool,
    download_closed: bool,
    member: Arc<Xh2Member>,
}

impl Entry {
    fn is_closed(&self) -> bool {
        self.download_closed && self.upload_closed
    }

    /// `closeStreamId:` — returns `isClosed` (0x100032eac).
    fn close_stream_id(&mut self, sid: u32) -> bool {
        if self.download_id == sid as i32 {
            self.download_closed = true;
        } else if self.upload_count > 0 {
            self.upload_count -= 1;
            if self.upload_count > 0 || !(self.upload_closing || self.half_closed) {
                return self.is_closed();
            }
            self.upload_closed = true;
            return self.is_closed();
        }
        if self.upload_id == sid as i32 || self.upload_id == -1 {
            self.upload_closed = true;
        }
        self.is_closed()
    }
}

// ---------------------------------------------------------------------------
// `Xh2Member` — the member-facing stream half of an h2 map entry.
// ---------------------------------------------------------------------------

#[derive(Default)]
struct Xh2MemberSt {
    /// Inbound payload for the member to read.
    q: VecDeque<u8>,
    /// Member-visible EOF — stream close, non-200, or session death.
    ended: bool,
    /// Session-kill reason surfaced to readers.
    err: Option<String>,
}

pub(crate) struct Xh2Member {
    sess: Arc<XhttpSession>,
    id: u32,
    st: Mutex<Xh2MemberSt>,
    cv: Condvar,
    writable: Arc<Condvar>,
    socket: OnceLock<Weak<Xhttp2Socket>>,
    #[cfg(test)]
    wait_probe: OnceLock<std::sync::mpsc::Sender<send::Condition>>,
    /// Pump → member wake pipe.
    wake_wr: std::net::UdpSocket,
    closed: AtomicBool,
    nb: AtomicBool,
}

impl Xh2Member {
    fn deliver(&self, data: &[u8]) {
        if data.is_empty() {
            return;
        }
        self.st.lock().unwrap().q.extend(data.iter().copied());
        self.cv.notify_all();
        let _ = self.wake_wr.send(&[0]);
    }

    /// `muxSession:didDisconnectWithStreamId:` — drain-then-EOF.
    fn eof(&self) {
        self.st.lock().unwrap().ended = true;
        self.cv.notify_all();
        let _ = self.wake_wr.send(&[0]);
    }

    pub(crate) fn fail(&self, reason: &str) {
        {
            let mut st = self.st.lock().unwrap();
            st.ended = true;
            st.err = Some(reason.to_string());
        }
        self.cv.notify_all();
        let _ = self.wake_wr.send(&[0]);
        if let Ok(socket) = self.upload_socket() {
            socket.cancel_member_sends(self.id, false);
        }
    }

    pub(crate) fn mark_closed(&self) {
        self.closed.store(true, Ordering::SeqCst);
        self.eof();
        if let Ok(socket) = self.upload_socket() {
            socket.cancel_member_sends(self.id, true);
        }
    }

    fn upload_socket(&self) -> io::Result<Arc<Xhttp2Socket>> {
        self.socket
            .get()
            .and_then(Weak::upgrade)
            .ok_or_else(send::broken)
    }

    fn wait_write<T>(
        &self,
        socket: &Xhttp2Socket,
        condition: send::Condition,
        mut operation: impl FnMut(&mut H2St) -> io::Result<T>,
    ) -> io::Result<T> {
        let mut state = socket.st.lock().unwrap();
        loop {
            if self.closed.load(Ordering::SeqCst) {
                return Err(send::broken());
            }
            match operation(&mut state) {
                Err(error)
                    if error.kind() == io::ErrorKind::WouldBlock
                        && !self.nb.load(Ordering::SeqCst) => {}
                result => return result,
            }
            state
                .send
                .accounts
                .get_mut(&self.id)
                .ok_or_else(send::broken)?
                .blocking
                .push(condition);
            #[cfg(test)]
            if let Some(probe) = self.wait_probe.get() {
                let _ = probe.send(condition);
            }
            state = self.writable.wait(state).unwrap();
            if let Some(account) = state.send.accounts.get_mut(&self.id) {
                if let Some(index) = account
                    .blocking
                    .iter()
                    .position(|value| *value == condition)
                {
                    account.blocking.swap_remove(index);
                }
            }
        }
    }

    fn write_planned(
        &self,
        socket: &Xhttp2Socket,
        data: &[u8],
        plan: WritePlan,
    ) -> io::Result<usize> {
        let result = self.wait_write(socket, send::Condition::Capacity(plan.charge), |state| {
            let room = state.wire_emitted - state.wire_confirmed < send::WIRE_LIMIT;
            let reservation = state
                .send
                .reserve(self.id, plan.charge, plan.parts, room, false)?;
            state.accepted.push_back(AcceptedWrite {
                member: self.id,
                data: data[..plan.bytes].to_vec(),
                plan,
                reservation,
                close: false,
            });
            state.send.notify(room);
            Ok(plan.bytes)
        });
        if result.is_ok() {
            socket.kick();
        }
        result
    }

    #[cfg(test)]
    fn write_data(&self, data: &[u8]) -> io::Result<usize> {
        if data.is_empty() {
            return Ok(0);
        }
        let socket = self.upload_socket()?;
        let plan = socket.write_plan(data.len())?;
        self.write_planned(&socket, data, plan)
    }
}

/// The `Stream` impl — same shape as `Xhttp1Member`.
pub(crate) struct Xh2MemberStream {
    core: Arc<Xh2Member>,
    wake_rd: std::net::UdpSocket,
    owner: Arc<MemberOwner>,
    write_wake: OnceLock<Arc<send::Wake>>,
    write_need: usize,
    flush_target: Cell<Option<u64>>,
}

struct MemberOwner {
    core: Weak<Xh2Member>,
}

impl Drop for MemberOwner {
    fn drop(&mut self) {
        if let Some(core) = self.core.upgrade() {
            core.sess.close_member(core.id);
        }
    }
}

impl Xh2MemberStream {
    fn drain_wake(&self) {
        let mut b = [0u8; 64];
        while self.wake_rd.recv(&mut b).is_ok() {}
    }
}

impl Read for Xh2MemberStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let core = &self.core;
        let mut st = core.st.lock().unwrap();
        loop {
            let n = st.q.len().min(buf.len());
            if n > 0 {
                for (i, b) in st.q.drain(..n).enumerate() {
                    buf[i] = b;
                }
                self.drain_wake();
                return Ok(n);
            }
            // `fail` sets both flags — the kill reason must win over a
            // plain EOF so the member conn logs what the socket logged.
            if let Some(reason) = st.err.clone() {
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if st.ended {
                self.drain_wake();
                return Ok(0);
            }
            if core.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = core.cv.wait(st).unwrap();
        }
    }
}

impl Xh2MemberStream {
    fn new(core: Arc<Xh2Member>, wake_rd: std::net::UdpSocket) -> Self {
        let owner = Arc::new(MemberOwner {
            core: Arc::downgrade(&core),
        });
        Self {
            core,
            wake_rd,
            owner,
            write_wake: OnceLock::new(),
            write_need: 0,
            flush_target: Cell::new(None),
        }
    }

    fn finish_write(&self, close: bool) -> io::Result<()> {
        let socket = self.core.upload_socket()?;
        let target = {
            let mut state = socket.st.lock().unwrap();
            if close {
                if let Some(sequence) = state
                    .send
                    .accounts
                    .get(&self.core.id)
                    .and_then(|a| a.close_sequence)
                {
                    sequence
                } else {
                    let reservation = state.send.reserve(self.core.id, 0, 1, true, true)?;
                    state.accepted.push_back(AcceptedWrite {
                        member: self.core.id,
                        data: Vec::new(),
                        plan: WritePlan {
                            bytes: 0,
                            packet_size: usize::MAX,
                            parts: 1,
                            charge: 0,
                        },
                        reservation,
                        close: true,
                    });
                    let room = state.wire_emitted - state.wire_confirmed < send::WIRE_LIMIT;
                    state.send.notify(room);
                    reservation.sequence
                }
            } else {
                self.flush_target.get().unwrap_or(
                    state
                        .send
                        .accounts
                        .get(&self.core.id)
                        .ok_or_else(send::broken)?
                        .submitted,
                )
            }
        };
        self.flush_target.set(Some(target));
        socket.kick();
        let result = self
            .core
            .wait_write(&socket, send::Condition::Flushed(target), |state| {
                state.send.flush(self.core.id, target)
            });
        if !matches!(&result, Err(error) if error.kind() == io::ErrorKind::WouldBlock) {
            self.flush_target.set(None);
        }
        result
    }
}

impl Write for Xh2MemberStream {
    fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
        if bytes.is_empty() {
            return Ok(0);
        }
        self.flush_target.set(None);
        let socket = self.core.upload_socket()?;
        let plan = socket.write_plan(bytes.len())?;
        self.write_need = plan.charge;
        let result = self.core.write_planned(&socket, bytes, plan);
        if result.is_ok() {
            self.write_need = 0;
        }
        result
    }
    fn flush(&mut self) -> io::Result<()> {
        self.finish_write(false)
    }
}

impl Stream for Xh2MemberStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Self {
            core: Arc::clone(&self.core),
            wake_rd: self.wake_rd.try_clone()?,
            owner: Arc::clone(&self.owner),
            write_wake: OnceLock::new(),
            write_need: 0,
            flush_target: Cell::new(None),
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.finish_write(true)
    }
    fn kill(&self) -> io::Result<()> {
        self.core.sess.close_member(self.core.id);
        Ok(())
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.core.nb.store(on, Ordering::SeqCst);
        Ok(())
    }
    fn shareable_across_threads(&self) -> bool {
        true
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
    }
    fn wants_write(&self) -> bool {
        self.core.upload_socket().ok().is_some_and(|socket| {
            socket
                .st
                .lock()
                .unwrap()
                .send
                .accounts
                .get(&self.core.id)
                .is_some_and(|account| !account.failed && account.completed != account.submitted)
        })
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        if readable || writable || self.wants_write() {
            crate::poller::POLLIN
        } else {
            0
        }
    }
    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        use crate::poller::{socket as descriptor, PollFd, POLLIN};
        if readable {
            out.push(PollFd::new(descriptor(&self.wake_rd), POLLIN));
        }
        let socket = self.core.upload_socket().ok();
        let mut state = socket.as_ref().map(|socket| socket.st.lock().unwrap());
        let account = state
            .as_ref()
            .and_then(|state| state.send.accounts.get(&self.core.id));
        let terminal = self.core.closed.load(Ordering::SeqCst)
            || account.is_none_or(|a| a.failed || a.detached);
        let flush = self.flush_target.get().or_else(|| {
            account
                .filter(|a| a.completed != a.submitted)
                .map(|a| a.submitted)
        });
        let capacity = (writable && self.flush_target.get().is_none()).then(|| {
            self.write_need
                .max(socket.as_ref().map_or(0, |s| s.part_charge(1)))
        });
        if capacity.is_none() && flush.is_none() && !(writable && terminal) {
            if let (Some(wake), Some(state)) = (self.write_wake.get(), state.as_mut()) {
                state.send.unwatch(self.core.id, wake);
            }
            return Ok(());
        }
        if self.write_wake.get().is_none() {
            let (rd, wr) = crate::mux_cool::wake_pair()?;
            let _ = self.write_wake.set(Arc::new(send::Wake { rd, wr }));
        }
        let wake = self.write_wake.get().unwrap();
        if let Some(state) = state.as_mut() {
            let room = state.wire_emitted - state.wire_confirmed < send::WIRE_LIMIT;
            state
                .send
                .watch(self.core.id, wake, send::Interest { capacity, flush }, room);
        } else {
            let _ = wake.wr.send(&[0]);
        }
        out.push(PollFd::new(descriptor(&wake.rd), POLLIN));
        Ok(())
    }
}

impl Drop for Xh2MemberStream {
    fn drop(&mut self) {
        if let (Some(wake), Ok(socket)) = (self.write_wake.get(), self.core.upload_socket()) {
            if let Ok(mut state) = socket.st.lock() {
                state.send.unwatch(self.core.id, wake);
            }
        }
        // The shared owner closes the member only after its last facade drops.
    }
}

// ---------------------------------------------------------------------------
// `Xhttp2Socket` — one transport conn + the nghttp2 engine state.
// ---------------------------------------------------------------------------

/// One `bufferList` node — an ordered outbound DATA job. The binary's
/// provider emits `framehd(9) + payload` straight into the buffer's
/// 9-byte headroom; mine serializes the same bytes into `st.out`.
struct DataJob {
    sid: u32,
    buf: Vec<u8>,
    off: usize,
    end_stream: bool,
    part: u64,
}

struct H2Stream {
    member: u32,
    send_win: i64,
    recv_win: h2::receive::Window,
    opened: bool,
    local_end: bool,
    remote_end: bool,
}

impl H2Stream {
    fn new(member: u32, send_win: i64) -> Self {
        Self {
            member,
            send_win,
            recv_win: h2::receive::Window::new(h2::receive::STREAM_WINDOW),
            opened: false,
            local_end: false,
            remote_end: false,
        }
    }
}

struct PendingHeaders {
    sid: u32,
    block: Vec<u8>,
    end_stream: bool,
    part: u64,
}

#[derive(Clone, Copy)]
struct WritePlan {
    bytes: usize,
    packet_size: usize,
    parts: usize,
    charge: usize,
}

struct AcceptedWrite {
    member: u32,
    data: Vec<u8>,
    plan: WritePlan,
    reservation: send::Reservation,
    close: bool,
}

/// Conservative retained-header allowance. This is a Windows memory policy,
/// not a recovered PacketTunnel constant or a total-process RAM bound.
fn packet_header_budget(cfg: &crate::xhttp::XhttpConfig) -> usize {
    if !cfg.is_packet_up() {
        return 0;
    }
    let fixed = cfg
        .headers
        .iter()
        .fold(0usize, |n, (key, value)| {
            n.saturating_add(key.len()).saturating_add(value.len())
        })
        .saturating_add(cfg.path.len().saturating_mul(2))
        .saturating_add(cfg.query.len().saturating_mul(2))
        .saturating_add(cfg.host.len().saturating_mul(2))
        .saturating_add(cfg.uplink_http_method.len())
        .saturating_add(cfg.session_key.len())
        .saturating_add(cfg.seq_key.len())
        .saturating_add(cfg.x_padding_key.len())
        .saturating_add(cfg.x_padding_header.len());
    2048usize
        .saturating_add(fixed.saturating_mul(4))
        .saturating_add((cfg.x_padding_bytes.upper_bound() as usize).saturating_mul(4))
        .saturating_add((cfg.session_length.upper_bound() as usize).saturating_mul(8))
}

struct H2St {
    /// Serialized egress (preface, SETTINGS, HEADERS, DATA, acks, pings).
    out: Vec<u8>,
    /// `bufferList` — DATA jobs in submission order.
    data_q: VecDeque<DataJob>,
    accepted: VecDeque<AcceptedWrite>,
    send: send::Budget,
    inbound: h2::receive::Decoder,
    defer_sends: bool,
    /// A HEADERS block awaiting CONTINUATIONs.
    pending_hdr: Option<(u32, Vec<u8>, bool)>,
    dec: hpack::Decoder,
    /// One stream context replaces separate member and send-window maps.
    streams: HashMap<u32, H2Stream>,
    pending_opens: VecDeque<PendingHeaders>,
    peer_max_streams: u32,
    open_streams: usize,
    last_opened_sid: u32,
    closed_entries: Vec<(u32, u32)>,
    recv_conn: h2::receive::Window,
    wire_emitted: u64,
    wire_confirmed: u64,
    /// Connection-level send window (`remoteWindowSize`).
    remote_conn_win: i64,
    /// Peer's current INITIAL_WINDOW_SIZE.
    peer_init_win: i64,
    /// Peer's MAX_FRAME_SIZE for our DATA writes.
    peer_max_frame: u64,
    next_sid: u32,
    /// `reuseTimes` — member opens on this socket.
    reuse_times: u64,
    ping_outstanding: bool,
    last_ingress: Instant,
    last_ping_sent: Option<Instant>,
    goaway: bool,
    dead: Option<String>,
}

pub(crate) struct Xhttp2Socket {
    sess: Arc<XhttpSession>,
    /// `socketId` — `++nextSocketId` at bind time.
    id: u16,
    /// `downloadSide` — this conn only carries GET download streams.
    download_side: bool,
    /// `parentSocket` — set on the download-side child.
    parent: Option<Weak<Xhttp2Socket>>,
    /// `downloadSocket` — the paired download-side conn.
    download_sock: Mutex<Option<Arc<Xhttp2Socket>>>,
    /// `map` — member entries, shared with the download-side child.
    entries: Arc<Mutex<HashMap<u32, Entry>>>,
    st: Mutex<H2St>,
    /// Member/writer → pump poke (installed by `start`).
    kick_wr: Mutex<Option<std::net::UdpSocket>>,
    closed: AtomicBool,
    h2ready: AtomicBool,
    packet_overhead: usize,
    handshaked: AtomicBool,
    start_time: Instant,
    // Sampled at `initWithSession:` (streamId == 0 sockets only).
    max_concurrency: u32,
    c_max_reuse_times: u32,
    h_max_request_times: u32,
    h_max_reusable_secs: u32,
}

impl Xhttp2Socket {
    fn new(
        sess: Arc<XhttpSession>,
        id: u16,
        download_side: bool,
        parent: Option<Weak<Xhttp2Socket>>,
    ) -> Self {
        // `socketWithXmuxConfig`-side sampling — each new transport
        // rolls its own concurrency/reuse ceilings.
        let (mc, crt, hrt, hrs) = (
            sess.cfg.xmux.max_concurrency.rand(),
            sess.cfg.xmux.c_max_reuse_times.rand(),
            sess.cfg.xmux.h_max_request_times.rand(),
            sess.cfg.xmux.h_max_reusable_secs.rand(),
        );
        Xhttp2Socket {
            sess: Arc::clone(&sess),
            id,
            download_side,
            parent,
            download_sock: Mutex::new(None),
            entries: Arc::new(Mutex::new(HashMap::new())),
            st: Mutex::new(H2St {
                out: Vec::new(),
                data_q: VecDeque::new(),
                accepted: VecDeque::new(),
                send: send::Budget::default(),
                inbound: h2::receive::Decoder::default(),
                defer_sends: false,
                pending_hdr: None,
                dec: hpack::Decoder::new(),
                streams: HashMap::new(),
                pending_opens: VecDeque::new(),
                peer_max_streams: u32::MAX,
                open_streams: 0,
                last_opened_sid: 0,
                closed_entries: Vec::new(),
                recv_conn: h2::receive::Window::new(h2::receive::CONNECTION_WINDOW),
                wire_emitted: 0,
                wire_confirmed: 0,
                remote_conn_win: 65_535,
                peer_init_win: 65_535,
                peer_max_frame: 16_384,
                next_sid: 1,
                reuse_times: 0,
                ping_outstanding: false,
                last_ingress: Instant::now(),
                last_ping_sent: None,
                goaway: false,
                dead: None,
            }),
            kick_wr: Mutex::new(None),
            closed: AtomicBool::new(false),
            h2ready: AtomicBool::new(false),
            packet_overhead: packet_header_budget(&sess.cfg),
            handshaked: AtomicBool::new(false),
            start_time: Instant::now(),
            max_concurrency: mc,
            c_max_reuse_times: crt,
            h_max_request_times: hrt,
            h_max_reusable_secs: hrs,
        }
    }

    pub(crate) fn kick(&self) {
        if let Some(w) = self.kick_wr.lock().unwrap().as_ref() {
            let _ = w.send(&[0]);
        }
    }

    /// `-[DLWXHTTPSocket isAvailable]` + the h2 health addendum
    /// (`-[DLWXHTTP2Socket isAvailable]` 0x1000bf2a4).
    fn is_available(&self) -> bool {
        if self.closed.load(Ordering::SeqCst) {
            return false;
        }
        let st = self.st.lock().unwrap();
        if st.dead.is_some() || st.goaway || st.next_sid > 0x7fff_ffff {
            return false;
        }
        let count = self.entries.lock().unwrap().len();
        if count >= self.max_concurrency as usize {
            return false;
        }
        if self.c_max_reuse_times != 0 && st.reuse_times >= self.c_max_reuse_times as u64 {
            return false;
        }
        if self.h_max_request_times != 0 && st.reuse_times >= self.h_max_request_times as u64 {
            return false;
        }
        if self.h_max_reusable_secs != 0
            && self.start_time.elapsed().as_secs() >= self.h_max_reusable_secs as u64
        {
            return false;
        }
        // Packet-up reuses only h2-healthy conns (self + download child).
        if self.sess.cfg.is_packet_up() {
            if !self.is_h2_healthy_locked(&st) {
                return false;
            }
            if let Some(dl) = self.download_sock.lock().unwrap().as_ref() {
                if !dl.is_h2_healthy() {
                    return false;
                }
            }
        }
        true
    }

    /// `isH2HealthyForReuse` (0x1000bf220).
    fn is_h2_healthy(&self) -> bool {
        if self.closed.load(Ordering::SeqCst) {
            return false;
        }
        if !self.h2ready.load(Ordering::SeqCst) {
            return true;
        }
        let st = self.st.lock().unwrap();
        self.is_h2_healthy_locked(&st)
    }

    fn is_h2_healthy_locked(&self, st: &H2St) -> bool {
        if !self.h2ready.load(Ordering::SeqCst) {
            return true;
        }
        if st.dead.is_some() || st.ping_outstanding {
            return false;
        }
        st.last_ingress.elapsed() < PING_IDLE
    }

    /// `start` — dial + pump spawn (+ download-side child for split
    /// configs). Blocks up to the 5s connect timeout like the binary's
    /// `connectToAddress:server:withTimeout:`.
    fn start(self: &Arc<Self>) -> io::Result<()> {
        let sess = &self.sess;
        let srv = &sess.srv;
        let (host, port) = if self.download_side {
            sess.download_addr
                .clone()
                .unwrap_or_else(|| (srv.host.clone(), srv.port))
        } else {
            (srv.host.clone(), srv.port)
        };
        let sni = if self.download_side {
            Some(sess.cfg.download_server_name.as_str())
        } else {
            None
        };
        let io = dial(srv, &host, port, sni)?;
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair()?;
        *self.kick_wr.lock().unwrap() = Some(kick_wr);
        let c = self.clone();
        std::thread::Builder::new()
            .name("xhttp2-pump".into())
            .spawn(move || pump(io, kick_rd, c))?;
        if !self.download_side && sess.cfg.has_download_endpoint() && !sess.cfg.is_stream_one() {
            // `setMap:` — the pair shares one entry map.
            let mut dl = Xhttp2Socket::new(sess.clone(), 0, true, Some(Arc::downgrade(self)));
            dl.entries = self.entries.clone();
            let dl = Arc::new(dl);
            *self.download_sock.lock().unwrap() = Some(dl.clone());
            if let Err(e) = dl.start() {
                self.kill();
                return Err(e);
            }
        }
        Ok(())
    }

    /// `wouldWriteBlock` (0x1000bde40) — conn-level remote window.
    fn would_write_block(st: &H2St) -> bool {
        st.remote_conn_win < 1
    }

    /// `writeData:streamId:number:` (0x1000c0f18) — packet bodies each
    /// become a sequenced POST stream; other modes append payload DATA
    /// on `entry.uploadId`. Silent no-op on a dead/unready socket,
    /// matching the `h2session && !closed` guard.
    fn part_charge(&self, bytes: usize) -> usize {
        let cfg = &self.sess.cfg;
        let payload = if cfg.is_packet_up()
            && matches!(cfg.uplink_data_placement.as_str(), "header" | "cookie")
        {
            let encoded = bytes.saturating_mul(4).saturating_add(2) / 3;
            bytes.saturating_mul(2).saturating_add(
                encoded.div_ceil(64).saturating_mul(
                    cfg.uplink_data_key
                        .len()
                        .saturating_mul(3)
                        .saturating_add(96),
                ),
            )
        } else {
            bytes
        };
        payload
            .saturating_add(self.packet_overhead)
            .saturating_add(send::ITEM_OVERHEAD)
    }

    fn write_plan(&self, size: usize) -> io::Result<WritePlan> {
        let packet_size = if self.sess.cfg.is_packet_up() {
            let size = self.sess.cfg.sc_max_each_post_bytes.rand() as usize;
            if size == 0 {
                1_000_000
            } else {
                size
            }
        } else {
            usize::MAX
        };
        let cost = |bytes: usize| {
            let whole = bytes / packet_size;
            let tail = bytes % packet_size;
            self.part_charge(packet_size)
                .saturating_mul(whole)
                .saturating_add(if tail != 0 { self.part_charge(tail) } else { 0 })
        };
        let (mut low, mut high) = (0, size.min(send::CHUNK));
        while low < high {
            let mid = low + (high - low).div_ceil(2);
            if cost(mid) <= send::MEMBER_LIMIT {
                low = mid;
            } else {
                high = mid - 1;
            }
        }
        if low == 0 {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "XHTTP request metadata exceeds send budget",
            ));
        }
        Ok(WritePlan {
            bytes: low,
            packet_size,
            parts: low.div_ceil(packet_size),
            charge: cost(low),
        })
    }

    fn process_accepted(self: &Arc<Self>) {
        loop {
            let next = {
                let mut st = self.st.lock().unwrap();
                let index = st.accepted.iter().position(|write| {
                    st.send
                        .accounts
                        .get(&write.member)
                        .is_none_or(|account| account.ready || account.failed || account.detached)
                });
                index.and_then(|index| st.accepted.remove(index))
            };
            let Some(write) = next else {
                return;
            };
            if write.close {
                self.submit_write_end(write);
            } else if self.sess.cfg.is_packet_up() {
                if write.plan.parts == 1 {
                    self.submit_packet_part(write.member, write.data, write.reservation.first_part);
                } else {
                    for (index, bytes) in write.data.chunks(write.plan.packet_size).enumerate() {
                        self.submit_packet_part(
                            write.member,
                            bytes.to_vec(),
                            write.reservation.first_part + index as u64,
                        );
                    }
                }
            } else {
                self.submit_payload_part(
                    write.member,
                    write.data,
                    false,
                    write.reservation.first_part,
                );
            }
        }
    }

    /// `submitDownloadRequestForEntry:` (0x1000bf700) — GET END_STREAM
    /// with `:authority = downloadAuthority`, on the download-side conn
    /// when split. Returns false on a dead socket.
    fn submit_download_request(&self, id: u32) -> bool {
        if self.closed.load(Ordering::SeqCst) {
            return false;
        }
        let uuid = {
            let entries = self.entries.lock().unwrap();
            entries.get(&id).map(|e| e.uuid.clone())
        };
        let Some(uuid) = uuid else { return false };
        let cfg = &self.sess.cfg;
        let req = request_with(cfg, "GET", Some(&uuid), None, None, false);
        let fields = pseudo_fields("GET", &cfg.download_authority(), &req);
        let mut st = self.st.lock().unwrap();
        let Some(sid) = submit_headers(&mut st, id, &fields, true) else {
            let detail = st
                .dead
                .clone()
                .unwrap_or_else(|| "session is closing".into());
            drop(st);
            self.kill_reason(&format!(
                "xhttp h2 session <{}> submit headers error: {detail}",
                self.sess.srv.uuid
            ));
            return false;
        };
        if let Some(e) = self.entries.lock().unwrap().get_mut(&id) {
            e.download_id = sid as i32;
        }
        drop(st);
        self.kick();
        true
    }

    /// `submitPacket:withStreamId:` (0x1000c04b4) — one sequenced POST
    /// per body: HEADERS (`content-length` set) + raw-payload DATA with
    /// END_STREAM; empty bodies END_STREAM on the HEADERS.
    #[cfg(test)]
    fn submit_packet(&self, id: u32, body: Vec<u8>) {
        self.submit_packet_part(id, body, 0);
    }

    fn submit_packet_part(&self, id: u32, body: Vec<u8>, part: u64) {
        let cfg = &self.sess.cfg;
        let mut st = self.st.lock().unwrap();
        if st.dead.is_some() || !st.send.pending(part) {
            return;
        }
        let (uuid, seq) = {
            let mut entries = self.entries.lock().unwrap();
            let Some(e) = entries.get_mut(&id) else {
                drop(entries);
                let (emitted, confirmed) = (st.wire_emitted, st.wire_confirmed);
                st.send.cancel_part(part, emitted, confirmed);
                st.send.notify(emitted - confirmed < send::WIRE_LIMIT);
                return;
            };
            let seq = crate::xhttp::take_packet_sequence(&mut e.seq);
            (e.uuid.clone(), seq)
        };
        let req = request_with(
            cfg,
            &cfg.uplink_http_method,
            Some(&uuid),
            Some(&seq.to_string()),
            Some(body),
            false,
        );
        let body_len = req.body.as_ref().map(|b| b.len()).unwrap_or(0);
        let mut fields = pseudo_fields(&cfg.uplink_http_method, &cfg.authority(), &req);
        // `content-length` sits between :path and the request headers.
        fields.insert(4, ("content-length".to_string(), body_len.to_string()));
        let Some(sid) = submit_headers_part(&mut st, id, &fields, body_len == 0, part) else {
            let detail = st
                .dead
                .clone()
                .unwrap_or_else(|| "session is closing".into());
            drop(st);
            self.kill_reason(&format!(
                "xhttp h2 session <{}> submit headers error: {detail}",
                self.sess.srv.uuid
            ));
            return;
        };
        {
            let mut entries = self.entries.lock().unwrap();
            if let Some(e) = entries.get_mut(&id) {
                e.upload_id = sid as i32;
                e.upload_count += 1;
            }
        }
        if let Some(b) = req.body {
            if !b.is_empty() {
                // `submitPayload:` → `nghttp2_submit_data(flags=END_STREAM)`.
                st.data_q.push_back(DataJob {
                    sid,
                    buf: b,
                    off: 0,
                    end_stream: true,
                    part,
                });
            }
        }
        drop(st);
        self.kick();
    }

    /// `submitPayload:withStreamId:flags:` (0x1000c0c04) — raw payload
    /// DATA on `entry.uploadId` (`flags=isPacketUp` for the 2-arg form).
    fn submit_payload_part(&self, id: u32, data: Vec<u8>, end_stream: bool, part: u64) {
        let mut st = self.st.lock().unwrap();
        if st.dead.is_some() || !st.send.pending(part) {
            return;
        }
        let sid = {
            let entries = self.entries.lock().unwrap();
            entries.get(&id).and_then(|e| {
                if e.upload_id >= 0 {
                    Some(e.upload_id as u32)
                } else {
                    None
                }
            })
        };
        let Some(sid) = sid else {
            let (emitted, confirmed) = (st.wire_emitted, st.wire_confirmed);
            st.send.cancel_part(part, emitted, confirmed);
            st.send.notify(emitted - confirmed < send::WIRE_LIMIT);
            return;
        };
        st.data_q.push_back(DataJob {
            sid,
            buf: data,
            off: 0,
            end_stream,
            part,
        });
        drop(st);
        self.kick();
    }

    fn submit_write_end(self: &Arc<Self>, write: AcceptedWrite) {
        let packet_up = self.sess.cfg.is_packet_up();
        let member_eof = {
            let mut entries = self.entries.lock().unwrap();
            let Some(entry) = entries.get_mut(&write.member) else {
                drop(entries);
                let mut state = self.st.lock().unwrap();
                let (emitted, confirmed) = (state.wire_emitted, state.wire_confirmed);
                state
                    .send
                    .cancel_part(write.reservation.first_part, emitted, confirmed);
                state.send.notify(emitted - confirmed < send::WIRE_LIMIT);
                return;
            };
            entry.half_closed = true;
            if packet_up && entry.upload_count == 0 {
                entry.upload_closed = true;
            }
            if entry.is_closed() {
                let member = Arc::clone(&entry.member);
                entries.remove(&write.member);
                Some(member)
            } else {
                None
            }
        };
        if let Some(member) = member_eof {
            member.eof();
        }
        if packet_up {
            // Packet-up has no upload FIN across its independent POSTs.
            // Its local close barrier still waits for every earlier ticket.
            let mut state = self.st.lock().unwrap();
            let (emitted, confirmed) = (state.wire_emitted, state.wire_confirmed);
            state
                .send
                .mark_wire(write.reservation.first_part, emitted, true);
            state.send.confirm(confirmed);
            state.send.notify(emitted - confirmed < send::WIRE_LIMIT);
        } else {
            self.submit_payload_part(write.member, Vec::new(), true, write.reservation.first_part);
        }
    }

    fn cancel_member_sends(self: &Arc<Self>, member: u32, detach: bool) {
        if let Some(entry) = self.entries.lock().unwrap().get_mut(&member) {
            entry.upload_closing = true;
        }
        let closed = {
            let mut state = self.st.lock().unwrap();
            let (emitted, confirmed) = (state.wire_emitted, state.wire_confirmed);
            state.send.fail(member, detach, emitted, confirmed);
            state.accepted.retain(|write| write.member != member);
            let streams = state
                .streams
                .iter()
                .filter(|(_, stream)| stream.member == member)
                .map(|(&id, stream)| (id, stream.opened))
                .collect::<Vec<_>>();
            for (sid, opened) in streams {
                if opened {
                    emit(&mut state, h2::RST_STREAM, 0, sid, &0u32.to_be_bytes());
                }
                retire_stream(&mut state, sid);
            }
            let room = state.wire_emitted - state.wire_confirmed < send::WIRE_LIMIT;
            state.send.notify(room);
            std::mem::take(&mut state.closed_entries)
        };
        for (sid, member) in closed {
            self.on_entry_close(sid, member);
        }
        self.kick();
    }

    /// `closeWithStreamId:` (0x1000c1078).
    pub(crate) fn close_stream(self: &Arc<Self>, id: u32) {
        if self.closed.load(Ordering::SeqCst) || !self.h2ready.load(Ordering::SeqCst) {
            return;
        }
        let packet_up = self.sess.cfg.is_packet_up();
        let mut end_job: Option<u32> = None;
        let mut rst_sid: Option<u32> = None;
        let mut member_eof: Option<Arc<Xh2Member>> = None;
        {
            let mut entries = self.entries.lock().unwrap();
            let Some(e) = entries.get_mut(&id) else {
                return;
            };
            if !e.upload_closed {
                if packet_up {
                    e.upload_closing = true;
                    if e.upload_count == 0 {
                        e.upload_closed = true;
                    }
                } else if e.upload_id >= 0 && !e.upload_closing {
                    e.upload_closing = true;
                    end_job = Some(e.upload_id as u32);
                }
            }
            if e.upload_closed
                && !e.download_closed
                && e.download_id >= 0
                && e.download_id != e.upload_id
            {
                rst_sid = Some(e.download_id as u32);
            }
            if e.is_closed() {
                member_eof = Some(e.member.clone());
                entries.remove(&id);
            }
        }
        if let Some(sid) = end_job {
            self.st.lock().unwrap().data_q.push_back(DataJob {
                part: 0,
                sid,
                buf: Vec::new(),
                off: 0,
                end_stream: true,
            });
        }
        if let Some(sid) = rst_sid {
            self.reset_download_stream(sid);
        }
        if let Some(m) = member_eof {
            m.eof();
        }
        self.kick();
    }

    /// `resetDownloadStreamForEntry:` (0x1000bfbac) — RST with error 0
    /// on the download-side conn (`downloadSocket ?? self`).
    fn reset_download_stream(self: &Arc<Self>, download_sid: u32) {
        let dl = self
            .download_sock
            .lock()
            .unwrap()
            .clone()
            .unwrap_or_else(|| self.clone());
        let closed = {
            let mut st = dl.st.lock().unwrap();
            if st
                .streams
                .get(&download_sid)
                .is_some_and(|stream| stream.opened)
            {
                emit(
                    &mut st,
                    h2::RST_STREAM,
                    0,
                    download_sid,
                    &0u32.to_be_bytes(),
                );
            }
            retire_stream(&mut st, download_sid);
            drain_data(&mut st);
            std::mem::take(&mut st.closed_entries)
        };
        for (sid, member) in closed {
            dl.on_entry_close(sid, member);
        }
        dl.kick();
    }

    /// `on_stream_close` bookkeeping — `entry.closeStreamId:` then the
    /// download reset + removal rules (0x1000bd95c).
    fn on_stream_close(self: &Arc<Self>, h2sid: u32) {
        let closed = {
            let mut st = self.st.lock().unwrap();
            retire_stream(&mut st, h2sid);
            drain_data(&mut st);
            std::mem::take(&mut st.closed_entries)
        };
        for (sid, member) in closed {
            self.on_entry_close(sid, member);
        }
    }

    fn on_remote_end(self: &Arc<Self>, sid: u32) {
        let (member, full_close) = {
            let mut st = self.st.lock().unwrap();
            let Some(stream) = st.streams.get_mut(&sid) else {
                return;
            };
            stream.remote_end = true;
            (stream.member, stream.local_end)
        };
        if full_close {
            self.on_stream_close(sid);
        } else if self.download_side || self.download_sock.lock().unwrap().is_none() {
            let reader = self.entries.lock().unwrap().get(&member).and_then(|entry| {
                (entry.download_id == sid as i32).then(|| Arc::clone(&entry.member))
            });
            if let Some(reader) = reader {
                reader.eof();
            }
        }
    }

    fn on_entry_close(self: &Arc<Self>, h2sid: u32, mid: u32) {
        let split_upload = !self.download_side && self.download_sock.lock().unwrap().is_some();
        let mut rst_sid: Option<u32> = None;
        let mut member_eof: Option<Arc<Xh2Member>> = None;
        {
            let mut entries = self.entries.lock().unwrap();
            let Some(e) = entries.get_mut(&mid) else {
                return;
            };
            let download_ended = !split_upload && e.download_id == h2sid as i32;
            if self.download_side {
                if download_ended {
                    e.download_closed = true;
                }
            } else if split_upload {
                // Stream ids belong to a connection. Upload id 1 must not
                // close download id 1 on the other socket of a split pair.
                if e.upload_count > 0 {
                    e.upload_count -= 1;
                    if e.upload_count == 0 && (e.upload_closing || e.half_closed) {
                        e.upload_closed = true;
                    }
                } else if e.upload_id == h2sid as i32 || e.upload_id == -1 {
                    e.upload_closed = true;
                }
            } else {
                e.close_stream_id(h2sid);
            }
            // Preserve the native full-close predicate for entry lifetime,
            // while mapping remote download END to the Rust read half now.
            if download_ended {
                member_eof = Some(Arc::clone(&e.member));
            }
            if e.upload_closing
                && e.upload_closed
                && !e.download_closed
                && e.download_id >= 0
                && e.download_id != e.upload_id
            {
                rst_sid = Some(e.download_id as u32);
            }
            if e.is_closed() {
                member_eof = Some(e.member.clone());
                entries.remove(&mid);
            }
        }
        if let Some(sid) = rst_sid {
            self.reset_download_stream(sid);
        }
        if let Some(m) = member_eof {
            m.eof();
        }
    }

    /// Transport death → `muxSessionDidDisconnect:` — the whole session
    /// goes down with the socket (0x1000bf080).
    fn tcp_disconnect(&self, err: Option<String>) {
        if self.closed.swap(true, Ordering::SeqCst) {
            return;
        }
        let reason = err.unwrap_or_else(|| "xhttp h2 session disconnect".to_string());
        self.sess.kill(&reason);
        self.sess.remove_socket(self);
    }

    /// `closeWithReason:` — socket-level kill + session disconnect.
    fn kill_reason(&self, reason: &str) {
        self.tcp_disconnect(Some(reason.to_string()));
    }

    /// Session teardown — socket closed by the pool (`closeWithReason:`).
    pub(crate) fn kill(&self) {
        self.closed.store(true, Ordering::SeqCst);
        {
            let mut state = self.st.lock().unwrap();
            state.dead = Some("xhttp h2 session closed".into());
            state.send.kill();
            state.accepted.clear();
            state.pending_opens.clear();
            state.data_q.clear();
            state.out.clear();
        }
        self.kick();
    }

    fn handshaked(&self) -> bool {
        self.handshaked.load(Ordering::SeqCst)
    }
}

// ---------------------------------------------------------------------------
// Outbound frame plumbing
// ---------------------------------------------------------------------------

fn emit(st: &mut H2St, typ: u8, flags: u8, sid: u32, payload: &[u8]) {
    h2::frame_into(&mut st.out, typ, flags, sid, payload);
    st.wire_emitted += (9 + payload.len()) as u64;
}

/// Pseudo-header order + request headers for an h2 request — the
/// nv-array layout `openStreamWithStreamId:`/`submitPacket:` build:
/// `:method`, `:scheme https`, `:authority`, `:path`, then headers.
fn pseudo_fields(method: &str, authority: &str, req: &XhttpRequest) -> Vec<(String, String)> {
    let mut fields = Vec::with_capacity(req.headers.len() + 4);
    fields.push((":method".into(), method.to_string()));
    fields.push((":scheme".into(), "https".into()));
    fields.push((":authority".into(), authority.to_string()));
    fields.push((":path".into(), req.path.clone()));
    for (n, v) in &req.headers {
        fields.push((
            String::from_utf8_lossy(n).into_owned(),
            String::from_utf8_lossy(v).into_owned(),
        ));
    }
    fields
}

/// `nghttp2_submit_headers` — allocate a client stream id, HPACK-encode,
/// fragment at the peer's MAX_FRAME_SIZE into HEADERS+CONTINUATION, and
/// register `stream_user_data`. `None` = the session is teardown-bound
/// (GOAWAY) — the binary surfaces `submit headers error`.
fn submit_headers(
    st: &mut H2St,
    member: u32,
    fields: &[(String, String)],
    end_stream: bool,
) -> Option<u32> {
    submit_headers_part(st, member, fields, end_stream, 0)
}

fn submit_headers_part(
    st: &mut H2St,
    member: u32,
    fields: &[(String, String)],
    end_stream: bool,
    part: u64,
) -> Option<u32> {
    if st.goaway || st.dead.is_some() || st.next_sid > 0x7fff_ffff {
        return None;
    }
    let sid = st.next_sid;
    st.next_sid += 2;
    let refs: Vec<(&str, &str)> = fields
        .iter()
        .map(|(name, value)| (name.as_str(), value.as_str()))
        .collect();
    let block = hpack::encode(&refs);
    st.streams
        .insert(sid, H2Stream::new(member, st.peer_init_win));
    st.pending_opens.push_back(PendingHeaders {
        sid,
        block,
        end_stream,
        part,
    });
    open_waiting_streams(st);
    Some(sid)
}

/// nghttp2 queues requests until SETTINGS_MAX_CONCURRENT_STREAMS permits
/// another OPEN stream. Reserved local ids have not appeared on the wire.
fn open_waiting_streams(st: &mut H2St) {
    if st.defer_sends || st.goaway || st.dead.is_some() {
        return;
    }
    while st.open_streams < st.peer_max_streams as usize {
        if st.wire_emitted - st.wire_confirmed >= send::WIRE_LIMIT {
            break;
        }
        let Some(pending) = st.pending_opens.pop_front() else {
            break;
        };
        let Some(stream) = st.streams.get_mut(&pending.sid) else {
            continue;
        };
        stream.opened = true;
        stream.local_end = pending.end_stream;
        st.open_streams += 1;
        st.last_opened_sid = pending.sid;
        let end = if pending.end_stream {
            h2::FLAG_END_STREAM
        } else {
            0
        };
        if pending.block.is_empty() {
            emit(
                st,
                h2::HEADERS,
                h2::FLAG_END_HEADERS | end,
                pending.sid,
                &[],
            );
            st.send
                .mark_wire(pending.part, st.wire_emitted, pending.end_stream);
            continue;
        }
        let max_frame = st.peer_max_frame as usize;
        let mut offset = 0;
        while offset < pending.block.len() {
            let n = max_frame.min(pending.block.len() - offset);
            let first = offset == 0;
            let last = offset + n == pending.block.len();
            emit(
                st,
                if first { h2::HEADERS } else { h2::CONTINUATION },
                (if first { end } else { 0 }) | if last { h2::FLAG_END_HEADERS } else { 0 },
                pending.sid,
                &pending.block[offset..offset + n],
            );
            offset += n;
        }
        st.send
            .mark_wire(pending.part, st.wire_emitted, pending.end_stream);
    }
}

fn retire_stream(st: &mut H2St, sid: u32) {
    let Some(stream) = st.streams.remove(&sid) else {
        return;
    };
    if stream.opened {
        st.open_streams = st
            .open_streams
            .checked_sub(1)
            .expect("H2 open stream count");
    }
    let (emitted, confirmed) = (st.wire_emitted, st.wire_confirmed);
    st.pending_opens.retain(|pending| {
        if pending.sid == sid {
            st.send.cancel_part(pending.part, emitted, confirmed);
            false
        } else {
            true
        }
    });
    st.data_q.retain(|job| {
        if job.sid == sid {
            st.send.cancel_part(job.part, emitted, confirmed);
            false
        } else {
            true
        }
    });
    st.send.notify(emitted - confirmed < send::WIRE_LIMIT);
    st.closed_entries.push((sid, stream.member));
}

fn local_stream_end(st: &mut H2St, sid: u32) {
    let closed = if let Some(stream) = st.streams.get_mut(&sid) {
        stream.local_end = true;
        stream.remote_end
    } else {
        false
    };
    if closed {
        retire_stream(st, sid);
        open_waiting_streams(st);
    }
}

/// Select the earliest ready provider. A pending request or blocked member
/// must not prevent an already-open sibling from finishing and freeing a
/// request slot. Selecting in submission order preserves each stream's FIFO.
fn drain_data(st: &mut H2St) {
    if st.defer_sends {
        return;
    }
    open_waiting_streams(st);
    loop {
        if st.wire_emitted - st.wire_confirmed >= send::WIRE_LIMIT {
            break;
        }
        while st
            .data_q
            .front()
            .is_some_and(|job| !st.streams.contains_key(&job.sid))
        {
            let orphan = st.data_q.pop_front().unwrap();
            st.send
                .cancel_part(orphan.part, st.wire_emitted, st.wire_confirmed);
        }
        let Some(index) = st.data_q.iter().position(|job| {
            st.streams.get(&job.sid).is_some_and(|stream| {
                stream.opened
                    && !stream.local_end
                    && (job.off == job.buf.len() || (st.remote_conn_win > 0 && stream.send_win > 0))
            })
        }) else {
            break;
        };
        let job = &st.data_q[index];
        let (sid, offset, len, end_stream, part) =
            (job.sid, job.off, job.buf.len(), job.end_stream, job.part);
        if offset == len {
            st.data_q.remove(index);
            emit(
                st,
                h2::DATA,
                if end_stream { h2::FLAG_END_STREAM } else { 0 },
                sid,
                &[],
            );
            st.send.mark_wire(part, st.wire_emitted, true);
            if end_stream {
                local_stream_end(st, sid);
            }
            continue;
        }
        let budget = st
            .remote_conn_win
            .min(st.streams[&sid].send_win)
            .min(st.peer_max_frame as i64);
        let n = (budget as usize).min(len - offset);
        let last = offset + n == len;
        let flags = if last && end_stream {
            h2::FLAG_END_STREAM
        } else {
            0
        };
        {
            let job = &st.data_q[index];
            h2::frame_into(
                &mut st.out,
                h2::DATA,
                flags,
                sid,
                &job.buf[offset..offset + n],
            );
            st.wire_emitted += (9 + n) as u64;
        }
        st.send.mark_wire(part, st.wire_emitted, last);
        st.remote_conn_win -= n as i64;
        st.streams.get_mut(&sid).unwrap().send_win -= n as i64;
        st.data_q[index].off += n;
        if last {
            st.data_q.remove(index);
            if end_stream {
                local_stream_end(st, sid);
            }
        } else {
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// Inbound frame dispatch — `nghttp2_session_mem_recv2`'s callbacks.
// ---------------------------------------------------------------------------

fn queue_receive_update(
    out: &mut Vec<u8>,
    emitted: &mut u64,
    window: &mut h2::receive::Window,
    sid: u32,
) {
    if let Some(n) = window.queue_update(*emitted + 13) {
        h2::frame_into(out, h2::WINDOW_UPDATE, 0, sid, &n.to_be_bytes());
        *emitted += 13;
    }
}

fn confirm_receive_credit(st: &mut H2St, wire_end: u64) {
    if st.wire_confirmed == wire_end {
        return;
    }
    st.wire_confirmed = wire_end;
    st.send.confirm(wire_end);
    st.recv_conn.confirm(wire_end);
    queue_receive_update(&mut st.out, &mut st.wire_emitted, &mut st.recv_conn, 0);
    for (&sid, stream) in &mut st.streams {
        stream.recv_win.confirm(wire_end);
        queue_receive_update(&mut st.out, &mut st.wire_emitted, &mut stream.recv_win, sid);
    }
    st.send
        .notify(st.wire_emitted - st.wire_confirmed < send::WIRE_LIMIT);
}

fn receive_data(
    sock: &Arc<Xhttp2Socket>,
    sid: u32,
    payload: &[u8],
    flow_bytes: usize,
    end_stream: bool,
    frame_end: bool,
) -> io::Result<()> {
    let mid = {
        let mut st = sock.st.lock().unwrap();
        if sid == 0 || sid & 1 == 0 || sid > st.last_opened_sid {
            return Err(h2::receive::fail(1, "XHTTP2 DATA on an idle stream"));
        }
        if st.streams.get(&sid).is_some_and(|stream| stream.remote_end) {
            return Err(h2::receive::fail(5, "XHTTP2 DATA after remote END_STREAM"));
        }
        st.recv_conn.receive(flow_bytes, true)?;
        let H2St {
            streams,
            out,
            wire_emitted,
            recv_conn,
            ..
        } = &mut *st;
        let mid = if let Some(stream) = streams.get_mut(&sid) {
            stream.recv_win.receive(flow_bytes, !end_stream)?;
            Some(stream.member)
        } else {
            None
        };
        queue_receive_update(out, wire_emitted, recv_conn, 0);
        if let Some(stream) = streams.get_mut(&sid) {
            queue_receive_update(out, wire_emitted, &mut stream.recv_win, sid);
        }
        mid
    };
    if sock.download_side || sock.download_sock.lock().unwrap().is_none() {
        let deliver_to = mid.and_then(|mid| {
            sock.entries.lock().unwrap().get(&mid).and_then(|entry| {
                (entry.download_id == sid as i32).then(|| Arc::clone(&entry.member))
            })
        });
        if let Some(member) = deliver_to {
            member.deliver(payload);
        }
    }
    if end_stream && frame_end {
        sock.on_remote_end(sid);
    }
    Ok(())
}

/// Returns a typed connection error on fatal input.
fn handle_frame(
    sock: &Arc<Xhttp2Socket>,
    typ: u8,
    flags: u8,
    sid: u32,
    payload: &[u8],
) -> io::Result<()> {
    h2::receive::validate_header(typ, flags, sid, payload.len())?;
    let flow_bytes = payload.len();
    let mut payload = h2::receive::unpad(typ, flags, payload)?;
    if sock.st.lock().unwrap().pending_hdr.is_some() && typ != h2::CONTINUATION {
        return Err(h2::receive::fail(1, "XHTTP2 interrupted header block"));
    }
    match typ {
        h2::SETTINGS => {
            let mut st = sock.st.lock().unwrap();
            if flags & h2::FLAG_ACK == 0 {
                for kv in payload.chunks_exact(6) {
                    let id = u16::from_be_bytes([kv[0], kv[1]]);
                    let val = u32::from_be_bytes([kv[2], kv[3], kv[4], kv[5]]) as i64;
                    match id {
                        3 => st.peer_max_streams = val as u32,
                        4 => {
                            let delta = val - st.peer_init_win;
                            if val > i32::MAX as i64
                                || st
                                    .streams
                                    .values()
                                    .any(|s| s.send_win + delta > i32::MAX as i64)
                            {
                                return Err(h2::receive::fail(
                                    3,
                                    "XHTTP2 SETTINGS window overflow",
                                ));
                            }
                            st.peer_init_win = val;
                            for stream in st.streams.values_mut() {
                                stream.send_win += delta;
                            }
                        }
                        5 => {
                            if !(16_384..=0x00ff_ffff).contains(&val) {
                                return Err(h2::receive::fail(
                                    1,
                                    "XHTTP2 invalid maximum frame size",
                                ));
                            }
                            st.peer_max_frame = val as u64;
                        }
                        _ => {}
                    }
                }
                emit(&mut st, h2::SETTINGS, h2::FLAG_ACK, 0, &[]);
                drain_data(&mut st);
            }
        }
        h2::PING => {
            if flags & h2::FLAG_ACK == 0 {
                let mut st = sock.st.lock().unwrap();
                emit(&mut st, h2::PING, h2::FLAG_ACK, 0, payload);
            }
        }
        h2::WINDOW_UPDATE => {
            let mut st = sock.st.lock().unwrap();
            if sid == 0 {
                h2::receive::add_send_credit(&mut st.remote_conn_win, payload)?;
            } else if sid & 1 == 0 || sid > st.last_opened_sid {
                return Err(h2::receive::fail(
                    1,
                    "XHTTP2 WINDOW_UPDATE on an idle stream",
                ));
            } else if let Some(stream) = st.streams.get_mut(&sid) {
                h2::receive::add_send_credit(&mut stream.send_win, payload)?;
            }
            drain_data(&mut st);
        }
        h2::HEADERS | h2::CONTINUATION => {
            let mut st = sock.st.lock().unwrap();
            if sid & 1 == 0 || sid > st.last_opened_sid {
                return Err(h2::receive::fail(1, "XHTTP2 HEADERS on an idle stream"));
            }
            // Header blocks cannot interleave (RFC 7540 §6.2): a stray
            // CONTINUATION or a HEADERS mid-block is PROTOCOL_ERROR —
            // nghttp2 surfaces it through `error_callback2` → kill.
            let mut block = match (typ, st.pending_hdr.take()) {
                (h2::HEADERS, None) => (sid, Vec::new(), false),
                (h2::CONTINUATION, Some(p)) if p.0 == sid => p,
                // `error_callback2` — NGHTTP2_ERR_PROTO (-505) class:
                // header blocks may not interleave (RFC 7540 §6.2).
                _ => return Err(h2::receive::fail(1, "XHTTP2 interleaved header block")),
            };
            if typ == h2::HEADERS && flags & h2::FLAG_PRIORITY != 0 {
                if payload.len() < 5 {
                    return Err(h2::receive::fail(6, "short XHTTP2 HEADERS priority"));
                }
                if u32::from_be_bytes(payload[..4].try_into().unwrap()) & 0x7fff_ffff == sid {
                    return Err(h2::receive::fail(
                        1,
                        "self-dependent XHTTP2 HEADERS priority",
                    ));
                }
                payload = &payload[5..];
            }
            block.1.extend_from_slice(payload);
            if typ == h2::HEADERS && flags & h2::FLAG_END_STREAM != 0 {
                block.2 = true;
            }
            if flags & h2::FLAG_END_HEADERS != 0 {
                // `error_callback2` — NGHTTP2_ERR_HEADER_COMP (-523).
                let fields = st
                    .dec
                    .decode(&block.1)
                    .map_err(|_| h2::receive::fail(9, "invalid XHTTP2 HPACK block"))?;
                // `on_header_callback` — only `:status` matters and it
                // must be exactly "200"; anything else disconnects the
                // member.
                let ok = fields.iter().any(|(k, v)| k == ":status" && v == "200");
                drop(st);
                if !ok {
                    member_for_sid(sock, sid).map(|m| m.eof());
                }
                if block.2 {
                    sock.on_remote_end(sid);
                }
            } else {
                st.pending_hdr = Some(block);
            }
        }
        h2::DATA => {
            receive_data(
                sock,
                sid,
                payload,
                flow_bytes,
                flags & h2::FLAG_END_STREAM != 0,
                true,
            )?;
        }
        h2::RST_STREAM => {
            if sid & 1 == 0 || sid > sock.st.lock().unwrap().last_opened_sid {
                return Err(h2::receive::fail(1, "XHTTP2 RST_STREAM on an idle stream"));
            }
            let code = u32::from_be_bytes(payload.try_into().unwrap());
            if code != 0 {
                if let Some(member) = member_for_sid(sock, sid) {
                    member.fail(&format!("xhttp h2 stream reset: {code}"));
                }
            }
            sock.on_stream_close(sid);
        }
        h2::GOAWAY => {
            let last = u32::from_be_bytes(payload[..4].try_into().unwrap()) & 0x7fff_ffff;
            let rejected = {
                let mut st = sock.st.lock().unwrap();
                st.goaway = true;
                st.streams
                    .iter()
                    .filter(|(sid, stream)| !stream.opened || **sid > last)
                    .map(|(&sid, _)| sid)
                    .collect::<Vec<_>>()
            };
            for sid in rejected {
                if let Some(member) = member_for_sid(sock, sid) {
                    member.fail("xhttp h2 request was not accepted before GOAWAY");
                }
                sock.on_stream_close(sid);
            }
        }
        _ => {}
    }
    Ok(())
}

/// `nghttp2_session_get_stream_user_data` → member object.
fn member_for_sid(sock: &Arc<Xhttp2Socket>, sid: u32) -> Option<Arc<Xh2Member>> {
    let mid = sock.st.lock().unwrap().streams.get(&sid)?.member;
    let entries = sock.entries.lock().unwrap();
    entries.get(&mid).map(|e| e.member.clone())
}

// ---------------------------------------------------------------------------
// Pump — ChainSocket delegate + dispatch timers, one thread per conn.
// ---------------------------------------------------------------------------

#[derive(Default)]
struct SocketWriter {
    inflight: Vec<u8>,
    offset: usize,
    accepted: u64,
    flush_pending: bool,
}

impl SocketWriter {
    fn pending(&self) -> bool {
        self.offset < self.inflight.len()
    }

    fn drive(&mut self, io: &mut dyn Stream, sock: &Xhttp2Socket) -> io::Result<bool> {
        if !self.pending() {
            self.inflight.clear();
            self.offset = 0;
            std::mem::swap(&mut self.inflight, &mut sock.st.lock().unwrap().out);
        }
        let mut progress = false;
        while self.pending() {
            match io.write(&self.inflight[self.offset..]) {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => {
                    self.offset += n;
                    self.accepted += n as u64;
                    self.flush_pending = true;
                    progress = true;
                }
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                    ) =>
                {
                    break
                }
                Err(e) => return Err(e),
            }
        }
        if self.flush_pending || io.wants_write() {
            match io.flush() {
                Ok(()) if !io.wants_write() => {
                    self.flush_pending = false;
                    let mut st = sock.st.lock().unwrap();
                    if st.wire_confirmed != self.accepted {
                        confirm_receive_credit(&mut st, self.accepted);
                        progress = true;
                    }
                }
                Ok(()) => {}
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                    ) => {}
                Err(e) => return Err(e),
            }
        }
        Ok(progress)
    }
}

fn pump(mut io: Box<dyn Stream>, kick_rd: std::net::UdpSocket, sock: Arc<Xhttp2Socket>) {
    if let Err(error) = io.set_nonblocking(true) {
        sock.tcp_disconnect(Some(error.to_string()));
        return;
    }
    // Native didHandshake uses the same defaults as DLWHTTP2Session.
    {
        let mut st = sock.st.lock().unwrap();
        let before = st.out.len();
        st.out.extend_from_slice(h2::PREFACE);
        let mut iv = Vec::with_capacity(OUR_SETTINGS.len() * 6);
        for (id, val) in OUR_SETTINGS {
            iv.extend_from_slice(&(id as u16).to_be_bytes());
            iv.extend_from_slice(&val.to_be_bytes());
        }
        h2::frame_into(&mut st.out, h2::SETTINGS, 0, 0, &iv);
        h2::frame_into(
            &mut st.out,
            h2::WINDOW_UPDATE,
            0,
            0,
            &CONN_WINDOW_BUMP.to_be_bytes(),
        );
        st.wire_emitted += (st.out.len() - before) as u64;
    }
    sock.h2ready.store(true, Ordering::SeqCst);
    maybe_handshake_queue(&sock);
    let mut writer = SocketWriter::default();
    let mut tmp = [0u8; 16 * 1024];
    let mut fds = Vec::with_capacity(3);
    loop {
        if sock.closed.load(Ordering::SeqCst) || sock.sess.expire_idle() {
            return;
        }
        sock.process_accepted();
        let closed = {
            let mut st = sock.st.lock().unwrap();
            drain_data(&mut st);
            std::mem::take(&mut st.closed_entries)
        };
        for (sid, member) in closed {
            sock.on_entry_close(sid, member);
        }
        let wrote = match writer.drive(&mut *io, &sock) {
            Ok(progress) => progress,
            Err(error) => {
                sock.tcp_disconnect(Some(error.to_string()));
                return;
            }
        };
        // One bounded input batch per pass; a blocked writer must still
        // process credit, and a readable peer must not starve its own updates.
        let reads_enabled = {
            let state = sock.st.lock().unwrap();
            state.wire_emitted - state.wire_confirmed < send::WIRE_LIMIT
        };
        if reads_enabled {
            match io.read(&mut tmp) {
                Ok(0) => {
                    let partial = sock.st.lock().unwrap().inbound.is_partial();
                    sock.tcp_disconnect(
                        partial.then(|| "xhttp h2: truncated inbound frame".into()),
                    );
                    return;
                }
                Ok(n) => {
                    if let Err(error) = parse_frames(&sock, &tmp[..n]) {
                        let code = h2::receive::error_code(&error);
                        sock.kill_reason(&error.to_string());
                        let _ = h2::receive::send_goaway(
                            &mut *io,
                            &writer.inflight[writer.offset..],
                            code,
                        );
                        return;
                    }
                    continue;
                }
                Err(error) if error.kind() == io::ErrorKind::Interrupted => continue,
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => {}
                Err(error) => {
                    sock.tcp_disconnect(Some(error.to_string()));
                    return;
                }
            }
        }
        if wrote {
            continue;
        }
        check_ping(&sock);
        if sock.closed.load(Ordering::SeqCst) {
            return;
        }
        fds.clear();
        if let Err(error) = io.poll_stream_set(&mut fds, reads_enabled, writer.pending()) {
            sock.tcp_disconnect(Some(error.to_string()));
            return;
        }
        fds.push(crate::poller::PollFd::new(
            crate::poller::socket(&kick_rd),
            crate::poller::POLLIN,
        ));
        let timeout = sock.sess.idle_poll_timeout(ping_deadline_ms(&sock));
        if let Err(error) = crate::poller::poll(&mut fds, timeout) {
            sock.tcp_disconnect(Some(error.to_string()));
            return;
        }
        while kick_rd.recv(&mut tmp).is_ok() {}
    }
}

/// ms until the ping timer's next decision point — mirrors the 30s
/// repeat timer checking `lastIngress+24`/`lastPingSent+30`.
fn ping_deadline_ms(sock: &Arc<Xhttp2Socket>) -> i32 {
    let st = sock.st.lock().unwrap();
    let now = Instant::now();
    let idle_fire = st.last_ingress + PING_IDLE;
    let timeout_fire = st
        .last_ping_sent
        .map(|t| t + PING_TIMEOUT)
        .unwrap_or_else(|| now + PING_TIMEOUT);
    // Once a ping is outstanding the idle point is already in the past
    // (that is why the ping went out) — the only deadline left is the
    // 30s timeout; `min` would busy-spin the pump.
    let next = if st.ping_outstanding {
        timeout_fire
    } else {
        idle_fire
    };
    next.saturating_duration_since(now).as_millis() as i32
}

/// `sub_1000BE81C` — the ping timer handler.
fn check_ping(sock: &Arc<Xhttp2Socket>) {
    let mut st = sock.st.lock().unwrap();
    if st.dead.is_some() || sock.closed.load(Ordering::SeqCst) {
        return;
    }
    let now = Instant::now();
    if st.ping_outstanding {
        if let Some(t) = st.last_ping_sent {
            if now.duration_since(t) >= PING_TIMEOUT {
                drop(st);
                sock.kill_reason(&format!(
                    "xhttp h2 session <{}> ping timeout",
                    sock.sess.srv.uuid
                ));
                return;
            }
        }
    }
    if now.duration_since(st.last_ingress) >= PING_IDLE && !st.ping_outstanding {
        emit(&mut st, h2::PING, 0, 0, &[0u8; 8]);
        st.last_ping_sent = Some(now);
        st.ping_outstanding = true;
        drop(st);
        sock.kick();
    }
}

/// Apply a whole available input batch before scheduling queued DATA.
fn parse_frames(sock: &Arc<Xhttp2Socket>, bytes: &[u8]) -> io::Result<()> {
    let mut inbound = {
        let mut st = sock.st.lock().unwrap();
        st.last_ingress = Instant::now();
        st.ping_outstanding = false;
        st.defer_sends = true;
        std::mem::take(&mut st.inbound)
    };
    let result = inbound.feed(bytes, |event| match event {
        h2::receive::Event::Frame {
            typ,
            flags,
            sid,
            payload,
        } => handle_frame(sock, typ, flags, sid, payload),
        h2::receive::Event::Data {
            sid,
            payload,
            flow_bytes,
            end_stream,
            frame_end,
        } => receive_data(sock, sid, payload, flow_bytes, end_stream, frame_end),
    });
    let mut st = sock.st.lock().unwrap();
    st.inbound = inbound;
    st.defer_sends = false;
    if result.is_ok() {
        drain_data(&mut st);
    }
    let closed = std::mem::take(&mut st.closed_entries);
    drop(st);
    for (sid, member) in closed {
        sock.on_entry_close(sid, member);
    }
    result
}

/// `maybeHandshakeQueueStreams` — `h2Ready && downloadSocket?.h2Ready`
/// → `handshaked` + `session.handshakeQueueStreams`. Download-side
/// sockets flag themselves then defer to the parent (0x1000be610).
fn maybe_handshake_queue(sock: &Arc<Xhttp2Socket>) {
    if sock.download_side {
        sock.handshaked.store(true, Ordering::SeqCst);
        if let Some(p) = sock.parent.as_ref().and_then(Weak::upgrade) {
            maybe_handshake_queue(&p);
        }
        return;
    }
    if !sock.h2ready.load(Ordering::SeqCst) {
        return;
    }
    let dl_ready = sock
        .download_sock
        .lock()
        .unwrap()
        .as_ref()
        .map(|d| d.h2ready.load(Ordering::SeqCst))
        .unwrap_or(true);
    if !dl_ready {
        return;
    }
    sock.handshaked.store(true, Ordering::SeqCst);
    handshake_queue_streams(&sock.sess);
}

/// `handshakeQueueStreams` — every queued member whose socket is
/// handshaked runs `openWithStreamId:` (block sub_10005D4C4).
fn handshake_queue_streams(sess: &Arc<XhttpSession>) {
    let mut ready = Vec::new();
    {
        let mut st = sess.st.lock().unwrap();
        let mut ids = Vec::new();
        {
            let Some(pool) = st.h2.as_mut() else { return };
            let mut keep = Vec::new();
            for id in pool.queued.drain(..) {
                let Some(sock) = pool.sock_of.get(&id).cloned() else {
                    continue;
                };
                if sock.handshaked() {
                    ids.push((id, sock));
                } else {
                    keep.push(id);
                }
            }
            pool.queued = keep;
        }
        for (id, sock) in ids {
            if let Some(Member::H2(m)) = st.map.get(&id) {
                ready.push((sock, m.clone()));
            }
        }
    }
    for (sock, m) in ready {
        open_entry(&sock, &m);
    }
}

/// `openWithStreamId:` — entry create + per-mode stream submission
/// (0x1000bf69c → `openPacket`/`openStream`).
fn open_entry(sock: &Arc<Xhttp2Socket>, member: &Arc<Xh2Member>) {
    let sess = &sock.sess;
    let cfg = &sess.cfg;
    sock.st.lock().unwrap().reuse_times += 1;
    sock.entries.lock().unwrap().insert(
        member.id,
        Entry {
            half_closed: false,
            uuid: cfg.generate_session_id(),
            seq: 0,
            upload_id: -1,
            download_id: -1,
            upload_count: 0,
            upload_closing: false,
            upload_closed: false,
            download_closed: false,
            member: member.clone(),
        },
    );
    if cfg.is_packet_up() {
        let dl = sock
            .download_sock
            .lock()
            .unwrap()
            .clone()
            .unwrap_or_else(|| sock.clone());
        dl.submit_download_request(member.id);
    } else {
        if !cfg.is_stream_one() {
            let dl = sock
                .download_sock
                .lock()
                .unwrap()
                .clone()
                .unwrap_or_else(|| sock.clone());
            dl.submit_download_request(member.id);
        }
        let req = if cfg.is_stream_one() {
            request_with(cfg, "POST", None, None, None, true)
        } else {
            let uuid = sock
                .entries
                .lock()
                .unwrap()
                .get(&member.id)
                .map(|e| e.uuid.clone())
                .unwrap_or_default();
            request_with(cfg, "POST", Some(&uuid), None, None, true)
        };
        let fields = pseudo_fields("POST", &cfg.authority(), &req);
        let mut st = sock.st.lock().unwrap();
        match submit_headers(&mut st, member.id, &fields, false) {
            Some(sid) => {
                drop(st);
                let mut entries = sock.entries.lock().unwrap();
                if let Some(e) = entries.get_mut(&member.id) {
                    e.upload_id = sid as i32;
                    if cfg.is_stream_one() {
                        e.download_id = sid as i32;
                    }
                }
            }
            None => {
                let detail = st
                    .dead
                    .clone()
                    .unwrap_or_else(|| "session is closing".into());
                drop(st);
                sock.kill_reason(&format!(
                    "xhttp h2 session <{}> submit headers error: {detail}",
                    sock.sess.srv.uuid
                ));
                return;
            }
        }
    }
    if let Some(account) = sock.st.lock().unwrap().send.accounts.get_mut(&member.id) {
        account.ready = true;
    }
    sock.kick();
}

/// `addResolvedStreamWithId:` for httpVersion == 2 — bind a member to
/// the first `isAvailable` `lmap` socket (or a fresh transport), then
/// open it when the socket is handshaked, else queue it.
pub(crate) fn open_member(sess: &Arc<XhttpSession>) -> io::Result<Box<dyn Stream>> {
    let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
    let member = {
        let mut st = sess.st.lock().unwrap();
        if let Some(reason) = &st.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason.clone()));
        }
        let id = st.next_id;
        st.next_id = st.next_id.wrapping_add(1).max(1);
        st.reuse_times += 1;
        sess.mark_active_locked(&mut st);
        let member = Arc::new(Xh2Member {
            sess: sess.clone(),
            id,
            st: Mutex::new(Xh2MemberSt::default()),
            cv: Condvar::new(),
            writable: Arc::new(Condvar::new()),
            socket: OnceLock::new(),
            #[cfg(test)]
            wait_probe: OnceLock::new(),
            wake_wr,
            closed: AtomicBool::new(false),
            nb: AtomicBool::new(false),
        });
        st.map.insert(id, Member::H2(member.clone()));
        let (sock, ready_now) = {
            let pool = st.h2.as_mut().expect("h2 session without pool");
            // `socketWithStreamId:` — first `isAvailable` in lmap order.
            let sock = match pool.sockets.iter().find(|s| s.is_available()) {
                Some(s) => s.clone(),
                None => {
                    // `socketId = ++nextSocketId` before `start`.
                    pool.next_socket_id = pool.next_socket_id.wrapping_add(1);
                    let s = Arc::new(Xhttp2Socket::new(
                        sess.clone(),
                        pool.next_socket_id,
                        false,
                        None,
                    ));
                    // `start` failure → `muxSession:didDisconnectWithStreamId:`
                    // — the member never exists.
                    if let Err(e) = s.start() {
                        st.map.remove(&id);
                        return Err(e);
                    }
                    pool.sockets.push_back(s.clone());
                    s
                }
            };
            pool.sock_of.insert(id, sock.clone());
            let _ = member.socket.set(Arc::downgrade(&sock));
            sock.st
                .lock()
                .unwrap()
                .send
                .attach(id, Arc::clone(&member.writable));
            if !sock.handshaked() {
                pool.queued.push(id);
            }
            let ready = sock.handshaked();
            (sock, ready)
        };
        if ready_now {
            // `streamIds.add` + `openWithStreamId:` — run outside the
            // session lock; record for after-drop.
            drop(st);
            open_entry(&sock, &member);
            member
        } else {
            drop(st);
            member
        }
    };
    Ok(Box::new(Xh2MemberStream::new(member, wake_rd)))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::Server;
    use rustls::pki_types::{CertificateDer, PrivateKeyDer};
    use std::net::TcpListener;

    /// The same minted CA + `quic.test` leaf the quic tests pin — the
    /// loopback peer TLS-terminates with it and the client verifies it
    /// through `pinned_roots`, exercising the real trust path.
    const LEAF_PEM: &str = "\
-----BEGIN CERTIFICATE-----
MIIBazCCARGgAwIBAgIBAjAKBggqhkjOPQQDAjAdMRswGQYDVQQDExJzaGFkb3dj
b3JlLXRlc3QtY2EwHhcNMjQwMTAxMDAwMDAwWhcNNDAwMTAxMDAwMDAwWjAUMRIw
EAYDVQQDEwlxdWljLnRlc3QwWTATBgcqhkjOPQIBBggqhkjOPQMBBwNCAATtuNXD
I9HclEevXh6WsnhZKHPOobl+hNcL3G5tuI1sxbZJJa56F6O2OB52B0WCfXENn0Y4
bbEE3DYKWlVCbttIo0swSTAOBgNVHQ8BAf8EBAMCB4AwEwYDVR0lBAwwCgYIKwYB
BQUHAwEwDAYDVR0TAQH/BAIwADAUBgNVHREEDTALgglxdWljLnRlc3QwCgYIKoZI
zj0EAwIDSAAwRQIhAJB+f50gWFR3bKtEPu8e0hQeVW62EsgeeDg6HamW1tL9AiBb
uy2VGL2qDsnNBOF9Jd9j1gb+nR/sdHgCQtkHxOZMmg==
-----END CERTIFICATE-----";
    const CA_PEM: &str = "\
-----BEGIN CERTIFICATE-----
MIIBajCCARGgAwIBAgIBATAKBggqhkjOPQQDAjAdMRswGQYDVQQDExJzaGFkb3dj
b3JlLXRlc3QtY2EwHhcNMjQwMTAxMDAwMDAwWhcNNDAwMTAxMDAwMDAwWjAdMRsw
GQYDVQQDExJzaGFkb3djb3JlLXRlc3QtY2EwWTATBgcqhkjOPQIBBggqhkjOPQMB
BwNCAARLN9+frBlEkIGl0A6oyGa3c1UZMTUEAiaeQP8w8pVvr1XjNZ78Kacv1fEx
VTAlA+jMD3rInCzPnWaq368EEEjCo0IwQDAOBgNVHQ8BAf8EBAMCAoQwDwYDVR0T
AQH/BAUwAwEB/zAdBgNVHQ4EFgQU21FVDIpNWG5GMJloVv9VDg8nQtAwCgYIKoZI
zj0EAwIDRwAwRAIgWaPczfWFP5Ni+GLkl2ERysauze6Hnlppa8oUh+NL/LwCIDaW
M2M+tSC+EnnpUccsXT1eTOUMfHfYxxFXtm8ZgSIv
-----END CERTIFICATE-----";
    const KEY_PEM: &str = "\
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEICKxf3mlPVeZYBbxwe/CKAOITxtXtp7jXxZrmwM1vsr4oAoGCCqGSM49
AwEHoUQDQgAE7bjVwyPR3JRHr14elrJ4WShzzqG5foTXC9xubbiNbMW2SSWuehej
tjgedgdFgn1xDZ9GOG2xBNw2ClpVQm7bSA==
-----END EC PRIVATE KEY-----";

    fn pem_der(pem: &str) -> Vec<u8> {
        let body: String = pem.lines().filter(|l| !l.starts_with("---")).collect();
        crate::ssr::base64_decode(&body).expect("pem body")
    }

    /// `hpkp` pin over the CA's DER — the loopback peer presents
    /// `[leaf, CA]`, so a chain-cert match verifies it (`PinVerify`).
    fn ca_pin() -> String {
        crate::tls::pin_hex_of_der(&pem_der(CA_PEM))
    }

    fn srv() -> Server {
        Server {
            kind: "Vmess".into(),
            host: "example.com".into(),
            port: 443,
            obfs: "xhttp".into(),
            tls: true,
            alpn: "h2".into(),
            sni: "quic.test".into(),
            hpkp: ca_pin(),
            ..Server::default()
        }
    }

    fn h2st() -> H2St {
        H2St {
            out: Vec::new(),
            data_q: VecDeque::new(),
            accepted: VecDeque::new(),
            send: send::Budget::default(),
            inbound: h2::receive::Decoder::default(),
            defer_sends: false,
            pending_hdr: None,
            dec: hpack::Decoder::new(),
            streams: HashMap::new(),
            pending_opens: VecDeque::new(),
            peer_max_streams: u32::MAX,
            open_streams: 0,
            last_opened_sid: 0,
            closed_entries: Vec::new(),
            recv_conn: h2::receive::Window::new(h2::receive::CONNECTION_WINDOW),
            wire_emitted: 0,
            wire_confirmed: 0,
            remote_conn_win: 65_535,
            peer_init_win: 65_535,
            peer_max_frame: 16_384,
            next_sid: 1,
            reuse_times: 0,
            ping_outstanding: false,
            last_ingress: Instant::now(),
            last_ping_sent: None,
            goaway: false,
            dead: None,
        }
    }

    impl H2St {
        fn open_test_stream(&mut self, sid: u32, member: u32, send_win: i64) {
            let mut stream = H2Stream::new(member, send_win);
            stream.opened = true;
            let previous = self.streams.insert(sid, stream);
            if previous.is_none_or(|stream| !stream.opened) {
                self.open_streams += 1;
            }
            self.last_opened_sid = self.last_opened_sid.max(sid);
            self.next_sid = self.next_sid.max(sid + 2);
        }
    }

    fn sock(sess: &Arc<XhttpSession>) -> Arc<Xhttp2Socket> {
        Arc::new(Xhttp2Socket::new(sess.clone(), 1, false, None))
    }

    fn member(sess: &Arc<XhttpSession>, id: u32) -> Arc<Xh2Member> {
        let (_rd, wr) = crate::mux_cool::wake_pair().unwrap();
        Arc::new(Xh2Member {
            sess: sess.clone(),
            id,
            st: Mutex::new(Xh2MemberSt::default()),
            cv: Condvar::new(),
            writable: Arc::new(Condvar::new()),
            socket: OnceLock::new(),
            wait_probe: OnceLock::new(),
            wake_wr: wr,
            closed: AtomicBool::new(false),
            nb: AtomicBool::new(false),
        })
    }

    /// Walk a byte stream into `(type, flags, sid, payload)` tuples —
    /// used on both `st.out` and the peer's wire reads.
    fn frames(buf: &[u8]) -> Vec<(u8, u8, u32, Vec<u8>)> {
        let mut v = Vec::new();
        let mut off = 0usize;
        while off + 9 <= buf.len() {
            let len = u32::from_be_bytes([0, buf[off], buf[off + 1], buf[off + 2]]) as usize;
            if off + 9 + len > buf.len() {
                break;
            }
            v.push((
                buf[off + 3],
                buf[off + 4],
                u32::from_be_bytes([buf[off + 5], buf[off + 6], buf[off + 7], buf[off + 8]])
                    & 0x7fff_ffff,
                buf[off + 9..off + 9 + len].to_vec(),
            ));
            off += 9 + len;
        }
        v
    }

    // ---- pure-state engine -------------------------------------------

    #[test]
    fn entry_close_stream_bookkeeping() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let m = member(&sess, 7);
        let mut e = Entry {
            half_closed: false,
            uuid: "u".into(),
            seq: 0,
            upload_id: 5,
            download_id: 9,
            upload_count: 0,
            upload_closing: false,
            upload_closed: false,
            download_closed: false,
            member: m,
        };
        // Upload sid closes the upload half only.
        assert!(!e.close_stream_id(5));
        assert!(e.upload_closed && !e.download_closed);
        // An unknown sid with no packet posts outstanding is a no-op.
        assert!(!e.close_stream_id(11));
        // Download sid closes the download half → fully closed.
        assert!(e.close_stream_id(9));
        // Packet-up posts drain uploadCount before uploadClosed.
        let (m2, _) = (member(&sess, 8), ());
        let mut e2 = Entry {
            half_closed: false,
            uuid: "u".into(),
            seq: 0,
            upload_id: -1,
            download_id: 9,
            upload_count: 2,
            upload_closing: true,
            upload_closed: false,
            download_closed: true,
            member: m2,
        };
        assert!(!e2.close_stream_id(3)); // first packet post closes
        assert!(!e2.upload_closed);
        assert!(e2.close_stream_id(5)); // drained → uploadClosed → isClosed
    }

    #[test]
    fn pseudo_fields_layout() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let cfg = &sess.cfg;
        let req = request_with(cfg, "POST", Some("uuid123"), None, None, true);
        let fields = pseudo_fields("POST", &cfg.authority(), &req);
        assert_eq!(fields[0].0, ":method");
        assert_eq!(fields[0].1, "POST");
        assert_eq!(fields[1], (":scheme".to_string(), "https".to_string()));
        assert_eq!(fields[2].0, ":authority");
        assert_eq!(fields[2].1, cfg.authority());
        assert_eq!(fields[3].0, ":path");
        assert!(fields[3].1.starts_with('/'), "{}", fields[3].1);
        // Session meta defaults to the path for non-obfs placement.
        assert!(
            fields.iter().any(|(k, _)| k.contains("session")) || fields[3].1.contains("uuid123"),
            "{fields:?}"
        );
    }

    #[test]
    fn submit_headers_allocates_registers_and_frames() {
        let mut st = h2st();
        let fields = vec![
            (":method".to_string(), "GET".to_string()),
            (":scheme".to_string(), "https".to_string()),
            (":authority".to_string(), "example.com".to_string()),
            (":path".to_string(), "/dl".to_string()),
        ];
        let s1 = submit_headers(&mut st, 42, &fields, true).unwrap();
        assert_eq!(s1, 1);
        assert_eq!(st.streams[&1].member, 42);
        assert_eq!(st.streams[&1].send_win, 65_535);
        let s2 = submit_headers(&mut st, 43, &fields, false).unwrap();
        assert_eq!(s2, 3);
        let fr = frames(&st.out);
        assert_eq!(fr.len(), 2);
        assert_eq!(fr[0].0, h2::HEADERS);
        assert_eq!(fr[0].2, 1);
        assert_ne!(fr[0].1 & h2::FLAG_END_HEADERS, 0);
        assert_ne!(fr[0].1 & h2::FLAG_END_STREAM, 0); // GET ends the stream
        assert_eq!(fr[1].1 & h2::FLAG_END_STREAM, 0); // POST stays open
                                                      // The block decodes to exactly the fields submitted.
        let mut dec = hpack::Decoder::new();
        let got = dec.decode(&fr[0].3).unwrap();
        assert_eq!(got[0], (":method".into(), "GET".into()));
        assert_eq!(got[3], (":path".into(), "/dl".into()));
    }

    #[test]
    fn submit_headers_fragments_into_continuations() {
        let mut st = h2st();
        st.peer_max_frame = 16;
        let fields = vec![
            (":method".to_string(), "POST".to_string()),
            (":path".to_string(), "/".to_string()),
            ("x-padding".to_string(), "y".repeat(200)),
        ];
        let sid = submit_headers(&mut st, 9, &fields, false).unwrap();
        assert_eq!(sid, 1);
        let fr = frames(&st.out);
        assert!(fr.len() >= 3, "{}", fr.len());
        assert_eq!(fr[0].0, h2::HEADERS);
        assert_eq!(fr[0].1 & h2::FLAG_END_HEADERS, 0);
        for (i, f) in fr.iter().enumerate().skip(1) {
            assert_eq!(f.0, h2::CONTINUATION);
            assert_eq!(f.2, 1);
            let last = i == fr.len() - 1;
            assert_eq!(
                f.1 & h2::FLAG_END_HEADERS != 0,
                last,
                "END_HEADERS only on the last fragment"
            );
        }
        // Reassembled block decodes.
        let block: Vec<u8> = fr.iter().flat_map(|f| f.3.iter().copied()).collect();
        let mut dec = hpack::Decoder::new();
        let got = dec.decode(&block).unwrap();
        assert!(got.iter().any(|(k, v)| k == "x-padding" && v.len() == 200));
    }

    #[test]
    fn submit_headers_none_after_goaway_or_death() {
        let mut st = h2st();
        st.goaway = true;
        assert_eq!(submit_headers(&mut st, 1, &[], false), None);
        let mut st = h2st();
        st.dead = Some("gone".into());
        assert_eq!(submit_headers(&mut st, 1, &[], false), None);
    }

    #[test]
    fn drain_data_caps_at_conn_window_then_resumes() {
        let mut st = h2st();
        st.remote_conn_win = 5;
        st.open_test_stream(1, 0, 1_000);
        st.data_q.push_back(DataJob {
            part: 0,
            sid: 1,
            buf: b"0123456789".to_vec(),
            off: 0,
            end_stream: true,
        });
        drain_data(&mut st);
        assert_eq!(st.remote_conn_win, 0);
        assert_eq!(st.streams[&1].send_win, 995);
        let fr = frames(&st.out);
        assert_eq!(fr.len(), 1);
        assert_eq!(fr[0].0, h2::DATA);
        assert_eq!(fr[0].3.len(), 5);
        assert_eq!(fr[0].1 & h2::FLAG_END_STREAM, 0);
        assert_eq!(st.data_q.front().unwrap().off, 5);
        // A conn-level WINDOW_UPDATE resumes the tail + END_STREAM.
        st.remote_conn_win += 10;
        drain_data(&mut st);
        let fr = frames(&st.out);
        assert_eq!(fr.len(), 2);
        assert_eq!(fr[1].3.len(), 5);
        assert_ne!(fr[1].1 & h2::FLAG_END_STREAM, 0);
        assert!(st.data_q.is_empty());
    }

    #[test]
    fn drain_data_zero_len_emits_end_stream_marker() {
        let mut st = h2st();
        st.open_test_stream(1, 0, 1_000);
        st.data_q.push_back(DataJob {
            part: 0,
            sid: 1,
            buf: Vec::new(),
            off: 0,
            end_stream: true,
        });
        drain_data(&mut st);
        let fr = frames(&st.out);
        assert_eq!(fr.len(), 1);
        assert_eq!(fr[0].0, h2::DATA);
        assert!(fr[0].3.is_empty());
        assert_ne!(fr[0].1 & h2::FLAG_END_STREAM, 0);
        assert!(st.data_q.is_empty());
        assert_eq!(st.remote_conn_win, 65_535); // no window spent
    }

    #[test]
    fn drain_data_stalls_on_zero_stream_window() {
        let mut st = h2st();
        st.open_test_stream(1, 0, 0);
        st.data_q.push_back(DataJob {
            part: 0,
            sid: 1,
            buf: b"x".to_vec(),
            off: 0,
            end_stream: false,
        });
        drain_data(&mut st);
        assert!(st.out.is_empty());
        assert_eq!(st.data_q.len(), 1);
    }

    #[test]
    fn ping_deadline_is_the_timeout_once_outstanding() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        {
            let mut st = s.st.lock().unwrap();
            st.last_ingress = Instant::now() - Duration::from_secs(25);
            st.ping_outstanding = true;
            st.last_ping_sent = Some(Instant::now());
        }
        // Outstanding ping → the deadline is the 30s timeout, not the
        // already-past idle point (which would busy-spin the pump).
        let ms = ping_deadline_ms(&s);
        assert!(ms > 20_000 && ms <= 30_000, "{ms}");
        // Fresh ingress, no ping → next decision at the 24s idle mark.
        {
            let mut st = s.st.lock().unwrap();
            st.ping_outstanding = false;
            st.last_ingress = Instant::now();
        }
        let ms = ping_deadline_ms(&s);
        assert!(ms > 20_000 && ms <= 24_000, "{ms}");
    }

    // ---- inbound frame handling --------------------------------------

    #[test]
    fn settings_inbound_acks_and_applies() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        {
            let mut st = s.st.lock().unwrap();
            st.open_test_stream(3, 0, 65_535);
        }
        let mut p = Vec::new();
        p.extend_from_slice(&4u16.to_be_bytes());
        p.extend_from_slice(&1_000u32.to_be_bytes());
        p.extend_from_slice(&5u16.to_be_bytes());
        p.extend_from_slice(&32_768u32.to_be_bytes());
        handle_frame(&s, h2::SETTINGS, 0, 0, &p).unwrap();
        let st = s.st.lock().unwrap();
        assert_eq!(st.peer_init_win, 1_000);
        assert_eq!(st.streams[&3].send_win, 1_000); // delta applied
        assert_eq!(st.peer_max_frame, 32_768);
        let fr = frames(&st.out);
        assert_eq!(fr.len(), 1);
        assert_eq!(fr[0].0, h2::SETTINGS);
        assert_ne!(fr[0].1 & h2::FLAG_ACK, 0);
    }

    #[test]
    fn inbound_ping_is_acked_verbatim() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        handle_frame(&s, h2::PING, 0, 0, &[1, 2, 3, 4, 5, 6, 7, 8]).unwrap();
        let st = s.st.lock().unwrap();
        let fr = frames(&st.out);
        assert_eq!(fr.len(), 1);
        assert_eq!(fr[0].0, h2::PING);
        assert_ne!(fr[0].1 & h2::FLAG_ACK, 0);
        assert_eq!(fr[0].3, vec![1, 2, 3, 4, 5, 6, 7, 8]);
    }

    #[test]
    fn window_update_grows_budgets_and_drains() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        {
            let mut st = s.st.lock().unwrap();
            st.remote_conn_win = 0;
            st.open_test_stream(1, 0, 0);
            st.data_q.push_back(DataJob {
                part: 0,
                sid: 1,
                buf: b"q".to_vec(),
                off: 0,
                end_stream: true,
            });
        }
        handle_frame(&s, h2::WINDOW_UPDATE, 0, 0, &10u32.to_be_bytes()).unwrap();
        {
            let st = s.st.lock().unwrap();
            assert_eq!(st.remote_conn_win, 10);
            assert_eq!(st.data_q.len(), 1); // stream window still 0
        }
        handle_frame(&s, h2::WINDOW_UPDATE, 0, 1, &5u32.to_be_bytes()).unwrap();
        let st = s.st.lock().unwrap();
        assert_eq!(st.streams[&1].send_win, 4);
        assert!(st.data_q.is_empty());
        let fr = frames(&st.out);
        assert_eq!(fr.iter().filter(|f| f.0 == h2::DATA).count(), 1);
    }

    #[test]
    fn status_200_passes_anything_else_disconnects_the_member() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        let m = member(&sess, 7);
        sess.st.lock().unwrap().map.insert(7, Member::H2(m.clone()));
        s.st.lock().unwrap().open_test_stream(1, 7, 65_535);
        s.st.lock().unwrap().open_test_stream(3, 7, 65_535);
        s.entries.lock().unwrap().insert(
            7,
            Entry {
                half_closed: false,
                uuid: "u".into(),
                seq: 0,
                upload_id: 3,
                download_id: 1,
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: m.clone(),
            },
        );
        // `:status: 200` = static index 8 → single byte 0x88.
        handle_frame(&s, h2::HEADERS, h2::FLAG_END_HEADERS, 1, &[0x88]).unwrap();
        assert!(!m.st.lock().unwrap().ended);
        // `:status: 404` = static index 13 → 0x8d → member disconnect.
        handle_frame(&s, h2::HEADERS, h2::FLAG_END_HEADERS, 3, &[0x8d]).unwrap();
        assert!(m.st.lock().unwrap().ended);
    }

    fn send_budget_fixture() -> (Xh2MemberStream, Arc<Xhttp2Socket>) {
        let mut server = srv();
        server.mode = "stream-one".into();
        send_budget_config(server)
    }

    fn send_budget_config(server: Server) -> (Xh2MemberStream, Arc<Xhttp2Socket>) {
        let session = XhttpSession::connect(&server).unwrap();
        let socket = sock(&session);
        socket.h2ready.store(true, Ordering::SeqCst);
        socket.handshaked.store(true, Ordering::SeqCst);
        let stream = send_budget_member(&socket, 7);
        (stream, socket)
    }

    fn send_budget_member(socket: &Arc<Xhttp2Socket>, id: u32) -> Xh2MemberStream {
        let session = &socket.sess;
        let (read_wake, write_wake) = crate::mux_cool::wake_pair().unwrap();
        let mut core = member(session, id);
        Arc::get_mut(&mut core).unwrap().wake_wr = write_wake;
        core.nb.store(true, Ordering::SeqCst);
        core.socket.set(Arc::downgrade(socket)).unwrap();
        socket
            .st
            .lock()
            .unwrap()
            .send
            .attach(id, Arc::clone(&core.writable));
        {
            let mut state = session.st.lock().unwrap();
            state.map.insert(id, Member::H2(Arc::clone(&core)));
            state
                .h2
                .as_mut()
                .unwrap()
                .sock_of
                .insert(id, Arc::clone(socket));
        }
        open_entry(socket, &core);
        Xh2MemberStream::new(core, read_wake)
    }

    #[test]
    fn pool_reuse_xhttp_keeps_one_transport_across_many_members() {
        let mut server = srv();
        server.mode = "stream-one".into();
        let session = XhttpSession::connect(&server).unwrap();
        let socket = sock(&session);
        socket.h2ready.store(true, Ordering::SeqCst);
        socket.handshaked.store(true, Ordering::SeqCst);
        session
            .st
            .lock()
            .unwrap()
            .h2
            .as_mut()
            .unwrap()
            .sockets
            .push_back(Arc::clone(&socket));
        let mut pool = vec![Arc::clone(&session)];
        let mut opened = 0;
        let mut failure = None;
        for _ in 0..64 {
            let Some(picked) = crate::backend::vmess::mux_pick(&mut pool, Duration::from_secs(10))
            else {
                break;
            };
            match picked.open() {
                Ok(member) => {
                    opened += 1;
                    drop(member);
                }
                Err(error) => {
                    failure = Some(error.to_string());
                    break;
                }
            }
        }
        let transports = session
            .st
            .lock()
            .unwrap()
            .h2
            .as_ref()
            .unwrap()
            .sockets
            .len();
        let members = session.stream_count();
        session.kill("reuse fixture cleanup");
        assert!(failure.is_none(), "{failure:?}");
        assert_eq!(
            opened, 64,
            "XHTTP inherits the unlimited base-session reuse default"
        );
        assert_eq!(transports, 1);
        assert_eq!(members, 0);
    }

    #[test]
    fn idle_session_expiry_closes_the_transport_without_another_pool_lookup() {
        let (stream, socket) = send_budget_fixture();
        let session = Arc::clone(&socket.sess);
        session
            .st
            .lock()
            .unwrap()
            .h2
            .as_mut()
            .unwrap()
            .sockets
            .push_back(Arc::clone(&socket));
        let (wake, signal) = crate::mux_cool::wake_pair().unwrap();
        *socket.kick_wr.lock().unwrap() = Some(signal);
        assert_eq!(session.idle_poll_timeout(-1), -1);
        stream.kill().unwrap();
        let timeout = session.idle_poll_timeout(-1);
        assert!((9000..=10000).contains(&timeout));
        assert_ne!(
            crate::poller::poll_one(crate::poller::socket(&wake), crate::poller::POLLIN, 100)
                .unwrap(),
            0
        );
        let armed_at = session.st.lock().unwrap().idle_since;
        session.close_member(u32::MAX);
        assert_eq!(
            session.st.lock().unwrap().idle_since,
            armed_at,
            "duplicate close cannot renew idle expiry"
        );
        session.st.lock().unwrap().idle_since = Some(Instant::now() - Duration::from_secs(11));
        assert_eq!(session.idle_poll_timeout(30000), 0);
        assert!(session.expire_idle());
        assert!(socket.closed.load(Ordering::SeqCst));
        assert!(!session.usable());
        assert_eq!(session.stream_count(), 0);
        assert!(session
            .st
            .lock()
            .unwrap()
            .h2
            .as_ref()
            .unwrap()
            .sockets
            .is_empty());
    }

    #[test]
    fn idle_session_pool_claim_cancels_the_previous_deadline_before_open() {
        let (stream, socket) = send_budget_fixture();
        let session = Arc::clone(&socket.sess);
        session
            .st
            .lock()
            .unwrap()
            .h2
            .as_mut()
            .unwrap()
            .sockets
            .push_back(Arc::clone(&socket));
        stream.kill().unwrap();
        session.st.lock().unwrap().idle_since = Some(Instant::now() - Duration::from_secs(9));
        let mut pool = vec![Arc::clone(&session)];
        let picked = crate::backend::vmess::mux_pick(&mut pool, Duration::from_secs(10)).unwrap();
        assert!(Arc::ptr_eq(&picked, &session));
        assert_eq!(session.idle_poll_timeout(-1), -1);
        assert!(!session.expire_idle());
        let active = picked.open().unwrap();
        assert!(!session.expire_idle());
        assert!(!socket.closed.load(Ordering::SeqCst));
        drop(active);
        session.st.lock().unwrap().idle_since = Some(Instant::now() - Duration::from_secs(11));
        assert!(!session.claim_for_pool(Duration::from_secs(10)));
        assert!(session.expire_idle());
    }

    #[test]
    fn idle_session_does_not_expire_a_live_member() {
        let (stream, socket) = send_budget_fixture();
        let session = Arc::clone(&socket.sess);
        session
            .st
            .lock()
            .unwrap()
            .h2
            .as_mut()
            .unwrap()
            .sockets
            .push_back(Arc::clone(&socket));
        let sibling = send_budget_member(&socket, 8);
        stream.kill().unwrap();
        assert_eq!(session.stream_count(), 1);
        assert_eq!(session.idle_poll_timeout(-1), -1);
        session.st.lock().unwrap().idle_since = Some(Instant::now() - Duration::from_secs(11));
        assert!(!session.expire_idle());
        assert!(session.usable());
        drop(sibling);
        session.kill("active idle fixture cleanup");
    }

    #[test]
    fn byte_admission_counts_header_payload_without_padding_obfuscation() {
        for placement in ["header", "cookie"] {
            for obfuscation in [false, true] {
                let mut server = srv();
                server.mode = "packet-up".into();
                server.obfs_param = serde_json::json!({"options": {
                    "uplinkDataPlacement": placement,
                    "uplinkDataKey": "x".repeat(128),
                    "uplinkChunkSize": 64,
                    "xPaddingBytes": 0,
                    "xPaddingObfsMode": obfuscation
                }})
                .to_string();
                let (mut stream, socket) = send_budget_config(server);
                socket.st.lock().unwrap().peer_max_streams = 0;
                let accepted = stream.write(&[0xa5; send::CHUNK]).unwrap();
                socket.process_accepted();
                let (charged, header_bytes, bodies) = {
                    let state = socket.st.lock().unwrap();
                    (
                        state.send.charged,
                        state
                            .pending_opens
                            .iter()
                            .filter(|h| h.part != 0)
                            .map(|h| h.block.len())
                            .sum::<usize>(),
                        state.data_q.len(),
                    )
                };
                assert!(accepted > 0 && header_bytes > accepted);
                assert_eq!(bodies, 0, "the payload is carried by HEADERS");
                assert!(charged >= header_bytes,
                    "{placement}, padding obfuscation={obfuscation}: charged {charged}, retained headers {header_bytes}");
                assert!(charged <= send::MEMBER_LIMIT);
                {
                    let mut state = socket.st.lock().unwrap();
                    state.peer_max_streams = u32::MAX;
                    drain_data(&mut state);
                }
                let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
                trace.lock().unwrap().flush_allowed = false;
                let mut writer = SocketWriter::default();
                writer.drive(&mut *carrier, &socket).unwrap();
                assert_eq!(
                    stream.flush().unwrap_err().kind(),
                    io::ErrorKind::WouldBlock
                );
                assert_eq!(socket.st.lock().unwrap().send.charged, charged);
                trace.lock().unwrap().flush_allowed = true;
                writer.drive(&mut *carrier, &socket).unwrap();
                stream.flush().unwrap();
                assert_eq!(socket.st.lock().unwrap().send.charged, 0);
            }
        }
    }

    #[test]
    fn byte_admission_removed_packet_entry_releases_unserialized_work() {
        let mut server = srv();
        server.mode = "packet-up".into();
        let (mut stream, socket) = send_budget_config(server);
        stream.write_all(b"pending packet").unwrap();
        socket.entries.lock().unwrap().remove(&stream.core.id);
        socket.process_accepted();
        let charged = socket.st.lock().unwrap().send.charged;
        assert_eq!(
            charged, 0,
            "a disappeared entry cannot retain accepted data"
        );
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
    }

    #[test]
    fn byte_admission_stops_a_member_behind_a_zero_window() {
        let (mut stream, socket) = send_budget_fixture();
        socket.st.lock().unwrap().remote_conn_win = 0;
        let bytes = [0x5a; 65536];
        let mut accepted = 0;
        let mut blocked = false;
        for _ in 0..64 {
            match stream.write(&bytes) {
                Ok(n) => accepted += n,
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => {
                    blocked = true;
                    break;
                }
                Err(error) => panic!("{error}"),
            }
            if accepted > 256 * 1024 {
                break;
            }
        }
        assert!(
            blocked && accepted <= 256 * 1024,
            "accepted {accepted} bytes without bounded ownership"
        );
    }

    #[test]
    fn byte_admission_covers_writes_waiting_for_handshake() {
        let (mut stream, socket) = send_budget_fixture();
        socket
            .st
            .lock()
            .unwrap()
            .send
            .accounts
            .get_mut(&7)
            .unwrap()
            .ready = false;
        socket.h2ready.store(false, Ordering::SeqCst);
        let mut accepted = 0;
        let mut blocked = false;
        for _ in 0..64 {
            match stream.write(&[0x5a; 65536]) {
                Ok(n) => accepted += n,
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => {
                    blocked = true;
                    break;
                }
                Err(error) => panic!("{error}"),
            }
            if accepted > 256 * 1024 {
                break;
            }
        }
        assert!(
            blocked && accepted <= 256 * 1024,
            "pre-handshake accepted {accepted}"
        );
    }

    #[test]
    fn byte_admission_flush_requires_actual_carrier_completion() {
        let (mut stream, socket) = send_budget_fixture();
        assert_eq!(stream.write(b"owned payload").unwrap(), 13);
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
        trace.lock().unwrap().flush_allowed = false;
        socket.process_accepted();
        drain_data(&mut socket.st.lock().unwrap());
        let mut writer = SocketWriter::default();
        writer.drive(&mut *carrier, &socket).unwrap();
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        trace.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &socket).unwrap();
        stream.flush().unwrap();
    }

    #[test]
    fn byte_admission_dropping_a_duplicate_keeps_the_member_alive() {
        let (mut stream, _socket) = send_budget_fixture();
        let duplicate = stream.dup().unwrap();
        drop(duplicate);
        assert_eq!(stream.write(b"still open").unwrap(), 10);
    }

    fn fill_member_sender(stream: &mut Xh2MemberStream) {
        let chunk = [0xa5; send::CHUNK];
        for bytes in [chunk.as_slice(), &chunk[..1]] {
            let mut blocked = false;
            for _ in 0..256 {
                match stream.write(bytes) {
                    Ok(n) => assert!(n > 0),
                    Err(error) if error.kind() == io::ErrorKind::WouldBlock => {
                        blocked = true;
                        break;
                    }
                    Err(error) => panic!("{error}"),
                }
            }
            assert!(
                blocked,
                "member admission must stop before copying more input"
            );
        }
    }

    fn grant_member_credit(socket: &Arc<Xhttp2Socket>) {
        {
            let mut state = socket.st.lock().unwrap();
            state.remote_conn_win = 8 * 1024 * 1024;
            for stream in state.streams.values_mut() {
                stream.send_win = 1024 * 1024;
            }
        }
        socket.process_accepted();
        drain_data(&mut socket.st.lock().unwrap());
    }

    fn drive_member_sender(
        writer: &mut SocketWriter,
        carrier: &mut dyn Stream,
        socket: &Arc<Xhttp2Socket>,
    ) -> io::Result<bool> {
        let mut progress = false;
        for _ in 0..512 {
            socket.process_accepted();
            let serialized = {
                let mut state = socket.st.lock().unwrap();
                let before = state.wire_emitted;
                drain_data(&mut state);
                state.wire_emitted != before
            };
            let written = writer.drive(carrier, socket)?;
            progress |= serialized || written;
            if !serialized && !written {
                return Ok(progress);
            }
        }
        Err(io::Error::new(
            io::ErrorKind::TimedOut,
            "test sender did not quiesce",
        ))
    }

    #[test]
    fn byte_admission_socket_budget_is_shared_by_live_members() {
        let (first, socket) = send_budget_fixture();
        socket.st.lock().unwrap().remote_conn_win = 0;
        let mut members = vec![first];
        for id in 8..=15 {
            members.push(send_budget_member(&socket, id));
        }
        for member in &mut members {
            for _ in 0..7 {
                assert_eq!(member.write(&[0x5a; send::CHUNK]).unwrap(), send::CHUNK);
            }
        }
        let charged = socket.st.lock().unwrap().send.charged;
        assert!(charged <= send::SOCKET_LIMIT);
        let mut waiting = send_budget_member(&socket, 16);
        assert_eq!(
            waiting.write(b"x").unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        members[0].kill().unwrap();
        assert_eq!(waiting.write(b"resumed").unwrap(), 7);
        assert!(members[1..].iter().all(Stream::wants_write));
        assert!(socket.st.lock().unwrap().send.charged < charged);
    }

    #[test]
    fn byte_admission_writer_notifications_are_independent_of_read_and_duplicates() {
        let (mut stream, socket) = send_budget_fixture();
        let mut duplicate = stream.dup().unwrap();
        socket.st.lock().unwrap().remote_conn_win = 0;
        fill_member_sender(&mut stream);
        let charged = socket.st.lock().unwrap().send.charged;
        handle_frame(&socket, h2::HEADERS, h2::FLAG_END_HEADERS, 1, &[0x88]).unwrap();
        handle_frame(&socket, h2::DATA, 0, 1, b"unread").unwrap();
        let mut first = Vec::new();
        let mut second = Vec::new();
        stream.poll_stream_set(&mut first, false, true).unwrap();
        duplicate.poll_stream_set(&mut second, false, true).unwrap();
        assert_eq!(first.len(), 1);
        assert_ne!(first[0].fd, stream.poll_socket().unwrap());
        assert_ne!(first[0].fd, second[0].fd);
        assert_eq!(crate::poller::poll(&mut first, 10).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 0);
        grant_member_credit(&socket);
        let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
        trace.lock().unwrap().flush_allowed = false;
        let mut writer = SocketWriter::default();
        writer.drive(&mut *carrier, &socket).unwrap();
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 0);
        trace.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &socket).unwrap();
        // A DATA frame completed, but the first 32 KiB application write
        // still owns its second frame. Neither quota nor wake may be released.
        assert_eq!(socket.st.lock().unwrap().send.charged, charged);
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 0);
        drive_member_sender(&mut writer, &mut *carrier, &socket).unwrap();
        assert_eq!(stream.read(&mut [0; 6]).unwrap(), 6);
        assert_eq!(crate::poller::poll(&mut first, 100).unwrap(), 1);
        assert_eq!(crate::poller::poll(&mut second, 100).unwrap(), 1);
        first.clear();
        stream.poll_stream_set(&mut first, false, false).unwrap();
        assert!(first.is_empty());
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 1);
        duplicate.flush().unwrap();
    }

    #[test]
    fn byte_admission_canceled_serialized_prefix_survives_partial_carrier_writes() {
        let (mut stream, socket) = send_budget_fixture();
        socket.st.lock().unwrap().remote_conn_win = 1;
        stream.write_all(&[0xa5; send::CHUNK]).unwrap();
        socket.process_accepted();
        drain_data(&mut socket.st.lock().unwrap());
        let charged = socket.st.lock().unwrap().send.charged;
        let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
        trace.lock().unwrap().allowance = 5;
        let mut writer = SocketWriter::default();
        writer.drive(&mut *carrier, &socket).unwrap();
        stream.kill().unwrap();
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        assert_eq!(socket.st.lock().unwrap().send.charged, charged);
        {
            let mut probe = trace.lock().unwrap();
            probe.allowance = usize::MAX;
            probe.flush_allowed = false;
        }
        writer.drive(&mut *carrier, &socket).unwrap();
        assert_eq!(socket.st.lock().unwrap().send.charged, charged);
        trace.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &socket).unwrap();
        writer.drive(&mut *carrier, &socket).unwrap();
        assert_eq!(socket.st.lock().unwrap().send.charged, 0);
        assert!(!socket.st.lock().unwrap().send.accounts.contains_key(&7));
        let wire = trace.lock().unwrap().delivered.clone();
        let sent = frames(&wire);
        let payload = sent
            .iter()
            .filter(|f| f.0 == h2::DATA)
            .flat_map(|f| f.3.iter().copied())
            .collect::<Vec<_>>();
        assert_eq!(payload, [0xa5]);
        assert_eq!(sent.iter().filter(|f| f.0 == h2::RST_STREAM).count(), 1);
    }

    #[test]
    fn byte_admission_multipart_packet_waits_for_every_request_to_flush() {
        let mut server = srv();
        server.mode = "packet-up".into();
        server.obfs_param = r#"{"options":{"scMaxEachPostBytes":3,"xPaddingBytes":0}}"#.into();
        let (mut stream, socket) = send_budget_config(server);
        stream.write_all(b"abcdefghij").unwrap();
        socket.process_accepted();
        drain_data(&mut socket.st.lock().unwrap());
        let (charged, wire) = {
            let state = socket.st.lock().unwrap();
            (state.send.charged, state.out.clone())
        };
        let mut first_end = 0;
        for frame in frames(&wire) {
            first_end += 9 + frame.3.len();
            if frame.0 == h2::DATA {
                break;
            }
        }
        let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
        trace.lock().unwrap().allowance = first_end;
        let mut writer = SocketWriter::default();
        writer.drive(&mut *carrier, &socket).unwrap();
        assert_eq!(socket.st.lock().unwrap().send.charged, charged);
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        trace.lock().unwrap().allowance = usize::MAX;
        writer.drive(&mut *carrier, &socket).unwrap();
        stream.flush().unwrap();
        assert_eq!(socket.st.lock().unwrap().send.charged, 0);
        let sent = frames(&trace.lock().unwrap().delivered);
        let payload = sent
            .iter()
            .filter(|f| f.0 == h2::DATA)
            .flat_map(|f| f.3.iter().copied())
            .collect::<Vec<_>>();
        assert_eq!(payload, b"abcdefghij");
        assert_eq!(
            sent.iter()
                .filter(|f| f.0 == h2::DATA && f.1 & h2::FLAG_END_STREAM != 0)
                .count(),
            4
        );
    }

    #[test]
    fn byte_admission_flush_barrier_ignores_later_duplicate_writes() {
        let (mut stream, socket) = send_budget_fixture();
        let mut duplicate = stream.dup().unwrap();
        stream.write_all(b"first").unwrap();
        socket.process_accepted();
        drain_data(&mut socket.st.lock().unwrap());
        let first_end = socket.st.lock().unwrap().wire_emitted;
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        duplicate.write_all(b"later").unwrap();
        socket.process_accepted();
        drain_data(&mut socket.st.lock().unwrap());
        let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
        trace.lock().unwrap().allowance = first_end as usize;
        let mut writer = SocketWriter::default();
        writer.drive(&mut *carrier, &socket).unwrap();
        stream.flush().unwrap();
        assert_eq!(
            duplicate.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        trace.lock().unwrap().allowance = usize::MAX;
        writer.drive(&mut *carrier, &socket).unwrap();
        duplicate.flush().unwrap();
    }

    #[test]
    fn byte_admission_half_close_is_idempotent_and_keeps_download_alive() {
        for mode in ["stream-one", "stream-up", "packet-up"] {
            let mut server = srv();
            server.mode = mode.into();
            let (mut stream, socket) = send_budget_config(server);
            let download = socket.entries.lock().unwrap()[&7].download_id as u32;
            stream.write_all(b"tail").unwrap();
            for _ in 0..2 {
                assert_eq!(
                    stream.shutdown_write().unwrap_err().kind(),
                    io::ErrorKind::WouldBlock
                );
            }
            assert_eq!(
                stream.write(b"too late").unwrap_err().kind(),
                io::ErrorKind::BrokenPipe
            );
            socket.process_accepted();
            drain_data(&mut socket.st.lock().unwrap());
            let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
            trace.lock().unwrap().flush_allowed = false;
            let mut writer = SocketWriter::default();
            writer.drive(&mut *carrier, &socket).unwrap();
            assert_eq!(
                stream.shutdown_write().unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            trace.lock().unwrap().flush_allowed = true;
            writer.drive(&mut *carrier, &socket).unwrap();
            stream.shutdown_write().unwrap();
            stream.shutdown_write().unwrap();
            assert_eq!(
                stream.read(&mut [0; 8]).unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            let sent = frames(&trace.lock().unwrap().delivered);
            assert_eq!(
                sent.iter().filter(|f| f.0 == h2::RST_STREAM).count(),
                0,
                "{mode}"
            );
            assert_eq!(
                sent.iter()
                    .filter(|f| f.0 == h2::DATA && f.1 & h2::FLAG_END_STREAM != 0)
                    .count(),
                1,
                "{mode}"
            );
            handle_frame(
                &socket,
                h2::HEADERS,
                h2::FLAG_END_HEADERS,
                download,
                &[0x88],
            )
            .unwrap();
            handle_frame(
                &socket,
                h2::DATA,
                h2::FLAG_END_STREAM,
                download,
                b"download",
            )
            .unwrap();
            let mut response = [0; 8];
            assert_eq!(stream.read(&mut response).unwrap(), response.len());
            assert_eq!(&response, b"download");
            assert_eq!(stream.read(&mut response).unwrap(), 0);
        }
    }

    #[test]
    fn byte_admission_blocking_capacity_waits_for_payload_flush() {
        let (mut stream, socket) = send_budget_fixture();
        socket.st.lock().unwrap().remote_conn_win = 0;
        fill_member_sender(&mut stream);
        let (park_tx, park_rx) = std::sync::mpsc::channel();
        stream.core.wait_probe.set(park_tx).unwrap();
        stream.set_nonblocking(false).unwrap();
        let mut duplicate = stream.dup().unwrap();
        let (done_tx, done_rx) = std::sync::mpsc::channel();
        let worker = std::thread::spawn(move || {
            let _ = done_tx.send(duplicate.write(&[0x5a; send::CHUNK]));
        });
        let parked = park_rx.recv_timeout(crate::testscale::dur_secs(1));
        emit(
            &mut socket.st.lock().unwrap(),
            h2::PING,
            h2::FLAG_ACK,
            0,
            &[0; 8],
        );
        let (mut carrier, _) = crate::io_util::buffered_probe::carrier();
        let mut writer = SocketWriter::default();
        let control = writer.drive(&mut *carrier, &socket);
        let extra_wake = park_rx.recv_timeout(crate::testscale::dur_ms(50));
        let pending = done_rx.try_recv().is_err();
        grant_member_credit(&socket);
        let payload = drive_member_sender(&mut writer, &mut *carrier, &socket);
        let completed = done_rx.recv_timeout(crate::testscale::dur_secs(1));
        stream.kill().unwrap();
        worker.join().unwrap();
        assert!(matches!(parked, Ok(send::Condition::Capacity(_))));
        assert!(pending);
        assert!(control.unwrap() && payload.unwrap());
        assert!(
            matches!(extra_wake, Err(std::sync::mpsc::RecvTimeoutError::Timeout)),
            "control-only flush must not wake a capacity waiter"
        );
        assert_eq!(completed.unwrap().unwrap(), send::CHUNK);
    }

    #[test]
    fn byte_admission_cancel_wakes_blocking_capacity_and_flush_waiters() {
        for capacity in [true, false] {
            let (mut stream, socket) = send_budget_fixture();
            socket.st.lock().unwrap().remote_conn_win = 0;
            if capacity {
                fill_member_sender(&mut stream);
            } else {
                stream.write_all(b"pending").unwrap();
                assert_eq!(
                    stream.flush().unwrap_err().kind(),
                    io::ErrorKind::WouldBlock
                );
            }
            let mut fds = Vec::new();
            stream.poll_stream_set(&mut fds, false, true).unwrap();
            assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 0);
            let (park_tx, park_rx) = std::sync::mpsc::channel();
            stream.core.wait_probe.set(park_tx).unwrap();
            stream.set_nonblocking(false).unwrap();
            let mut duplicate = stream.dup().unwrap();
            let (done_tx, done_rx) = std::sync::mpsc::channel();
            let worker = std::thread::spawn(move || {
                let result = if capacity {
                    duplicate.write(&[0x5a; send::CHUNK]).map(|_| ())
                } else {
                    duplicate.flush()
                };
                let _ = done_tx.send(result);
            });
            let parked = park_rx.recv_timeout(crate::testscale::dur_secs(1));
            stream.kill().unwrap();
            let completed = done_rx.recv_timeout(crate::testscale::dur_secs(1));
            socket.kill();
            worker.join().unwrap();
            assert!(parked.is_ok());
            assert_eq!(
                completed.unwrap().unwrap_err().kind(),
                io::ErrorKind::BrokenPipe
            );
            assert_eq!(crate::poller::poll(&mut fds, 100).unwrap(), 1);
        }
    }

    fn receive_fixture() -> (Arc<Xhttp2Socket>, Arc<Xh2Member>) {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let socket = sock(&sess);
        let member = member(&sess, 7);
        member.socket.set(Arc::downgrade(&socket)).unwrap();
        socket
            .st
            .lock()
            .unwrap()
            .send
            .attach(7, Arc::clone(&member.writable));
        socket
            .st
            .lock()
            .unwrap()
            .send
            .accounts
            .get_mut(&7)
            .unwrap()
            .ready = true;
        sess.st
            .lock()
            .unwrap()
            .map
            .insert(7, Member::H2(Arc::clone(&member)));
        {
            let mut state = socket.st.lock().unwrap();
            state.open_test_stream(1, 7, 65_535);
            state.streams.get_mut(&1).unwrap().local_end = true;
            state.next_sid = 3;
        }
        socket.entries.lock().unwrap().insert(
            7,
            Entry {
                half_closed: false,
                uuid: "receive-test".into(),
                seq: 0,
                upload_id: 1,
                download_id: 1,
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: Arc::clone(&member),
            },
        );
        (socket, member)
    }

    #[test]
    fn opening_publish_waits_for_all_buffered_and_concurrent_writes() {
        let (mut stream, socket) = send_budget_fixture();
        {
            let mut state = socket.st.lock().unwrap();
            state.send.accounts.get_mut(&7).unwrap().ready = false;
            state.remote_conn_win = 0;
        }
        stream.write_all(b"protocol head").unwrap();
        stream.write_all(b"request prefix").unwrap();
        socket
            .st
            .lock()
            .unwrap()
            .send
            .accounts
            .get_mut(&7)
            .unwrap()
            .ready = true;
        stream.write_all(b"concurrent body").unwrap();
        socket.process_accepted();
        let output = socket
            .st
            .lock()
            .unwrap()
            .data_q
            .iter()
            .map(|job| job.buf.clone())
            .collect::<Vec<_>>();
        assert_eq!(
            output,
            [
                b"protocol head".to_vec(),
                b"request prefix".to_vec(),
                b"concurrent body".to_vec()
            ]
        );
        assert!(socket.st.lock().unwrap().accepted.is_empty());
    }

    #[test]
    fn receive_flow_xhttp_batches_credit_at_the_native_half_window() {
        let (socket, member) = receive_fixture();
        let packet = h2::frame(h2::DATA, 0, 1, &vec![0x5a; 16384]);
        let mut updates = Vec::new();
        for index in 1..=130 {
            parse_frames(&socket, &packet).unwrap();
            member.st.lock().unwrap().q.clear();
            let output = {
                let mut state = socket.st.lock().unwrap();
                let output = frames(&state.out);
                state.out.clear();
                let emitted = state.wire_emitted;
                confirm_receive_credit(&mut state, emitted);
                output
            };
            if index < 128 {
                assert!(output.is_empty());
            }
            updates.extend(output.into_iter().map(|(typ, _, sid, body)| {
                assert_eq!(typ, h2::WINDOW_UPDATE);
                (sid, u32::from_be_bytes(body.try_into().unwrap()))
            }));
        }
        assert_eq!(updates, [(1, 2097152), (0, 2129920)]);
    }

    #[test]
    fn receive_flow_xhttp_delivers_padded_data_before_the_frame_finishes() {
        let (socket, member) = receive_fixture();
        let wire = h2::frame(
            h2::DATA,
            h2::FLAG_PADDED | h2::FLAG_END_STREAM,
            1,
            &[3, b'a', b'b', b'c', b'd', b'e', b'f', 0, 0, 0],
        );
        parse_frames(&socket, &wire[..13]).unwrap();
        let (payload, ended) = {
            let state = member.st.lock().unwrap();
            (state.q.iter().copied().collect::<Vec<_>>(), state.ended)
        };
        assert_eq!(payload, b"abc");
        assert!(!ended);
        parse_frames(&socket, &wire[13..]).unwrap();
        let (payload, ended) = {
            let state = member.st.lock().unwrap();
            (state.q.iter().copied().collect::<Vec<_>>(), state.ended)
        };
        assert_eq!(payload, b"abcdef");
        assert!(ended);
        assert!(socket.st.lock().unwrap().streams.is_empty());
    }

    #[test]
    fn receive_flow_xhttp_rejects_bad_credit_settings_and_fixed_headers() {
        for wire in [
            h2::frame(h2::WINDOW_UPDATE, 0, 0, &[0; 4]),
            h2::frame(h2::WINDOW_UPDATE, 0, 1, &0x7fff_ffffu32.to_be_bytes()),
            h2::frame(h2::WINDOW_UPDATE, 0, 3, &1u32.to_be_bytes()),
            h2::frame(h2::SETTINGS, 0, 0, &[0, 4, 0x80, 0, 0, 0]),
            h2::frame(h2::SETTINGS, 0, 0, &[0, 5, 0, 0, 0, 1]),
            h2::frame(h2::DATA, h2::FLAG_PADDED, 1, &[2, 0]),
            vec![0xff, 0xff, 0xff, h2::PING, 0, 0, 0, 0, 0],
        ] {
            let (socket, member) = receive_fixture();
            assert!(parse_frames(&socket, &wire).is_err(), "{wire:?}");
            assert!(member.st.lock().unwrap().q.is_empty());
            let windows = {
                let state = socket.st.lock().unwrap();
                (state.remote_conn_win, state.streams[&1].send_win)
            };
            assert_eq!(windows, (65_535, 65_535));
        }
    }

    #[test]
    fn receive_flow_xhttp_data_batch_has_no_temporary_allocations() {
        let (socket, member) = receive_fixture();
        let wire = h2::frame(h2::DATA, 0, 1, &[0x5a; 128]).repeat(64);
        member.st.lock().unwrap().q.reserve(8192);
        let before = crate::alloc_count::count();
        parse_frames(&socket, &wire).unwrap();
        assert_eq!(crate::alloc_count::count() - before, 0);
        assert_eq!(member.st.lock().unwrap().q.len(), 8192);
    }

    #[test]
    fn receive_flow_xhttp_output_reuses_the_buffer_across_partial_writes() {
        let (socket, _member) = receive_fixture();
        let wire = h2::frame(h2::DATA, 0, 1, b"already accepted");
        emit(
            &mut socket.st.lock().unwrap(),
            h2::DATA,
            0,
            1,
            b"already accepted",
        );
        let (mut carrier, trace) = crate::io_util::buffered_probe::carrier();
        let mut writer = SocketWriter::default();
        trace.lock().unwrap().flush_allowed = false;
        for _ in 0..2 {
            trace.lock().unwrap().allowance = 3;
            writer.drive(&mut *carrier, &socket).unwrap();
        }
        let addresses = trace.lock().unwrap().writes.clone();
        assert_eq!(addresses[1].0, addresses[0].0 + 3);
        assert_eq!(socket.st.lock().unwrap().wire_confirmed, 0);
        {
            let mut state = trace.lock().unwrap();
            state.allowance = usize::MAX;
            state.flush_allowed = true;
        }
        writer.drive(&mut *carrier, &socket).unwrap();
        let delivered = trace.lock().unwrap().delivered.clone();
        assert_eq!(delivered, wire);
        assert_eq!(socket.st.lock().unwrap().wire_confirmed, wire.len() as u64);
    }

    #[test]
    fn receive_flow_xhttp_combines_received_credit_before_data_scheduling() {
        let (socket, _member) = receive_fixture();
        {
            let mut state = socket.st.lock().unwrap();
            state.streams.get_mut(&1).unwrap().send_win = 0;
            state.streams.get_mut(&1).unwrap().local_end = false;
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 1,
                buf: b"ab".to_vec(),
                off: 0,
                end_stream: false,
            });
        }
        let credits = h2::frame(h2::WINDOW_UPDATE, 0, 1, &1u32.to_be_bytes()).repeat(2);
        parse_frames(&socket, &credits).unwrap();
        let output = frames(&socket.st.lock().unwrap().out);
        assert_eq!(output, [(h2::DATA, 0, 1, b"ab".to_vec())]);
    }

    #[test]
    fn packet_up_sequence_h2_matches_native_postincrement() {
        for initial in [0, u32::MAX] {
            let (socket, _member) = receive_fixture();
            socket.entries.lock().unwrap().get_mut(&7).unwrap().seq = initial;
            socket.submit_packet(7, b"first".to_vec());
            socket.submit_packet(7, b"second".to_vec());
            let output = frames(&socket.st.lock().unwrap().out);
            let mut decoder = hpack::Decoder::new();
            let sequences = output
                .into_iter()
                .filter(|f| f.0 == h2::HEADERS)
                .map(|frame| {
                    let fields = decoder.decode(&frame.3).unwrap();
                    let path = fields.iter().find(|f| f.0 == ":path").unwrap().1.clone();
                    path.split('?')
                        .next()
                        .unwrap()
                        .rsplit('/')
                        .next()
                        .unwrap()
                        .parse::<u32>()
                        .unwrap()
                })
                .collect::<Vec<_>>();
            assert_eq!(sequences, [initial, initial.wrapping_add(1)]);
            let next = socket.entries.lock().unwrap()[&7].seq;
            assert_eq!(next, initial.wrapping_add(2));
        }
    }

    #[test]
    fn request_slots_wait_for_peer_concurrency_credit() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let socket = sock(&sess);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        let first = {
            let mut state = socket.st.lock().unwrap();
            state.out.clear();
            assert_eq!(submit_headers(&mut state, 1, &[], true), Some(1));
            assert_eq!(submit_headers(&mut state, 2, &[], true), Some(3));
            let out = frames(&state.out);
            state.out.clear();
            out
        };
        assert_eq!(
            first.iter().map(|f| (f.0, f.2)).collect::<Vec<_>>(),
            [(h2::HEADERS, 1)]
        );
        socket.on_stream_close(1);
        let next = frames(&socket.st.lock().unwrap().out);
        assert_eq!(
            next.iter().map(|f| (f.0, f.2)).collect::<Vec<_>>(),
            [(h2::HEADERS, 3)]
        );
    }

    #[test]
    fn request_slots_zero_and_reduced_limits_do_not_abort_open_streams() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let socket = sock(&sess);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 0]).unwrap();
        let before = {
            let mut state = socket.st.lock().unwrap();
            state.out.clear();
            submit_headers(&mut state, 1, &[], true).unwrap();
            submit_headers(&mut state, 2, &[], true).unwrap();
            state.out.clone()
        };
        assert!(before.is_empty());
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        let output = frames(&socket.st.lock().unwrap().out);
        assert_eq!(
            output
                .iter()
                .filter(|f| f.0 == h2::HEADERS)
                .map(|f| f.2)
                .collect::<Vec<_>>(),
            [1]
        );
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 0]).unwrap();
        socket.st.lock().unwrap().out.clear();
        socket.on_stream_close(1);
        assert!(socket.st.lock().unwrap().out.is_empty());
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 2]).unwrap();
        let output = frames(&socket.st.lock().unwrap().out);
        assert!(output.iter().any(|f| f.0 == h2::HEADERS && f.2 == 3));
    }

    #[test]
    fn request_slots_pending_headers_cannot_block_an_existing_upload() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let socket = sock(&sess);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        let output = {
            let mut state = socket.st.lock().unwrap();
            submit_headers(&mut state, 1, &[], false).unwrap();
            submit_headers(&mut state, 2, &[], false).unwrap();
            state.out.clear();
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 3,
                buf: b"waiting".to_vec(),
                off: 0,
                end_stream: true,
            });
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 1,
                buf: b"active".to_vec(),
                off: 0,
                end_stream: true,
            });
            drain_data(&mut state);
            let output = frames(&state.out);
            state.out.clear();
            output
        };
        assert_eq!(
            output,
            [(h2::DATA, h2::FLAG_END_STREAM, 1, b"active".to_vec())]
        );
        handle_frame(
            &socket,
            h2::HEADERS,
            h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
            1,
            &[0x88],
        )
        .unwrap();
        let output = frames(&socket.st.lock().unwrap().out);
        assert_eq!(
            output.iter().map(|f| (f.0, f.2)).collect::<Vec<_>>(),
            [(h2::HEADERS, 3), (h2::DATA, 3)]
        );
    }

    #[test]
    fn request_slots_remote_end_keeps_an_unfinished_upload_counted() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let socket = sock(&sess);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        {
            let mut state = socket.st.lock().unwrap();
            submit_headers(&mut state, 1, &[], false).unwrap();
            submit_headers(&mut state, 2, &[], true).unwrap();
            state.out.clear();
        }
        handle_frame(
            &socket,
            h2::HEADERS,
            h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
            1,
            &[0x88],
        )
        .unwrap();
        let still_open = socket.st.lock().unwrap().streams.contains_key(&1);
        assert!(
            still_open,
            "a half-closed remote stream still occupies a peer slot"
        );
        assert!(socket.st.lock().unwrap().out.is_empty());
        let output = {
            let mut state = socket.st.lock().unwrap();
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 1,
                buf: Vec::new(),
                off: 0,
                end_stream: true,
            });
            drain_data(&mut state);
            frames(&state.out)
        };
        assert_eq!(
            output.iter().map(|f| (f.0, f.2)).collect::<Vec<_>>(),
            [(h2::DATA, 1), (h2::HEADERS, 3)]
        );
    }

    #[test]
    fn request_slots_closed_stream_work_cannot_stall_other_streams() {
        let (socket, _member) = receive_fixture();
        {
            let mut state = socket.st.lock().unwrap();
            state.open_test_stream(3, 9, 65_535);
            state.next_sid = 5;
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 1,
                buf: b"closed".to_vec(),
                off: 0,
                end_stream: false,
            });
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 3,
                buf: b"healthy".to_vec(),
                off: 0,
                end_stream: false,
            });
        }
        socket.on_stream_close(1);
        let output = {
            let mut state = socket.st.lock().unwrap();
            drain_data(&mut state);
            frames(&state.out)
        };
        assert_eq!(output, [(h2::DATA, 0, 3, b"healthy".to_vec())]);
    }

    #[test]
    fn request_slots_unopened_ids_cannot_receive_data_or_credit() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let socket = sock(&sess);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 0]).unwrap();
        submit_headers(&mut socket.st.lock().unwrap(), 1, &[], false).unwrap();
        assert!(handle_frame(&socket, h2::WINDOW_UPDATE, 0, 1, &1u32.to_be_bytes()).is_err());
        assert!(handle_frame(&socket, h2::DATA, 0, 1, b"idle").is_err());
    }

    #[test]
    fn request_slots_stream_id_exhaustion_does_not_reuse_wire_ids() {
        let mut state = h2st();
        state.next_sid = 0x7fff_ffff;
        assert_eq!(submit_headers(&mut state, 1, &[], true), Some(0x7fff_ffff));
        assert_eq!(submit_headers(&mut state, 2, &[], true), None);
        assert_eq!(
            frames(&state.out).iter().map(|f| f.2).collect::<Vec<_>>(),
            [0x7fff_ffff]
        );
    }

    #[test]
    fn request_slots_goaway_rejects_queued_requests_without_hanging() {
        let mut server = srv();
        server.mode = "packet-up".into();
        let (mut healthy, socket) = send_budget_config(server);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        let mut rejected = send_budget_member(&socket, 9);
        rejected.write_all(b"queued").unwrap();
        socket.process_accepted();
        handle_frame(&socket, h2::GOAWAY, 0, 0, &[0, 0, 0, 1, 0, 0, 0, 0]).unwrap();
        assert_eq!(
            rejected.write(b"after GOAWAY").unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        assert_eq!(
            rejected.flush().unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        {
            let state = socket.st.lock().unwrap();
            assert!(state.streams.contains_key(&1));
            assert!(!state.streams.contains_key(&3));
            assert!(!state.streams.contains_key(&5));
            assert!(state.pending_opens.is_empty());
            assert!(state.data_q.is_empty());
            assert_eq!(state.send.charged, 0);
        }
        handle_frame(&socket, h2::HEADERS, h2::FLAG_END_HEADERS, 1, &[0x88]).unwrap();
        handle_frame(&socket, h2::DATA, 0, 1, b"healthy").unwrap();
        let mut bytes = [0; 7];
        assert_eq!(healthy.read(&mut bytes).unwrap(), 7);
        assert_eq!(&bytes, b"healthy");
    }

    #[test]
    fn request_slots_goaway_cancels_the_failed_members_other_requests() {
        let mut server = srv();
        server.mode = "packet-up".into();
        let (mut member, socket) = send_budget_config(server);
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        member.write_all(&[0x5a; send::CHUNK]).unwrap();
        socket.process_accepted();
        handle_frame(&socket, h2::GOAWAY, 0, 0, &[0, 0, 0, 1, 0, 0, 0, 0]).unwrap();
        assert_eq!(
            member.flush().unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        assert_eq!(
            member.read(&mut [0; 1]).unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        assert_eq!(socket.st.lock().unwrap().send.charged, 0);
        assert!(socket.st.lock().unwrap().streams.is_empty());
        assert!(socket.st.lock().unwrap().accepted.is_empty());
    }

    #[test]
    fn request_slots_reset_is_visible_to_the_writer_and_releases_work() {
        let (socket, member) = receive_fixture();
        {
            let mut state = socket.st.lock().unwrap();
            state.streams.get_mut(&1).unwrap().local_end = false;
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 1,
                buf: b"unconfirmed".to_vec(),
                off: 0,
                end_stream: true,
            });
        }
        handle_frame(&socket, h2::RST_STREAM, 0, 1, &7u32.to_be_bytes()).unwrap();
        assert!(member.write_data(b"after reset").is_err());
        assert!(member.st.lock().unwrap().err.is_some());
        let state = socket.st.lock().unwrap();
        assert!(state.streams.is_empty());
        assert!(state.data_q.is_empty());
    }

    #[test]
    fn request_slots_local_cancel_never_sends_a_reset_for_an_idle_id() {
        let (socket, _member) = receive_fixture();
        handle_frame(&socket, h2::SETTINGS, 0, 0, &[0, 3, 0, 0, 0, 1]).unwrap();
        {
            let mut state = socket.st.lock().unwrap();
            state.out.clear();
            assert_eq!(submit_headers(&mut state, 2, &[], false), Some(3));
        }
        socket.reset_download_stream(3);
        let state = socket.st.lock().unwrap();
        assert!(state.out.is_empty());
        assert!(!state.streams.contains_key(&3));
        assert!(state.pending_opens.is_empty());
        assert_eq!(state.open_streams, 1);
    }

    #[test]
    fn request_slots_ready_sibling_keeps_its_payload_fifo() {
        let (socket, _member) = receive_fixture();
        let first = {
            let mut state = socket.st.lock().unwrap();
            state.streams.get_mut(&1).unwrap().local_end = false;
            state.streams.get_mut(&1).unwrap().send_win = 0;
            state.open_test_stream(3, 9, 65_535);
            for (sid, body) in [
                (1, b"held".as_slice()),
                (3, b"ab".as_slice()),
                (3, b"cd".as_slice()),
            ] {
                state.data_q.push_back(DataJob {
                    part: 0,
                    sid,
                    buf: body.to_vec(),
                    off: 0,
                    end_stream: false,
                });
            }
            drain_data(&mut state);
            let output = frames(&state.out);
            state.out.clear();
            output
        };
        assert_eq!(
            first,
            [
                (h2::DATA, 0, 3, b"ab".to_vec()),
                (h2::DATA, 0, 3, b"cd".to_vec())
            ]
        );
        handle_frame(&socket, h2::WINDOW_UPDATE, 0, 1, &4u32.to_be_bytes()).unwrap();
        assert_eq!(
            frames(&socket.st.lock().unwrap().out),
            [(h2::DATA, 0, 1, b"held".to_vec())]
        );
    }

    #[test]
    fn download_eof_h2_does_not_wait_for_upload_cleanup() {
        let (socket, member) = receive_fixture();
        {
            let mut state = socket.st.lock().unwrap();
            state.remote_conn_win = 0; // keep the owned upload backpressured
            state.open_test_stream(3, 7, 65_535);
            state.next_sid = 5;
            state.data_q.push_back(DataJob {
                part: 0,
                sid: 3,
                buf: b"owned upload".to_vec(),
                off: 0,
                end_stream: true,
            });
        }
        {
            let mut entries = socket.entries.lock().unwrap();
            entries.get_mut(&7).unwrap().upload_id = 3;
            entries.get_mut(&7).unwrap().upload_count = 1;
        }
        handle_frame(&socket, h2::DATA, h2::FLAG_END_STREAM, 1, b"last bytes").unwrap();
        let (data, ended) = {
            let state = member.st.lock().unwrap();
            (state.q.iter().copied().collect::<Vec<_>>(), state.ended)
        };
        assert_eq!(data, b"last bytes");
        assert!(
            ended,
            "download END must wake the member reader without waiting for its write half"
        );
        assert!(!member.closed.load(Ordering::SeqCst));
        let entry = socket.entries.lock().unwrap();
        assert!(entry[&7].download_closed);
        assert!(!entry[&7].upload_closed);
        assert_eq!(entry[&7].upload_count, 1);
        drop(entry);
        assert_eq!(
            socket.st.lock().unwrap().data_q.front().unwrap().buf,
            b"owned upload"
        );
    }

    #[test]
    fn download_eof_h2_split_connections_do_not_confuse_equal_stream_ids() {
        let (upload, member) = receive_fixture();
        let mut download = Xhttp2Socket::new(
            Arc::clone(&upload.sess),
            2,
            true,
            Some(Arc::downgrade(&upload)),
        );
        download.entries = Arc::clone(&upload.entries);
        let download = Arc::new(download);
        *upload.download_sock.lock().unwrap() = Some(Arc::clone(&download));
        download.st.lock().unwrap().open_test_stream(1, 7, 65_535);
        upload.on_stream_close(1);
        let flags = {
            let entries = upload.entries.lock().unwrap();
            entries
                .get(&7)
                .map(|e| (e.upload_closed, e.download_closed))
        };
        assert_eq!(flags, Some((true, false)));
        assert!(!member.st.lock().unwrap().ended);
        download.on_stream_close(1);
        assert!(member.st.lock().unwrap().ended);
        assert!(upload.entries.lock().unwrap().is_empty());
    }

    #[test]
    fn data_delivers_only_on_the_download_sid() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        let m = member(&sess, 7);
        s.st.lock().unwrap().open_test_stream(1, 7, 65_535);
        s.st.lock().unwrap().open_test_stream(3, 7, 65_535);
        s.entries.lock().unwrap().insert(
            7,
            Entry {
                half_closed: false,
                uuid: "u".into(),
                seq: 0,
                upload_id: 3,
                download_id: 1,
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: m.clone(),
            },
        );
        // DATA on the upload sid is credited but not delivered.
        handle_frame(&s, h2::DATA, 0, 3, b"nope").unwrap();
        assert!(m.st.lock().unwrap().q.is_empty());
        handle_frame(&s, h2::DATA, 0, 1, b"PONG").unwrap();
        {
            let st = m.st.lock().unwrap();
            assert_eq!(st.q.iter().copied().collect::<Vec<u8>>(), b"PONG");
        }
        // Tiny frames accumulate credit until the native half-window threshold.
        let st = s.st.lock().unwrap();
        let wus: Vec<_> = frames(&st.out)
            .into_iter()
            .filter(|f| f.0 == h2::WINDOW_UPDATE)
            .collect();
        assert!(wus.is_empty());
    }

    #[test]
    fn zero_length_data_emits_no_window_update() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        s.st.lock().unwrap().next_sid = 3; // stream 1 has already closed
        s.st.lock().unwrap().last_opened_sid = 1;
        handle_frame(&s, h2::DATA, h2::FLAG_END_STREAM, 1, &[]).unwrap();
        let st = s.st.lock().unwrap();
        assert!(st.out.is_empty(), "zero increment is PROTOCOL_ERROR");
    }

    #[test]
    fn stray_continuation_and_mid_block_headers_are_protocol_errors() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        s.st.lock().unwrap().open_test_stream(1, 7, 65_535);
        // CONTINUATION with no open block.
        assert!(handle_frame(&s, h2::CONTINUATION, h2::FLAG_END_HEADERS, 1, &[0x88]).is_err());
        // HEADERS while a block is pending.
        handle_frame(&s, h2::HEADERS, 0, 1, &[0x88]).unwrap();
        assert!(handle_frame(&s, h2::HEADERS, 0, 3, &[0x88]).is_err());
        // CONTINUATION on a different sid than the pending block.
        let s2 = sock(&sess);
        s2.st.lock().unwrap().open_test_stream(1, 7, 65_535);
        handle_frame(&s2, h2::HEADERS, 0, 1, &[0x88]).unwrap();
        assert!(handle_frame(&s2, h2::CONTINUATION, h2::FLAG_END_HEADERS, 3, &[0x88]).is_err());
    }

    #[test]
    fn end_stream_on_upload_sid_drains_packet_count() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        let m = member(&sess, 7);
        s.st.lock().unwrap().open_test_stream(3, 7, 65_535);
        s.st.lock().unwrap().streams.get_mut(&3).unwrap().local_end = true;
        s.entries.lock().unwrap().insert(
            7,
            Entry {
                half_closed: false,
                uuid: "u".into(),
                seq: 0,
                upload_id: -1,
                download_id: 1,
                upload_count: 1,
                upload_closing: true,
                upload_closed: false,
                download_closed: false,
                member: m.clone(),
            },
        );
        handle_frame(
            &s,
            h2::HEADERS,
            h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
            3,
            &[0x88],
        )
        .unwrap();
        let entries = s.entries.lock().unwrap();
        let e = &entries[&7];
        assert_eq!(e.upload_count, 0);
        assert!(e.upload_closed);
    }

    // ---- live loopback: real TLS + h2 peer ----------------------------

    /// The TLS-terminating minimal h2 server: accepts one conn, runs the
    /// rustls server side with `h2` ALPN, then speaks raw frames.
    struct Peer {
        io: rustls::StreamOwned<rustls::ServerConnection, TcpStream>,
        dec: hpack::Decoder,
    }
    use std::net::TcpStream;

    impl Peer {
        fn accept(l: &TcpListener) -> Peer {
            let (tcp, _) = l.accept().unwrap();
            let mut cfg = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(pem_der(LEAF_PEM)),
                        CertificateDer::from(pem_der(CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(pem_der(KEY_PEM)).expect("key"),
                )
                .expect("server tls");
            cfg.alpn_protocols = vec![b"h2".to_vec()];
            let conn = rustls::ServerConnection::new(Arc::new(cfg)).unwrap();
            let mut io = rustls::StreamOwned::new(conn, tcp);
            while io.conn.is_handshaking() {
                io.conn.complete_io(&mut io.sock).unwrap();
            }
            assert_eq!(io.conn.alpn_protocol(), Some(b"h2".as_ref()));
            io.sock
                .set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .unwrap();
            Peer {
                io,
                dec: hpack::Decoder::new(),
            }
        }

        fn read_exact(&mut self, n: usize) -> Vec<u8> {
            let mut b = vec![0u8; n];
            self.io.read_exact(&mut b).unwrap();
            b
        }

        /// `(type, flags, sid, payload)` — client SETTINGS ACK frames are
        /// skipped so each leg sees a deterministic stream.
        fn read_frame(&mut self) -> (u8, u8, u32, Vec<u8>) {
            loop {
                let head = self.read_exact(9);
                let len = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
                let payload = self.read_exact(len);
                let sid = u32::from_be_bytes([head[5], head[6], head[7], head[8]]) & 0x7fff_ffff;
                if head[3] == h2::SETTINGS && head[4] & h2::FLAG_ACK != 0 {
                    continue;
                }
                return (head[3], head[4], sid, payload);
            }
        }

        fn write_frame(&mut self, typ: u8, flags: u8, sid: u32, payload: &[u8]) {
            self.io
                .write_all(&h2::frame(typ, flags, sid, payload))
                .unwrap();
            self.io.flush().unwrap();
        }

        /// The handshake tail: server SETTINGS after the client banner.
        fn setup(&mut self) {
            assert_eq!(self.read_exact(24), h2::PREFACE);
            let (t, _, _, _) = self.read_frame();
            assert_eq!(t, h2::SETTINGS);
            let (t, _, sid, p) = self.read_frame();
            assert_eq!(t, h2::WINDOW_UPDATE);
            assert_eq!(sid, 0);
            assert_eq!(
                u32::from_be_bytes([p[0], p[1], p[2], p[3]]) & 0x7fff_ffff,
                CONN_WINDOW_BUMP
            );
            self.write_frame(h2::SETTINGS, 0, 0, &[]);
        }

        /// Read the next HEADERS block and decode its fields.
        fn read_headers(&mut self) -> (u32, u8, Vec<(String, String)>) {
            let mut block = Vec::new();
            let mut sid = 0;
            let mut flags = 0u8;
            loop {
                let (t, f, s, p) = self.read_frame();
                match t {
                    h2::HEADERS | h2::CONTINUATION => {
                        if t == h2::HEADERS {
                            sid = s;
                            flags = f;
                        } else {
                            assert_eq!(s, sid, "continuation sid");
                            if f & h2::FLAG_END_HEADERS != 0 {
                                flags |= h2::FLAG_END_HEADERS;
                            }
                        }
                        block.extend_from_slice(&p);
                        if f & h2::FLAG_END_HEADERS != 0
                            || (t == h2::CONTINUATION && flags & h2::FLAG_END_HEADERS != 0)
                        {
                            break;
                        }
                    }
                    _ => continue,
                }
            }
            let fields = self.dec.decode(&block).unwrap();
            (sid, flags, fields)
        }
    }

    fn loopback_srv(port: u16, mode: &str) -> Server {
        let mut s = srv();
        s.host = "127.0.0.1".into();
        s.port = port;
        s.mode = mode.into();
        // No pacing noise in the headers the peer decodes.
        s.obfs_param =
            r#"{"options":{"scMinPostsIntervalMs":0,"xPaddingBytes":0,"xPaddingObfsMode":false}}"#
                .into();
        s
    }

    /// `packet-up`: GET END_STREAM on the download stream, then each
    /// write becomes its own POST HEADERS + DATA END_STREAM stream.
    #[test]
    fn packet_up_member_loopback() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let s = loopback_srv(port, "packet-up");
        // `authority` passes non-IPv6 hosts through bare — no `:port`.
        let authority = "127.0.0.1".to_string();
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            let mut peer = Peer::accept(&listener);
            peer.setup();
            // Download GET — END_STREAM on HEADERS.
            let (sid, flags, fields) = peer.read_headers();
            assert_eq!(sid, 1);
            assert_ne!(flags & h2::FLAG_END_STREAM, 0);
            assert!(fields.iter().any(|(k, v)| k == ":method" && v == "GET"));
            assert!(
                fields
                    .iter()
                    .any(|(k, v)| k == ":authority" && v == &authority),
                "{fields:?}"
            );
            // `:status 200` (static index 8) — no END_STREAM yet.
            peer.write_frame(h2::HEADERS, h2::FLAG_END_HEADERS, sid, &[0x88]);
            // The member's write arrives as a POST stream of its own.
            let (psid, _, pfields) = peer.read_headers();
            assert_ne!(psid, sid);
            assert!(pfields.iter().any(|(k, v)| k == ":method" && v == "POST"));
            assert!(
                pfields
                    .iter()
                    .any(|(k, v)| k == "content-length" && v == "4"),
                "{pfields:?}"
            );
            let (t, f, dsid, data) = peer.read_frame();
            assert_eq!(t, h2::DATA);
            assert_eq!(dsid, psid);
            assert_eq!(&data, b"PING");
            assert_ne!(f & h2::FLAG_END_STREAM, 0);
            // Ack the packet POST, then deliver the download payload.
            peer.write_frame(
                h2::HEADERS,
                h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
                psid,
                &[0x88],
            );
            peer.write_frame(h2::DATA, h2::FLAG_END_STREAM, sid, b"PONG");
            peer
        });

        let mut member = sess.open().unwrap();
        member.write_all(b"PING").unwrap();
        let mut buf = [0u8; 16];
        let n = member.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"PONG");
        let _peer = handle.join().unwrap();
        drop(member);
        assert_eq!(sess.stream_count(), 0);
    }

    #[test]
    fn download_eof_h2_live_reader_ends_while_later_upload_remains_possible() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let session = XhttpSession::connect(&loopback_srv(
            listener.local_addr().unwrap().port(),
            "packet-up",
        ))
        .unwrap();
        let task = std::thread::spawn(move || {
            let mut peer = Peer::accept(&listener);
            peer.setup();
            let (download, _, _) = peer.read_headers();
            peer.write_frame(h2::HEADERS, h2::FLAG_END_HEADERS, download, &[0x88]);
            let (upload, _, _) = peer.read_headers();
            let (_, _, _, first) = peer.read_frame();
            assert_eq!(first, b"PING");
            peer.write_frame(
                h2::HEADERS,
                h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
                upload,
                &[0x88],
            );
            peer.write_frame(h2::DATA, h2::FLAG_END_STREAM, download, b"PONG");
            let (next, _, fields) = peer.read_headers();
            assert!(fields
                .iter()
                .any(|(k, v)| k == ":path" && v.ends_with("/1")));
            let (_, _, _, second) = peer.read_frame();
            assert_eq!(second, b"AFTER");
            peer.write_frame(
                h2::HEADERS,
                h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
                next,
                &[0x88],
            );
            peer
        });
        let mut member = session.open().unwrap();
        member.write_all(b"PING").unwrap();
        let mut body = [0; 4];
        member.read_exact(&mut body).unwrap();
        member.set_nonblocking(true).unwrap();
        // DATA delivery and its following close callback are separate events.
        // A nonblocking read may legitimately race between them; wait on the
        // actual member descriptor instead of assuming an immediate callback.
        let deadline = Instant::now() + crate::testscale::dur_secs(1);
        let mut fds = Vec::new();
        let eof = loop {
            match member.read(&mut [0; 1]) {
                Err(error)
                    if error.kind() == io::ErrorKind::WouldBlock && Instant::now() < deadline =>
                {
                    fds.clear();
                    member.poll_stream_set(&mut fds, true, false).unwrap();
                    let ms = deadline
                        .saturating_duration_since(Instant::now())
                        .as_millis()
                        .min(1000) as i32;
                    crate::poller::poll(&mut fds, ms.max(1)).unwrap();
                }
                result => break result,
            }
        };
        let upload = member.write_all(b"AFTER");
        let _peer = task.join().unwrap();
        assert_eq!(&body, b"PONG");
        assert!(matches!(eof, Ok(0)), "{eof:?}");
        upload.unwrap();
    }

    /// `stream-up`: GET + an open POST stream; member writes ride that
    /// POST's DATA without END_STREAM.
    #[test]
    fn stream_up_member_loopback() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let s = loopback_srv(port, "stream-up");
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            let mut peer = Peer::accept(&listener);
            peer.setup();
            // Download GET.
            let (gsid, flags, fields) = peer.read_headers();
            assert_eq!(gsid, 1);
            assert_ne!(flags & h2::FLAG_END_STREAM, 0);
            assert!(fields.iter().any(|(k, v)| k == ":method" && v == "GET"));
            peer.write_frame(h2::HEADERS, h2::FLAG_END_HEADERS, gsid, &[0x88]);
            // The long-lived upload POST — no END_STREAM.
            let (psid, flags, pfields) = peer.read_headers();
            assert_ne!(psid, gsid);
            assert_eq!(flags & h2::FLAG_END_STREAM, 0);
            assert!(pfields.iter().any(|(k, v)| k == ":method" && v == "POST"));
            peer.write_frame(h2::HEADERS, h2::FLAG_END_HEADERS, psid, &[0x88]);
            // Member payload → DATA on the POST sid, stream stays open.
            let (t, f, dsid, data) = peer.read_frame();
            assert_eq!(t, h2::DATA);
            assert_eq!(dsid, psid);
            assert_eq!(&data, b"PING");
            assert_eq!(f & h2::FLAG_END_STREAM, 0);
            peer.write_frame(h2::DATA, h2::FLAG_END_STREAM, gsid, b"PONG");
            peer
        });

        let mut member = sess.open().unwrap();
        member.write_all(b"PING").unwrap();
        let mut buf = [0u8; 16];
        let n = member.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"PONG");
        let _peer = handle.join().unwrap();
        drop(member);
        assert_eq!(sess.stream_count(), 0);
    }

    /// `stream-one`: one POST stream carries both directions; its sid is
    /// both uploadId and downloadId.
    #[test]
    fn stream_one_member_loopback() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let s = loopback_srv(port, "stream-one");
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            let mut peer = Peer::accept(&listener);
            peer.setup();
            // Exactly one HEADERS — the POST, no GET stream exists.
            let (psid, flags, fields) = peer.read_headers();
            assert_eq!(psid, 1);
            assert_eq!(flags & h2::FLAG_END_STREAM, 0);
            assert!(fields.iter().any(|(k, v)| k == ":method" && v == "POST"));
            peer.write_frame(h2::HEADERS, h2::FLAG_END_HEADERS, psid, &[0x88]);
            let (t, f, dsid, data) = peer.read_frame();
            assert_eq!(t, h2::DATA);
            assert_eq!(dsid, psid);
            assert_eq!(&data, b"PING");
            assert_eq!(f & h2::FLAG_END_STREAM, 0);
            // Response DATA on the same stream.
            peer.write_frame(h2::DATA, h2::FLAG_END_STREAM, psid, b"PONG");
            peer
        });

        let mut member = sess.open().unwrap();
        member.write_all(b"PING").unwrap();
        let mut buf = [0u8; 16];
        let n = member.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"PONG");
        let _peer = handle.join().unwrap();
        drop(member);
        assert_eq!(sess.stream_count(), 0);
    }

    /// Session kill surfaces the reason to member readers —
    /// `muxSessionDidDisconnect:`.
    #[test]
    fn session_kill_fails_member_reads() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let m = member(&sess, 7);
        sess.st.lock().unwrap().map.insert(7, Member::H2(m.clone()));
        let (_rd, wr) = crate::mux_cool::wake_pair().unwrap();
        let mut stream = Xh2MemberStream::new(m.clone(), _rd);
        drop(wr);
        sess.kill("test teardown");
        let mut buf = [0u8; 8];
        let e = stream.read(&mut buf).unwrap_err();
        assert_eq!(e.to_string(), "test teardown");
        assert_eq!(sess.stream_count(), 0);
    }

    /// Perf leg (`--ignored`): 8 MiB up then 8 MiB echoed down through
    /// the stream-one dialect on a live TLS+h2 peer. The server
    /// advertises a large conn+stream window so the client's outbound
    /// flows without stalling, then echoes each inbound DATA frame.
    #[test]
    #[ignore]
    fn perf_stream_one_throughput() {
        const TOTAL: usize = 8 * 1024 * 1024;
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let s = loopback_srv(port, "stream-one");
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            let mut peer = Peer::accept(&listener);
            peer.setup();
            // stream-one → one POST, no END_STREAM — both directions
            // share the sid.
            let (sid, flags, fields) = peer.read_headers();
            assert!(fields.iter().any(|(k, v)| k == ":method" && v == "POST"));
            assert_eq!(flags & h2::FLAG_END_STREAM, 0);
            // Refill the client's outbound windows for the whole ramp.
            peer.write_frame(h2::WINDOW_UPDATE, 0, 0, &(8 * 1024 * 1024u32).to_be_bytes());
            peer.write_frame(
                h2::WINDOW_UPDATE,
                0,
                sid,
                &(8 * 1024 * 1024u32).to_be_bytes(),
            );
            peer.write_frame(h2::HEADERS, h2::FLAG_END_HEADERS, sid, &[0x88]);
            let mut echoed = 0usize;
            while echoed < TOTAL {
                let (t, f, fsid, payload) = peer.read_frame();
                match t {
                    h2::DATA if fsid == sid => {
                        let _ = f;
                        peer.write_frame(h2::DATA, 0, sid, &payload);
                        echoed += payload.len();
                    }
                    // Ack the client's keepalive ping; consume its
                    // WINDOW_UPDATEs silently (we don't enforce window).
                    h2::PING if f & h2::FLAG_ACK == 0 => {
                        peer.write_frame(h2::PING, h2::FLAG_ACK, 0, &payload);
                    }
                    _ => {}
                }
            }
            peer
        });

        let t0 = Instant::now();
        let mut member = sess.open().unwrap();
        let mut wr = member.dup().unwrap();
        // `wr` rides back out of the thread — a member-stream Drop
        // closes the shared member, so it must outlive the read loop.
        let writer = std::thread::spawn(move || {
            let buf = vec![0xcdu8; 32 * 1024];
            let mut sent = 0usize;
            while sent < TOTAL {
                wr.write_all(&buf).unwrap();
                sent += buf.len();
            }
            (sent, wr)
        });
        let mut buf = vec![0u8; 32 * 1024];
        let mut got = 0usize;
        while got < TOTAL {
            let n = member.read(&mut buf).unwrap();
            assert!(n > 0, "member eof at {got}");
            assert!(buf[..n].iter().all(|&b| b == 0xcd), "corrupt echo at {got}");
            got += n;
        }
        let (sent, _wr) = writer.join().unwrap();
        let secs = t0.elapsed().as_secs_f64();
        eprintln!(
            "xhttp h2 perf [stream-one]: {} up + {} down in {:.2}s = {:.2} MB/s",
            sent,
            got,
            secs,
            (sent + got) as f64 / secs / 1e6
        );
        let _peer = handle.join().unwrap();
    }
}
