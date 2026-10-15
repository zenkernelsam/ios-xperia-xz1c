//! `DLWXHTTP3Socket` — the shared QUIC/nghttp3 transport `obfs=xhttp` uses
//! when `DLWXHTTPConfig.httpVersion == 3` (`alpn` resolves to "h3"). Like the
//! h2 sibling, every member binds to a pooled socket; the transport is one
//! QUIC conn carrying HTTP/3 control+QPACK unidirectional streams plus one
//! bidi stream per request, with an optional paired download-side conn when
//! the config's `download*` endpoint knobs are set.
//!
//! Wire contract recovered from the binary:
//!
//!   - `setupQuic` (0x1001c4d20): ALPN "h3"; SNI = `downloadServerName` on
//!     the download side else `peer`(sni) else host; keepalive =
//!     `hKeepAlivePeriod` if >= 5s else 30; transport params — stream
//!     windows ~0x20000, max UDP payload 1200, `quicVersion` = 1.
//!   - `setupHTTP3` (0x1001c5b48): three client unidirectional streams —
//!     control (0x00, carrying our SETTINGS: QPACK_MAX_TABLE_CAPACITY=4096,
//!     QPACK_BLOCKED_STREAMS=100), QPACK encoder (0x02), QPACK decoder
//!     (0x03); `h3Ready` once bound; `maybeHandshakeQueueStreams` requires
//!     h3Ready on self and on the download-side socket when split.
//!   - `openWithStreamId:` (0x1001c73d8): `DLWXHTTPMapEntry` +
//!     `generateSessionId` uuid; `reuseTimes++`; stream-one → open bidi +
//!     POST headers (`grpcHeader=1`, no sessionId/seq) →
//!     `downloadId = uploadId = sid`; packet-up AND stream-up →
//!     `submitDownloadRequestForEntry:` (GET uuid, `:authority` =
//!     `downloadAuthority`) on `downloadSocket ?? self` → `downloadId`.
//!     Stream-up's POST is lazy (first write).
//!   - `writeData:streamId:number:` → `DLWXHTTPWritePacket`s on
//!     `writeQueue`; `maybeDequeueWrite` pops one `currentWrite` at a time
//!     into `doWriteData` (0x1001c8088): stream-one →
//!     `nghttp3_conn_resume_stream(downloadId)`; `uploadId != -1` →
//!     `resume_stream(uploadId)`; else open bidi + `submit_request` of
//!     `requestWithMethod:`(uplinkMethod, uuid, seq++ packet-up only,
//!     body, `grpcHeader = !isPacketUp`) — stream-up records `uploadId`.
//!     `open_bidi` failure `-206` (stream limit) → `flags |= 0x100` and
//!     the write waits; other failures → `submit headers error` kill.
//!   - `read_data` provider (sub_1001C7AAC): serves `currentWrite`'s
//!     buffer; `isPacketUp` → EOF flag on the DATA (each packet POST ends
//!     with FIN); hands the buffer then `notifyDidWriteData`.
//!   - `notifyDidWriteData` (0x1001c8b24): `currentWrite` → `ackQueue`;
//!     >= 0x41 outstanding → write backpressure (member bytes stop);
//!     `notifyAckWriteWithLength:` (0x1001c8c80) drains acked lengths;
//!     <= 0x3f resumes dequeueing.
//!   - Callbacks (nghttp3 table off_1007E8C48): `recv_data`
//!     (sub_1001C96F0) delivers only when `downloadSide || downloadSocket
//!     == nil` and `sid == entry.downloadId`; `recv_header`
//!     (sub_1001C9934) disconnects the member when `:status != "200"`;
//!     `end_headers` (sub_1001C9ACC) clears stream user data when the
//!     entry is an orphan (`uploadId == -1 && downloadId != sid`);
//!     `stream_close` (sub_1001C9548): downloadSide → `downloadId match →
//!     downloadClosed`; upload conn with a download socket →
//!     `uploadId == sid || uploadId == -1 → uploadClosed`; single conn →
//!     `closeStreamId:`; `isClosed` → `didDisconnectWithStreamId:`.
//!   - `closeWithStreamId:` (0x1001c7df0): closes the download stream
//!     when it differs from the upload stream (`downloadSocket ?? self`),
//!     then the upload stream when open; removes the entry.
//!   - `isAvailable`/`isH3HealthyForReuse` (0x1001c6a4c/0x1001c69c0):
//!     super checks + packet-up additionally requires ingress idle <
//!     `h3KeepAliveInterval` on self and the download socket.
//!   - `reconnectWithReason:` (0x1001c5e28): transport-level death →
//!     `tries > 1` → `closeWithReason`; else `tries++` + `start` again.
//!
//! The engine is quinn-proto (`crate::quic::Quic`) plus `crate::h3`'s
//! frame/QPACK layer — the clone of the binary's embedded ngtcp2+nghttp3
//! stack. Shared Bytes extents let QUIC retain payloads without another
//! copy. Acceptance publishes didWrite; the byte charge and native ACK
//! gate remain until QUIC releases the last slice after ACK or reset.

mod control;
mod message;
mod receive;

use crate::h3;
use crate::io_util::Stream;
use crate::quic::Quic;
use crate::xhttp::send::{self, WritePlan};
use crate::xhttp::{request_with, Member, XhttpRequest, XhttpSession};
use bytes::Bytes;
use quinn_proto::StreamId;
use std::cell::Cell;
use std::collections::{BTreeMap, HashMap, HashSet, VecDeque};
use std::io::{self, Read, Write};
use std::sync::atomic::{AtomicBool, AtomicU32, AtomicUsize, Ordering};
use std::sync::{Arc, Condvar, Mutex, OnceLock, Weak};
use std::time::{Duration, Instant};

/// `ngtcp2` handshake ceiling — mirrors `setupQuic`'s 10s handshake timeout.
const HANDSHAKE_TIMEOUT: Duration = Duration::from_secs(10);
/// `notifyDidWriteData` — suspend member writes at >= 0x41 ack-queued packets.
const ACK_HIGH: usize = 0x41;
/// `notifyAckWriteWithLength` — resume dequeueing at <= 0x3f.
const ACK_LOW: usize = 0x3f;
/// `ngtcp2_conn_open_bidi_stream` stream-limit error → `flags |= 0x100`.
/// Retry opportunistically each pump cycle (open credit re-appears on
/// `StreamEvent::Available`, which the retry also covers).
const ST_BLOCKED: u32 = 0x100;

// ---------------------------------------------------------------------------
// `H3Pool` — the `DLWXHTTPSession` `lmap`/`map`/`queueStreamIds` for h3.
// ---------------------------------------------------------------------------

pub(crate) struct H3Pool {
    pub sockets: VecDeque<Arc<Xhttp3Socket>>,
    pub sock_of: HashMap<u32, Arc<Xhttp3Socket>>,
    pub queued: Vec<u32>,
    next_socket_id: u16,
}

impl H3Pool {
    pub fn new() -> Self {
        H3Pool {
            sockets: VecDeque::new(),
            sock_of: HashMap::new(),
            queued: Vec::new(),
            next_socket_id: 0,
        }
    }
}

// ---------------------------------------------------------------------------
// `DLWXHTTPMapEntry` — same shape as the h2 map entry (`uploadCount` stays
// 0 on h3 — the binary never increments it here, which is why a single
// packet-POST close flips `uploadClosed` on the upload conn).
// ---------------------------------------------------------------------------

struct Entry {
    uuid: String,
    seq: u32,
    upload_id: Option<StreamId>,
    download_id: Option<StreamId>,
    upload_count: u32,
    upload_closing: bool,
    upload_closed: bool,
    download_closed: bool,
    member: Arc<Xh3Member>,
}

impl Entry {
    fn is_closed(&self) -> bool {
        self.download_closed && self.upload_closed
    }

    /// `closeStreamId:` — single-conn bookkeeping (0x100032eac).
    fn close_stream_id(&mut self, sid: StreamId) -> bool {
        if self.download_id == Some(sid) {
            self.download_closed = true;
        } else if self.upload_count > 0 {
            self.upload_count -= 1;
            if self.upload_count > 0 || !self.upload_closing {
                return self.is_closed();
            }
            self.upload_closed = true;
            return self.is_closed();
        }
        if self.upload_id == Some(sid) || self.upload_id.is_none() {
            self.upload_closed = true;
        }
        self.is_closed()
    }
}

// ---------------------------------------------------------------------------
// `Xh3Member` — the member-facing half of an h3 map entry.
// ---------------------------------------------------------------------------

#[derive(Default)]
struct Xh3MemberSt {
    q: VecDeque<receive::Chunk>,
    queued_bytes: usize,
    read_signaled: bool,
    ended: bool,
    err: Option<String>,
    opened: bool,
}

pub(crate) struct Xh3Member {
    sess: Arc<XhttpSession>,
    id: u32,
    st: Mutex<Xh3MemberSt>,
    cv: Condvar,
    received: Arc<AtomicUsize>,
    wake_wr: std::net::UdpSocket,
    closed: AtomicBool,
    nb: AtomicBool,
    socket: OnceLock<Weak<Xhttp3Socket>>,
    writable: Arc<Condvar>,
    #[cfg(test)]
    wait_probe: OnceLock<std::sync::mpsc::Sender<send::Condition>>,
}

impl Xh3Member {
    fn signal_read(&self, state: &mut Xh3MemberSt) {
        if !state.read_signaled {
            state.read_signaled = matches!(self.wake_wr.send(&[0]), Ok(1));
        }
    }

    fn deliver_chunk(&self, chunk: receive::Chunk) {
        let mut state = self.st.lock().unwrap();
        if self.closed.load(Ordering::Acquire) || state.ended || state.err.is_some() {
            return;
        }
        state.queued_bytes += chunk.remaining().len();
        state.q.push_back(chunk);
        self.signal_read(&mut state);
        drop(state);
        self.cv.notify_all();
    }

    #[cfg(test)]
    fn deliver(&self, data: &[u8]) {
        if data.is_empty() {
            return;
        }
        let quota = Arc::new(receive::Quota::default());
        let credit = quota.reserve(&self.received, data.len()).unwrap();
        self.deliver_chunk(receive::Chunk::new(data.to_vec(), credit));
    }

    /// `muxSession:didDisconnectWithStreamId:` — drain-then-EOF.
    fn eof(&self) {
        #[cfg(debug_assertions)]
        if std::env::var_os("SC_XHTTP_TRACE").is_some() {
            eprintln!(
                "[xhttp3] member={} EOF local_closed={}",
                self.id,
                self.closed.load(Ordering::SeqCst)
            );
        }
        {
            let mut state = self.st.lock().unwrap();
            state.ended = true;
            self.signal_read(&mut state);
        }
        self.cv.notify_all();
    }

    pub(crate) fn fail(&self, reason: &str) {
        #[cfg(debug_assertions)]
        if std::env::var_os("SC_XHTTP_TRACE").is_some() {
            eprintln!("[xhttp3] member={} failure={reason}", self.id);
        }
        {
            let mut st = self.st.lock().unwrap();
            st.ended = true;
            st.err = Some(reason.to_string());
            self.closed.store(true, Ordering::Release);
            self.signal_read(&mut st);
        }
        if let Ok(socket) = self.upload_socket() {
            let mut state = socket.st.lock().unwrap();
            state.send.fail(self.id, false, 0, 0);
            let room = !state.write_blocked;
            state.send.notify(room);
        }
        self.cv.notify_all();
    }

    pub(crate) fn mark_closed(&self) {
        self.closed.store(true, Ordering::SeqCst);
        self.eof();
    }

    fn upload_socket(&self) -> io::Result<Arc<Xhttp3Socket>> {
        self.socket
            .get()
            .and_then(Weak::upgrade)
            .ok_or_else(send::broken)
    }

    fn wait_write<T>(
        &self,
        socket: &Xhttp3Socket,
        condition: send::Condition,
        mut operation: impl FnMut(&mut H3St) -> io::Result<T>,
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
        socket: &Xhttp3Socket,
        data: &[u8],
        plan: WritePlan,
    ) -> io::Result<usize> {
        let result = self.wait_write(socket, send::Condition::Capacity(plan.charge), |state| {
            let room = !state.write_blocked;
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

/// The `Stream` impl — same shape as `Xh2MemberStream`.
pub(crate) struct Xh3MemberStream {
    core: Arc<Xh3Member>,
    wake_rd: std::net::UdpSocket,
    owner: Arc<MemberOwner>,
    write_wake: OnceLock<Arc<send::Wake>>,
    write_need: usize,
    flush_target: Cell<Option<u64>>,
}

struct MemberOwner {
    core: Weak<Xh3Member>,
}

impl Drop for MemberOwner {
    fn drop(&mut self) {
        if let Some(core) = self.core.upgrade() {
            core.sess.close_member(core.id);
        }
    }
}

impl Xh3MemberStream {
    fn drain_wake(&self) {
        let mut b = [0u8; 64];
        while self.wake_rd.recv(&mut b).is_ok() {}
    }
}

impl Read for Xh3MemberStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let core = &self.core;
        let mut st = core.st.lock().unwrap();
        loop {
            let mut copied = 0;
            while copied < buf.len() {
                let Some(chunk) = st.q.front_mut() else { break };
                let n = chunk.remaining().len().min(buf.len() - copied);
                buf[copied..copied + n].copy_from_slice(&chunk.remaining()[..n]);
                chunk.offset += n;
                let exhausted = chunk.remaining().is_empty();
                copied += n;
                st.queued_bytes -= n;
                if exhausted {
                    st.q.pop_front();
                }
            }
            if st.q.capacity() > 4 && st.q.len() * 4 < st.q.capacity() {
                let capacity = st.q.len().max(4);
                st.q.shrink_to(capacity);
            }
            if copied != 0 {
                // Keep a level-triggered read indication while data or EOF
                // remains. Partial reads must not consume the sole wakeup.
                if st.q.is_empty() && !st.ended && st.err.is_none() {
                    self.drain_wake();
                    st.read_signaled = false;
                }
                return Ok(copied);
            }
            if let Some(reason) = st.err.clone() {
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if st.ended {
                return Ok(0);
            }
            if core.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = core.cv.wait(st).unwrap();
        }
    }
}

impl Xh3MemberStream {
    fn new(core: Arc<Xh3Member>, wake_rd: std::net::UdpSocket) -> Self {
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
                    let room = !state.write_blocked;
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

impl Write for Xh3MemberStream {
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

impl Stream for Xh3MemberStream {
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
            let room = !state.write_blocked;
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

impl Drop for Xh3MemberStream {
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
// `Xhttp3Socket` — one QUIC conn + the nghttp3-engine equivalent state.
// ---------------------------------------------------------------------------

/// Member → pump work item (`Ops` ride the socket's queue + kick).
enum Op {
    /// `openWithStreamId:` — insert the entry + per-mode submissions.
    Open(u32),
    /// `submitDownloadRequestForEntry:` — GET stream on THIS socket
    /// (the upload socket routes here when split).
    Get(u32),
    /// `closeWithStreamId:`.
    Close(u32),
    /// `nghttp3_conn_close_stream` on THIS socket — the download reset a
    /// split upload conn requests on its paired download conn.
    CloseStream(StreamId),
    RejectStream(StreamId),
}

/// One outbound extent on a request stream — a serialized HEADERS and/or
/// DATA frame block plus an optional FIN. `tag` joins the extent to an
/// `ack_q` entry so stream-mode packets retire on full acceptance.
struct SendChunk {
    data: Bytes,
    off: usize,
    fin: bool,
    tag: u64,
}

/// What kind of packet an `ack_q` entry tracks — drives when it retires.
#[derive(PartialEq, Debug)]
enum AckKind {
    /// packet-up POST: retires when the request stream's send side is
    /// `Finished`/`Stopped` (the real-ACK equivalent).
    Packet,
    /// stream-one/stream-up extent: also retained through QUIC ACK/reset.
    Stream,
}

struct AckEnt {
    sid: StreamId,
    member: u32,
    tag: u64,
    kind: AckKind,
    part: u64,
    bytes: Bytes,
    accepted: bool,
}

/// Per-request-stream inbound parser state — DATA payloads stream through
/// chunk-at-a-time (nghttp3's `recv_data` fires per extent, not per frame).
struct ReqSt {
    buf: Vec<u8>,
    /// Parsed frame header awaiting its full payload (non-DATA frames).
    cur: Option<(u64, u64)>,
    /// Remaining bytes of an in-flight DATA frame payload.
    data_rem: u64,
    message: message::Response,
    message_failed: bool,
    headers_blocked: bool,
    header_prefix: Option<h3::qpack::FieldPrefix>,
    prefix_state: h3::qpack::PrefixState,
    header_offset: usize,
    recv_ended: bool,
    send_ended: bool,
}

impl ReqSt {
    fn new() -> Self {
        ReqSt {
            buf: Vec::new(),
            cur: None,
            data_rem: 0,
            message: message::Response::default(),
            message_failed: false,
            headers_blocked: false,
            header_prefix: None,
            prefix_state: h3::qpack::PrefixState::default(),
            header_offset: 0,
            recv_ended: false,
            send_ended: false,
        }
    }
}

struct AcceptedWrite {
    member: u32,
    data: Vec<u8>,
    plan: WritePlan,
    reservation: send::Reservation,
    close: bool,
}

struct BlockedSection {
    sid: StreamId,
    prefix: h3::qpack::FieldPrefix,
}

struct H3St {
    receive: Arc<receive::Quota>,
    paused_reads: HashSet<StreamId>,
    #[cfg(test)]
    read_pause_probe: Option<std::sync::mpsc::Sender<StreamId>>,
    accepted: VecDeque<AcceptedWrite>,
    send: send::Budget,
    ops: VecDeque<Op>,
    /// `writeQueue` — `DLWXHTTPWritePacket`s awaiting `maybeDequeueWrite`.
    write_q: VecDeque<(u32, Vec<u8>, u64, bool)>,
    /// `currentWrite` — the packet `doWriteData` is serving.
    current: Option<(u32, Vec<u8>, u64, bool)>,
    /// `ackQueue` — writes handed to the engine awaiting their ack.
    ack_q: VecDeque<AckEnt>,
    /// `writeBlocked` — `setAcceptBytesEnabled(false)` equivalent.
    write_blocked: bool,
    next_tag: u64,
    // Submit sequenced POST streams to QUIC in creation order. Hash-map
    // traversal can overrun the peer's finite out-of-order packet buffer.
    send_bufs: BTreeMap<StreamId, VecDeque<SendChunk>>,
    req: HashMap<StreamId, ReqSt>,
    /// Ops parked on `-206` stream-limit (`flags |= 0x100`) — re-injected
    /// into `ops` each pump cycle until open credit reappears.
    retry: VecDeque<Op>,
    /// `stream_user_data` — QUIC sid → member id.
    sid_member: HashMap<StreamId, u32>,
    /// Peer uni streams not yet type-classified.
    uni_pending: HashMap<StreamId, Vec<u8>>,
    /// Peer uni stream → H3 stream type once classified.
    uni_role: HashMap<StreamId, u64>,
    control: control::Parser,
    peer_uni_seen: u8,
    decoder_input: Vec<u8>,
    encoder_work: usize,
    got_peer_settings: bool,
    enc_buf: Vec<u8>,
    qpdec: h3::qpack::Decoder,
    /// Field blocks stashed on `insert_count` (blocked streams).
    blocked: VecDeque<BlockedSection>,
    /// Insertions already covered by decoder acknowledgments/increments.
    qp_known_received: u64,
    /// Our decoder-stream outbound bytes (section acks).
    dec_out: Vec<u8>,
    dec_sid: Option<StreamId>,
    ctrl_sid: Option<StreamId>,
    enc_sid: Option<StreamId>,
    goaway: bool,
    dead: Option<String>,
    protocol_error: Option<u64>,
    flags: u32,
    reuse_times: u64,
    last_ingress: Instant,
    rx_seen: u64,
}

pub(crate) struct Xhttp3Socket {
    sess: Arc<XhttpSession>,
    id: u16,
    download_side: bool,
    parent: Option<Weak<Xhttp3Socket>>,
    download_sock: Mutex<Option<Arc<Xhttp3Socket>>>,
    entries: Arc<Mutex<HashMap<u32, Entry>>>,
    st: Mutex<H3St>,
    kick_wr: Mutex<Option<std::net::UdpSocket>>,
    closed: AtomicBool,
    h3ready: AtomicBool,
    read_ready: AtomicBool,
    handshaked: AtomicBool,
    /// `tries` — `reconnectWithReason:` retry counter.
    tries: AtomicU32,
    /// Member-write backpressure wake (`setAcceptBytesEnabled`).
    packet_overhead: usize,
    start_time: Instant,
    max_concurrency: u32,
    c_max_reuse_times: u32,
    h_max_request_times: u32,
    h_max_reusable_secs: u32,
}

impl Xhttp3Socket {
    fn new(
        sess: Arc<XhttpSession>,
        id: u16,
        download_side: bool,
        parent: Option<Weak<Xhttp3Socket>>,
        entries: Option<Arc<Mutex<HashMap<u32, Entry>>>>,
    ) -> Self {
        let (mc, crt, hrt, hrs) = (
            sess.cfg.xmux.max_concurrency.rand(),
            sess.cfg.xmux.c_max_reuse_times.rand(),
            sess.cfg.xmux.h_max_request_times.rand(),
            sess.cfg.xmux.h_max_reusable_secs.rand(),
        );
        let packet_overhead = send::packet_header_budget(&sess.cfg);
        Xhttp3Socket {
            sess,
            id,
            download_side,
            parent,
            download_sock: Mutex::new(None),
            entries: entries.unwrap_or_else(|| Arc::new(Mutex::new(HashMap::new()))),
            st: Mutex::new(H3St {
                receive: Arc::new(receive::Quota::default()),
                paused_reads: HashSet::new(),
                #[cfg(test)]
                read_pause_probe: None,
                accepted: VecDeque::new(),
                send: send::Budget::default(),
                ops: VecDeque::new(),
                write_q: VecDeque::new(),
                current: None,
                ack_q: VecDeque::new(),
                write_blocked: false,
                next_tag: 1,
                send_bufs: BTreeMap::new(),
                req: HashMap::new(),
                retry: VecDeque::new(),
                sid_member: HashMap::new(),
                uni_pending: HashMap::new(),
                uni_role: HashMap::new(),
                control: control::Parser::default(),
                peer_uni_seen: 0,
                decoder_input: Vec::new(),
                encoder_work: 0,
                got_peer_settings: false,
                enc_buf: Vec::new(),
                qpdec: h3::qpack::Decoder::new(),
                blocked: VecDeque::new(),
                qp_known_received: 0,
                dec_out: Vec::new(),
                dec_sid: None,
                ctrl_sid: None,
                enc_sid: None,
                goaway: false,
                dead: None,
                protocol_error: None,
                flags: 0,
                reuse_times: 0,
                last_ingress: Instant::now(),
                rx_seen: 0,
            }),
            kick_wr: Mutex::new(None),
            closed: AtomicBool::new(false),
            h3ready: AtomicBool::new(false),
            read_ready: AtomicBool::new(false),
            handshaked: AtomicBool::new(false),
            tries: AtomicU32::new(0),
            packet_overhead,
            start_time: Instant::now(),
            max_concurrency: mc,
            c_max_reuse_times: crt,
            h_max_request_times: hrt,
            h_max_reusable_secs: hrs,
        }
    }

    /// `hKeepAlivePeriod` >= 5s else 30 — the effective QUIC keepalive and
    /// `h3KeepAliveInterval` (0x1001c4d20 transport-params branch).
    fn keepalive_secs(&self) -> u64 {
        let ka = self.sess.cfg.xmux.h_keep_alive_period;
        if ka >= 5 {
            ka
        } else {
            30
        }
    }

    pub(crate) fn kick(&self) {
        if let Some(w) = self.kick_wr.lock().unwrap().as_ref() {
            let _ = w.send(&[0]);
        }
    }

    /// `-[DLWXHTTPSocket isAvailable]` + `isH3HealthyForReuse` for packet-up
    /// (0x1001c6a4c).
    fn is_available(&self) -> bool {
        if self.closed.load(Ordering::SeqCst) {
            return false;
        }
        let st = self.st.lock().unwrap();
        if st.dead.is_some() || st.goaway {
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
        if self.sess.cfg.is_packet_up() {
            if !self.is_h3_healthy_locked(&st) {
                return false;
            }
            if let Some(dl) = self.download_sock.lock().unwrap().as_ref() {
                if !dl.is_h3_healthy() {
                    return false;
                }
            }
        }
        true
    }

    /// `isH3HealthyForReuse` (0x1001c69c0): closed → 0; not h3-ready → 1;
    /// dead engine → 0; else ingress idle < `h3KeepAliveInterval`.
    fn is_h3_healthy(&self) -> bool {
        if self.closed.load(Ordering::SeqCst) {
            return false;
        }
        if !self.h3ready.load(Ordering::SeqCst) {
            return true;
        }
        let st = self.st.lock().unwrap();
        self.is_h3_healthy_locked(&st)
    }

    fn is_h3_healthy_locked(&self, st: &H3St) -> bool {
        if st.dead.is_some() {
            return false;
        }
        st.last_ingress.elapsed().as_secs() < self.keepalive_secs()
    }

    /// `start` (0x1001c6b2c): UDP socket + `setupQuic` + pump thread, then
    /// the download-side pairing (`hasDownloadEndpoint && !isStreamOne`).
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
        // `DLWQuicSocket connectWithAddress4:address6:` — QUIC connects
        // only the IPv4-preferred family, no race.
        let remote = crate::dns_tunnel::resolve_udp_dial(host.as_str(), port)?;
        // SNI: `downloadServerName` when set on the download side, then the
        // configured peer name, then the server host (`setupQuic`).
        let dsn = if self.download_side {
            sess.cfg.download_server_name.as_str()
        } else {
            ""
        };
        let sni = if !dsn.is_empty() {
            dsn.to_string()
        } else if !srv.sni.is_empty() {
            srv.sni.clone()
        } else {
            srv.host.clone()
        };
        let mut tls = if srv.allow_insecure {
            crate::tls::insecure_config()
        } else if let Some(pin) = srv.pin_sha256() {
            rustls::ClientConfig::builder()
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(crate::tls::PinVerify::new(pin)))
                .with_no_client_auth()
        } else {
            rustls::ClientConfig::builder()
                .with_root_certificates(crate::tls::public_roots())
                .with_no_client_auth()
        };
        // `setupQuic` hardcodes the ALPN to "h3".
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let ka = self.keepalive_secs();
        let q = Quic::new(
            remote,
            &sni,
            Arc::new(tls),
            crate::quic::transport_config_h3(ka, &srv.proto),
        )?;
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair()?;
        *self.kick_wr.lock().unwrap() = Some(kick_wr);
        let c = self.clone();
        std::thread::Builder::new()
            .name("xhttp3-pump".into())
            .spawn(move || h3_pump(q, kick_rd, c))?;
        if !self.download_side && sess.cfg.has_download_endpoint() && !sess.cfg.is_stream_one() {
            // `setMap:` — the pair shares one entry map.
            let dl = Xhttp3Socket::new(
                sess.clone(),
                0,
                true,
                Some(Arc::downgrade(self)),
                Some(self.entries.clone()),
            );
            let dl = Arc::new(dl);
            *self.download_sock.lock().unwrap() = Some(dl.clone());
            if let Err(e) = dl.start() {
                self.kill();
                return Err(e);
            }
        }
        Ok(())
    }

    fn part_charge(&self, bytes: usize) -> usize {
        send::part_charge(&self.sess.cfg, self.packet_overhead, bytes)
    }

    fn write_plan(&self, size: usize) -> io::Result<WritePlan> {
        send::write_plan(&self.sess.cfg, self.packet_overhead, size)
    }

    fn attach(&self, member: &Arc<Xh3Member>, socket: &Arc<Self>) {
        let _ = member.socket.set(Arc::downgrade(socket));
        self.st
            .lock()
            .unwrap()
            .send
            .attach(member.id, member.writable.clone());
    }

    fn process_accepted(&self) {
        let mut st = self.st.lock().unwrap();
        loop {
            let index = st.accepted.iter().position(|write| {
                st.send
                    .accounts
                    .get(&write.member)
                    .is_none_or(|a| a.ready || a.failed || a.detached)
            });
            let Some(write) = index.and_then(|i| st.accepted.remove(i)) else {
                break;
            };
            if st
                .send
                .accounts
                .get(&write.member)
                .is_none_or(|a| a.failed || a.detached)
            {
                for part in write.reservation.first_part
                    ..write.reservation.first_part + write.reservation.parts as u64
                {
                    st.send.cancel_part(part, 0, 0);
                }
                continue;
            }
            if write.plan.parts == 1 {
                st.write_q.push_back((
                    write.member,
                    write.data,
                    write.reservation.first_part,
                    write.close,
                ));
            } else {
                for (index, bytes) in write.data.chunks(write.plan.packet_size).enumerate() {
                    st.write_q.push_back((
                        write.member,
                        bytes.to_vec(),
                        write.reservation.first_part + index as u64,
                        false,
                    ));
                }
            }
        }
        let room = !st.write_blocked;
        st.send.notify(room);
    }

    /// `closeWithStreamId:` (0x1001c7df0) — queued onto the pump so stream
    /// teardown happens on the engine thread.
    pub(crate) fn close_stream(self: &Arc<Self>, id: u32) {
        if self.closed.load(Ordering::SeqCst) {
            return;
        }
        {
            let mut st = self.st.lock().unwrap();
            st.send.fail(id, true, 0, 0);
            st.accepted.retain(|write| write.member != id);
            st.write_q.retain(|write| write.0 != id);
            if st.current.as_ref().is_some_and(|write| write.0 == id) {
                st.current = None;
            }
            st.ops.push_back(Op::Close(id));
            let room = !st.write_blocked;
            st.send.notify(room);
        }
        self.kick();
    }

    /// `reconnectWithReason:` (0x1001c5e28) — `tries > 1` →
    /// `closeWithReason` (session kill); else `reconnect` (fresh conn).
    fn conn_gone(self: &Arc<Self>, reason: String) {
        #[cfg(debug_assertions)]
        if std::env::var_os("SC_XHTTP_TRACE").is_some() {
            eprintln!("[xhttp3] socket={} transport={reason}", self.id);
        }
        if self.closed.load(Ordering::SeqCst) {
            return;
        }
        if self.tries.fetch_add(1, Ordering::SeqCst) >= 2 {
            self.kill_reason(&reason);
            return;
        }
        let member_ids: Vec<_> = self
            .st
            .lock()
            .unwrap()
            .send
            .accounts
            .keys()
            .copied()
            .collect();
        let queued_members: Vec<_> = {
            let session = self.sess.st.lock().unwrap();
            member_ids
                .into_iter()
                .filter_map(|id| match session.map.get(&id) {
                    Some(Member::H3(member)) => Some(member.clone()),
                    _ => None,
                })
                .collect()
        };
        // `start`'s cleanup: the old engine state goes with the dead conn;
        // the paired download conn dies with it.
        if let Some(dl) = self.download_sock.lock().unwrap().take() {
            dl.kill();
        }
        {
            let mut st = self.st.lock().unwrap();
            st.receive.waiting.store(false, Ordering::Release);
            st.paused_reads.clear();
            self.read_ready.store(false, Ordering::Release);
            st.send.kill();
            st.send = send::Budget::default();
            st.receive = Arc::new(receive::Quota::default());
            st.accepted.clear();
            st.ops.clear();
            st.write_q.clear();
            st.current = None;
            st.ack_q.clear();
            st.write_blocked = false;
            st.send_bufs.clear();
            st.req.clear();
            st.retry.clear();
            st.sid_member.clear();
            st.uni_pending.clear();
            st.uni_role.clear();
            st.control = control::Parser::default();
            st.peer_uni_seen = 0;
            st.decoder_input.clear();
            st.encoder_work = 0;
            st.got_peer_settings = false;
            st.enc_buf.clear();
            st.qpdec = h3::qpack::Decoder::new();
            st.blocked.clear();
            st.qp_known_received = 0;
            st.dec_out.clear();
            st.dec_sid = None;
            st.ctrl_sid = None;
            st.enc_sid = None;
            st.goaway = false;
            st.dead = None;
            st.protocol_error = None;
            st.flags = 0;
            st.last_ingress = Instant::now();
            st.rx_seen = 0;
        }
        // The dead conn's members can't survive a stream-id reset.
        let members: Vec<Arc<Xh3Member>> = {
            let mut entries = self.entries.lock().unwrap();
            entries.drain().map(|(_, e)| e.member).collect()
        };
        for m in members.into_iter().chain(queued_members) {
            m.fail(&reason);
        }
        self.h3ready.store(false, Ordering::SeqCst);
        self.handshaked.store(false, Ordering::SeqCst);
        if let Err(e) = self.start() {
            self.kill_reason(&e.to_string());
        }
    }

    /// `closeWithReason:` — socket death ⇒ `muxSessionDidDisconnect:`
    /// (whole session down, same as the h2 socket's transport death).
    fn kill_reason(&self, reason: &str) {
        #[cfg(debug_assertions)]
        if std::env::var_os("SC_XHTTP_TRACE").is_some() {
            eprintln!("[xhttp3] socket={} failure={reason}", self.id);
        }
        if self.closed.swap(true, Ordering::SeqCst) {
            return;
        }
        {
            let mut st = self.st.lock().unwrap();
            st.dead = Some(reason.to_string());
            st.receive.waiting.store(false, Ordering::Release);
            st.paused_reads.clear();
            self.read_ready.store(false, Ordering::Release);
            st.send.kill();
            st.accepted.clear();
            st.write_q.clear();
            st.current = None;
            st.send_bufs.clear();
            st.ack_q.clear();
        }
        self.sess.kill(reason);
        self.sess.remove_socket3(self);
    }

    /// Session teardown — `closeWithReason:` from the pool side.
    pub(crate) fn kill(&self) {
        self.closed.store(true, Ordering::SeqCst);
        {
            let mut st = self.st.lock().unwrap();
            st.dead = Some("xhttp h3 session closed".into());
            st.receive.waiting.store(false, Ordering::Release);
            st.paused_reads.clear();
            self.read_ready.store(false, Ordering::Release);
            st.send.kill();
            st.accepted.clear();
            st.write_q.clear();
            st.current = None;
            st.send_bufs.clear();
            st.ack_q.clear();
        }
        self.kick();
    }

    fn handshaked(&self) -> bool {
        self.handshaked.load(Ordering::SeqCst)
    }
}

// ---------------------------------------------------------------------------
// Outbound H3 plumbing — request submission + the writeQueue engine.
// ---------------------------------------------------------------------------

/// Pseudo-header order + request headers — the nv-array layout
/// `openWithStreamId:`/`submitDownloadRequestForEntry:`/`doWriteData`
/// build: `:method`, `:scheme https`, `:authority`, `:path`, then headers.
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

/// HEADERS frame + optional DATA extent — the wire bytes a request submit
/// emits (`submit_request`/`doWriteData` share this serializer).
fn request_wire(fields: &[(String, String)], body: Option<&[u8]>) -> Vec<u8> {
    let block = h3::qpack::encode_block(
        &fields
            .iter()
            .map(|(a, b)| (a.as_str(), b.as_str()))
            .collect::<Vec<_>>(),
    );
    let mut out = h3::frame(h3::FRAME_HEADERS, &block);
    if let Some(b) = body {
        if !b.is_empty() {
            out.extend_from_slice(&h3::frame(h3::FRAME_DATA, b));
        }
    }
    out
}

/// `nghttp3_conn_submit_request`: open a bidi stream, emit HEADERS (+ DATA
/// when the body is nonempty), arm FIN when `fin`, register
/// `stream_user_data`. `None` = refused (GOAWAY/dead) or stream-limit —
/// the caller distinguishes via `st.flags & ST_BLOCKED` vs kill.
fn submit_request(
    st: &mut H3St,
    q: &mut Quic,
    member: u32,
    fields: &[(String, String)],
    body: Option<&[u8]>,
    fin: bool,
) -> Option<StreamId> {
    if st.goaway || st.dead.is_some() {
        return None;
    }
    let Some(sid) = q.open_bidi() else {
        st.flags |= ST_BLOCKED;
        return None;
    };
    st.flags &= !ST_BLOCKED;
    let data = request_wire(fields, body);
    st.send_bufs.entry(sid).or_default().push_back(SendChunk {
        data: data.into(),
        off: 0,
        fin,
        tag: 0,
    });
    st.sid_member.insert(sid, member);
    st.req.insert(sid, ReqSt::new());
    Some(sid)
}

/// Outcome of serving one `currentWrite`.
enum Serve {
    /// Packet consumed — `currentWrite` clears, next may dequeue.
    Done,
    /// `open_bidi` limit hit — `flags |= 0x100`; `currentWrite` stays.
    Blocked,
    /// `closeWithReason` pending — the caller drops `st` before the
    /// kill re-locks it.
    Kill(String),
}

/// `doWriteData` (0x1001c8088): stream-one → resume `downloadId`; set
/// `uploadId` → resume it; else open bidi + `submit_request` of the
/// sequenced packet POST (packet-up) or the stream-up POST (first write).
#[cfg(test)]
fn do_write(sock: &Arc<Xhttp3Socket>, q: &mut Quic, st: &mut H3St, id: u32, body: &[u8]) -> Serve {
    do_write_owned(sock, q, st, id, &mut body.to_vec(), 0, false)
}

fn track_write(
    st: &mut H3St,
    sid: StreamId,
    member: u32,
    data: Vec<u8>,
    fin: bool,
    kind: AckKind,
    part: u64,
) {
    let tag = st.next_tag;
    st.next_tag += 1;
    let bytes = Bytes::from(data);
    st.send.retain_part(part);
    st.send_bufs.entry(sid).or_default().push_back(SendChunk {
        data: bytes.clone(),
        off: 0,
        fin,
        tag,
    });
    st.ack_q.push_back(AckEnt {
        sid,
        member,
        tag,
        kind,
        part,
        bytes,
        accepted: false,
    });
    if st.ack_q.len() >= ACK_HIGH {
        st.write_blocked = true;
    }
}

fn do_write_owned(
    sock: &Arc<Xhttp3Socket>,
    q: &mut Quic,
    st: &mut H3St,
    id: u32,
    body: &mut Vec<u8>,
    part: u64,
    close: bool,
) -> Serve {
    let cfg = &sock.sess.cfg;
    // Resolve the member entry and the resume target.
    let (resume_sid, open_needed) = {
        let entries = sock.entries.lock().unwrap();
        match entries.get(&id) {
            None => {
                st.send.cancel_part(part, 0, 0);
                return Serve::Done;
            }
            Some(e) => {
                if cfg.is_stream_one() {
                    (e.download_id, false)
                } else if e.upload_id.is_some() {
                    (e.upload_id, false)
                } else {
                    (None, true)
                }
            }
        }
    };
    if let Some(sid) = resume_sid {
        // `nghttp3_conn_resume_stream` — the write becomes a DATA extent
        // on the existing request stream (no FIN: only packet-up EOFs).
        // GOAWAY bars NEW streams only; resume on an existing stream is
        // still issued. A sid nghttp3 no longer tracks is a hard
        // `closeWithReason:@"xhttp h3 session <%@> resume stream
        // error: %s"` — the binary feeds the nghttp3 code to
        // `ngtcp2_strerror`, which prints `(unknown)` for foreign
        // negatives.
        if st.dead.is_some() {
            return Serve::Done;
        }
        if !st.req.contains_key(&sid) {
            return Serve::Kill(format!(
                "xhttp h3 session <{}> resume stream error: (unknown)",
                sock.sess.srv.uuid
            ));
        }
        let data = if body.is_empty() {
            Vec::new()
        } else {
            h3::frame(h3::FRAME_DATA, body)
        };
        track_write(st, sid, id, data, close, AckKind::Stream, part);
        return Serve::Done;
    }
    if !open_needed {
        st.send.cancel_part(part, 0, 0);
        return Serve::Done;
    }
    if st.goaway || st.dead.is_some() {
        // `nghttp3_conn_submit_request` refuses new streams on a
        // draining/dead conn → `submit headers error` kill (a no-op
        // when the socket is already closed).
        let detail = st
            .dead
            .clone()
            .unwrap_or_else(|| "connection is draining".into());
        return Serve::Kill(format!(
            "xhttp h3 session <{}> submit headers error: {detail}",
            sock.sess.srv.uuid
        ));
    }
    // `ngtcp2_conn_open_bidi_stream` — `-206` (stream limit) →
    // `flags |= 0x100`; the write stays `currentWrite` and retries.
    let Some(sid) = ({
        let s = q.open_bidi();
        if s.is_none() {
            st.flags |= ST_BLOCKED;
        } else {
            st.flags &= !ST_BLOCKED;
        }
        s
    }) else {
        return Serve::Blocked;
    };
    let packet_up = cfg.is_packet_up();
    let (uuid, seq) = {
        let mut entries = sock.entries.lock().unwrap();
        let Some(e) = entries.get_mut(&id) else {
            return Serve::Done;
        };
        let seq = if packet_up {
            Some(crate::xhttp::take_packet_sequence(&mut e.seq).to_string())
        } else {
            None
        };
        (e.uuid.clone(), seq)
    };
    let req = request_with(
        &cfg,
        &cfg.uplink_http_method,
        Some(&uuid),
        seq.as_deref(),
        Some(std::mem::take(body)),
        !packet_up, // grpcHeader = !isPacketUp
    );
    let fields = pseudo_fields(&cfg.uplink_http_method, &cfg.authority(), &req);
    let data = request_wire(&fields, req.body.as_deref());
    track_write(
        st,
        sid,
        id,
        data,
        packet_up || close,
        if packet_up {
            AckKind::Packet
        } else {
            AckKind::Stream
        },
        part,
    );
    st.sid_member.insert(sid, id);
    st.req.insert(sid, ReqSt::new());
    if cfg.is_stream_up() {
        if let Some(e) = sock.entries.lock().unwrap().get_mut(&id) {
            e.upload_id = Some(sid);
        }
    }
    Serve::Done
}

/// `maybeDequeueWrite` (0x1001c8d70) — one `currentWrite` at a time.
fn maybe_dequeue(sock: &Arc<Xhttp3Socket>, q: &mut Quic) {
    loop {
        let mut st = sock.st.lock().unwrap();
        if st.write_blocked || st.dead.is_some() {
            return;
        }
        if st.current.is_none() {
            st.current = st.write_q.pop_front();
        }
        let Some((id, mut body, part, close)) = st.current.take() else {
            return;
        };
        match do_write_owned(sock, q, &mut st, id, &mut body, part, close) {
            Serve::Done => {}
            Serve::Blocked => {
                st.current = Some((id, body, part, close));
                return;
            }
            Serve::Kill(reason) => {
                drop(st);
                sock.kill_reason(&reason);
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Op application — member-facing work serialized onto the pump.
// ---------------------------------------------------------------------------

/// `openWithStreamId:` — insert the entry, then per-mode submission.
fn apply_open(sock: &Arc<Xhttp3Socket>, q: &mut Quic, id: u32) {
    let member = {
        let sess = &sock.sess;
        let st = sess.st.lock().unwrap();
        match st.map.get(&id) {
            Some(Member::H3(m)) => m.clone(),
            _ => return,
        }
    };
    if member.closed.load(Ordering::Acquire) {
        return;
    }
    {
        let mut st = sock.st.lock().unwrap();
        st.reuse_times += 1;
    }
    sock.entries.lock().unwrap().insert(
        id,
        Entry {
            uuid: sock.sess.cfg.generate_session_id(),
            seq: 0,
            upload_id: None,
            download_id: None,
            upload_count: 0,
            upload_closing: false,
            upload_closed: false,
            download_closed: false,
            member: member.clone(),
        },
    );
    if sock.sess.cfg.is_stream_one() {
        // stream-one → open bidi + POST, both ids on the one stream.
        let req = request_with(&sock.sess.cfg, "POST", None, None, None, true);
        let fields = pseudo_fields("POST", &sock.sess.cfg.authority(), &req);
        let mut st = sock.st.lock().unwrap();
        match submit_request(&mut st, q, id, &fields, None, false) {
            Some(sid) => {
                drop(st);
                if let Some(e) = sock.entries.lock().unwrap().get_mut(&id) {
                    e.upload_id = Some(sid);
                    e.download_id = Some(sid);
                }
                member_opened(sock, &member);
            }
            None => {
                let blocked = st.flags & ST_BLOCKED != 0;
                let detail = st
                    .dead
                    .clone()
                    .unwrap_or_else(|| "session is closing".into());
                drop(st);
                if blocked {
                    // `flags |= 0x100` — the open parks until stream
                    // credit reappears.
                    sock.st.lock().unwrap().retry.push_back(Op::Open(id));
                } else {
                    sock.kill_reason(&format!(
                        "xhttp h3 session <{}> submit headers error: {detail}",
                        sock.sess.srv.uuid
                    ));
                }
            }
        }
    } else {
        // packet-up + stream-up → `submitDownloadRequestForEntry:` on
        // `downloadSocket ?? self`; the upload POST is lazy (doWriteData).
        let dl = sock
            .download_sock
            .lock()
            .unwrap()
            .clone()
            .unwrap_or_else(|| sock.clone());
        if Arc::ptr_eq(&dl, sock) {
            submit_download(sock, q, id);
        } else {
            dl.st.lock().unwrap().ops.push_back(Op::Get(id));
            dl.kick();
        }
    }
}

/// `submitDownloadRequestForEntry:` (0x1001c6e68) — open bidi + GET
/// (uuid, `:authority = downloadAuthority`), END_STREAM → `downloadId`,
/// then the member's handshake callback.
fn submit_download(sock: &Arc<Xhttp3Socket>, q: &mut Quic, id: u32) -> bool {
    if sock.closed.load(Ordering::SeqCst) {
        return false;
    }
    let (uuid, member) = {
        let entries = sock.entries.lock().unwrap();
        match entries.get(&id) {
            Some(e) => (e.uuid.clone(), e.member.clone()),
            None => return false,
        }
    };
    let cfg = &sock.sess.cfg;
    let req = request_with(cfg, "GET", Some(&uuid), None, None, false);
    let fields = pseudo_fields("GET", &cfg.download_authority(), &req);
    let mut st = sock.st.lock().unwrap();
    match submit_request(&mut st, q, id, &fields, None, true) {
        Some(sid) => {
            drop(st);
            if let Some(e) = sock.entries.lock().unwrap().get_mut(&id) {
                e.download_id = Some(sid);
            }
            member_opened(sock, &member);
            true
        }
        None => {
            let blocked = st.flags & ST_BLOCKED != 0;
            let detail = st
                .dead
                .clone()
                .unwrap_or_else(|| "session is closing".into());
            drop(st);
            if blocked {
                sock.st.lock().unwrap().retry.push_back(Op::Get(id));
            } else {
                sock.kill_reason(&format!(
                    "xhttp h3 session <{}> submit headers error: {detail}",
                    sock.sess.srv.uuid
                ));
            }
            false
        }
    }
}

/// Publish readiness under the same socket mutex that admits writes. Older
/// accepted data therefore cannot be overtaken by a concurrent producer.
fn member_opened(_sock: &Arc<Xhttp3Socket>, member: &Arc<Xh3Member>) {
    if let Ok(upload) = member.upload_socket() {
        let mut st = upload.st.lock().unwrap();
        if let Some(account) = st.send.accounts.get_mut(&member.id) {
            account.ready = true;
        }
        drop(st);
        member.st.lock().unwrap().opened = true;
        upload.kick();
    }
}

/// `closeWithStreamId:` (0x1001c7df0): close the download stream when it
/// differs from the upload stream (on `downloadSocket ?? self`), then the
/// upload stream when open; remove the entry.
fn apply_close(sock: &Arc<Xhttp3Socket>, id: u32) {
    sock.entries.lock().unwrap().remove(&id);
    let download = sock.download_sock.lock().unwrap().clone();
    for side in std::iter::once(sock.clone()).chain(download) {
        let mut st = side.st.lock().unwrap();
        let mut streams: Vec<_> = st
            .sid_member
            .iter()
            .filter_map(|(&sid, &member)| (member == id).then_some(sid))
            .collect();
        for receipt in &st.ack_q {
            if receipt.member == id && !streams.contains(&receipt.sid) {
                streams.push(receipt.sid);
            }
        }
        for sid in streams {
            st.ops.push_back(Op::CloseStream(sid));
        }
        drop(st);
        side.kick();
    }
}

/// `nghttp3_conn_close_stream` — RESET our send side + STOP_SENDING the
/// recv side with app error 0; drop the engine bookkeeping.
fn close_quic_stream(sock: &Arc<Xhttp3Socket>, q: &mut Quic, sid: StreamId) {
    close_quic_stream_with_code(sock, q, sid, CLOSE_ERR);
}

fn close_quic_stream_with_code(sock: &Arc<Xhttp3Socket>, q: &mut Quic, sid: StreamId, code: u64) {
    let member = {
        let mut st = sock.st.lock().unwrap();
        st.send_bufs.remove(&sid);
        retire_request(&mut st, sid);
        st.paused_reads.remove(&sid);
        let member = st.sid_member.remove(&sid);
        if let Some(member) = member {
            st.send.fail(member, false, 0, 0);
        }
        member
    };
    // Reset releases Quinn's send-buffer slices before their byte charge.
    let _ = q.stream_reset(sid, code);
    let _ = q.stream_stop(sid, code);
    q.retire_receive(sid);
    on_send_done(sock, sid);
    if let Some(member) = member {
        let core = sock
            .entries
            .lock()
            .unwrap()
            .get(&member)
            .map(|e| e.member.clone());
        if let Some(core) = core {
            core.fail(if code == H3_MESSAGE_ERROR {
                "malformed HTTP/3 response"
            } else {
                "xhttp h3 stream canceled"
            });
        }
    }
}

/// Drain `st.ops` on the pump thread — ops parked on `flags & 0x100`
/// stream-limit retry each cycle (the binary's streams-available wake).
fn apply_ops(sock: &Arc<Xhttp3Socket>, q: &mut Quic) {
    {
        let mut st = sock.st.lock().unwrap();
        let n = st.retry.len();
        for _ in 0..n {
            if let Some(op) = st.retry.pop_front() {
                st.ops.push_front(op);
            }
        }
    }
    loop {
        let op = sock.st.lock().unwrap().ops.pop_front();
        match op {
            None => return,
            Some(Op::Open(id)) => apply_open(sock, q, id),
            Some(Op::Get(id)) => {
                submit_download(sock, q, id);
            }
            Some(Op::Close(id)) => apply_close(sock, id),
            Some(Op::CloseStream(sid)) => close_quic_stream(sock, q, sid),
            Some(Op::RejectStream(sid)) => {
                close_quic_stream_with_code(sock, q, sid, H3_MESSAGE_ERROR)
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Send path — `flushEgress`'s H3 half: drain send_bufs into QUIC streams.
// ---------------------------------------------------------------------------

fn retire_acked(st: &mut H3St) {
    // Quinn keeps shared slices in SendBuffer until the acknowledged prefix
    // can actually be discarded. A partially ACKed allocation is not unique
    // and therefore stays fully charged, including its already consumed head.
    let count = st.ack_q.len();
    for _ in 0..count {
        let receipt = st.ack_q.pop_front().unwrap();
        if receipt.accepted && (receipt.bytes.is_empty() || receipt.bytes.is_unique()) {
            st.send.complete_part(receipt.part);
        } else {
            st.ack_q.push_back(receipt);
        }
    }
    if st.write_blocked && st.ack_q.len() <= ACK_LOW {
        st.write_blocked = false;
    }
    st.send.notify(!st.write_blocked);
}

fn flush_send(sock: &Arc<Xhttp3Socket>, q: &mut Quic) {
    let mut st = sock.st.lock().unwrap();
    let sids: Vec<StreamId> = st.send_bufs.keys().copied().collect();
    for sid in sids {
        let Some(mut chunks) = st.send_bufs.remove(&sid) else {
            continue;
        };
        loop {
            let Some(c) = chunks.front_mut() else { break };
            if c.off < c.data.len() {
                let mut remaining = [c.data.slice(c.off..)];
                match q.stream_write_chunks(sid, &mut remaining) {
                    Ok(0) => break,
                    Ok(n) => {
                        c.off += n;
                        continue;
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(e) => {
                        let reason = format!(
                            "xhttp h3 session <{}> stream write error: {e}",
                            sock.sess.srv.uuid
                        );
                        drop(st);
                        sock.kill_reason(&reason);
                        return;
                    }
                }
            }
            let tag = c.tag;
            if c.fin {
                if let Err(e) = q.stream_finish(sid) {
                    drop(st);
                    sock.kill_reason(&format!("xhttp h3 stream finish: {e}"));
                    return;
                }
            }
            chunks.pop_front();
            if let Some(receipt) = st.ack_q.iter_mut().find(|a| a.tag == tag) {
                receipt.accepted = true;
                let part = receipt.part;
                // Native didWrite is distinct from ACK-owned buffer release.
                st.send.deliver_part(part);
            }
        }
        if !chunks.is_empty() {
            st.send_bufs.insert(sid, chunks);
        }
    }
    retire_acked(&mut st);
}

/// FIN acknowledgement: Quinn has released this stream's retained bytes.
fn on_send_done(sock: &Arc<Xhttp3Socket>, sid: StreamId) {
    let mut st = sock.st.lock().unwrap();
    st.send_bufs.remove(&sid);
    let count = st.ack_q.len();
    for _ in 0..count {
        let receipt = st.ack_q.pop_front().unwrap();
        if receipt.sid == sid {
            st.send.complete_part(receipt.part);
        } else {
            st.ack_q.push_back(receipt);
        }
    }
    let fully_closed = st.req.get_mut(&sid).is_some_and(|request| {
        request.send_ended = true;
        request.recv_ended
    });
    retire_acked(&mut st);
    drop(st);
    if fully_closed {
        on_stream_close(sock, sid);
    }
}

// ---------------------------------------------------------------------------
// Inbound — the nghttp3 callbacks + stream-close bookkeeping.
// ---------------------------------------------------------------------------

/// App-level stream-close error code (`H3_REQUEST_CANCELLED`-family
/// constant is irrelevant on the wire vs the binary's 0 — use 0).
const CLOSE_ERR: u64 = 0;
const H3_FRAME_UNEXPECTED: u64 = 0x105;
const H3_FRAME_ERROR: u64 = 0x106;
const H3_EXCESSIVE_LOAD: u64 = 0x107;
const H3_ID_ERROR: u64 = 0x108;
const H3_MESSAGE_ERROR: u64 = 0x10e;
const QPACK_DECOMPRESSION_FAILED: u64 = 0x200;
const QPACK_ENCODER_STREAM_ERROR: u64 = 0x201;
const QPACK_BLOCKED_STREAMS: usize = 100;
// The native decoder guards feedback at 20 * max(concurrent streams, 100).
// Use its minimum 2000-byte threshold as the Windows feedback queue policy.
const QPACK_FEEDBACK_LIMIT: usize = 2000;

fn decoder_instruction(st: &mut H3St, value: u64, bits: u8, prefix: u8) -> bool {
    if st.dead.is_some() {
        return false;
    }
    if st.dec_out.len() > QPACK_FEEDBACK_LIMIT {
        frame_error(st, H3_EXCESSIVE_LOAD, "QPACK decoder feedback not draining");
        return false;
    }
    pint(&mut st.dec_out, value, bits, prefix);
    true
}

/// RFC 9204 §2.2.2.2: abandoning an unfinished receive direction releases
/// every dynamic-table reference, even if HEADERS has not arrived yet.
fn retire_request(st: &mut H3St, sid: StreamId) {
    if let Some(request) = st.req.remove(&sid) {
        if !request.recv_ended || request.headers_blocked {
            decoder_instruction(st, u64::from(sid), 6, 0x40);
        }
    }
    st.blocked.retain(|section| section.sid != sid);
}

fn frame_error(st: &mut H3St, code: u64, reason: &str) {
    if st.dead.is_none() {
        st.dead = Some(format!("HTTP/3 {reason} (0x{code:x})"));
        st.protocol_error = Some(code);
    }
}

fn message_error(st: &mut H3St, sid: StreamId, error: message::Error) {
    match error {
        message::Error::Sequence => {
            frame_error(st, H3_FRAME_UNEXPECTED, "invalid response frame order")
        }
        message::Error::Malformed(_) => {
            if let Some(request) = st.req.get_mut(&sid) {
                if !request.message_failed {
                    request.message_failed = true;
                    st.ops.push_back(Op::RejectStream(sid));
                }
            }
        }
    }
}

fn send_protocol_error(sock: &Arc<Xhttp3Socket>, q: &mut Quic) -> bool {
    let error = {
        let mut st = sock.st.lock().unwrap();
        st.protocol_error
            .take()
            .map(|code| (code, st.dead.clone().unwrap_or_default()))
    };
    if let Some((code, reason)) = error {
        q.close_application(code, &reason);
        sock.kill_reason(&reason);
        true
    } else {
        false
    }
}

/// A response FIN ends the download, not the independent upload. The native
/// stream_close callback only follows completion of both QUIC directions.
fn on_response_end(sock: &Arc<Xhttp3Socket>, sid: StreamId) {
    let (member, fully_closed) = {
        let mut st = sock.st.lock().unwrap();
        if st
            .req
            .get(&sid)
            .is_some_and(|request| request.headers_blocked || request.message_failed)
        {
            // The reader remains paused before consuming QUIC's FIN.
            return;
        }
        if st.req.get(&sid).is_some_and(|request| {
            request.data_rem != 0 || request.cur.is_some() || !request.buf.is_empty()
        }) {
            frame_error(&mut st, H3_FRAME_ERROR, "truncated frame at stream FIN");
            return;
        }
        if let Some(Err(error)) = st.req.get_mut(&sid).map(|request| request.message.finish()) {
            message_error(&mut st, sid, error);
            return;
        }
        let closed = st.req.get_mut(&sid).is_some_and(|request| {
            request.recv_ended = true;
            request.send_ended
        });
        (st.sid_member.get(&sid).copied(), closed)
    };
    let serving = sock.download_side || sock.download_sock.lock().unwrap().is_none();
    let reader = if serving {
        let mut entries = sock.entries.lock().unwrap();
        member
            .and_then(|id| entries.get_mut(&id))
            .and_then(|entry| {
                if entry.download_id == Some(sid) {
                    entry.download_closed = true;
                    Some(entry.member.clone())
                } else {
                    None
                }
            })
    } else {
        None
    };
    if let Some(reader) = reader {
        reader.eof();
    }
    if fully_closed {
        on_stream_close(sock, sid);
    }
}

/// `sub_1001C9548` (`stream_close`): per-side bookkeeping then
/// `isClosed → muxSession:didDisconnectWithStreamId:`.
fn on_stream_close(sock: &Arc<Xhttp3Socket>, sid: StreamId) {
    #[cfg(debug_assertions)]
    if std::env::var_os("SC_XHTTP_TRACE").is_some() {
        eprintln!("[xhttp3] socket={} stream-close={sid:?}", sock.id);
    }
    let mid = {
        let mut st = sock.st.lock().unwrap();
        retire_request(&mut st, sid);
        st.paused_reads.remove(&sid);
        st.send_bufs.remove(&sid);
        st.sid_member.remove(&sid)
    };
    let Some(mid) = mid else { return };
    let split_upload = !sock.download_side && sock.download_sock.lock().unwrap().is_some();
    let member_eof = {
        let mut entries = sock.entries.lock().unwrap();
        let Some(e) = entries.get_mut(&mid) else {
            return;
        };
        let download_ended = !split_upload && e.download_id == Some(sid);
        if sock.download_side {
            if e.download_id == Some(sid) {
                e.download_closed = true;
            }
        } else if split_upload {
            // Upload conn of a split pair — this conn's own streams
            // closing are upload closes.
            if e.upload_id == Some(sid) || e.upload_id.is_none() {
                e.upload_closed = true;
            }
        } else {
            e.close_stream_id(sid);
        }
        let notify = download_ended || e.is_closed();
        let member = notify.then(|| Arc::clone(&e.member));
        if e.is_closed() {
            entries.remove(&mid);
        }
        member
    };
    if let Some(m) = member_eof {
        m.eof();
    }
}

/// `sub_1001C96F0` (`recv_data`) — deliver only when the callback socket
/// serves downloads (`downloadSide || downloadSocket == nil`) and the
/// stream is the entry's `downloadId`; extends flow control implicitly.
struct ReadContext {
    reader: Option<Arc<Xh3Member>>,
    quota: Arc<receive::Quota>,
}

impl ReadContext {
    fn abandoned(&self) -> bool {
        self.reader
            .as_ref()
            .is_some_and(|m| m.closed.load(Ordering::Acquire))
    }

    fn reader(&self) -> Option<&Arc<Xh3Member>> {
        self.reader
            .as_ref()
            .filter(|m| !m.closed.load(Ordering::Acquire))
    }

    fn room(&self) -> usize {
        self.reader().map_or(usize::MAX, |member| {
            self.quota.available_or_arm(&member.received)
        })
    }
}

fn read_context(sock: &Arc<Xhttp3Socket>, sid: StreamId) -> ReadContext {
    let serving = sock.download_side || sock.download_sock.lock().unwrap().is_none();
    let st = sock.st.lock().unwrap();
    let reader = if serving {
        st.sid_member.get(&sid).and_then(|mid| {
            sock.entries
                .lock()
                .unwrap()
                .get(mid)
                .filter(|entry| entry.download_id == Some(sid))
                .map(|entry| entry.member.clone())
        })
    } else {
        None
    };
    let quota = st.receive.clone();
    drop(st);
    quota.bind(sock);
    ReadContext { reader, quota }
}

#[cfg(test)]
fn on_req_data(sock: &Arc<Xhttp3Socket>, sid: StreamId, data: &[u8]) {
    if data.is_empty() {
        return;
    }
    let context = read_context(sock, sid);
    if let Some(member) = context.reader() {
        let credit = context.quota.reserve(&member.received, data.len()).unwrap();
        member.deliver_chunk(receive::Chunk::new(data.to_vec(), credit));
    }
}

fn mark_read_paused(st: &mut H3St, sid: StreamId) {
    if st.paused_reads.insert(sid) {
        #[cfg(test)]
        if let Some(probe) = &st.read_pause_probe {
            let _ = probe.send(sid);
        }
    }
}

/// Native recv_header only inspects :status; reject before any body is
/// delivered. Other metadata can be validated without retaining all fields.
fn on_bad_status(sock: &Arc<Xhttp3Socket>, sid: StreamId) {
    let member = sock.st.lock().unwrap().sid_member.get(&sid).copied();
    if let Some(member) = member {
        sock.sess.close_member(member);
    }
}

/// Native end_headers detaches orphan packet POST user data.
fn on_fields_end(sock: &Arc<Xhttp3Socket>, sid: StreamId) {
    let mid = sock.st.lock().unwrap().sid_member.get(&sid).copied();
    let Some(mid) = mid else { return };
    let orphan = sock
        .entries
        .lock()
        .unwrap()
        .get(&mid)
        .is_some_and(|e| e.upload_id.is_none() && e.download_id != Some(sid));
    if orphan {
        sock.st.lock().unwrap().sid_member.remove(&sid);
    }
}

#[cfg(test)]
fn on_fields(sock: &Arc<Xhttp3Socket>, sid: StreamId, fields: &[(String, String)]) {
    for field in fields {
        if field.0 == ":status" && field.1 != "200" {
            on_bad_status(sock, sid);
        }
    }
    on_fields_end(sock, sid);
}

fn compact_header_buffer(request: &mut ReqSt) {
    if request.header_offset != 0 {
        request.buf.drain(..request.header_offset);
        request.header_offset = 0;
    }
    // Release a completed large literal's spare allocation before returning
    // to DATA or a small next field. Compact once per read, not per field.
    if request.buf.capacity() > 32768
        && request.buf.capacity() > request.buf.len().saturating_mul(2)
    {
        request.buf = request.buf.to_vec();
    }
}

enum HeaderStep {
    Wait,
    Again,
    RejectStatus,
    Done(u64, Result<(), message::Error>),
    MessageError(message::Error),
    Blocked(h3::qpack::FieldPrefix),
}

/// One prefix or field per step. Buffer only an incomplete bounded literal,
/// never a complete aggregate HEADERS payload or a Vec of all decoded fields.
fn header_step(decoder: &h3::qpack::Decoder, request: &mut ReqSt) -> io::Result<HeaderStep> {
    let (_, remaining) = request.cur.unwrap();
    let available = remaining.min((request.buf.len() - request.header_offset) as u64) as usize;
    let start = request.header_offset;
    let prefix = match request.header_prefix {
        Some(prefix) => prefix,
        None => match decoder.field_prefix_incremental(
            &request.buf[start..start + available],
            &mut request.prefix_state,
        )? {
            Some(prefix) => {
                let used = prefix.encoded_len();
                request.header_offset += used;
                request.cur = Some((h3::FRAME_HEADERS, remaining - used as u64));
                request.header_prefix = Some(prefix);
                if prefix.required_insert_count > decoder.insert_count() {
                    request.headers_blocked = true;
                    compact_header_buffer(request);
                    return Ok(HeaderStep::Blocked(prefix));
                }
                return Ok(HeaderStep::Again);
            }
            None if available as u64 == remaining => {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "truncated QPACK prefix",
                ))
            }
            None => {
                compact_header_buffer(request);
                return Ok(HeaderStep::Wait);
            }
        },
    };
    if remaining == 0 {
        request.cur = None;
        request.header_prefix = None;
        request.prefix_state = h3::qpack::PrefixState::default();
        compact_header_buffer(request);
        return Ok(HeaderStep::Done(
            prefix.required_insert_count,
            request.message.end_headers(),
        ));
    }
    match decoder.decode_field(&request.buf[start..start + available], prefix)? {
        Some((used, field)) => {
            request.header_offset += used;
            request.cur = Some((h3::FRAME_HEADERS, remaining - used as u64));
            Ok(
                match request.message.field_bytes(&field.name, &field.value) {
                    Ok(true)
                        if field.name.as_ref() == b":status" && field.value.as_ref() != b"200" =>
                    {
                        HeaderStep::RejectStatus
                    }
                    Ok(_) => HeaderStep::Again,
                    Err(error) => HeaderStep::MessageError(error),
                },
            )
        }
        None if available as u64 == remaining => Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "truncated QPACK field",
        )),
        None => {
            compact_header_buffer(request);
            Ok(HeaderStep::Wait)
        }
    }
}

fn acknowledge_section(st: &mut H3St, sid: StreamId, required: u64) {
    if required != 0 {
        if decoder_instruction(st, u64::from(sid), 7, 0x80) {
            st.qp_known_received = st.qp_known_received.max(required);
        }
    }
}

/// Retry stashed field blocks after encoder-stream progress.
fn retry_blocked(sock: &Arc<Xhttp3Socket>) {
    let count = sock.st.lock().unwrap().blocked.len();
    for _ in 0..count {
        let ready = {
            let mut st = sock.st.lock().unwrap();
            if st.dead.is_some() {
                return;
            }
            let Some(section) = st.blocked.pop_front() else {
                return;
            };
            if !st.req.contains_key(&section.sid) {
                continue;
            }
            if section.prefix.required_insert_count > st.qpdec.insert_count() {
                st.blocked.push_back(section);
                None
            } else {
                st.req.get_mut(&section.sid).unwrap().headers_blocked = false;
                Some(section.sid)
            }
        };
        if let Some(sid) = ready {
            req_parse_with(sock, sid, &read_context(sock, sid));
            // Parse retained data now, and resume QUIC reads on the physical
            // receive socket next pump iteration. FIN cannot overtake HEADERS.
            let mut st = sock.st.lock().unwrap();
            if st.req.contains_key(&sid) {
                mark_read_paused(&mut st, sid);
            }
            sock.read_ready.store(true, Ordering::Release);
        }
    }
}

/// Parse buffered frames on a request stream — DATA payloads stream
/// through chunk-wise (`recv_data` fires per extent).
#[cfg(test)]
fn req_parse(sock: &Arc<Xhttp3Socket>, sid: StreamId) -> bool {
    req_parse_with(sock, sid, &read_context(sock, sid))
}

/// Return true when application memory is full or HEADERS is blocked. DATA is
/// either transferred as one owned chunk or remains in the bounded read
/// staging buffer; it is never silently discarded to obtain flow credit.
fn req_parse_with(sock: &Arc<Xhttp3Socket>, sid: StreamId, context: &ReadContext) -> bool {
    loop {
        if context.abandoned() {
            return false;
        }
        enum Ev {
            Data(Arc<Xh3Member>, receive::Chunk),
            Header(HeaderStep),
            Error(u64, &'static str),
            MessageError(message::Error),
            Wait,
            Again,
        }
        let ev = {
            let mut st = sock.st.lock().unwrap();
            if st.dead.is_some() {
                return false;
            }
            st.paused_reads.remove(&sid);
            let H3St { req, qpdec, .. } = &mut *st;
            let Some(r) = req.get_mut(&sid) else {
                return false;
            };
            if r.message_failed {
                return false;
            }
            if r.headers_blocked {
                mark_read_paused(&mut st, sid);
                return true;
            }
            if r.data_rem > 0 {
                let n = r.data_rem.min(r.buf.len() as u64) as usize;
                if n == 0 {
                    Ev::Wait
                } else if let Some(member) = context.reader() {
                    let room = context.quota.available_or_arm(&member.received);
                    let n = n.min(room);
                    if n == 0 {
                        mark_read_paused(&mut st, sid);
                        return true;
                    }
                    // The common DATA-only buffer can become the reader's
                    // allocation directly. Charge its capacity, not just its
                    // length, and avoid retaining sparse/oversized storage.
                    let transfer = n == r.buf.len()
                        && r.buf.capacity() <= room
                        && r.buf.capacity() <= n.saturating_mul(2);
                    let retained = if transfer { r.buf.capacity() } else { n };
                    let credit = context
                        .quota
                        .reserve(&member.received, retained)
                        .expect("one receive producer; consumers only release credit");
                    let data = if transfer {
                        std::mem::take(&mut r.buf)
                    } else {
                        let mut data = Vec::with_capacity(n);
                        data.extend(r.buf.drain(..n));
                        data
                    };
                    r.data_rem -= n as u64;
                    Ev::Data(member.clone(), receive::Chunk::new(data, credit))
                } else {
                    // Upload-only/orphan responses have no application reader.
                    r.buf.drain(..n);
                    r.data_rem -= n as u64;
                    Ev::Again
                }
            } else if let Some((typ, len)) = r.cur {
                if typ != h3::FRAME_HEADERS {
                    // RFC 9114 unknown extensions are ignored. Stream their
                    // payload past the parser instead of retaining it all.
                    let n = len.min(r.buf.len() as u64) as usize;
                    if n == 0 {
                        Ev::Wait
                    } else {
                        r.buf.drain(..n);
                        r.cur = (len != n as u64).then_some((typ, len - n as u64));
                        Ev::Again
                    }
                } else {
                    match header_step(qpdec, r) {
                        Ok(step) => Ev::Header(step),
                        Err(error) => Ev::Error(
                            if h3::qpack::is_size_error(&error) {
                                H3_EXCESSIVE_LOAD
                            } else {
                                QPACK_DECOMPRESSION_FAILED
                            },
                            "invalid or oversized QPACK field",
                        ),
                    }
                }
            } else {
                match frame_hdr(&r.buf) {
                    Some((typ, len, hdrlen)) => {
                        r.buf.drain(..hdrlen);
                        if matches!(typ, 2 | 3 | 4 | 6 | 7 | 8 | 9 | 13) {
                            Ev::Error(
                                H3_FRAME_UNEXPECTED,
                                "frame type not allowed on a request stream",
                            )
                        } else if typ == 5 {
                            // No MAX_PUSH_ID has been sent by this client.
                            Ev::Error(H3_ID_ERROR, "PUSH_PROMISE without push credit")
                        } else if typ == h3::FRAME_DATA {
                            match r.message.data(len) {
                                Ok(()) => {
                                    r.data_rem = len;
                                    Ev::Again
                                }
                                Err(error) => Ev::MessageError(error),
                            }
                        } else if typ == h3::FRAME_HEADERS {
                            match r.message.begin_headers() {
                                Ok(()) => {
                                    r.cur = Some((typ, len));
                                    Ev::Again
                                }
                                Err(error) => Ev::MessageError(error),
                            }
                        } else if len == 0 && typ != h3::FRAME_HEADERS {
                            Ev::Again
                        } else {
                            r.cur = Some((typ, len));
                            Ev::Again
                        }
                    }
                    None => Ev::Wait,
                }
            }
        };
        match ev {
            Ev::MessageError(error) | Ev::Header(HeaderStep::MessageError(error)) => {
                message_error(&mut sock.st.lock().unwrap(), sid, error);
                return false;
            }
            Ev::Error(code, reason) => {
                frame_error(&mut sock.st.lock().unwrap(), code, reason);
                return false;
            }
            Ev::Wait => return false,
            Ev::Again => continue,
            Ev::Data(member, chunk) => member.deliver_chunk(chunk),
            Ev::Header(HeaderStep::Wait) => return false,
            Ev::Header(HeaderStep::Again) => continue,
            Ev::Header(HeaderStep::RejectStatus) => on_bad_status(sock, sid),
            Ev::Header(HeaderStep::Done(required, outcome)) => {
                {
                    let mut st = sock.st.lock().unwrap();
                    acknowledge_section(&mut st, sid, required);
                    st.encoder_work = 0;
                }
                match outcome {
                    Ok(()) => on_fields_end(sock, sid),
                    Err(error) => {
                        message_error(&mut sock.st.lock().unwrap(), sid, error);
                        return false;
                    }
                }
            }
            Ev::Header(HeaderStep::Blocked(prefix)) => {
                let mut st = sock.st.lock().unwrap();
                if st.blocked.len() >= QPACK_BLOCKED_STREAMS {
                    frame_error(
                        &mut st,
                        QPACK_DECOMPRESSION_FAILED,
                        "too many blocked streams",
                    );
                    return false;
                }
                st.blocked.push_back(BlockedSection { sid, prefix });
                mark_read_paused(&mut st, sid);
                return true;
            }
        }
    }
}

/// `[type][length]` frame-header parse — incomplete → `None`.
fn frame_hdr(buf: &[u8]) -> Option<(u64, u64, usize)> {
    let (typ, n1) = h3::get_varint(buf)?;
    let (len, n2) = h3::get_varint(&buf[n1..])?;
    Some((typ, len, n1 + n2))
}

/// `recv_uni` classification — the first varint on a peer uni stream is
/// its H3 stream type; route its payload by role after that.
fn on_uni_readable(sock: &Arc<Xhttp3Socket>, q: &mut Quic, sid: StreamId) {
    let mut scratch = [0; 8192];
    loop {
        match q.stream_read(sid, &mut scratch) {
            Ok(0) => {
                end_uni(sock, sid);
                q.retire_receive(sid);
                send_protocol_error(sock, q);
                return;
            }
            Ok(n) => {
                let stop_unknown = feed_uni_data(sock, sid, &scratch[..n]);
                if send_protocol_error(sock, q) {
                    return;
                }
                if stop_unknown {
                    let _ = q.stream_stop(sid, 0x103);
                    q.retire_receive(sid);
                    return;
                }
            }
            Err(error) if error.kind() == io::ErrorKind::WouldBlock => return,
            Err(_) => {
                end_uni(sock, sid);
                q.retire_receive(sid);
                send_protocol_error(sock, q);
                return;
            }
        }
    }
}

/// Return true for an unknown stream type, which the native client stops
/// with 0x103. Retain at most one partial eight-byte stream-type varint.
fn feed_uni_data(sock: &Arc<Xhttp3Socket>, sid: StreamId, mut data: &[u8]) -> bool {
    let encoder = {
        let mut st = sock.st.lock().unwrap();
        if st.dead.is_some() {
            return false;
        }
        let role = if let Some(role) = st.uni_role.get(&sid).copied() {
            role
        } else {
            let pending = st.uni_pending.entry(sid).or_default();
            if pending.is_empty() {
                let Some((&first, rest)) = data.split_first() else {
                    return false;
                };
                pending.push(first);
                data = rest;
            }
            let needed = 1usize << (pending[0] >> 6);
            let take = (needed - pending.len()).min(data.len());
            pending.extend_from_slice(&data[..take]);
            data = &data[take..];
            let Some((role, _)) = h3::get_varint(pending) else {
                return false;
            };
            st.uni_pending.remove(&sid);
            let bit = match role {
                0 => 1,
                2 => 2,
                3 => 4,
                1 => {
                    frame_error(&mut st, 0x103, "unsupported push stream");
                    return false;
                }
                _ => return true,
            };
            if st.peer_uni_seen & bit != 0 {
                frame_error(&mut st, 0x103, "duplicate critical stream");
                return false;
            }
            st.peer_uni_seen |= bit;
            st.uni_role.insert(sid, role);
            role
        };
        match role {
            h3::STREAM_CONTROL => {
                if let Err(error) = st.control.feed(data) {
                    frame_error(&mut st, error.code, error.reason);
                }
                st.got_peer_settings = st.control.settings_complete;
                st.goaway |= st.control.goaway.is_some();
                false
            }
            h3::STREAM_QPACK_ENC => {
                // Native read_encoder allows 128 KiB of instructions since
                // the last completed field section, then returns -402.
                st.encoder_work = st.encoder_work.saturating_add(data.len());
                if st.encoder_work > 128 * 1024 {
                    frame_error(
                        &mut st,
                        QPACK_ENCODER_STREAM_ERROR,
                        "QPACK encoder work limit exceeded",
                    );
                    return false;
                }
                st.enc_buf.extend_from_slice(data);
                true
            }
            h3::STREAM_QPACK_DEC => {
                let mut buf = std::mem::take(&mut st.decoder_input);
                buf.extend_from_slice(data);
                match h3::qpack::feed_static_decoder(&buf) {
                    Ok(used) => {
                        buf.drain(..used);
                        st.decoder_input = buf;
                    }
                    Err(_) => frame_error(&mut st, 0x202, "invalid QPACK decoder instruction"),
                }
                false
            }
            _ => unreachable!(),
        }
    };
    if encoder {
        feed_qpack_encoder(sock);
    }
    false
}

fn end_uni(sock: &Arc<Xhttp3Socket>, sid: StreamId) {
    let mut st = sock.st.lock().unwrap();
    let role = st.uni_role.remove(&sid);
    let partial = st
        .uni_pending
        .remove(&sid)
        .is_some_and(|buf| !buf.is_empty());
    if matches!(role, Some(0 | 2 | 3)) {
        frame_error(&mut st, 0x104, "critical unidirectional stream ended");
    } else if partial {
        frame_error(&mut st, 0x101, "truncated unidirectional stream type");
    }
}

fn feed_qpack_encoder(sock: &Arc<Xhttp3Socket>) {
    let fed = {
        let mut st = sock.st.lock().unwrap();
        let mut buf = std::mem::take(&mut st.enc_buf);
        match st.qpdec.feed_encoder(&buf) {
            Ok(consumed) => {
                buf.drain(..consumed);
                st.enc_buf = buf;
                consumed > 0
            }
            Err(_) => {
                // Malformed encoder instruction — a QPACK conn error in
                // nghttp3 terms.
                frame_error(
                    &mut st,
                    QPACK_ENCODER_STREAM_ERROR,
                    "invalid QPACK encoder instruction",
                );
                false
            }
        }
    };
    if fed {
        retry_blocked(sock);
        let mut st = sock.st.lock().unwrap();
        let received = st.qpdec.insert_count();
        if st.dead.is_none() && received > st.qp_known_received {
            let increment = received - st.qp_known_received;
            if decoder_instruction(&mut st, increment, 6, 0) {
                st.qp_known_received = received;
            }
        }
    }
}

/// `Readable` on a request stream — buffer, parse, then FIN/reset close.
fn on_req_readable(sock: &Arc<Xhttp3Socket>, q: &mut Quic, sid: StreamId) {
    if sid.initiator() == quinn_proto::Side::Server {
        frame_error(
            &mut sock.st.lock().unwrap(),
            0x103,
            "peer opened a bidirectional stream",
        );
        send_protocol_error(sock, q);
        return;
    }
    if q.stream_received_reset(sid).is_some() {
        close_quic_stream(sock, q, sid);
        return;
    }
    let context = read_context(sock, sid);
    let mut scratch = [0u8; 16384];
    loop {
        let paused = req_parse_with(sock, sid, &context);
        if send_protocol_error(sock, q) {
            return;
        }
        if paused || context.abandoned() {
            return;
        }
        if sock
            .st
            .lock()
            .unwrap()
            .req
            .get(&sid)
            .is_none_or(|request| request.message_failed)
        {
            return;
        }
        let room = context.room().min(scratch.len());
        if room == 0 {
            mark_read_paused(&mut sock.st.lock().unwrap(), sid);
            return;
        }
        match q.stream_read(sid, &mut scratch[..room]) {
            Ok(0) => {
                on_response_end(sock, sid);
                if send_protocol_error(sock, q) {
                    return;
                }
                q.retire_receive(sid);
                return;
            }
            Ok(n) => {
                if let Some(request) = sock.st.lock().unwrap().req.get_mut(&sid) {
                    request.buf.extend_from_slice(&scratch[..n]);
                }
                // Parse before consuming any more QUIC data. stream_read
                // returns MAX_DATA credit, so draining blindly would move an
                // unbounded network backlog into the application queue.
            }
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => return,
            Err(_) => {
                close_quic_stream(sock, q, sid);
                return;
            }
        }
    }
}

fn resume_paused_reads(sock: &Arc<Xhttp3Socket>, q: &mut Quic) {
    if !sock.read_ready.swap(false, Ordering::AcqRel) {
        return;
    }
    let streams: Vec<_> = sock
        .st
        .lock()
        .unwrap()
        .paused_reads
        .iter()
        .copied()
        .collect();
    for sid in streams {
        on_req_readable(sock, q, sid);
    }
    let st = sock.st.lock().unwrap();
    if st.paused_reads.is_empty() {
        st.receive.waiting.store(false, Ordering::Release);
    }
}

// ---------------------------------------------------------------------------
// `setupHTTP3` + the pump — `tcpSocket_didReadData:`/`flushEgress`/
// `updateFlushTimer` as a QUIC event loop.
// ---------------------------------------------------------------------------

/// `setupHTTP3` (0x1001c5b48): our three unidirectional streams —
/// control + SETTINGS, QPACK encoder, QPACK decoder.
fn setup_h3(sock: &Arc<Xhttp3Socket>, q: &mut Quic) -> io::Result<()> {
    let ctrl = q
        .open_uni()
        .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "xhttp h3 uni streams exhausted"))?;
    q.stream_write(ctrl, &[0x00])
        .map_err(|e| io::Error::new(e.kind(), format!("xhttp h3 control stream: {e}")))?;
    // SETTINGS — the binary's fixed pair: QPACK_MAX_TABLE_CAPACITY=4096,
    // QPACK_BLOCKED_STREAMS=100 (the literal `settings_payload`).
    let settings = h3::frame(h3::FRAME_SETTINGS, &h3::settings_payload());
    q.stream_write(ctrl, &settings)
        .map_err(|e| io::Error::new(e.kind(), format!("xhttp h3 settings: {e}")))?;
    let enc = q
        .open_uni()
        .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "xhttp h3 uni streams exhausted"))?;
    q.stream_write(enc, &[0x02])
        .map_err(|e| io::Error::new(e.kind(), format!("xhttp h3 encoder stream: {e}")))?;
    let dec = q
        .open_uni()
        .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "xhttp h3 uni streams exhausted"))?;
    q.stream_write(dec, &[0x03])
        .map_err(|e| io::Error::new(e.kind(), format!("xhttp h3 decoder stream: {e}")))?;
    let mut st = sock.st.lock().unwrap();
    st.ctrl_sid = Some(ctrl);
    st.enc_sid = Some(enc);
    st.dec_sid = Some(dec);
    Ok(())
}

/// `maybeHandshakeQueueStreams` — both sockets h3-ready ⇒ `handshaked`
/// on self and the paired download socket, then drain `queueStreamIds`.
fn maybe_handshake_queue(sock: &Arc<Xhttp3Socket>) {
    if sock.handshaked() {
        return;
    }
    if !sock.h3ready.load(Ordering::SeqCst) {
        return;
    }
    if let Some(dl) = sock.download_sock.lock().unwrap().as_ref() {
        if !dl.h3ready.load(Ordering::SeqCst) {
            return;
        }
        if !dl.handshaked() {
            dl.handshaked.store(true, Ordering::SeqCst);
            let queued = {
                let mut st = sock.sess.st.lock().unwrap();
                st.h3
                    .as_mut()
                    .map(|p| std::mem::take(&mut p.queued))
                    .unwrap_or_default()
            };
            for id in queued {
                if let Some(sock2) = {
                    sock.sess
                        .st
                        .lock()
                        .unwrap()
                        .h3
                        .as_ref()
                        .and_then(|p| p.sock_of.get(&id).cloned())
                } {
                    sock2.st.lock().unwrap().ops.push_back(Op::Open(id));
                    sock2.kick();
                }
            }
        }
        sock.handshaked.store(true, Ordering::SeqCst);
        return;
    }
    sock.handshaked.store(true, Ordering::SeqCst);
    let queued = {
        let mut st = sock.sess.st.lock().unwrap();
        st.h3
            .as_mut()
            .map(|p| std::mem::take(&mut p.queued))
            .unwrap_or_default()
    };
    for id in queued {
        if let Some(sock2) = {
            sock.sess
                .st
                .lock()
                .unwrap()
                .h3
                .as_ref()
                .and_then(|p| p.sock_of.get(&id).cloned())
        } {
            sock2.st.lock().unwrap().ops.push_back(Op::Open(id));
            sock2.kick();
        }
    }
}

/// The QUIC pump — `tcpSocket_didReadData:` + `flushEgress` +
/// `updateFlushTimer` in one loop: ops → maybeDequeue → send_bufs →
/// poll(UDP+kick | quic-expiry) → `conn.pump` → stream events.
fn h3_pump(mut q: Quic, kick_rd: std::net::UdpSocket, sock: Arc<Xhttp3Socket>) {
    if let Err(e) = q.wait_connected(HANDSHAKE_TIMEOUT) {
        // `doReceiveDataWithSocket:` during handshake — sslError →
        // `cert verify error => %s` kill; transport errors → the
        // `ngtcp2_conn_read_pkt => %s` reconnect ladder.
        let reason = q
            .lost()
            .map(str::to_string)
            .unwrap_or_else(|| e.to_string());
        if q.lost_crypto() {
            sock.kill_reason(&format!("cert verify error => {reason}"));
        } else {
            sock.conn_gone(format!("ngtcp2_conn_read_pkt => {reason}"));
        }
        return;
    }
    if let Err(e) = setup_h3(&sock, &mut q) {
        sock.conn_gone(e.to_string());
        return;
    }
    sock.h3ready.store(true, Ordering::SeqCst);
    maybe_handshake_queue(&sock);
    let mut tmp = [0u8; 64];
    loop {
        if sock.closed.load(Ordering::SeqCst) || sock.sess.expire_idle() {
            return;
        }
        resume_paused_reads(&sock, &mut q);
        // Apply ACK release before dequeueing so queued writes do not wait
        // for an unrelated timer after the native ACK gate opens.
        retire_acked(&mut sock.st.lock().unwrap());
        apply_ops(&sock, &mut q);
        loop {
            sock.process_accepted();
            maybe_dequeue(&sock, &mut q);
            flush_send(&sock, &mut q);
            let st = sock.st.lock().unwrap();
            if st.dead.is_some()
                || st.write_blocked
                || st.flags & ST_BLOCKED != 0
                || (st.current.is_none() && st.write_q.is_empty())
            {
                break;
            }
        }
        // Decoder-stream bytes (section acks).
        {
            let mut st = sock.st.lock().unwrap();
            if !st.dec_out.is_empty() {
                if let Some(dsid) = st.dec_sid {
                    match q.stream_write(dsid, &st.dec_out) {
                        Ok(n) => {
                            st.dec_out.drain(..n);
                        }
                        Err(_) => {}
                    }
                } else {
                    st.dec_out.clear();
                }
            }
        }
        // `updateFlushTimer` — poll until the QUIC expiry (or readability).
        let timeout_ms = q
            .poll_timeout()
            .map(|t| {
                t.saturating_duration_since(Instant::now())
                    .as_millis()
                    .min(i32::MAX as u128) as i32
            })
            .unwrap_or(-1);
        let timeout_ms = sock.sess.idle_poll_timeout(timeout_ms);
        {
            let quic_fd = q
                .poll_socket()
                .unwrap_or_else(|| crate::poller::socket(&kick_rd));
            let mut fds = [
                crate::poller::PollFd::new(quic_fd, crate::poller::POLLIN),
                crate::poller::PollFd::new(crate::poller::socket(&kick_rd), crate::poller::POLLIN),
            ];
            let _ = crate::poller::poll(&mut fds, timeout_ms);
        }
        while kick_rd.recv(&mut tmp).is_ok() {}
        if let Err(e) = q.pump() {
            if !sock.closed.load(Ordering::SeqCst) {
                // UDP recv errno ≠ EAGAIN — the `closeWithReason` arm
                // of `doReceiveDataWithSocket:`.
                sock.kill_reason(&format!("ngtcp2_conn_read_pkt => {e}"));
            }
            return;
        }
        if let Some(e) = q.send_err() {
            if !sock.closed.load(Ordering::SeqCst) {
                // `handleSocketError` — non-transient `sendmsg` errno.
                sock.kill_reason(&format!("sendmsg returned error: {e}"));
            }
            return;
        }
        if !q.is_connected() {
            if !sock.closed.load(Ordering::SeqCst) {
                let r = q.lost().unwrap_or("connection lost").to_string();
                if q.lost_crypto() {
                    sock.kill_reason(&format!("cert verify error => {r}"));
                } else {
                    // The retriable `ngtcp2_conn_read_pkt` codes route
                    // through `reconnectWithReason:` (tries ladder).
                    sock.conn_gone(format!("ngtcp2_conn_read_pkt => {r}"));
                }
            }
            return;
        }
        // `lastIngressActive` — datagrams seen since the last check.
        {
            let mut st = sock.st.lock().unwrap();
            let rx = q.rx_count();
            if rx != st.rx_seen {
                st.rx_seen = rx;
                st.last_ingress = Instant::now();
            }
        }
        // Stream events — `readable`/`writable`/`finished`/`stopped` drain
        // per-queue (`Writable` needs no extra action: `flush_send` already
        // retries every cycle).
        while let Some(sid) = q.take_readable() {
            if sid.dir() == quinn_proto::Dir::Uni {
                on_uni_readable(&sock, &mut q, sid);
            } else {
                on_req_readable(&sock, &mut q, sid);
            }
        }
        while let Some(sid) = q.take_finished() {
            on_send_done(&sock, sid);
        }
        while let Some(sid) = q.take_stopped() {
            let critical = {
                let st = sock.st.lock().unwrap();
                [st.ctrl_sid, st.enc_sid, st.dec_sid].contains(&Some(sid))
            };
            if critical {
                frame_error(
                    &mut sock.st.lock().unwrap(),
                    0x104,
                    "peer stopped a critical stream",
                );
            } else {
                close_quic_stream(&sock, &mut q, sid);
            }
        }
        while q.take_writable().is_some() {}
        // Newly-accepted peer streams → drain readable ones.
        while let Some(sid) = q.accept_uni() {
            if sid.dir() == quinn_proto::Dir::Uni {
                on_uni_readable(&sock, &mut q, sid);
            } else {
                frame_error(
                    &mut sock.st.lock().unwrap(),
                    0x103,
                    "peer opened a bidirectional stream",
                );
            }
        }
        if send_protocol_error(&sock, &mut q) {
            return;
        }
        // Session death — propagate via `closeWithReason`.
        {
            let dead = sock.st.lock().unwrap().dead.clone();
            if let Some(reason) = dead {
                if !sock.closed.load(Ordering::SeqCst) {
                    sock.kill_reason(&reason);
                }
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Session glue — `addStream:`'s h3 half: pool pick, handshake queue, open.
// ---------------------------------------------------------------------------

/// `addResolvedStreamWithId:` for httpVersion == 3 — same flow as the h2
/// dispatch (member alloc → `socketWithStreamId:` pool pick → queue
/// until `handshaked` else `openWithStreamId:`), except the open itself
/// rides `Op::Open` onto the QUIC pump — `submit_request` needs the conn.
pub(crate) fn open_member(sess: &Arc<XhttpSession>) -> io::Result<Box<dyn Stream>> {
    let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
    let (member, id) = {
        let mut st = sess.st.lock().unwrap();
        if let Some(reason) = &st.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason.clone()));
        }
        let id = st.next_id;
        st.next_id = st.next_id.wrapping_add(1).max(1);
        st.reuse_times += 1;
        sess.mark_active_locked(&mut st);
        let member = Arc::new(Xh3Member {
            sess: sess.clone(),
            id,
            st: Mutex::new(Xh3MemberSt::default()),
            cv: Condvar::new(),
            received: Arc::new(AtomicUsize::new(0)),
            wake_wr,
            closed: AtomicBool::new(false),
            nb: AtomicBool::new(false),
            socket: OnceLock::new(),
            writable: Arc::new(Condvar::new()),
            #[cfg(test)]
            wait_probe: OnceLock::new(),
        });
        st.map.insert(id, Member::H3(member.clone()));
        (member, id)
    };
    let sock = match pick_socket(sess) {
        Ok(s) => s,
        Err(e) => {
            // `start` failure → `didDisconnectWithStreamId:` — the member
            // never exists.
            sess.st.lock().unwrap().map.remove(&id);
            return Err(e);
        }
    };
    sock.attach(&member, &sock);
    let queued = {
        let mut st = sess.st.lock().unwrap();
        let pool = st.h3.as_mut().expect("h3 session without pool");
        pool.sock_of.insert(id, sock.clone());
        if !sock.handshaked() {
            pool.queued.push(id);
            true
        } else {
            false
        }
    };
    if !queued {
        sock.st.lock().unwrap().ops.push_back(Op::Open(id));
        sock.kick();
    }
    Ok(Box::new(Xh3MemberStream::new(member, wake_rd)))
}

/// The pool pick — mirrors `XHTTP2Socket`'s reuse scan + `start()` spawn.
fn pick_socket(sess: &Arc<XhttpSession>) -> io::Result<Arc<Xhttp3Socket>> {
    let mut st = sess.st.lock().unwrap();
    if let Some(reason) = st.dead.clone() {
        return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
    }
    {
        let pool = st
            .h3
            .as_ref()
            .ok_or_else(|| io::Error::new(io::ErrorKind::BrokenPipe, "xhttp h3 pool missing"))?;
        for s in &pool.sockets {
            if s.is_available() {
                return Ok(s.clone());
            }
        }
    }
    let pool = st.h3.as_mut().unwrap();
    let id = pool.next_socket_id;
    pool.next_socket_id += 1;
    let sock = Arc::new(Xhttp3Socket::new(sess.clone(), id, false, None, None));
    pool.sockets.push_back(sock.clone());
    drop(st);
    if let Err(e) = sock.start() {
        let mut st = sess.st.lock().unwrap();
        if let Some(p) = st.h3.as_mut() {
            p.sockets.retain(|s| !Arc::ptr_eq(s, &sock));
        }
        return Err(e);
    }
    Ok(sock)
}

// ---------------------------------------------------------------------------
// QPACK decoder-stream helpers.
// ---------------------------------------------------------------------------

/// Prefix-int encoder for decoder-stream instructions (Section Ack =
/// `1xxxxxxx`, Insert Count Increment = `00xxxxxx`).
fn pint(out: &mut Vec<u8>, v: u64, prefix: u8, flags: u8) {
    let max = (1u64 << prefix) - 1;
    if v < max {
        out.push(flags | v as u8);
        return;
    }
    out.push(flags | max as u8);
    let mut r = v - max;
    while r >= 0x80 {
        out.push((r as u8 & 0x7f) | 0x80);
        r >>= 7;
    }
    out.push(r as u8);
}

// ---------------------------------------------------------------------------
// Tests — pure-state engine checks plus a live QUIC+H3 loopback peer
// (quinn-proto server side, same pattern as `quic.rs`'s echo_server).
// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::Server;
    use quinn_proto::{Connection, ConnectionHandle, DatagramEvent, Dir, Endpoint};
    use rustls::pki_types::{CertificateDer, PrivateKeyDer};
    use std::net::UdpSocket;
    use std::sync::mpsc;

    /// The minted CA + `quic.test` leaf shared with the quic/xhttp2 tests.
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

    /// `hpkp` pin over the CA's DER — the loopback server presents
    /// `[leaf, CA]`, so a chain-cert match verifies it (`PinVerify`).
    fn ca_pin() -> String {
        crate::tls::pin_hex_of_der(&pem_der(CA_PEM))
    }

    /// `sessionWithServer:` input — tls + a single `h3` alpn resolves to
    /// `DLWXHTTP3Socket` (httpVersion == 3).
    fn srv(port: u16, mode: &str) -> Server {
        Server {
            kind: "Vmess".into(),
            host: "127.0.0.1".into(),
            port,
            obfs: "xhttp".into(),
            mode: mode.into(),
            tls: true,
            alpn: "h3".into(),
            sni: "quic.test".into(),
            hpkp: ca_pin(),
            ..Server::default()
        }
    }

    /// A handshaken QUIC conn to `port` — `open_bidi`/`open_uni` need the
    /// peer's transport params, so the state-machine legs run on a real
    /// conn against the loopback server.
    fn live_quic(port: u16) -> Quic {
        let remote: std::net::SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut tls = crate::tls::insecure_config();
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let mut q = Quic::new(
            remote,
            "quic.test",
            Arc::new(tls),
            crate::quic::transport_config_h3(5, ""),
        )
        .unwrap();
        q.wait_connected(Duration::from_secs(10)).unwrap();
        q
    }

    fn mk_member(sess: &Arc<XhttpSession>, id: u32) -> Arc<Xh3Member> {
        let (_rd, wr) = crate::mux_cool::wake_pair().unwrap();
        Arc::new(Xh3Member {
            sess: sess.clone(),
            id,
            st: Mutex::new(Xh3MemberSt::default()),
            cv: Condvar::new(),
            received: Arc::new(AtomicUsize::new(0)),
            wake_wr: wr,
            closed: AtomicBool::new(false),
            nb: AtomicBool::new(false),
            socket: OnceLock::new(),
            writable: Arc::new(Condvar::new()),
            #[cfg(test)]
            wait_probe: OnceLock::new(),
        })
    }

    fn mk_sock(sess: &Arc<XhttpSession>) -> Arc<Xhttp3Socket> {
        Arc::new(Xhttp3Socket::new(sess.clone(), 1, false, None, None))
    }

    /// Register a member the way `open_member` does (map + sock_of).
    fn bind(sess: &Arc<XhttpSession>, sock: &Arc<Xhttp3Socket>, id: u32) -> Arc<Xh3Member> {
        let m = mk_member(sess, id);
        sock.attach(&m, sock);
        sess.st
            .lock()
            .unwrap()
            .map
            .insert(id, Member::H3(m.clone()));
        sess.st
            .lock()
            .unwrap()
            .h3
            .as_mut()
            .unwrap()
            .sock_of
            .insert(id, sock.clone());
        m
    }

    /// Decode one outbound chunk into (HEADERS fields, DATA payloads).
    fn decode_chunk(data: &[u8]) -> (Vec<(String, String)>, Vec<Vec<u8>>) {
        let mut buf = data.to_vec();
        let mut dec = h3::qpack::Decoder::new();
        let mut fields = Vec::new();
        let mut datas = Vec::new();
        while let Some((typ, payload)) = h3::pop_frame(&mut buf) {
            match typ {
                t if t == h3::FRAME_HEADERS => {
                    fields = dec.decode_block(&payload).unwrap();
                }
                t if t == h3::FRAME_DATA => datas.push(payload),
                _ => {}
            }
        }
        (fields, datas)
    }

    fn field<'a>(fields: &'a [(String, String)], name: &str) -> Option<&'a str> {
        fields
            .iter()
            .find(|(n, _)| n == name)
            .map(|(_, v)| v.as_str())
    }

    // ---- pure helpers -------------------------------------------------

    fn send_fixture() -> (Arc<Xhttp3Socket>, Xh3MemberStream) {
        send_fixture_mode("stream-one")
    }

    fn send_fixture_mode(mode: &str) -> (Arc<Xhttp3Socket>, Xh3MemberStream) {
        let sess = XhttpSession::connect(&srv(443, mode)).unwrap();
        let sock = mk_sock(&sess);
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair().unwrap();
        let mut member = mk_member(&sess, 7);
        Arc::get_mut(&mut member).unwrap().wake_wr = wake_wr;
        {
            let mut st = sess.st.lock().unwrap();
            st.map.insert(7, Member::H3(member.clone()));
            st.h3.as_mut().unwrap().sock_of.insert(7, sock.clone());
        }
        sock.attach(&member, &sock);
        let stream = Xh3MemberStream::new(member, wake_rd);
        stream.set_nonblocking(true).unwrap();
        (sock, stream)
    }

    #[test]
    fn h3_byte_admission_bounds_prehandshake_backlog() {
        let (_sock, mut stream) = send_fixture();
        let block = [0x5a; 32 * 1024];
        let mut accepted = 0;
        for _ in 0..64 {
            match stream.write(&block) {
                Ok(n) => accepted += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(accepted > 0 && accepted <= 256 * 1024);
                    return;
                }
                Err(e) => panic!("unexpected write error: {e}"),
            }
        }
        panic!("handshake pending accepted {accepted} bytes without backpressure");
    }

    #[test]
    fn h3_byte_admission_large_write_accepts_only_a_bounded_prefix() {
        let (_sock, mut stream) = send_fixture();
        let accepted = stream.write(&vec![0x5a; 1024 * 1024]).unwrap();
        assert!(accepted > 0 && accepted <= 32 * 1024, "accepted {accepted}");
    }

    #[test]
    fn h3_byte_admission_flush_waits_for_transport_progress() {
        let (_sock, mut stream) = send_fixture();
        stream.write_all(b"not handshaken yet").unwrap();
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }

    #[test]
    fn h3_byte_admission_dropping_duplicate_preserves_live_member() {
        let (_sock, mut stream) = send_fixture();
        drop(stream.dup().unwrap());
        assert_eq!(stream.write(b"still alive").unwrap(), 11);
        assert!(!stream.core.closed.load(Ordering::SeqCst));
    }

    #[test]
    fn h3_byte_admission_nonblocking_ack_gate_returns_without_waiting() {
        let (sock, mut stream) = send_fixture();
        stream.core.st.lock().unwrap().opened = true;
        sock.h3ready.store(true, Ordering::SeqCst);
        sock.st.lock().unwrap().write_blocked = true;
        let (tx, rx) = std::sync::mpsc::channel();
        let worker = std::thread::spawn(move || {
            tx.send(stream.write(b"blocked")).unwrap();
            stream
        });
        let observed = rx.recv_timeout(Duration::from_millis(200));
        // Always release the old blocking implementation before asserting.
        {
            let mut st = sock.st.lock().unwrap();
            st.write_blocked = false;
            st.send.notify(true);
        }
        let _stream = worker.join().unwrap();
        let result = observed.expect("nonblocking write waited for an ACK");
        assert_eq!(result.unwrap_err().kind(), io::ErrorKind::WouldBlock);
    }

    #[test]
    fn h3_byte_admission_quic_acceptance_keeps_charge_until_actual_ack() {
        let (sock, mut stream) = send_fixture();
        let (port, _rx, _grant) = spawn_server(false, 200);
        let mut quic = live_quic(port);
        apply_open(&sock, &mut quic, stream.core.id);
        stream.write_all(&[0x5a; 32768]).unwrap();
        let charged = sock.st.lock().unwrap().send.charged;
        sock.process_accepted();
        maybe_dequeue(&sock, &mut quic);
        flush_send(&sock, &mut quic);
        stream.flush().unwrap();
        {
            let st = sock.st.lock().unwrap();
            assert_eq!(st.send.charged, charged);
            assert_eq!(st.ack_q.len(), 1);
            assert!(st.ack_q[0].accepted);
            assert!(
                !st.ack_q[0].bytes.is_unique(),
                "QUIC must still own the sent buffer"
            );
        }
        let deadline = Instant::now() + Duration::from_secs(5);
        loop {
            quic.pump().unwrap();
            flush_send(&sock, &mut quic);
            if sock.st.lock().unwrap().send.charged == 0 {
                break;
            }
            assert!(
                Instant::now() < deadline,
                "ACK did not release the byte reservation"
            );
            quic.poll_wait(Duration::from_millis(20)).unwrap();
        }
        assert!(sock.st.lock().unwrap().ack_q.is_empty());
    }

    #[test]
    fn h3_byte_admission_reset_releases_partially_accepted_quic_buffer() {
        let (sock, mut stream) = send_fixture();
        let (port, _rx, _grant) = spawn_server(false, 200);
        let mut quic = live_quic(port);
        sock.h3ready.store(true, Ordering::SeqCst);
        apply_open(&sock, &mut quic, stream.core.id);
        stream.write_all(&[0x5a; 32768]).unwrap();
        sock.process_accepted();
        maybe_dequeue(&sock, &mut quic);
        flush_send(&sock, &mut quic);
        let charged = sock.st.lock().unwrap().send.charged;
        assert!(charged > 0);
        stream.kill().unwrap();
        // The socket has not processed RESET yet, so QUIC's allocation remains.
        assert_eq!(sock.st.lock().unwrap().send.charged, charged);
        apply_ops(&sock, &mut quic);
        let st = sock.st.lock().unwrap();
        assert_eq!(st.send.charged, 0);
        assert!(st.ack_q.is_empty());
        assert!(st.send.accounts.is_empty());
    }

    #[test]
    fn h3_byte_admission_half_close_keeps_response_and_is_idempotent() {
        let (sock, mut stream) = send_fixture();
        let (port, _rx, _grant) = spawn_server(false, 200);
        let mut quic = live_quic(port);
        apply_open(&sock, &mut quic, stream.core.id);
        stream.write_all(b"request").unwrap();
        assert_eq!(
            stream.shutdown_write().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let submitted = sock.st.lock().unwrap().send.accounts[&7].submitted;
        sock.process_accepted();
        maybe_dequeue(&sock, &mut quic);
        flush_send(&sock, &mut quic);
        stream.shutdown_write().unwrap();
        stream.shutdown_write().unwrap();
        assert_eq!(
            sock.st.lock().unwrap().send.accounts[&7].submitted,
            submitted
        );
        assert!(!stream.core.closed.load(Ordering::SeqCst));
        assert!(sock.entries.lock().unwrap().contains_key(&7));
        assert_eq!(
            stream.write(b"late").unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        stream.core.deliver(b"response");
        let mut response = [0; 8];
        stream.read_exact(&mut response).unwrap();
        assert_eq!(&response, b"response");
    }

    #[test]
    fn h3_byte_admission_cancel_wakes_blocking_writer_and_flush() {
        for flush in [false, true] {
            let (sock, mut stream) = send_fixture();
            while stream.write(&[0x5a; 32768]).is_ok() {}
            let (parked_tx, parked_rx) = std::sync::mpsc::channel();
            stream.core.wait_probe.set(parked_tx).unwrap();
            let mut writer = stream.dup().unwrap();
            writer.set_nonblocking(false).unwrap();
            let child = std::thread::spawn(move || {
                if flush {
                    writer.flush()
                } else {
                    writer.write(&[0x5a; 32768]).map(|_| ())
                }
            });
            let parked = parked_rx.recv_timeout(Duration::from_secs(3));
            stream.kill().unwrap();
            let result = child.join().unwrap();
            assert!(
                parked.is_ok(),
                "writer did not wait on its completion/capacity predicate"
            );
            assert_eq!(result.unwrap_err().kind(), io::ErrorKind::BrokenPipe);
            assert_eq!(sock.st.lock().unwrap().send.charged, 0);
        }
    }

    #[test]
    fn h3_byte_admission_response_fin_preserves_unfinished_upload() {
        let (sock, mut stream) = send_fixture();
        let (port, _rx, _grant) = spawn_server(false, 200);
        let mut quic = live_quic(port);
        apply_open(&sock, &mut quic, stream.core.id);
        stream.write_all(b"first").unwrap();
        sock.process_accepted();
        maybe_dequeue(&sock, &mut quic);
        let sid = sock.entries.lock().unwrap()[&7].upload_id.unwrap();
        let charged = sock.st.lock().unwrap().send.charged;
        qpack_request_headers(&sock, sid, &[0, 0, 0xd9]);
        on_response_end(&sock, sid);
        assert_eq!(stream.read(&mut [0; 8]).unwrap(), 0);
        assert_eq!(sock.st.lock().unwrap().send.charged, charged);
        assert!(sock.st.lock().unwrap().send_bufs.contains_key(&sid));
        stream.write_all(b"tail").unwrap();
        sock.process_accepted();
        maybe_dequeue(&sock, &mut quic);
        flush_send(&sock, &mut quic);
        stream.flush().unwrap();
        assert!(!stream.core.closed.load(Ordering::SeqCst));
        assert!(sock.st.lock().unwrap().req.contains_key(&sid));
    }

    #[test]
    fn h3_byte_admission_cancel_includes_orphan_packet_posts() {
        let (sock, mut stream) = send_fixture_mode("packet-up");
        let (port, _rx, _grant) = spawn_server(false, 200);
        let mut quic = live_quic(port);
        sock.h3ready.store(true, Ordering::SeqCst);
        apply_open(&sock, &mut quic, stream.core.id);
        stream.write_all(&[0x5a; 32768]).unwrap();
        sock.process_accepted();
        maybe_dequeue(&sock, &mut quic);
        flush_send(&sock, &mut quic);
        let sid = sock.st.lock().unwrap().ack_q.front().unwrap().sid;
        on_fields(&sock, sid, &[(":status".into(), "200".into())]);
        assert!(!sock.st.lock().unwrap().sid_member.contains_key(&sid));
        assert!(sock.st.lock().unwrap().send.charged > 0);
        stream.kill().unwrap();
        apply_ops(&sock, &mut quic);
        assert_eq!(sock.st.lock().unwrap().send.charged, 0);
        assert!(sock.st.lock().unwrap().ack_q.is_empty());
    }

    #[test]
    fn h3_byte_admission_writer_notifications_do_not_share_read_or_duplicate_wakes() {
        let (_sock, mut stream) = send_fixture();
        while stream.write(&[0x5a; 32768]).is_ok() {}
        let mut duplicate = stream.dup().unwrap();
        assert_eq!(
            duplicate.write(&[0x5a; 32768]).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let mut first = Vec::new();
        let mut second = Vec::new();
        stream.poll_stream_set(&mut first, false, true).unwrap();
        duplicate.poll_stream_set(&mut second, false, true).unwrap();
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 0);
        stream.kill().unwrap();
        assert_eq!(stream.read(&mut [0; 8]).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 1);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 1);
    }

    #[test]
    fn h3_byte_admission_socket_budget_is_shared_before_handshake() {
        let (sock, _stream) = send_fixture();
        let mut accepted = 0usize;
        for id in 20..36 {
            let member = bind(&sock.sess, &sock, id);
            member.nb.store(true, Ordering::SeqCst);
            let mut one = 0usize;
            while let Ok(n) = member.write_data(&[0x5a; 32768]) {
                one += n;
            }
            assert!(one <= send::MEMBER_LIMIT);
            accepted += one;
        }
        assert!(accepted > send::MEMBER_LIMIT && accepted <= send::SOCKET_LIMIT);
        assert!(sock.st.lock().unwrap().send.charged <= send::SOCKET_LIMIT);
        sock.sess.kill("test complete");
    }

    fn receive_fixture() -> (Arc<Xhttp3Socket>, Xh3MemberStream, StreamId) {
        receive_fixture_mode("stream-one")
    }

    fn receive_fixture_mode(mode: &str) -> (Arc<Xhttp3Socket>, Xh3MemberStream, StreamId) {
        let (sock, stream) = send_fixture_mode(mode);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "receive-test".into(),
                seq: 0,
                upload_id: Some(sid),
                download_id: Some(sid),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: stream.core.clone(),
            },
        );
        {
            let mut st = sock.st.lock().unwrap();
            let mut request = ReqSt::new();
            request.message.begin_headers().unwrap();
            request.message.field(":status", "200").unwrap();
            request.message.end_headers().unwrap();
            st.req.insert(sid, request);
            st.sid_member.insert(sid, 7);
        }
        (sock, stream, sid)
    }

    #[test]
    fn h3_receive_partial_reads_keep_credit_and_level_readiness() {
        let (sock, mut stream, sid) = receive_fixture();
        on_req_data(&sock, sid, &[0x5a; 32768]);
        let quota = sock.st.lock().unwrap().receive.clone();
        let charged = 32768 + receive::OVERHEAD;
        let mut first = [0];
        stream.read_exact(&mut first).unwrap();
        assert_eq!(first, [0x5a]);
        assert_eq!(quota.charged.load(Ordering::Acquire), charged);
        let mut fds = Vec::new();
        stream.poll_stream_set(&mut fds, true, false).unwrap();
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 1);
        stream.read_exact(&mut [0; 32767]).unwrap();
        assert_eq!(quota.charged.load(Ordering::Acquire), 0);
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 0);
        assert!(
            !sock.read_ready.load(Ordering::Acquire),
            "healthy reads do not need pump kicks"
        );
        stream.core.eof();
        assert_eq!(stream.read(&mut first).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 1);
    }

    #[test]
    fn h3_receive_transfers_a_complete_staging_buffer_without_another_payload_allocation() {
        let (sock, mut stream, sid) = receive_fixture();
        let payload = vec![0x5a; 32768];
        let original = payload.as_ptr() as usize;
        let capacity = payload.capacity();
        {
            let mut st = sock.st.lock().unwrap();
            let request = st.req.get_mut(&sid).unwrap();
            request.data_rem = payload.len() as u64;
            request.buf = payload;
        }
        assert!(!req_parse(&sock, sid));
        let retained = stream
            .core
            .st
            .lock()
            .unwrap()
            .q
            .front()
            .unwrap()
            .remaining()
            .as_ptr() as usize;
        assert_eq!(
            retained, original,
            "the complete DATA allocation should transfer to its reader"
        );
        assert_eq!(
            stream.core.received.load(Ordering::Acquire),
            capacity + receive::OVERHEAD
        );
        let mut actual = vec![0; 32768];
        stream.read_exact(&mut actual).unwrap();
        assert!(actual.iter().all(|byte| *byte == 0x5a));
        assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
    }

    #[test]
    fn h3_receive_sparse_staging_does_not_transfer_oversized_storage() {
        let (sock, mut stream, sid) = receive_fixture();
        let mut staging = Vec::with_capacity(1024 * 1024);
        staging.extend_from_slice(&[0x5a; 8192]);
        let original = staging.as_ptr() as usize;
        {
            let mut st = sock.st.lock().unwrap();
            let request = st.req.get_mut(&sid).unwrap();
            request.data_rem = staging.len() as u64;
            request.buf = staging;
        }
        assert!(!req_parse(&sock, sid));
        let retained = stream
            .core
            .st
            .lock()
            .unwrap()
            .q
            .front()
            .unwrap()
            .remaining()
            .as_ptr() as usize;
        assert_ne!(retained, original);
        assert!(stream.core.received.load(Ordering::Acquire) < 16 * 1024);
        stream.read_exact(&mut [0; 8192]).unwrap();
        assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
    }

    #[test]
    fn h3_receive_transferred_spare_capacity_stays_charged_through_partial_reads() {
        let (sock, mut stream, sid) = receive_fixture();
        let mut staging = Vec::with_capacity(65536);
        staging.extend_from_slice(&[0x5a; 32768]);
        let original = staging.as_ptr() as usize;
        {
            let mut st = sock.st.lock().unwrap();
            let request = st.req.get_mut(&sid).unwrap();
            request.data_rem = staging.len() as u64;
            request.buf = staging;
        }
        assert!(!req_parse(&sock, sid));
        let retained = stream
            .core
            .st
            .lock()
            .unwrap()
            .q
            .front()
            .unwrap()
            .remaining()
            .as_ptr() as usize;
        assert_eq!(retained, original);
        stream.read_exact(&mut [0; 1]).unwrap();
        assert_eq!(
            stream.core.received.load(Ordering::Acquire),
            65536 + receive::OVERHEAD
        );
        stream.read_exact(&mut [0; 32767]).unwrap();
        assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
    }

    #[test]
    fn h3_receive_large_frame_pauses_and_preserves_every_byte() {
        let (sock, mut stream, sid) = receive_fixture();
        let payload: Vec<_> = (0..400_000).map(|n| (n % 251) as u8).collect();
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf =
            h3::frame(h3::FRAME_DATA, &payload);
        assert!(req_parse(&sock, sid));
        assert!(stream.core.received.load(Ordering::Acquire) <= receive::MEMBER_LIMIT);
        assert!(sock.st.lock().unwrap().paused_reads.contains(&sid));
        let mut actual = Vec::new();
        let mut chunk = [0; 32768];
        while actual.len() < payload.len() {
            let n = stream.read(&mut chunk).unwrap();
            assert!(n > 0);
            actual.extend_from_slice(&chunk[..n]);
            req_parse(&sock, sid);
        }
        assert_eq!(actual, payload);
        assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
        let st = sock.st.lock().unwrap();
        assert_eq!(st.receive.charged.load(Ordering::Acquire), 0);
        assert!(st.req[&sid].buf.is_empty());
        assert_eq!(st.req[&sid].data_rem, 0);
        assert!(st.paused_reads.is_empty());
    }

    #[test]
    fn h3_receive_draining_small_chunks_releases_queue_storage() {
        let (sock, mut stream, sid) = receive_fixture();
        for _ in 0..200 {
            on_req_data(&sock, sid, &[0x5a]);
        }
        assert!(stream.core.st.lock().unwrap().q.capacity() >= 200);
        let mut data = [0; 200];
        stream.read_exact(&mut data).unwrap();
        assert_eq!(data, [0x5a; 200]);
        assert!(stream.core.st.lock().unwrap().q.capacity() <= 4);
        assert_eq!(
            sock.st
                .lock()
                .unwrap()
                .receive
                .charged
                .load(Ordering::Acquire),
            0
        );
    }

    #[test]
    fn h3_receive_live_quic_resumes_after_application_drains() {
        let (port, _rx, _grant) = spawn_server(true, 200);
        let sess = live_sess(port, "stream-one");
        let mut stream = sess.open().unwrap();
        let core = {
            let st = sess.st.lock().unwrap();
            st.map
                .values()
                .find_map(|member| match member {
                    Member::H3(core) => Some(core.clone()),
                    _ => None,
                })
                .unwrap()
        };
        let sock = core.upload_socket().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        sock.st.lock().unwrap().read_pause_probe = Some(tx);
        let payload = vec![0x5a; 512 * 1024];
        stream.write_all(&payload).unwrap();
        let paused = rx.recv_timeout(crate::testscale::dur_secs(5));
        let held = core.received.load(Ordering::Acquire);
        assert!(
            paused.is_ok(),
            "QUIC reader never stopped for the application queue"
        );
        assert!(held > 0 && held <= receive::MEMBER_LIMIT);
        let mut actual = vec![0; payload.len()];
        stream.read_exact(&mut actual).unwrap();
        assert_eq!(actual, payload);
        assert_eq!(core.received.load(Ordering::Acquire), 0);
        sess.kill("test complete");
    }

    #[test]
    fn h3_receive_split_pair_charges_and_wakes_only_the_download_socket() {
        let (upload, mut stream, sid) = receive_fixture_mode("stream-up");
        let download = Arc::new(Xhttp3Socket::new(
            upload.sess.clone(),
            0,
            true,
            Some(Arc::downgrade(&upload)),
            Some(upload.entries.clone()),
        ));
        *upload.download_sock.lock().unwrap() = Some(download.clone());
        download.st.lock().unwrap().sid_member.insert(sid, 7);
        // Both transports can use the same QUIC ID: the physical socket is
        // part of the reader's identity, not just the numeric stream ID.
        on_req_data(&upload, sid, b"wrong side");
        assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
        on_req_data(&download, sid, b"download");
        let quota = download.st.lock().unwrap().receive.clone();
        quota.waiting.store(true, Ordering::Release);
        let mut data = [0; 8];
        stream.read_exact(&mut data).unwrap();
        assert_eq!(&data, b"download");
        assert!(download.read_ready.load(Ordering::Acquire));
        assert!(!upload.read_ready.load(Ordering::Acquire));
        assert_eq!(quota.charged.load(Ordering::Acquire), 0);
    }

    #[test]
    fn h3_receive_failed_member_is_not_reopened_by_a_stale_handshake_item() {
        let sess = XhttpSession::connect(&srv(443, "stream-one")).unwrap();
        let sock = mk_sock(&sess);
        let member = bind(&sess, &sock, 7);
        member.fail("old connection failed");
        let (port, _rx, _grant) = spawn_server(false, 200);
        let mut quic = live_quic(port);
        apply_open(&sock, &mut quic, 7);
        assert!(sock.entries.lock().unwrap().is_empty());
        assert_eq!(sock.st.lock().unwrap().reuse_times, 0);
    }

    #[test]
    fn h3_frame_unknown_payload_is_discarded_incrementally() {
        let (sock, stream, sid) = receive_fixture();
        let mut header = Vec::new();
        h3::put_varint(&mut header, 0x21);
        h3::put_varint(&mut header, 256 * 1024);
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = header;
        req_parse(&sock, sid);
        for _ in 0..16 {
            sock.st
                .lock()
                .unwrap()
                .req
                .get_mut(&sid)
                .unwrap()
                .buf
                .extend_from_slice(&[0x5a; 16384]);
            assert!(!req_parse(&sock, sid));
            let retained = sock.st.lock().unwrap().req[&sid].buf.len();
            assert_eq!(retained, 0, "unknown frame payload must not accumulate");
        }
        assert!(sock.st.lock().unwrap().req[&sid].cur.is_none());
        assert_eq!(stream.core.st.lock().unwrap().queued_bytes, 0);
    }

    #[test]
    fn h3_frame_unknown_extension_preserves_following_data() {
        let (sock, mut stream, sid) = receive_fixture();
        let mut wire = h3::frame(0x21, b"ignored extension");
        wire.extend_from_slice(&h3::frame(h3::FRAME_DATA, b"after extension"));
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        assert!(!req_parse(&sock, sid));
        let mut data = [0; 15];
        stream.read_exact(&mut data).unwrap();
        assert_eq!(&data, b"after extension");
    }

    #[test]
    fn h3_frame_clean_fin_rejects_incomplete_header_or_payload() {
        for case in 0..4 {
            let (sock, _stream, sid) = receive_fixture();
            {
                let mut st = sock.st.lock().unwrap();
                let request = st.req.get_mut(&sid).unwrap();
                match case {
                    0 => request.buf = vec![0x40],
                    1 => request.data_rem = 9,
                    2 => request.cur = Some((h3::FRAME_HEADERS, 9)),
                    _ => request.cur = Some((0x21, 9)),
                }
            }
            on_response_end(&sock, sid);
            assert!(
                sock.st.lock().unwrap().dead.is_some(),
                "truncated frame case {case} became a normal EOF"
            );
        }
    }

    #[test]
    fn h3_frame_control_and_http2_reserved_types_are_rejected_on_requests() {
        for typ in [2, 3, 4, 6, 7, 8, 9, 13] {
            let (sock, _stream, sid) = receive_fixture();
            let mut header = Vec::new();
            h3::put_varint(&mut header, typ);
            h3::put_varint(&mut header, 1024 * 1024);
            sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = header;
            req_parse(&sock, sid);
            assert!(
                sock.st.lock().unwrap().dead.is_some(),
                "illegal request frame {typ} was accepted"
            );
        }
    }

    #[test]
    fn h3_frame_push_promise_requires_advertised_push_credit() {
        let (sock, _stream, sid) = receive_fixture();
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = h3::frame(5, &[0]);
        req_parse(&sock, sid);
        assert_eq!(sock.st.lock().unwrap().protocol_error, Some(H3_ID_ERROR));
    }

    #[test]
    fn h3_frame_boundary_fin_after_empty_unknown_frame_remains_clean() {
        let (sock, mut stream, sid) = receive_fixture();
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = h3::frame(0x21, &[]);
        assert!(!req_parse(&sock, sid));
        on_response_end(&sock, sid);
        assert!(sock.st.lock().unwrap().dead.is_none());
        assert_eq!(stream.read(&mut [0; 1]).unwrap(), 0);
    }

    #[test]
    fn pint_section_ack() {
        // sid 4 → single byte (152 needs the extension byte).
        let mut b = Vec::new();
        pint(&mut b, 4, 7, 0x80);
        assert_eq!(b, vec![0x84]);
        b.clear();
        pint(&mut b, 127, 7, 0x80);
        assert_eq!(b, vec![0xff, 0x00]);
        b.clear();
        pint(&mut b, 152, 7, 0x80);
        assert_eq!(b, vec![0xff, 0x19]);
    }

    fn header_fixture() -> (Arc<Xhttp3Socket>, Xh3MemberStream, StreamId) {
        let result = receive_fixture();
        result
            .0
            .st
            .lock()
            .unwrap()
            .req
            .get_mut(&result.2)
            .unwrap()
            .message = message::Response::default();
        result
    }

    fn qpack_status_insert(status: &[u8]) -> Vec<u8> {
        let mut wire = vec![0x3f, 0x45, 0x47]; // capacity 100, literal :status
        wire.extend_from_slice(b":status");
        wire.push(status.len() as u8);
        wire.extend_from_slice(status);
        wire
    }

    fn qpack_request_headers(sock: &Arc<Xhttp3Socket>, sid: StreamId, block: &[u8]) {
        sock.st
            .lock()
            .unwrap()
            .req
            .get_mut(&sid)
            .unwrap()
            .buf
            .extend_from_slice(&h3::frame(h3::FRAME_HEADERS, block));
        req_parse(sock, sid);
    }

    #[test]
    fn h3_qpack_malformed_section_closes_connection() {
        let (sock, _stream, sid) = header_fixture();
        qpack_request_headers(&sock, sid, &[0xff]);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(0x200));
    }

    #[test]
    fn h3_qpack_static_section_has_no_acknowledgment() {
        let (sock, _stream, sid) = header_fixture();
        qpack_request_headers(&sock, sid, &[0, 0, 0xd9]); // static :status 200
        let output = sock.st.lock().unwrap().dec_out.clone();
        assert!(output.is_empty());
    }

    #[test]
    fn h3_qpack_dynamic_section_is_acknowledged_after_retry() {
        let (sock, _stream, sid) = header_fixture();
        qpack_request_headers(&sock, sid, &[2, 0x80, 0x10]);
        let output = sock.st.lock().unwrap().dec_out.clone();
        assert!(output.is_empty());
        sock.st
            .lock()
            .unwrap()
            .qpdec
            .feed_encoder(&qpack_status_insert(b"200"))
            .unwrap();
        retry_blocked(&sock);
        let output = sock.st.lock().unwrap().dec_out.clone();
        assert_eq!(output, [0x80]);
    }

    #[test]
    fn h3_qpack_blocked_headers_hold_data_until_status_is_known() {
        for status in [b"200", b"403"] {
            let (sock, mut stream, sid) = header_fixture();
            let mut wire = h3::frame(h3::FRAME_HEADERS, &[2, 0x80, 0x10]);
            wire.extend_from_slice(&h3::frame(h3::FRAME_DATA, b"body"));
            sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
            assert!(req_parse(&sock, sid));
            assert_eq!(
                stream.read(&mut [0; 4]).unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            sock.st
                .lock()
                .unwrap()
                .qpdec
                .feed_encoder(&qpack_status_insert(status))
                .unwrap();
            retry_blocked(&sock);
            assert!(sock.read_ready.load(Ordering::Acquire));
            req_parse(&sock, sid);
            if status == b"200" {
                let mut body = [0; 4];
                stream.read_exact(&mut body).unwrap();
                assert_eq!(&body, b"body");
            } else {
                assert_eq!(stream.core.st.lock().unwrap().queued_bytes, 0);
                assert!(stream.core.closed.load(Ordering::Acquire));
            }
        }
    }

    #[test]
    fn h3_qpack_retry_visits_later_ready_streams() {
        let (sock, _stream, first) = header_fixture();
        let second = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 1);
        sock.st.lock().unwrap().req.insert(second, ReqSt::new());
        qpack_request_headers(&sock, first, &[3, 0x80, 0x10]); // requires 2
        qpack_request_headers(&sock, second, &[2, 0x80, 0x10]); // requires 1
        sock.st
            .lock()
            .unwrap()
            .qpdec
            .feed_encoder(&qpack_status_insert(b"200"))
            .unwrap();
        retry_blocked(&sock);
        let snapshot = {
            let st = sock.st.lock().unwrap();
            (st.blocked.len(), st.dec_out.clone())
        };
        assert_eq!(snapshot, (1, vec![0x84]));
    }

    #[test]
    fn h3_qpack_enforces_advertised_blocked_stream_limit() {
        let (sock, _stream, _) = header_fixture();
        for index in 0..101 {
            let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, index);
            sock.st.lock().unwrap().req.insert(sid, ReqSt::new());
            qpack_request_headers(&sock, sid, &[2, 0x80, 0x10]);
            if index < 100 {
                assert!(sock.st.lock().unwrap().dead.is_none());
            }
        }
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(0x200));
    }

    #[test]
    fn h3_qpack_retirement_releases_blocked_sections_and_cancels_once() {
        let (sock, _stream, sid) = header_fixture();
        qpack_request_headers(&sock, sid, &[2, 0x80, 0x10]);
        on_stream_close(&sock, sid);
        on_stream_close(&sock, sid);
        let snapshot = {
            let st = sock.st.lock().unwrap();
            (st.blocked.len(), st.dec_out.clone())
        };
        assert_eq!(snapshot, (0, vec![0x40]));
    }

    #[test]
    fn h3_qpack_encoder_progress_reports_only_unacknowledged_inserts() {
        let (sock, _stream, sid) = header_fixture();
        let wire = qpack_status_insert(b"200");
        sock.st.lock().unwrap().enc_buf = wire[..wire.len() - 1].to_vec();
        feed_qpack_encoder(&sock);
        let output = sock.st.lock().unwrap().dec_out.clone();
        assert!(
            output.is_empty(),
            "incomplete insert must not advance the count"
        );
        sock.st.lock().unwrap().enc_buf.push(*wire.last().unwrap());
        feed_qpack_encoder(&sock);
        qpack_request_headers(&sock, sid, &[2, 0x80, 0x10]);
        feed_qpack_encoder(&sock);
        let output = sock.st.lock().unwrap().dec_out.clone();
        assert_eq!(output, [1, 0x80]);
    }

    #[test]
    fn h3_qpack_encoder_error_has_correct_application_code() {
        for wire in [vec![0x20, 0x41, b'x', 0], vec![0x3f, 0xe2, 0x1f], vec![0]] {
            let (sock, _stream, _) = header_fixture();
            sock.st.lock().unwrap().enc_buf = wire;
            feed_qpack_encoder(&sock);
            let code = sock.st.lock().unwrap().protocol_error;
            assert_eq!(code, Some(0x201));
        }
    }

    #[test]
    fn h3_qpack_blocked_fin_is_not_application_eof() {
        let (sock, mut stream, sid) = header_fixture();
        qpack_request_headers(&sock, sid, &[2, 0x80, 0x10]);
        on_response_end(&sock, sid);
        assert_eq!(
            stream.read(&mut [0]).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        sock.st.lock().unwrap().enc_buf = qpack_status_insert(b"200");
        feed_qpack_encoder(&sock);
        req_parse(&sock, sid);
        on_response_end(&sock, sid);
        assert_eq!(stream.read(&mut [0]).unwrap(), 0);
        let output = sock.st.lock().unwrap().dec_out.clone();
        assert_eq!(output, [0x80]); // acknowledgment covers the insertion
    }

    #[test]
    fn h3_qpack_retry_does_not_reinterpret_wrapped_insert_count() {
        let (sock, _stream, sid) = header_fixture();
        qpack_request_headers(&sock, sid, &[2, 0x80, 0x10]);
        // Processing many instructions cannot change the original RIC=1 to
        // RIC=257. The original referenced entry was evicted: fail decoding.
        let mut wire = qpack_status_insert(b"200");
        wire.extend(std::iter::repeat_n(0, 256)); // duplicate newest entry
        sock.st.lock().unwrap().enc_buf = wire;
        feed_qpack_encoder(&sock);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(0x200));
    }

    #[test]
    fn h3_qpack_field_references_must_be_below_required_count() {
        let mut dec = h3::qpack::Decoder::new();
        dec.feed_encoder(&qpack_status_insert(b"200")).unwrap();
        for block in [
            vec![0, 1, 0x80],    // indexed relative
            vec![0, 1, 0x40, 0], // relative name reference
            vec![0, 0, 0x10],    // indexed post-base
            vec![0, 0, 0, 0],    // post-base name reference
        ] {
            assert!(dec.decode_block(&block).is_err(), "accepted {block:x?}");
        }
    }

    #[test]
    fn h3_qpack_feedback_backpressure_has_bounded_storage() {
        for cancel in [false, true] {
            let (sock, _stream, sid) = header_fixture();
            let snapshot = {
                let mut st = sock.st.lock().unwrap();
                for _ in 0..10_000 {
                    if cancel {
                        st.req.insert(sid, ReqSt::new());
                        retire_request(&mut st, sid);
                    } else {
                        acknowledge_section(&mut st, sid, 1);
                    }
                }
                (st.dec_out.len(), st.protocol_error)
            };
            assert!(snapshot.0 <= QPACK_FEEDBACK_LIMIT + 10);
            assert_eq!(snapshot.1, Some(H3_EXCESSIVE_LOAD));
        }
    }

    #[test]
    fn h3_header_blocks_on_prefix_before_entire_section_arrives() {
        let (sock, _stream, sid) = header_fixture();
        let mut wire = vec![1];
        h3::put_varint(&mut wire, 64 * 1024 * 1024);
        wire.extend_from_slice(&[2, 0x80]);
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        assert!(
            req_parse(&sock, sid),
            "must stop reading as soon as RIC blocks"
        );
        let retained = sock.st.lock().unwrap().req[&sid].buf.len();
        assert!(retained <= 2);
    }

    #[test]
    fn h3_header_streams_fields_without_retaining_whole_section() {
        let (sock, _stream, sid) = header_fixture();
        let mut wire = vec![1];
        h3::put_varint(&mut wire, 64 * 1024 * 1024);
        wire.extend_from_slice(&[0, 0, 0xd9]);
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        req_parse(&sock, sid);
        for _ in 0..256 {
            let fields = [0x21, b'x', 1, b'y'].repeat(4096);
            sock.st
                .lock()
                .unwrap()
                .req
                .get_mut(&sid)
                .unwrap()
                .buf
                .extend_from_slice(&fields);
            assert!(!req_parse(&sock, sid));
            let retained = sock.st.lock().unwrap().req[&sid].buf.len();
            assert!(
                retained < 16,
                "retained {retained} bytes of complete fields"
            );
        }
    }

    #[test]
    fn h3_header_rejects_native_literal_limits_before_reading_payload() {
        for (name, huffman, length) in [
            (true, false, 257),
            (true, true, 161),
            (false, false, 65537),
            (false, true, 40961),
        ] {
            let (sock, _stream, sid) = header_fixture();
            let mut wire = vec![1];
            h3::put_varint(&mut wire, 128 * 1024);
            wire.extend_from_slice(&[0, 0]);
            if name {
                pint(&mut wire, length, 3, if huffman { 0x28 } else { 0x20 });
            } else {
                wire.extend_from_slice(&[0x21, b'x']);
                pint(&mut wire, length, 7, if huffman { 0x80 } else { 0 });
            }
            sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
            req_parse(&sock, sid);
            let code = sock.st.lock().unwrap().protocol_error;
            assert_eq!(
                code,
                Some(H3_EXCESSIVE_LOAD),
                "literal name={name}, Huffman={huffman}"
            );
        }
    }

    #[test]
    fn h3_header_fragmented_literal_at_native_limit_remains_valid() {
        let (sock, mut stream, sid) = header_fixture();
        let mut block = vec![0, 0, 0xd9];
        pint(&mut block, 256, 3, 0x20);
        block.extend(std::iter::repeat_n(b'x', 256));
        pint(&mut block, 65536, 7, 0);
        block.extend(std::iter::repeat_n(b'y', 65536));
        let mut wire = h3::frame(h3::FRAME_HEADERS, &block);
        wire.extend_from_slice(&h3::frame(h3::FRAME_DATA, b"body"));
        for chunk in wire.chunks(1023) {
            sock.st
                .lock()
                .unwrap()
                .req
                .get_mut(&sid)
                .unwrap()
                .buf
                .extend_from_slice(chunk);
            assert!(!req_parse(&sock, sid));
        }
        let dead = sock.st.lock().unwrap().dead.clone();
        assert!(dead.is_none(), "{dead:?}");
        let mut body = [0; 4];
        stream.read_exact(&mut body).unwrap();
        assert_eq!(&body, b"body");
    }

    #[test]
    fn h3_header_partial_prefix_freezes_required_insert_count() {
        let (sock, _stream, sid) = header_fixture();
        // RIC=1 arrives separately from the Base, before the encoder can
        // cycle its wrapping count and evict the originally referenced entry.
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = vec![1, 3, 2];
        assert!(!req_parse(&sock, sid));
        let mut instructions = qpack_status_insert(b"200");
        instructions.extend(std::iter::repeat_n(0, 256));
        sock.st
            .lock()
            .unwrap()
            .qpdec
            .feed_encoder(&instructions)
            .unwrap();
        sock.st
            .lock()
            .unwrap()
            .req
            .get_mut(&sid)
            .unwrap()
            .buf
            .extend_from_slice(&[0x80, 0x10]);
        req_parse(&sock, sid);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(QPACK_DECOMPRESSION_FAILED));
    }

    #[test]
    fn h3_message_data_requires_initial_headers() {
        let (sock, _stream, sid) = header_fixture();
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = h3::frame(0, b"body");
        req_parse(&sock, sid);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(H3_FRAME_UNEXPECTED));
    }

    #[test]
    fn h3_message_data_after_trailers_is_rejected() {
        let (sock, stream, sid) = header_fixture();
        let mut wire = h3::frame(1, &h3::qpack::encode_block(&[(":status", "200")]));
        wire.extend_from_slice(&h3::frame(0, b"a"));
        wire.extend_from_slice(&h3::frame(
            1,
            &h3::qpack::encode_block(&[("x-trailer", "ok")]),
        ));
        wire.extend_from_slice(&h3::frame(0, b"b"));
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        req_parse(&sock, sid);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(H3_FRAME_UNEXPECTED));
        let queued = stream.core.st.lock().unwrap().queued_bytes;
        assert_eq!(queued, 1, "preserve the valid body prefix only");
    }

    #[test]
    fn h3_message_bad_fields_do_not_expose_response_body() {
        let cases = [
            vec![("x-header", "no status")],
            vec![(":status", "200"), (":status", "200")],
            vec![("x-header", "value"), (":status", "200")],
            vec![(":status", "200"), (":path", "/")],
            vec![(":status", "200"), ("Uppercase", "value")],
            vec![(":status", "200"), ("connection", "close")],
            vec![
                (":status", "200"),
                ("content-length", "6"),
                ("content-length", "6"),
            ],
        ];
        for fields in cases {
            let (sock, stream, sid) = header_fixture();
            let mut wire = h3::frame(1, &h3::qpack::encode_block(&fields));
            wire.extend_from_slice(&h3::frame(0, b"secret"));
            sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
            req_parse(&sock, sid);
            let queued = stream.core.st.lock().unwrap().queued_bytes;
            assert_eq!(queued, 0, "malformed fields: {fields:?}");
            let connection_dead = sock.st.lock().unwrap().dead.is_some();
            assert!(
                !connection_dead,
                "message errors must not kill unrelated streams"
            );
        }
    }

    #[test]
    fn h3_message_short_content_length_is_not_clean_eof() {
        let (sock, stream, sid) = header_fixture();
        let mut wire = h3::frame(
            1,
            &h3::qpack::encode_block(&[(":status", "200"), ("content-length", "5")]),
        );
        wire.extend_from_slice(&h3::frame(0, b"abc"));
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        req_parse(&sock, sid);
        on_response_end(&sock, sid);
        let ended = stream.core.st.lock().unwrap().ended;
        assert!(
            !ended,
            "a malformed short response must schedule stream failure, not clean EOF"
        );
    }

    #[test]
    fn h3_message_native_invalid_regular_fields_are_removed() {
        let (sock, mut stream, sid) = header_fixture();
        let fields = [
            (":status", "200"),
            ("x-header", "bad\r\nvalue"),
            ("x-padded", " value"),
            ("", "empty name"),
            ("x bad", "invalid name"),
        ];
        let mut wire = h3::frame(1, &h3::qpack::encode_block(&fields));
        wire.extend_from_slice(&h3::frame(0, b"body"));
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        assert!(!req_parse(&sock, sid));
        on_response_end(&sock, sid);
        let mut body = [0; 4];
        stream.read_exact(&mut body).unwrap();
        assert_eq!(&body, b"body");
        assert_eq!(stream.read(&mut [0]).unwrap(), 0);
    }

    #[test]
    fn h3_message_valid_length_and_trailer_preserve_eof() {
        let (sock, mut stream, sid) = header_fixture();
        let mut wire = h3::frame(
            1,
            &h3::qpack::encode_block(&[(":status", "200"), ("content-length", "3")]),
        );
        wire.extend_from_slice(&h3::frame(0, b"abc"));
        wire.extend_from_slice(&h3::frame(
            1,
            &h3::qpack::encode_block(&[("x-trailer", "ok")]),
        ));
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        assert!(!req_parse(&sock, sid));
        on_response_end(&sock, sid);
        let mut data = [0; 3];
        stream.read_exact(&mut data).unwrap();
        assert_eq!(&data, b"abc");
        assert_eq!(stream.read(&mut [0]).unwrap(), 0);
    }

    #[test]
    fn h3_message_rejection_preserves_another_member_on_the_same_socket() {
        let (sock, bad, first) = header_fixture();
        let second = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 1);
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair().unwrap();
        let mut member = mk_member(&sock.sess, 8);
        Arc::get_mut(&mut member).unwrap().wake_wr = wake_wr;
        {
            let mut st = sock.sess.st.lock().unwrap();
            st.map.insert(8, Member::H3(member.clone()));
            st.h3.as_mut().unwrap().sock_of.insert(8, sock.clone());
        }
        sock.attach(&member, &sock);
        let mut good = Xh3MemberStream::new(member.clone(), wake_rd);
        good.set_nonblocking(true).unwrap();
        sock.entries.lock().unwrap().insert(
            8,
            Entry {
                uuid: "good-member".into(),
                seq: 0,
                upload_id: Some(second),
                download_id: Some(second),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member,
            },
        );
        {
            let mut st = sock.st.lock().unwrap();
            st.req.insert(second, ReqSt::new());
            st.sid_member.insert(second, 8);
            let mut invalid = h3::frame(1, &h3::qpack::encode_block(&[("x", "missing status")]));
            invalid.extend_from_slice(&h3::frame(0, b"secret"));
            st.req.get_mut(&first).unwrap().buf = invalid;
            let mut valid = h3::frame(1, &h3::qpack::encode_block(&[(":status", "200")]));
            valid.extend_from_slice(&h3::frame(0, b"good"));
            st.req.get_mut(&second).unwrap().buf = valid;
        }
        req_parse(&sock, first);
        req_parse(&sock, first); // rejection is idempotent
        req_parse(&sock, second);
        on_response_end(&sock, second);
        let mut body = [0; 4];
        good.read_exact(&mut body).unwrap();
        assert_eq!(&body, b"good");
        assert_eq!(good.read(&mut [0]).unwrap(), 0);
        let rejected_bytes = bad.core.st.lock().unwrap().queued_bytes;
        assert_eq!(rejected_bytes, 0);
        let snapshot = {
            let st = sock.st.lock().unwrap();
            (
                st.dead.is_none(),
                st.ops
                    .iter()
                    .filter(|op| matches!(op, Op::RejectStream(sid) if *sid == first))
                    .count(),
            )
        };
        assert_eq!(snapshot, (true, 1));
    }

    #[test]
    fn h3_control_duplicate_critical_roles_are_connection_errors() {
        for role in [0, 2, 3] {
            let (sock, _stream, _) = header_fixture();
            let first = StreamId::new(quinn_proto::Side::Server, Dir::Uni, 0);
            let second = StreamId::new(quinn_proto::Side::Server, Dir::Uni, 1);
            assert!(!feed_uni_data(&sock, first, &[role]));
            assert!(!feed_uni_data(&sock, second, &[role]));
            let code = sock.st.lock().unwrap().protocol_error;
            assert_eq!(code, Some(0x103));
        }
    }

    #[test]
    fn h3_control_fin_on_each_critical_role_is_fatal() {
        for role in [0, 2, 3] {
            let (sock, _stream, _) = header_fixture();
            let sid = StreamId::new(quinn_proto::Side::Server, Dir::Uni, 0);
            feed_uni_data(&sock, sid, &[role]);
            end_uni(&sock, sid);
            let code = sock.st.lock().unwrap().protocol_error;
            assert_eq!(code, Some(0x104));
        }
    }

    #[test]
    fn h3_control_partial_type_and_unknown_stream_retention() {
        let (sock, _stream, _) = header_fixture();
        let first = StreamId::new(quinn_proto::Side::Server, Dir::Uni, 0);
        end_uni(&sock, first); // Native accepts an untyped empty stream.
        let dead = sock.st.lock().unwrap().dead.clone();
        assert!(dead.is_none());
        let unknown = [vec![0x21], vec![0x5a; 1024 * 1024]].concat();
        assert!(feed_uni_data(&sock, first, &unknown));
        let retained = {
            let st = sock.st.lock().unwrap();
            (st.uni_pending.len(), st.uni_role.len())
        };
        assert_eq!(retained, (0, 0));
        feed_uni_data(&sock, first, &[0x40]);
        end_uni(&sock, first);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(0x101));
    }

    #[test]
    fn h3_control_decoder_allows_cancellation_but_not_false_ack() {
        let (sock, _stream, _) = header_fixture();
        let sid = StreamId::new(quinn_proto::Side::Server, Dir::Uni, 0);
        feed_uni_data(&sock, sid, &[3, 0x7f]); // partial cancellation of sid 63
        feed_uni_data(&sock, sid, &[0]);
        let snapshot = {
            let st = sock.st.lock().unwrap();
            (st.decoder_input.len(), st.dead.is_none())
        };
        assert_eq!(snapshot, (0, true));
        feed_uni_data(&sock, sid, &[0x80]);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(0x202));
        assert!(h3::qpack::feed_static_decoder(&[0]).is_err());
    }

    #[test]
    fn h3_control_encoder_work_limit_resets_only_on_completed_headers() {
        let (sock, _stream, request) = header_fixture();
        let sid = StreamId::new(quinn_proto::Side::Server, Dir::Uni, 0);
        let mut wire = vec![2];
        wire.extend_from_slice(&qpack_status_insert(b"200"));
        feed_uni_data(&sock, sid, &wire);
        feed_uni_data(&sock, sid, &[0; 65536]);
        qpack_request_headers(&sock, request, &[0, 0, 0xd9]);
        let used = sock.st.lock().unwrap().encoder_work;
        assert_eq!(used, 0);
        feed_uni_data(&sock, sid, &[0; 65536]);
        let code = sock.st.lock().unwrap().protocol_error;
        assert!(code.is_none());
        feed_uni_data(&sock, sid, &[0; 65537]);
        let code = sock.st.lock().unwrap().protocol_error;
        assert_eq!(code, Some(0x201));
    }

    #[test]
    fn h3_raw_qpack_table_counts_original_octets() {
        let mut decoder = h3::qpack::Decoder::new();
        // Capacity 35; entry x: 0xff occupies 1 + 1 + 32 = 34 bytes.
        let wire = [0x3f, 4, 0x41, b'x', 1, 0xff];
        let result = decoder.feed_encoder(&wire);
        assert!(
            result.is_ok(),
            "valid raw-byte entry was rejected: {result:?}"
        );
        assert_eq!(result.unwrap(), wire.len());
    }

    #[test]
    fn h3_raw_plain_headers_do_not_allocate_per_field() {
        let (sock, _stream, sid) = header_fixture();
        let mut block = vec![0, 0, 0xd9];
        block.extend_from_slice(&[0x21, b'x', 1, b'y'].repeat(1024));
        sock.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = h3::frame(1, &block);
        let before = crate::alloc_count::count();
        req_parse(&sock, sid);
        let allocations = crate::alloc_count::count() - before;
        eprintln!("1025 plain/static header fields: {allocations} allocations");
        assert_eq!(allocations, 0);
    }

    #[test]
    fn h3_raw_literal_and_dynamic_views_preserve_bytes_and_storage() {
        let mut decoder = h3::qpack::Decoder::new();
        let prefix = decoder.field_prefix(&[0, 0]).unwrap();
        let literal = [0x21, b'x', 1, 0xff];
        {
            let before = crate::alloc_count::count();
            let (_, field) = decoder.decode_field(&literal, prefix).unwrap().unwrap();
            let count = crate::alloc_count::count() - before;
            assert_eq!(count, 0);
            assert_eq!(field.name.as_ptr(), literal[1..].as_ptr());
            assert_eq!(field.value.as_ptr(), literal[3..].as_ptr());
            assert_eq!(field.value.as_ref(), [0xff]);
        }
        decoder
            .feed_encoder(&[0x3f, 4, 0x41, b'x', 1, 0xff])
            .unwrap();
        let pointer = {
            let prefix = decoder.field_prefix(&[2, 0x80]).unwrap();
            let (_, field) = decoder.decode_field(&[0x10], prefix).unwrap().unwrap();
            assert_eq!(field.value.as_ref(), [0xff]);
            field.value.as_ptr() as usize
        };
        decoder.feed_encoder(&[0]).unwrap(); // duplicate shares storage, evicts old index
        let prefix = decoder.field_prefix(&[3, 0x80]).unwrap();
        let (_, field) = decoder.decode_field(&[0x10], prefix).unwrap().unwrap();
        assert_eq!(field.value.as_ref(), [0xff]);
        assert_eq!(field.value.as_ptr() as usize, pointer);
    }

    #[test]
    fn h3_raw_huffman_field_retains_its_decoded_bytes() {
        let decoder = h3::qpack::Decoder::new();
        let prefix = decoder.field_prefix(&[0, 0]).unwrap();
        let wire = [
            0x21, b'x', 0x8c, 0xf1, 0xe3, 0xc2, 0xe5, 0xf2, 0x3a, 0x6b, 0xa0, 0xab, 0x90, 0xf4,
            0xff,
        ];
        let (_, field) = decoder.decode_field(&wire, prefix).unwrap().unwrap();
        assert_eq!(field.value.as_ref(), b"www.example.com");
        assert!(matches!(&field.value, std::borrow::Cow::Owned(_)));
        let mut response = message::Response::default();
        response.begin_headers().unwrap();
        response.field_bytes(b":status", b"200").unwrap();
        assert!(response.field_bytes(b"x", &[0xff]).unwrap());
    }

    #[test]
    fn h3_raw_post_base_index_overflow_is_a_decode_error() {
        for indexed in [true, false] {
            let mut block = vec![0];
            pint(&mut block, 1 << 63, 7, 0);
            pint(
                &mut block,
                1 << 63,
                if indexed { 4 } else { 3 },
                if indexed { 0x10 } else { 0 },
            );
            if !indexed {
                block.push(0);
            }
            assert!(h3::qpack::Decoder::new().decode_block(&block).is_err());
        }
    }

    #[test]
    fn pseudo_fields_layout() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let req = request_with(&sess.cfg, "GET", Some("uuid-1"), None, None, false);
        let f = pseudo_fields("GET", &sess.cfg.authority(), &req);
        assert_eq!(f[0], (":method".into(), "GET".into()));
        assert_eq!(f[1], (":scheme".into(), "https".into()));
        assert_eq!(f[2].0, ":authority");
        assert_eq!(f[3].0, ":path");
        // Request headers follow the four pseudo headers.
        assert!(f.len() >= 5);
        assert!(f.iter().all(|(n, _)| !n.starts_with(':')
            || f[..4].contains(&(n.clone(), String::new()))
            || f.iter().position(|x| x.0 == *n).unwrap() < 4));
    }

    #[test]
    fn request_wire_roundtrip() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let req = request_with(
            &sess.cfg,
            "POST",
            Some("u"),
            Some("3"),
            Some(b"pay".to_vec()),
            false,
        );
        let f = pseudo_fields("POST", &sess.cfg.authority(), &req);
        let wire = request_wire(&f, req.body.as_deref());
        let (fields, datas) = decode_chunk(&wire);
        assert_eq!(field(&fields, ":method"), Some("POST"));
        assert_eq!(field(&fields, ":scheme"), Some("https"));
        assert!(field(&fields, ":path").unwrap().contains('3'));
        assert_eq!(datas, vec![b"pay".to_vec()]);
    }

    #[test]
    fn frame_hdr_parse() {
        let mut wire = h3::frame(h3::FRAME_HEADERS, b"abc");
        wire.extend_from_slice(&h3::frame(h3::FRAME_DATA, b"x"));
        let (t, l, n) = frame_hdr(&wire).unwrap();
        assert_eq!((t, l), (h3::FRAME_HEADERS, 3));
        let (t2, l2, _) = frame_hdr(&wire[n + l as usize..]).unwrap();
        assert_eq!((t2, l2), (h3::FRAME_DATA, 1));
        assert!(frame_hdr(&wire[..1]).is_none()); // truncated
    }

    // ---- entry + health bookkeeping ------------------------------------

    #[test]
    fn entry_close_stream_bookkeeping() {
        let sess = XhttpSession::connect(&srv(443, "stream-one")).unwrap();
        let m = mk_member(&sess, 7);
        let mut e = Entry {
            uuid: "u".into(),
            seq: 0,
            upload_id: Some(StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0)),
            download_id: Some(StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0)),
            upload_count: 0,
            upload_closing: false,
            upload_closed: false,
            download_closed: false,
            member: m,
        };
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        assert!(e.close_stream_id(sid));
        assert!(e.is_closed());
    }

    #[test]
    fn is_available_gates() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        // Not h3-ready → healthy-for-reuse true, and packet-up gate passes
        // (the binary returns 1 before h3 is ready).
        sock.h3ready.store(true, Ordering::SeqCst);
        assert!(sock.is_available());
        sock.st.lock().unwrap().goaway = true;
        assert!(!sock.is_available());
        sock.st.lock().unwrap().goaway = false;
        sock.closed.store(true, Ordering::SeqCst);
        assert!(!sock.is_available());
    }

    #[test]
    fn keepalive_defaults() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        // Default h_keep_alive_period = 45 → 45.
        assert_eq!(sock.keepalive_secs(), 45);
    }

    fn install_queued_packet_entry(sock: &Arc<Xhttp3Socket>) {
        let member = bind(&sock.sess, sock, 7);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "queue-test".into(),
                seq: 0,
                upload_id: None,
                download_id: None,
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member,
            },
        );
    }

    #[test]
    fn opening_publish_waits_for_all_buffered_and_concurrent_writes() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        let member = bind(&sess, &sock, 7);
        member.write_data(b"protocol head").unwrap();
        member.write_data(b"request prefix").unwrap();
        sock.process_accepted();
        assert!(sock.st.lock().unwrap().write_q.is_empty());
        let mut locked = sock.st.lock().unwrap();
        let producer = member.clone();
        let thread = std::thread::spawn(move || producer.write_data(b"concurrent body"));
        locked.send.accounts.get_mut(&7).unwrap().ready = true;
        drop(locked);
        thread.join().unwrap().unwrap();
        sock.process_accepted();
        let output: Vec<_> = sock
            .st
            .lock()
            .unwrap()
            .write_q
            .iter()
            .map(|write| write.1.clone())
            .collect();
        assert_eq!(
            output,
            [
                b"protocol head".to_vec(),
                b"request prefix".to_vec(),
                b"concurrent body".to_vec()
            ]
        );
    }

    #[test]
    fn send_queue_respects_the_native_ack_gate_even_for_prequeued_writes() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        install_queued_packet_entry(&sock);
        let (port, _rx, _gtx) = spawn_server(false, 200);
        let mut q = live_quic(port);
        let payload = vec![0x5a; 65536];
        let address = payload.as_ptr() as usize;
        {
            let mut st = sock.st.lock().unwrap();
            for index in 0..ACK_HIGH {
                st.ack_q.push_back(AckEnt {
                    sid: StreamId::new(quinn_proto::Side::Client, Dir::Bi, index as u64),
                    member: 7,
                    tag: index as u64 + 1,
                    kind: AckKind::Packet,
                    part: 0,
                    bytes: Bytes::new(),
                    accepted: false,
                });
            }
            st.write_blocked = true;
            st.write_q.push_back((7, payload, 0, false));
        }
        let before = crate::alloc_count::count();
        maybe_dequeue(&sock, &mut q);
        let allocations = crate::alloc_count::count() - before;
        let state = {
            let st = sock.st.lock().unwrap();
            (
                st.write_q.len(),
                st.write_q.front().map(|entry| entry.1.as_ptr() as usize),
                st.ack_q.len(),
            )
        };
        assert_eq!(state, (1, Some(address), ACK_HIGH));
        assert_eq!(allocations, 0);
    }

    #[test]
    fn send_queue_stream_limit_retries_retain_the_original_body_without_copying() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        install_queued_packet_entry(&sock);
        let (port, _rx, _gtx) = spawn_server(false, 200);
        let mut q = live_quic(port);
        let mut blocked = false;
        for _ in 0..1024 {
            if q.open_bidi().is_none() {
                blocked = true;
                break;
            }
        }
        assert!(blocked);
        let payload = vec![0x5a; 65536];
        let address = payload.as_ptr() as usize;
        sock.st.lock().unwrap().current = Some((7, payload, 0, false));
        let before = crate::alloc_count::count();
        maybe_dequeue(&sock, &mut q);
        maybe_dequeue(&sock, &mut q);
        let allocations = crate::alloc_count::count() - before;
        let retained = sock
            .st
            .lock()
            .unwrap()
            .current
            .as_ref()
            .map(|entry| entry.1.as_ptr() as usize);
        assert_eq!(retained, Some(address));
        assert_eq!(allocations, 0);
    }

    // ---- writeQueue / ackQueue engine -----------------------------------

    #[test]
    fn packet_up_sequence_h3_matches_native_postincrement() {
        for initial in [0, u32::MAX] {
            let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
            let sock = mk_sock(&sess);
            let m = bind(&sess, &sock, 7);
            sock.entries.lock().unwrap().insert(
                7,
                Entry {
                    uuid: "uuid-x".into(),
                    seq: initial,
                    upload_id: None,
                    download_id: None,
                    upload_count: 0,
                    upload_closing: false,
                    upload_closed: false,
                    download_closed: false,
                    member: m,
                },
            );
            let (port, _rx, _gtx) = spawn_server(false, 200);
            let mut q = live_quic(port);
            for (index, body) in [b"aaa".as_slice(), b"bbb".as_slice()]
                .into_iter()
                .enumerate()
            {
                let (result, fields, data, fin, count, ack) = {
                    let mut st = sock.st.lock().unwrap();
                    let result = do_write(&sock, &mut q, &mut st, 7, body);
                    let receipt = st.ack_q.back().unwrap();
                    let chunk = &st.send_bufs[&receipt.sid][0];
                    let (fields, data) = decode_chunk(&chunk.data);
                    (
                        result,
                        fields,
                        data,
                        chunk.fin,
                        st.send_bufs.len(),
                        matches!(receipt.kind, AckKind::Packet),
                    )
                };
                assert!(matches!(result, Serve::Done));
                assert_eq!(field(&fields, ":method"), Some("POST"));
                let path = field(&fields, ":path").unwrap();
                assert!(path.contains("uuid-x"));
                let sequence = path
                    .split('?')
                    .next()
                    .unwrap()
                    .rsplit('/')
                    .next()
                    .unwrap()
                    .parse::<u32>()
                    .unwrap();
                assert_eq!(sequence, initial.wrapping_add(index as u32));
                assert_eq!(data, vec![body.to_vec()]);
                assert!(fin);
                assert_eq!(count, index + 1);
                assert!(ack);
            }
            let next = sock.entries.lock().unwrap()[&7].seq;
            assert_eq!(next, initial.wrapping_add(2));
        }
    }

    #[test]
    fn do_write_stream_one_resumes_single_stream() {
        let sess = XhttpSession::connect(&srv(443, "stream-one")).unwrap();
        let sock = mk_sock(&sess);
        let _m = bind(&sess, &sock, 7);
        let (port, _rx, _gtx) = spawn_server(false, 200);
        let mut q = live_quic(port);
        // openWithStreamId → the shared POST stream.
        apply_open(&sock, &mut q, 7);
        let sid = {
            let entries = sock.entries.lock().unwrap();
            let e = entries.get(&7).unwrap();
            assert_eq!(e.upload_id, e.download_id);
            e.download_id.unwrap()
        };
        {
            let mut st = sock.st.lock().unwrap();
            do_write(&sock, &mut q, &mut st, 7, b"one");
            do_write(&sock, &mut q, &mut st, 7, b"two");
            // Both writes resume the ONE stream — DATA chunks only.
            let chunks = &st.send_bufs[&sid];
            assert_eq!(chunks.len(), 3); // submit chunk + 2 DATA
            let (_, d1) = decode_chunk(&chunks[1].data);
            let (_, d2) = decode_chunk(&chunks[2].data);
            assert_eq!(d1, vec![b"one".to_vec()]);
            assert_eq!(d2, vec![b"two".to_vec()]);
            assert_eq!(st.ack_q.len(), 2);
            assert!(st.ack_q.iter().all(|a| a.kind == AckKind::Stream));
        }
    }

    #[test]
    fn do_write_stream_up_lazy_post() {
        let sess = XhttpSession::connect(&srv(443, "stream-up")).unwrap();
        let sock = mk_sock(&sess);
        let _m = bind(&sess, &sock, 7);
        let (port, _rx, _gtx) = spawn_server(false, 200);
        let mut q = live_quic(port);
        apply_open(&sock, &mut q, 7);
        {
            let entries = sock.entries.lock().unwrap();
            let e = entries.get(&7).unwrap();
            assert!(e.download_id.is_some());
            assert!(e.upload_id.is_none()); // lazy until first write
        }
        {
            let mut st = sock.st.lock().unwrap();
            do_write(&sock, &mut q, &mut st, 7, b"up");
        }
        let up_sid = {
            let entries = sock.entries.lock().unwrap();
            entries.get(&7).unwrap().upload_id.unwrap()
        };
        let st = sock.st.lock().unwrap();
        let chunks = &st.send_bufs[&up_sid];
        // First write = request HEADERS + DATA in one chunk, grpc CT.
        let (fields, datas) = decode_chunk(&chunks[0].data);
        assert_eq!(field(&fields, ":method"), Some("POST"));
        assert_eq!(field(&fields, "content-type"), Some("application/grpc"));
        assert_eq!(datas, vec![b"up".to_vec()]);
        assert!(!chunks[0].fin); // stream modes never FIN the POST
        drop(st);
        // Second write resumes the same stream — DATA only.
        {
            let mut st = sock.st.lock().unwrap();
            do_write(&sock, &mut q, &mut st, 7, b"up2");
            let chunks = &st.send_bufs[&up_sid];
            assert_eq!(chunks.len(), 2);
            let (f2, d2) = decode_chunk(&chunks[1].data);
            assert!(f2.is_empty());
            assert_eq!(d2, vec![b"up2".to_vec()]);
        }
    }

    #[test]
    fn apply_open_packet_up_get_only() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        let _m = bind(&sess, &sock, 7);
        let (port, _rx, _gtx) = spawn_server(false, 200);
        let mut q = live_quic(port);
        apply_open(&sock, &mut q, 7);
        let get_sid = {
            let entries = sock.entries.lock().unwrap();
            let e = entries.get(&7).unwrap();
            assert!(e.upload_id.is_none());
            e.download_id.unwrap()
        };
        {
            let st = sock.st.lock().unwrap();
            let chunks = &st.send_bufs[&get_sid];
            assert!(chunks[0].fin); // GET carries END_STREAM
            let (fields, datas) = decode_chunk(&chunks[0].data);
            assert_eq!(field(&fields, ":method"), Some("GET"));
            assert!(datas.is_empty());
        }
        // member marked opened (didHandshake).
        let m = sock.entries.lock().unwrap()[&7].member.clone();
        assert!(m.st.lock().unwrap().opened);
    }

    // ---- inbound callbacks ----------------------------------------------

    #[test]
    fn recv_data_gates_on_download_id() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        let m = bind(&sess, &sock, 7);
        let good = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let bad = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 1);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "u".into(),
                seq: 0,
                upload_id: None,
                download_id: Some(good),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: m.clone(),
            },
        );
        sock.st.lock().unwrap().sid_member.insert(good, 7);
        sock.st.lock().unwrap().sid_member.insert(bad, 7);
        on_req_data(&sock, bad, b"nope");
        assert!(m.st.lock().unwrap().q.is_empty());
        on_req_data(&sock, good, b"yes");
        assert_eq!(m.st.lock().unwrap().queued_bytes, 3);
    }

    #[test]
    fn status_404_disconnects_member() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        let m = bind(&sess, &sock, 7);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "u".into(),
                seq: 0,
                upload_id: None,
                download_id: Some(sid),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: m.clone(),
            },
        );
        sock.st.lock().unwrap().sid_member.insert(sid, 7);
        on_fields(&sock, sid, &[(":status".into(), "404".into())]);
        assert!(m.st.lock().unwrap().ended);
    }

    #[test]
    fn orphan_stream_drops_user_data() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        let m = bind(&sess, &sock, 7);
        let dl_sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let post_sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 1);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "u".into(),
                seq: 0,
                upload_id: None,
                download_id: Some(dl_sid),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: m,
            },
        );
        sock.st.lock().unwrap().sid_member.insert(post_sid, 7);
        // The packet POST's response HEADERS — entry is an orphan for it.
        on_fields(&sock, post_sid, &[(":status".into(), "200".into())]);
        assert!(!sock.st.lock().unwrap().sid_member.contains_key(&post_sid));
    }

    #[test]
    fn download_eof_h3_does_not_wait_for_upload_cleanup() {
        let sess = XhttpSession::connect(&srv(443, "stream-up")).unwrap();
        let sock = mk_sock(&sess);
        let member = bind(&sess, &sock, 7);
        let down = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let up = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 1);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "half-close".into(),
                seq: 0,
                upload_id: Some(up),
                download_id: Some(down),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: Arc::clone(&member),
            },
        );
        {
            let mut state = sock.st.lock().unwrap();
            state.sid_member.insert(down, 7);
            state.sid_member.insert(up, 7);
        }
        on_req_data(&sock, down, b"last bytes");
        on_stream_close(&sock, down);
        let (data, ended) = {
            let state = member.st.lock().unwrap();
            (
                state
                    .q
                    .iter()
                    .flat_map(|chunk| chunk.remaining().iter().copied())
                    .collect::<Vec<_>>(),
                state.ended,
            )
        };
        assert_eq!(data, b"last bytes");
        assert!(ended);
        assert!(!member.closed.load(Ordering::SeqCst));
        let flags = {
            let entries = sock.entries.lock().unwrap();
            entries
                .get(&7)
                .map(|e| (e.download_closed, e.upload_closed))
        };
        assert_eq!(flags, Some((true, false)));
        assert!(sock.st.lock().unwrap().sid_member.contains_key(&up));
    }

    #[test]
    fn stream_close_bookkeeping_single_conn() {
        let sess = XhttpSession::connect(&srv(443, "stream-one")).unwrap();
        let sock = mk_sock(&sess);
        let m = bind(&sess, &sock, 7);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        sock.entries.lock().unwrap().insert(
            7,
            Entry {
                uuid: "u".into(),
                seq: 0,
                upload_id: Some(sid),
                download_id: Some(sid),
                upload_count: 0,
                upload_closing: false,
                upload_closed: false,
                download_closed: false,
                member: m.clone(),
            },
        );
        sock.st.lock().unwrap().sid_member.insert(sid, 7);
        on_stream_close(&sock, sid);
        // download_id matched → download_closed → both halves → member eof.
        assert!(m.st.lock().unwrap().ended);
        assert!(sock.entries.lock().unwrap().get(&7).is_none());
    }

    #[test]
    fn send_done_retires_packet_acks() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        {
            let mut st = sock.st.lock().unwrap();
            for i in 0..65 {
                let s = StreamId::new(quinn_proto::Side::Client, Dir::Bi, i);
                st.ack_q.push_back(AckEnt {
                    sid: s,
                    member: 7,
                    tag: i + 1,
                    kind: AckKind::Packet,
                    part: 0,
                    bytes: Bytes::new(),
                    accepted: false,
                });
            }
            st.write_blocked = true;
        }
        // One retirement leaves 64 > ACK_LOW — still blocked.
        on_send_done(&sock, StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0));
        assert!(sock.st.lock().unwrap().write_blocked);
        // Drain to 63 → the gate clears (exactly the `<= 0x3f` resume).
        for i in 1..63 {
            on_send_done(&sock, StreamId::new(quinn_proto::Side::Client, Dir::Bi, i));
        }
        assert_eq!(sock.st.lock().unwrap().ack_q.len(), 2);
        on_send_done(&sock, StreamId::new(quinn_proto::Side::Client, Dir::Bi, 63));
        assert!(!sock.st.lock().unwrap().write_blocked);
        on_send_done(&sock, StreamId::new(quinn_proto::Side::Client, Dir::Bi, 64));
        let st = sock.st.lock().unwrap();
        assert!(st.ack_q.is_empty());
        assert!(!st.write_blocked);
    }

    #[test]
    fn member_pending_replay() {
        let sess = XhttpSession::connect(&srv(443, "packet-up")).unwrap();
        let sock = mk_sock(&sess);
        let member = bind(&sess, &sock, 7);
        member.write_data(b"hello").unwrap();
        member.write_data(b"world").unwrap();
        member_opened(&sock, &member);
        sock.process_accepted();
        let st = sock.st.lock().unwrap();
        assert_eq!(
            st.write_q.iter().map(|write| write.1.len()).sum::<usize>(),
            10
        );
        assert!(st.send.accounts[&7].ready);
        assert!(st.accepted.is_empty());
    }

    // ---- live QUIC + H3 loopback -----------------------------------------

    /// Server-observed stream events.
    enum SrvMsg {
        /// (sid, decoded header fields)
        Headers(StreamId, Vec<(String, String)>),
        /// (sid, DATA payload, fin-seen)
        Data(StreamId, Vec<u8>, bool),
        /// (sid, uni stream type)
        Uni(StreamId, u64),
        /// Control stream SETTINGS payload, raw.
        Settings(Vec<u8>),
    }

    struct SrvReqSt {
        buf: Vec<u8>,
        cur: Option<(u64, u64)>,
        data_rem: u64,
        responded: bool,
    }

    /// A minimal HTTP/3 server: accepts the conn, classifies uni streams,
    /// parses request frames, answers every HEADERS with `:status` and
    /// injects `get_data` payloads as DATA frames on the GET stream (or,
    /// for `echo`, echoes DATA back on the same stream).
    fn h3_server(
        sock: UdpSocket,
        tx: mpsc::Sender<SrvMsg>,
        get_data: mpsc::Receiver<Vec<u8>>,
        echo: bool,
        status: u16,
    ) {
        let mut tls = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                vec![
                    CertificateDer::from(pem_der(LEAF_PEM)),
                    CertificateDer::from(pem_der(CA_PEM)),
                ],
                PrivateKeyDer::try_from(pem_der(KEY_PEM)).expect("key"),
            )
            .expect("server tls");
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let qtls = quinn_proto::crypto::rustls::QuicServerConfig::try_from(tls).expect("quic tls");
        let mut scfg = quinn_proto::ServerConfig::with_crypto(Arc::new(qtls));
        scfg.transport_config(crate::quic::transport_config(30, ""));
        let mut ep = Endpoint::new(
            Arc::new(quinn_proto::EndpointConfig::default()),
            Some(Arc::new(scfg)),
            true,
            None,
        );
        sock.set_nonblocking(true).unwrap();
        sock.set_read_timeout(Some(crate::testscale::dur_ms(10 as u64)))
            .unwrap();
        let local = sock.local_addr().unwrap().ip();
        let mut conn: Option<(ConnectionHandle, Connection)> = None;
        let mut rx = vec![0u8; 65536];
        let mut out = Vec::with_capacity(65536);
        let mut uni_sids: Vec<StreamId> = Vec::new();
        let mut uni_pending: HashMap<StreamId, Vec<u8>> = HashMap::new();
        let mut uni_role: HashMap<StreamId, u64> = HashMap::new();
        let mut reqs: HashMap<StreamId, SrvReqSt> = HashMap::new();
        let mut get_sid: Option<StreamId> = None;
        // Lossless echo backlog — `send_stream.write` returns `Blocked`
        // once the stream's send window is spent; the remainder retries
        // every loop iteration instead of dropping bytes.
        let mut echo_q: HashMap<StreamId, Vec<u8>> = HashMap::new();
        let mut dec = h3::qpack::Decoder::new();
        let mut npkts = 0u64;
        let deadline = Instant::now() + crate::testscale::dur_secs(90 as u64);
        while Instant::now() < deadline {
            let now = Instant::now();
            match sock.recv_from(&mut rx) {
                Ok((n, src)) => {
                    npkts += 1;
                    let data = bytes::BytesMut::from(&rx[..n]);
                    out.clear();
                    match ep.handle(now, src, Some(local), None, data, &mut out) {
                        Some(DatagramEvent::NewConnection(incoming)) => {
                            out.clear();
                            match ep.accept(incoming, now, &mut out, None) {
                                Ok(new) => conn = Some(new),
                                Err(e) => {
                                    if let Some(t) = e.response {
                                        let _ = sock.send_to(&out[..t.size], t.destination);
                                    }
                                }
                            }
                        }
                        Some(DatagramEvent::ConnectionEvent(_, ev)) => {
                            if let Some((_, c)) = conn.as_mut() {
                                c.handle_event(ev);
                            }
                        }
                        Some(DatagramEvent::Response(t)) => {
                            let _ = sock.send_to(&out[..t.size], t.destination);
                        }
                        None => {}
                    }
                }
                // WSAECONNRESET after a peer port went away is transient.
                Err(ref e)
                    if e.kind() == io::ErrorKind::WouldBlock
                        || e.kind() == io::ErrorKind::TimedOut
                        || e.kind() == io::ErrorKind::ConnectionReset => {}
                Err(ref e) => {
                    eprintln!("[h3srv] recv error: {e:?}");
                    break;
                }
            }
            let Some((h, c)) = conn.as_mut() else {
                continue;
            };
            while let Some(ev) = c.poll_endpoint_events() {
                if let Some(ce) = ep.handle_event(*h, ev) {
                    c.handle_event(ce);
                }
            }
            if c.poll_timeout().is_some_and(|t| t <= now) {
                c.handle_timeout(now);
            }
            // Accept streams.
            while let Some(id) = c.streams().accept(Dir::Uni) {
                uni_sids.push(id);
            }
            while let Some(id) = c.streams().accept(Dir::Bi) {
                reqs.insert(
                    id,
                    SrvReqSt {
                        buf: Vec::new(),
                        cur: None,
                        data_rem: 0,
                        responded: false,
                    },
                );
            }
            // Read uni streams — classify then dispatch.
            let us: Vec<StreamId> = uni_sids.clone();
            for sid in us {
                let mut stream = c.recv_stream(sid);
                let mut chunks = match stream.read(true) {
                    Ok(ch) => ch,
                    Err(_) => continue,
                };
                let mut data = Vec::new();
                let mut fin = false;
                loop {
                    match chunks.next(usize::MAX) {
                        Ok(Some(chk)) => data.extend_from_slice(&chk.bytes),
                        Ok(None) => {
                            fin = true;
                            break;
                        }
                        Err(_) => break,
                    }
                }
                let _ = chunks.finalize();
                if data.is_empty() && !fin {
                    continue;
                }
                if let Some(role) = uni_role.get(&sid).copied() {
                    if role == h3::STREAM_CONTROL {
                        let mut b = data;
                        while let Some((typ, payload)) = h3::pop_frame(&mut b) {
                            if typ == h3::FRAME_SETTINGS {
                                let _ = tx.send(SrvMsg::Settings(payload));
                            }
                        }
                    }
                } else {
                    let p = uni_pending.entry(sid).or_default();
                    p.extend_from_slice(&data);
                    if let Some((role, n)) = h3::get_varint(p) {
                        uni_role.insert(sid, role);
                        let _ = tx.send(SrvMsg::Uni(sid, role));
                        let rest: Vec<u8> = p[n..].to_vec();
                        if role == h3::STREAM_CONTROL {
                            let mut b = rest;
                            while let Some((typ, payload)) = h3::pop_frame(&mut b) {
                                if typ == h3::FRAME_SETTINGS {
                                    let _ = tx.send(SrvMsg::Settings(payload));
                                }
                            }
                        }
                    }
                }
            }
            // Read request streams.
            let rids: Vec<StreamId> = reqs.keys().copied().collect();
            for sid in rids {
                let mut data = Vec::new();
                let mut fin = false;
                {
                    let mut stream = c.recv_stream(sid);
                    let mut chunks = match stream.read(true) {
                        Ok(ch) => ch,
                        Err(_) => continue,
                    };
                    loop {
                        match chunks.next(usize::MAX) {
                            Ok(Some(chk)) => data.extend_from_slice(&chk.bytes),
                            Ok(None) => {
                                fin = true;
                                break;
                            }
                            Err(_) => break,
                        }
                    }
                    let _ = chunks.finalize();
                }
                let r = reqs.get_mut(&sid).unwrap();
                r.buf.extend_from_slice(&data);
                // Frame-walk the buffer.
                loop {
                    if r.data_rem > 0 {
                        let n = (r.data_rem as usize).min(r.buf.len());
                        if n == 0 {
                            break;
                        }
                        let d: Vec<u8> = r.buf.drain(..n).collect();
                        r.data_rem -= n as u64;
                        let _ = tx.send(SrvMsg::Data(sid, d.clone(), fin && r.data_rem == 0));
                        if echo {
                            let resp = h3::frame(h3::FRAME_DATA, &d);
                            echo_q.entry(sid).or_default().extend_from_slice(&resp);
                        }
                        continue;
                    }
                    if r.cur.is_none() {
                        match frame_hdr(&r.buf) {
                            Some((typ, len, hdrlen)) => {
                                r.buf.drain(..hdrlen);
                                if typ == h3::FRAME_DATA {
                                    r.data_rem = len;
                                    continue;
                                }
                                r.cur = Some((typ, len));
                            }
                            None => break,
                        }
                    }
                    let (typ, len) = r.cur.unwrap();
                    if (r.buf.len() as u64) < len {
                        break;
                    }
                    let payload: Vec<u8> = r.buf.drain(..len as usize).collect();
                    r.cur = None;
                    if typ == h3::FRAME_HEADERS {
                        let fields = dec.decode_block(&payload).unwrap_or_default();
                        if field(&fields, ":method") == Some("GET") {
                            get_sid = Some(sid);
                        }
                        let _ = tx.send(SrvMsg::Headers(sid, fields));
                        if !r.responded {
                            r.responded = true;
                            let st = status.to_string();
                            let block = h3::qpack::encode_block(&[(":status", st.as_str())]);
                            let resp = h3::frame(h3::FRAME_HEADERS, &block);
                            let _ = c.send_stream(sid).write(&resp);
                        }
                    }
                }
            }
            // Test-injected DATA on the GET stream.
            while let Ok(payload) = get_data.try_recv() {
                if let Some(gsid) = get_sid {
                    let f = h3::frame(h3::FRAME_DATA, &payload);
                    let _ = c.send_stream(gsid).write(&f);
                }
            }
            // Drain echo backlogs — partial writes keep the remainder.
            for (sid, buf) in echo_q.iter_mut() {
                while !buf.is_empty() {
                    match c.send_stream(*sid).write(&buf[..]) {
                        Ok(0) => break,
                        Ok(n) => {
                            buf.drain(..n);
                        }
                        Err(_) => break,
                    }
                }
            }
            echo_q.retain(|_, buf| !buf.is_empty());
            // Flush transmits — `poll_transmit` appends to `buf`, so it
            // must be drained/cleared between iterations (debug quinn
            // panics on a nonempty buf otherwise).
            while let Some(t) = c.poll_transmit(now, 1, &mut out) {
                let _ = sock.send_to(&out[..t.size], t.destination);
                out.clear();
            }
        }
        let _ = npkts;
        let _ = uni_role;
    }

    /// Spawn the loopback peer; returns its port.
    fn spawn_server(
        echo: bool,
        status: u16,
    ) -> (u16, mpsc::Receiver<SrvMsg>, mpsc::Sender<Vec<u8>>) {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = sock.local_addr().unwrap().port();
        let (tx, rx) = mpsc::channel();
        let (gtx, grx) = mpsc::channel();
        std::thread::spawn(move || h3_server(sock, tx, grx, echo, status));
        (port, rx, gtx)
    }

    fn wait_msg(rx: &mpsc::Receiver<SrvMsg>, dur: Duration) -> SrvMsg {
        let deadline = Instant::now() + crate::testscale::scaled(dur);
        loop {
            match rx.recv_timeout(crate::testscale::dur_ms(100 as u64)) {
                Ok(m) => return m,
                Err(mpsc::RecvTimeoutError::Timeout) => {
                    assert!(Instant::now() < deadline, "timed out waiting for peer msg");
                }
                Err(e) => panic!("peer channel closed: {e}"),
            }
        }
    }

    /// The client session verifies via `srv.hpkp` (the CA cert's pin).
    fn live_sess(port: u16, mode: &str) -> Arc<XhttpSession> {
        XhttpSession::connect(&srv(port, mode)).unwrap()
    }

    #[test]
    fn live_h3_uni_streams_and_settings() {
        // Even this minimal leg proves ALPN "h3" negotiates (the handshake
        // completes only because the server offers h3) and the three
        // unidirectional streams arrive with our SETTINGS pair.
        let (port, rx, _gtx) = spawn_server(false, 200);
        let sess = live_sess(port, "stream-one");
        let _m = sess.open().unwrap();
        let mut unis = Vec::new();
        let mut settings = None;
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        while Instant::now() < deadline && (unis.len() < 3 || settings.is_none()) {
            match wait_msg(&rx, Duration::from_secs(4)) {
                SrvMsg::Uni(_, role) => unis.push(role),
                SrvMsg::Settings(p) => settings = Some(p),
                _ => {}
            }
        }
        unis.sort();
        assert_eq!(
            unis,
            vec![
                h3::STREAM_CONTROL,
                h3::STREAM_QPACK_ENC,
                h3::STREAM_QPACK_DEC
            ]
        );
        // SETTINGS advertises QPACK cap 4096 + blocked 100 (the binary's
        // `nghttp3_settings_default` overrides).
        let s = settings.expect("settings frame");
        let kv = h3::parse_settings(&s);
        assert!(kv.contains(&(h3::SETTINGS_QPACK_MAX_TABLE_CAPACITY, 4096)));
        assert!(kv.contains(&(h3::SETTINGS_QPACK_BLOCKED_STREAMS, 100)));
    }

    #[test]
    fn idle_session_h3_pump_observes_expiry_without_new_member_activity() {
        let (port, rx, _gtx) = spawn_server(false, 200);
        let session = live_sess(port, "packet-up");
        let member = session.open().unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(10);
        let mut opened = false;
        while Instant::now() < deadline && !opened {
            if let SrvMsg::Headers(_, fields) = wait_msg(&rx, Duration::from_secs(4)) {
                opened = field(&fields, ":method") == Some("GET");
            }
        }
        let socket = session
            .st
            .lock()
            .unwrap()
            .h3
            .as_ref()
            .unwrap()
            .sockets
            .front()
            .cloned()
            .unwrap();
        drop(member);
        session.st.lock().unwrap().idle_since = Some(Instant::now() - Duration::from_secs(11));
        socket.kick();
        let deadline = Instant::now() + crate::testscale::dur_secs(2);
        while !socket.closed.load(Ordering::SeqCst) && Instant::now() < deadline {
            crate::testscale::idle_pause();
        }
        let expired = socket.closed.load(Ordering::SeqCst) && !session.usable();
        session.kill("H3 idle fixture cleanup");
        assert!(opened, "download request must reach the peer before expiry");
        assert!(
            expired,
            "the QUIC pump must enforce the session idle deadline"
        );
    }

    #[test]
    fn live_packet_up_get_and_post() {
        let (port, rx, gtx) = spawn_server(false, 200);
        let sess = live_sess(port, "packet-up");
        let mut member = sess.open().unwrap();
        // First: the GET download stream's HEADERS.
        let mut got_get = false;
        let mut download_path = None;
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        while Instant::now() < deadline && !got_get {
            match wait_msg(&rx, Duration::from_secs(4)) {
                SrvMsg::Headers(_, f) => {
                    if field(&f, ":method") == Some("GET") {
                        got_get = true;
                        download_path = field(&f, ":path").map(str::to_owned);
                    }
                }
                _ => {}
            }
        }
        assert!(got_get, "GET download stream HEADERS not observed");
        let download_path = download_path.expect("GET path");
        let expected_post = format!(
            "{}/0",
            download_path
                .split('?')
                .next()
                .unwrap()
                .trim_end_matches('/')
        );
        // A write → a POST with seq + DATA + FIN.
        member.write_all(b"ping").unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        let (mut got_post, mut got_data) = (false, false);
        while Instant::now() < deadline && !(got_post && got_data) {
            match wait_msg(&rx, Duration::from_secs(4)) {
                SrvMsg::Headers(_, f) => {
                    if field(&f, ":method") == Some("POST") {
                        assert_eq!(
                            field(&f, ":path").unwrap().split('?').next(),
                            Some(expected_post.as_str()),
                            "the first packet uses sequence zero, independent of the random session id"
                        );
                        got_post = true;
                    }
                }
                SrvMsg::Data(_, d, _) => {
                    if d == b"ping" {
                        got_data = true;
                    }
                }
                _ => {}
            }
        }
        assert!(got_post && got_data);
        // Server pushes DATA on the GET stream → member reads it.
        gtx.send(b"pong!".to_vec()).unwrap();
        let mut buf = [0u8; 16];
        let n = member.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"pong!");
    }

    #[test]
    fn live_stream_one_single_stream() {
        let (port, rx, _gtx) = spawn_server(true, 200);
        let sess = live_sess(port, "stream-one");
        let mut member = sess.open().unwrap();
        // The POST HEADERS arrive on open; writes echo as DATA.
        member.write_all(b"abc").unwrap();
        member.write_all(b"def").unwrap();
        let mut got_post = false;
        let mut datas = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        while Instant::now() < deadline && !(got_post && datas.len() >= 2) {
            match wait_msg(&rx, Duration::from_secs(4)) {
                SrvMsg::Headers(_, f) => {
                    if field(&f, ":method") == Some("POST") {
                        assert_eq!(field(&f, "content-type"), Some("application/grpc"));
                        got_post = true;
                    }
                }
                SrvMsg::Data(_, d, _) => datas.push(d),
                _ => {}
            }
        }
        assert!(got_post);
        assert!(datas.contains(&b"abc".to_vec()) && datas.contains(&b"def".to_vec()));
        // Echoed DATA comes back on the same stream → member reads it.
        let mut buf = [0u8; 6];
        let mut got = 0;
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        while got < 6 && Instant::now() < deadline {
            match member.read(&mut buf[got..]) {
                Ok(0) => break,
                Ok(n) => got += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => panic!("read: {e}"),
            }
        }
        assert_eq!(&buf[..got], b"abcdef");
    }

    #[test]
    fn live_status_reject_disconnects_member() {
        let (port, rx, _gtx) = spawn_server(false, 404);
        let sess = live_sess(port, "packet-up");
        let mut member = sess.open().unwrap();
        // Drain until the GET HEADERS are recorded (server answered 404).
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        let mut got_get = false;
        while Instant::now() < deadline && !got_get {
            match wait_msg(&rx, Duration::from_secs(4)) {
                SrvMsg::Headers(_, f) => {
                    if field(&f, ":method") == Some("GET") {
                        got_get = true;
                    }
                }
                _ => {}
            }
        }
        assert!(got_get);
        // The 404 → `muxSession:didDisconnectWithStreamId:` — read EOFs.
        let mut buf = [0u8; 8];
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
        loop {
            match member.read(&mut buf) {
                Ok(0) => break,
                Ok(_) => {
                    assert!(Instant::now() < deadline, "expected EOF");
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(Instant::now() < deadline, "expected EOF");
                    crate::testscale::idle_pause();
                }
                Err(e) => panic!("read: {e}"),
            }
        }
    }

    /// Perf leg (`--ignored`): 8 MiB up then 8 MiB echoed down through
    /// the stream-one dialect on a live QUIC+H3 peer (echo mode).
    #[test]
    #[ignore]
    fn perf_stream_one_throughput() {
        const TOTAL: usize = 8 * 1024 * 1024;
        let (port, rx, _gtx) = spawn_server(true, 200);
        let s = srv(port, "stream-one");
        let sess = XhttpSession::connect(&s).unwrap();

        let t0 = Instant::now();
        let mut member = sess.open().unwrap();
        let mut wr = member.dup().unwrap();
        // Wait for the request HEADERS to reach the peer so the timer
        // measures the body exchange, not the QUIC handshake.
        let _ = wait_msg(&rx, Duration::from_secs(15));
        // `wr` rides back out of the thread — a member-stream Drop
        // closes the shared member, so it must outlive the read loop.
        let writer = std::thread::spawn(move || {
            let buf = vec![0xefu8; 32 * 1024];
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
            assert!(buf[..n].iter().all(|&b| b == 0xef), "corrupt echo at {got}");
            got += n;
        }
        let (sent, _wr) = writer.join().unwrap();
        let secs = t0.elapsed().as_secs_f64();
        eprintln!(
            "xhttp h3 perf [stream-one]: {} up + {} down in {:.2}s = {:.2} MB/s",
            sent,
            got,
            secs,
            (sent + got) as f64 / secs / 1e6
        );
        sess.kill("test teardown");
    }
}
