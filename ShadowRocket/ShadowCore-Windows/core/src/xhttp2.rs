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
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex, Weak};
use std::time::{Duration, Instant};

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
            if self.upload_count > 0 || !self.upload_closing {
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
    /// Writes submitted before `openWithStreamId:` ran — the binary's
    /// member conn only starts producing once its streams exist, so the
    /// earliest payload (a vmess/vless head) must not be dropped.
    pending: Vec<Vec<u8>>,
    opened: bool,
}

pub(crate) struct Xh2Member {
    sess: Arc<XhttpSession>,
    id: u32,
    st: Mutex<Xh2MemberSt>,
    cv: Condvar,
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
    }

    pub(crate) fn mark_closed(&self) {
        self.closed.store(true, Ordering::SeqCst);
        self.eof();
    }

    /// `writePayload:` → `socketWithStreamId:` → `writeData:streamId:` —
    /// buffered while the member's streams do not exist yet.
    fn write_data(&self, data: &[u8]) -> io::Result<()> {
        let sock = {
            let mut mst = self.st.lock().unwrap();
            if self.closed.load(Ordering::SeqCst) {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    "xhttp stream ended",
                ));
            }
            if !mst.opened {
                mst.pending.push(data.to_vec());
                return Ok(());
            }
            drop(mst);
            let st = self.sess.st.lock().unwrap();
            if let Some(reason) = &st.dead {
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason.clone()));
            }
            st.h2
                .as_ref()
                .and_then(|p| p.sock_of.get(&self.id).cloned())
        };
        let Some(sock) = sock else {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "xhttp h2 session closed",
            ));
        };
        sock.write_data(self.id, data);
        Ok(())
    }
}

/// The `Stream` impl — same shape as `Xhttp1Member`.
pub(crate) struct Xh2MemberStream {
    core: Arc<Xh2Member>,
    wake_rd: std::net::UdpSocket,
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
            if let Some(reason) = core.sess.st.lock().unwrap().dead.clone() {
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if core.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = core.cv.wait(st).unwrap();
        }
    }
}

impl Write for Xh2MemberStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.core.write_data(buf)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

impl Stream for Xh2MemberStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Xh2MemberStream {
            core: self.core.clone(),
            wake_rd: self.wake_rd.try_clone()?,
        }))
    }

    /// `closeStreamWithId:` — entry close + session-map removal.
    fn shutdown_write(&self) -> io::Result<()> {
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
}

impl Drop for Xh2MemberStream {
    fn drop(&mut self) {
        self.core.sess.close_member(self.core.id);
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
}

struct H2St {
    /// Serialized egress (preface, SETTINGS, HEADERS, DATA, acks, pings).
    out: Vec<u8>,
    /// `bufferList` — DATA jobs in submission order.
    data_q: VecDeque<DataJob>,
    /// Unparsed inbound bytes.
    fbuf: Vec<u8>,
    /// A HEADERS block awaiting CONTINUATIONs.
    pending_hdr: Option<(u32, Vec<u8>, bool)>,
    dec: hpack::Decoder,
    /// nghttp2 stream id → member id (`stream_user_data`).
    sid_member: HashMap<u32, u32>,
    /// Per-stream send window (peer SETTINGS + WINDOW_UPDATEs).
    stream_win: HashMap<u32, i64>,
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
            sess,
            id,
            download_side,
            parent,
            download_sock: Mutex::new(None),
            entries: Arc::new(Mutex::new(HashMap::new())),
            st: Mutex::new(H2St {
                out: Vec::new(),
                data_q: VecDeque::new(),
                fbuf: Vec::new(),
                pending_hdr: None,
                dec: hpack::Decoder::new(),
                sid_member: HashMap::new(),
                stream_win: HashMap::new(),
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
            handshaked: AtomicBool::new(false),
            start_time: Instant::now(),
            max_concurrency: mc,
            c_max_reuse_times: crt,
            h_max_request_times: hrt,
            h_max_reusable_secs: hrs,
        }
    }

    fn kick(&self) {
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
    fn write_data(&self, id: u32, data: &[u8]) {
        if self.closed.load(Ordering::SeqCst) || !self.h2ready.load(Ordering::SeqCst) {
            return;
        }
        let cfg = &self.sess.cfg;
        if cfg.is_packet_up() {
            for body in packet_bodies(cfg, data) {
                self.submit_packet(id, body);
            }
        } else {
            self.submit_payload(id, data.to_vec(), false);
        }
        self.kick();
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
    fn submit_packet(&self, id: u32, body: Vec<u8>) {
        let cfg = &self.sess.cfg;
        let mut st = self.st.lock().unwrap();
        if st.dead.is_some() {
            return;
        }
        let (uuid, seq) = {
            let mut entries = self.entries.lock().unwrap();
            let Some(e) = entries.get_mut(&id) else {
                return;
            };
            e.seq += 1;
            (e.uuid.clone(), e.seq)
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
        let Some(sid) = submit_headers(&mut st, id, &fields, body_len == 0) else {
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
                });
            }
        }
        drop(st);
        self.kick();
    }

    /// `submitPayload:withStreamId:flags:` (0x1000c0c04) — raw payload
    /// DATA on `entry.uploadId` (`flags=isPacketUp` for the 2-arg form).
    fn submit_payload(&self, id: u32, data: Vec<u8>, end_stream: bool) {
        let mut st = self.st.lock().unwrap();
        if st.dead.is_some() {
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
        let Some(sid) = sid else { return };
        st.data_q.push_back(DataJob {
            sid,
            buf: data,
            off: 0,
            end_stream,
        });
        drop(st);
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
        {
            let mut st = dl.st.lock().unwrap();
            emit(
                &mut st,
                h2::RST_STREAM,
                0,
                download_sid,
                &0u32.to_be_bytes(),
            );
        }
        dl.kick();
    }

    /// `on_stream_close` bookkeeping — `entry.closeStreamId:` then the
    /// download reset + removal rules (0x1000bd95c).
    fn on_stream_close(self: &Arc<Self>, h2sid: u32) {
        let mid = self.st.lock().unwrap().sid_member.remove(&h2sid);
        let Some(mid) = mid else { return };
        self.st.lock().unwrap().stream_win.remove(&h2sid);
        let mut rst_sid: Option<u32> = None;
        let mut member_eof: Option<Arc<Xh2Member>> = None;
        {
            let mut entries = self.entries.lock().unwrap();
            let Some(e) = entries.get_mut(&mid) else {
                return;
            };
            e.close_stream_id(h2sid);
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
        self.st.lock().unwrap().dead = Some("xhttp h2 session closed".into());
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
    st.out
        .extend_from_slice(&h2::frame(typ, flags, sid, payload));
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
    if st.goaway || st.dead.is_some() {
        return None;
    }
    let sid = st.next_sid;
    st.next_sid = st.next_sid.wrapping_add(2).max(1);
    let refs: Vec<(&str, &str)> = fields
        .iter()
        .map(|(a, b)| (a.as_str(), b.as_str()))
        .collect();
    let block = hpack::encode(&refs);
    let maxf = st.peer_max_frame as usize;
    let end_flag = if end_stream { h2::FLAG_END_STREAM } else { 0 };
    if block.len() <= maxf {
        emit(
            st,
            h2::HEADERS,
            h2::FLAG_END_HEADERS | end_flag,
            sid,
            &block,
        );
    } else {
        let mut off = 0usize;
        let mut first = true;
        while off < block.len() {
            let n = (block.len() - off).min(maxf);
            let last = off + n == block.len();
            let (typ, flags) = if first {
                (
                    h2::HEADERS,
                    if last {
                        h2::FLAG_END_HEADERS | end_flag
                    } else {
                        end_flag
                    },
                )
            } else {
                (
                    h2::CONTINUATION,
                    if last { h2::FLAG_END_HEADERS } else { 0 },
                )
            };
            emit(st, typ, flags, sid, &block[off..off + n]);
            off += n;
            first = false;
        }
    }
    st.sid_member.insert(sid, member);
    st.stream_win.insert(sid, st.peer_init_win);
    Some(sid)
}

/// Serve `bufferList` in submission order — bounded by the conn window,
/// the stream window, and the peer's MAX_FRAME_SIZE.
fn drain_data(st: &mut H2St) {
    loop {
        let (sid, off, len, end_stream) = match st.data_q.front() {
            Some(j) => (j.sid, j.off, j.buf.len(), j.end_stream),
            None => break,
        };
        if len == 0 {
            // END_STREAM marker — a 0-length DATA costs no window.
            st.data_q.pop_front();
            emit(
                st,
                h2::DATA,
                if end_stream { h2::FLAG_END_STREAM } else { 0 },
                sid,
                &[],
            );
            continue;
        }
        let swin = *st.stream_win.get(&sid).unwrap_or(&0);
        let budget = st.remote_conn_win.min(swin).min(st.peer_max_frame as i64);
        if budget <= 0 {
            break;
        }
        let n = (budget as usize).min(len - off);
        let last = off + n == len;
        let flags = if last && end_stream {
            h2::FLAG_END_STREAM
        } else {
            0
        };
        // Field-precise borrows: the payload slice lives in `data_q`
        // while `out` is appended — the binary's zero-copy equivalent.
        {
            let job = st.data_q.front().unwrap();
            let frame = h2::frame(h2::DATA, flags, sid, &job.buf[job.off..job.off + n]);
            st.out.extend_from_slice(&frame);
        }
        st.remote_conn_win -= n as i64;
        if let Some(w) = st.stream_win.get_mut(&sid) {
            *w -= n as i64;
        }
        st.data_q.front_mut().unwrap().off += n;
        if last {
            st.data_q.pop_front();
        } else {
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// Inbound frame dispatch — `nghttp2_session_mem_recv2`'s callbacks.
// ---------------------------------------------------------------------------

/// Returns the session close reason on fatal input.
fn handle_frame(
    sock: &Arc<Xhttp2Socket>,
    typ: u8,
    flags: u8,
    sid: u32,
    payload: &[u8],
) -> Result<(), String> {
    let mut payload = payload;
    if flags & h2::FLAG_PADDED != 0 && !payload.is_empty() && matches!(typ, h2::DATA | h2::HEADERS)
    {
        let pad = payload[0] as usize;
        let end = payload.len().saturating_sub(1 + pad);
        payload = &payload[1..=end.min(payload.len().saturating_sub(1))];
    }
    match typ {
        h2::SETTINGS => {
            let mut st = sock.st.lock().unwrap();
            if flags & h2::FLAG_ACK == 0 {
                for kv in payload.chunks_exact(6) {
                    let id = u16::from_be_bytes([kv[0], kv[1]]);
                    let val = u32::from_be_bytes([kv[2], kv[3], kv[4], kv[5]]) as i64;
                    match id {
                        4 => {
                            let delta = val - st.peer_init_win;
                            st.peer_init_win = val;
                            for w in st.stream_win.values_mut() {
                                *w += delta;
                            }
                        }
                        5 => st.peer_max_frame = val.max(16_384) as u64,
                        _ => {}
                    }
                }
                emit(&mut st, h2::SETTINGS, h2::FLAG_ACK, 0, &[]);
            }
        }
        h2::PING => {
            if flags & h2::FLAG_ACK == 0 {
                let mut st = sock.st.lock().unwrap();
                emit(&mut st, h2::PING, h2::FLAG_ACK, 0, payload);
            }
        }
        h2::WINDOW_UPDATE => {
            if payload.len() >= 4 {
                let inc = u32::from_be_bytes([payload[0], payload[1], payload[2], payload[3]])
                    & 0x7fff_ffff;
                let mut st = sock.st.lock().unwrap();
                if sid == 0 {
                    st.remote_conn_win += inc as i64;
                } else if let Some(w) = st.stream_win.get_mut(&sid) {
                    *w += inc as i64;
                }
                drain_data(&mut st);
            }
        }
        h2::HEADERS | h2::CONTINUATION => {
            let mut st = sock.st.lock().unwrap();
            // Header blocks cannot interleave (RFC 7540 §6.2): a stray
            // CONTINUATION or a HEADERS mid-block is PROTOCOL_ERROR —
            // nghttp2 surfaces it through `error_callback2` → kill.
            let mut block = match (typ, st.pending_hdr.take()) {
                (h2::HEADERS, None) => (sid, Vec::new(), false),
                (h2::CONTINUATION, Some(p)) if p.0 == sid => p,
                // `error_callback2` — NGHTTP2_ERR_PROTO (-505) class:
                // header blocks may not interleave (RFC 7540 §6.2).
                _ => {
                    return Err(format!(
                        "xhttp h2 session <{}> lib_error_code => -505 error => \
                         interleaved header block",
                        sock.sess.srv.uuid
                    ))
                }
            };
            if typ == h2::HEADERS && flags & h2::FLAG_PRIORITY != 0 && payload.len() >= 5 {
                payload = &payload[5..];
            }
            block.1.extend_from_slice(payload);
            if flags & h2::FLAG_END_STREAM != 0 {
                block.2 = true;
            }
            if flags & h2::FLAG_END_HEADERS != 0 {
                // `error_callback2` — NGHTTP2_ERR_HEADER_COMP (-523).
                let fields = st.dec.decode(&block.1).map_err(|e| {
                    format!(
                        "xhttp h2 session <{}> lib_error_code => -523 error => {e}",
                        sock.sess.srv.uuid
                    )
                })?;
                // `on_header_callback` — only `:status` matters and it
                // must be exactly "200"; anything else disconnects the
                // member.
                let ok = fields.iter().any(|(k, v)| k == ":status" && v == "200");
                drop(st);
                if !ok {
                    member_for_sid(sock, sid).map(|m| m.eof());
                }
                if block.2 {
                    sock.on_stream_close(sid);
                }
            } else {
                st.pending_hdr = Some(block);
            }
        }
        h2::DATA => {
            // Credit every received DATA payload on both windows; a
            // zero increment is a conn PROTOCOL_ERROR so 0-length DATA
            // emits nothing (same guard as h2mux).
            let n = payload.len() as u32;
            let mut st = sock.st.lock().unwrap();
            if n > 0 {
                emit(&mut st, h2::WINDOW_UPDATE, 0, 0, &n.to_be_bytes());
                emit(&mut st, h2::WINDOW_UPDATE, 0, sid, &n.to_be_bytes());
            }
            drop(st);
            // `on_data_chunk_recv` — deliver only when this socket
            // serves downloads and the stream is the entry's download
            // side.
            if sock.download_side || sock.download_sock.lock().unwrap().is_none() {
                let mid = sock.st.lock().unwrap().sid_member.get(&sid).copied();
                let deliver_to = mid.and_then(|mid| {
                    sock.entries.lock().unwrap().get(&mid).and_then(|e| {
                        if e.download_id == sid as i32 {
                            Some(e.member.clone())
                        } else {
                            None
                        }
                    })
                });
                if let Some(m) = deliver_to {
                    m.deliver(payload);
                }
            }
            if flags & h2::FLAG_END_STREAM != 0 {
                sock.on_stream_close(sid);
            }
        }
        h2::RST_STREAM => sock.on_stream_close(sid),
        h2::GOAWAY => {
            sock.st.lock().unwrap().goaway = true;
        }
        _ => {}
    }
    Ok(())
}

/// `nghttp2_session_get_stream_user_data` → member object.
fn member_for_sid(sock: &Arc<Xhttp2Socket>, sid: u32) -> Option<Arc<Xh2Member>> {
    let mid = *sock.st.lock().unwrap().sid_member.get(&sid)?;
    let entries = sock.entries.lock().unwrap();
    entries.get(&mid).map(|e| e.member.clone())
}

// ---------------------------------------------------------------------------
// Pump — ChainSocket delegate + dispatch timers, one thread per conn.
// ---------------------------------------------------------------------------

fn pump(mut io: Box<dyn Stream>, kick_rd: std::net::UdpSocket, sock: Arc<Xhttp2Socket>) {
    let _ = io.set_nonblocking(true);
    // `didHandshake` — client preface, SETTINGS, conn WINDOW_UPDATE.
    {
        let mut st = sock.st.lock().unwrap();
        st.out.extend_from_slice(h2::PREFACE);
        let mut iv = Vec::with_capacity(OUR_SETTINGS.len() * 6);
        for (id, val) in OUR_SETTINGS {
            iv.extend_from_slice(&(id as u16).to_be_bytes());
            iv.extend_from_slice(&val.to_be_bytes());
        }
        st.out
            .extend_from_slice(&h2::frame(h2::SETTINGS, 0, 0, &iv));
        st.out.extend_from_slice(&h2::frame(
            h2::WINDOW_UPDATE,
            0,
            0,
            &CONN_WINDOW_BUMP.to_be_bytes(),
        ));
    }
    sock.h2ready.store(true, Ordering::SeqCst);
    maybe_handshake_queue(&sock);

    let mut inflight: Vec<u8> = Vec::new();
    let mut tmp = [0u8; 16 * 1024];
    loop {
        // Stage egress + serve the DATA provider queue.
        {
            let mut st = sock.st.lock().unwrap();
            drain_data(&mut st);
            if !st.out.is_empty() {
                inflight.extend(st.out.drain(..));
            }
        }
        if !inflight.is_empty() {
            match io.write(&inflight) {
                // `TlsStream` reports a full TLS plaintext queue as
                // `Ok(0)` — the send-callback `none`/retry case, not a
                // disconnect; inflight stays queued for the POLLOUT retry.
                Ok(0) => {}
                Ok(n) => {
                    inflight.drain(..n);
                    continue;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => {
                    // `nghttp2_session_send` <0 — the send callback's
                    // TCP write failed → `send error: %s` kill.
                    sock.tcp_disconnect(Some(format!(
                        "xhttp h2 session <{}> send error: {e}",
                        sock.sess.srv.uuid
                    )));
                    return;
                }
            }
        } else if io.wants_write() {
            // TLS-layer bytes the last `write` could not push onto the
            // socket — `wants_write` keeps them draining once `inflight`
            // is empty (the send callback's underlying socket queue).
            let _ = io.flush();
        }
        if sock.closed.load(Ordering::SeqCst) {
            return;
        }
        // Poll: readable + writable-when-inflight + kick + ping deadline.
        let mut fds = Vec::with_capacity(2);
        let sock_fd = io.poll_socket();
        {
            let mut ev = crate::poller::POLLIN;
            if !inflight.is_empty() || io.wants_write() {
                ev |= crate::poller::POLLOUT;
            }
            fds.push(crate::poller::PollFd::new(
                sock_fd.unwrap_or(crate::poller::INVALID_SOCKET),
                if sock_fd.is_some() { ev } else { 0 },
            ));
        }
        fds.push(crate::poller::PollFd::new(
            crate::poller::socket(&kick_rd),
            crate::poller::POLLIN,
        ));
        let timeout = ping_deadline_ms(&sock);
        let _ = crate::poller::poll(&mut fds, timeout);
        while kick_rd.recv(&mut tmp).is_ok() {}

        // `startPingTimer`'s 30s handler, evaluated at its real deadline.
        check_ping(&sock);

        if fds[0].revents & crate::poller::POLLIN != 0 {
            // Drain until WouldBlock — a TLS session holds decrypted
            // backlog past the point the kernel socket empties, so a
            // single read per POLLIN would strand it.
            loop {
                match io.read(&mut tmp) {
                    Ok(0) => {
                        // `tcpSocketDidDisconnect:` — session-level death.
                        sock.tcp_disconnect(None);
                        return;
                    }
                    Ok(n) => {
                        // `didReadData` — lastActive/lastIngressActive
                        // bump, pingOutstanding clear, nghttp2 consume.
                        {
                            let mut st = sock.st.lock().unwrap();
                            st.last_ingress = Instant::now();
                            st.ping_outstanding = false;
                            st.fbuf.extend_from_slice(&tmp[..n]);
                        }
                        if parse_frames(&sock).is_err() {
                            return;
                        }
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(e) => {
                        sock.tcp_disconnect(Some(e.to_string()));
                        return;
                    }
                }
            }
        }
        if sock.closed.load(Ordering::SeqCst) {
            return;
        }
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

/// `nghttp2_session_mem_recv2` — walk `fbuf` one 9+len frame at a time.
fn parse_frames(sock: &Arc<Xhttp2Socket>) -> Result<(), ()> {
    loop {
        let frame = {
            let mut st = sock.st.lock().unwrap();
            if st.fbuf.len() < 9 {
                return Ok(());
            }
            let len = u32::from_be_bytes([0, st.fbuf[0], st.fbuf[1], st.fbuf[2]]) as usize;
            if st.fbuf.len() < 9 + len {
                return Ok(());
            }
            let typ = st.fbuf[3];
            let flags = st.fbuf[4];
            let sid =
                u32::from_be_bytes([st.fbuf[5], st.fbuf[6], st.fbuf[7], st.fbuf[8]]) & 0x7fff_ffff;
            let payload: Vec<u8> = st.fbuf[9..9 + len].to_vec();
            st.fbuf.drain(..9 + len);
            (typ, flags, sid, payload)
        };
        if let Err(reason) = handle_frame(sock, frame.0, frame.1, frame.2, &frame.3) {
            sock.kill_reason(&reason);
            return Err(());
        }
    }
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
    // Mark the member open and replay the buffered writes in order —
    // `writePayload:` before handshake has nowhere to go in the binary;
    // the conn-level contract needs those bytes delivered once streams
    // exist (the member's protocol head is written immediately).
    let pending = {
        let mut mst = member.st.lock().unwrap();
        mst.opened = true;
        std::mem::take(&mut mst.pending)
    };
    for w in pending {
        sock.write_data(member.id, &w);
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
        st.idle_since = None;
        let member = Arc::new(Xh2Member {
            sess: sess.clone(),
            id,
            st: Mutex::new(Xh2MemberSt::default()),
            cv: Condvar::new(),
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
    Ok(Box::new(Xh2MemberStream {
        core: member,
        wake_rd,
    }))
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

    /// `pinned_roots` reads a file — park the CA DER in the temp dir.
    /// `OnceLock` keeps parallel legs from racing the write into a torn
    /// certificate.
    fn ca_file() -> String {
        static CA: std::sync::OnceLock<String> = std::sync::OnceLock::new();
        CA.get_or_init(|| {
            let path = std::env::temp_dir().join("shadowcore-xhttp2-test-ca.der");
            std::fs::write(&path, pem_der(CA_PEM)).unwrap();
            path.to_string_lossy().into_owned()
        })
        .clone()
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
            cert: ca_file(),
            ..Server::default()
        }
    }

    fn h2st() -> H2St {
        H2St {
            out: Vec::new(),
            data_q: VecDeque::new(),
            fbuf: Vec::new(),
            pending_hdr: None,
            dec: hpack::Decoder::new(),
            sid_member: HashMap::new(),
            stream_win: HashMap::new(),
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
        assert_eq!(st.sid_member[&1], 42);
        assert_eq!(st.stream_win[&1], 65_535);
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
        st.stream_win.insert(1, 1_000);
        st.data_q.push_back(DataJob {
            sid: 1,
            buf: b"0123456789".to_vec(),
            off: 0,
            end_stream: true,
        });
        drain_data(&mut st);
        assert_eq!(st.remote_conn_win, 0);
        assert_eq!(st.stream_win[&1], 995);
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
        st.stream_win.insert(1, 1_000);
        st.data_q.push_back(DataJob {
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
        st.stream_win.insert(1, 0);
        st.data_q.push_back(DataJob {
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
            st.stream_win.insert(3, 65_535);
        }
        let mut p = Vec::new();
        p.extend_from_slice(&4u16.to_be_bytes());
        p.extend_from_slice(&1_000u32.to_be_bytes());
        p.extend_from_slice(&5u16.to_be_bytes());
        p.extend_from_slice(&32_768u32.to_be_bytes());
        handle_frame(&s, h2::SETTINGS, 0, 0, &p).unwrap();
        let st = s.st.lock().unwrap();
        assert_eq!(st.peer_init_win, 1_000);
        assert_eq!(st.stream_win[&3], 1_000); // delta applied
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
            st.stream_win.insert(1, 0);
            st.data_q.push_back(DataJob {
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
        assert_eq!(st.stream_win[&1], 4);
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
        s.st.lock().unwrap().sid_member.insert(1, 7);
        s.st.lock().unwrap().sid_member.insert(3, 7);
        s.entries.lock().unwrap().insert(
            7,
            Entry {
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

    #[test]
    fn data_delivers_only_on_the_download_sid() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        let m = member(&sess, 7);
        s.st.lock().unwrap().sid_member.insert(1, 7);
        s.st.lock().unwrap().sid_member.insert(3, 7);
        s.entries.lock().unwrap().insert(
            7,
            Entry {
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
        // Both windows got credited for the 4-byte frames.
        let st = s.st.lock().unwrap();
        let wus: Vec<_> = frames(&st.out)
            .into_iter()
            .filter(|f| f.0 == h2::WINDOW_UPDATE)
            .collect();
        assert_eq!(wus.len(), 4); // conn+stream for each 4B DATA
    }

    #[test]
    fn zero_length_data_emits_no_window_update() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        handle_frame(&s, h2::DATA, h2::FLAG_END_STREAM, 1, &[]).unwrap();
        let st = s.st.lock().unwrap();
        assert!(st.out.is_empty(), "zero increment is PROTOCOL_ERROR");
    }

    #[test]
    fn stray_continuation_and_mid_block_headers_are_protocol_errors() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        // CONTINUATION with no open block.
        assert!(handle_frame(&s, h2::CONTINUATION, h2::FLAG_END_HEADERS, 1, &[0x88]).is_err());
        // HEADERS while a block is pending.
        handle_frame(&s, h2::HEADERS, 0, 1, &[0x88]).unwrap();
        assert!(handle_frame(&s, h2::HEADERS, 0, 3, &[0x88]).is_err());
        // CONTINUATION on a different sid than the pending block.
        let s2 = sock(&sess);
        handle_frame(&s2, h2::HEADERS, 0, 1, &[0x88]).unwrap();
        assert!(handle_frame(&s2, h2::CONTINUATION, h2::FLAG_END_HEADERS, 3, &[0x88]).is_err());
    }

    #[test]
    fn end_stream_on_upload_sid_drains_packet_count() {
        let sess = XhttpSession::connect(&srv()).unwrap();
        let s = sock(&sess);
        let m = member(&sess, 7);
        s.st.lock().unwrap().sid_member.insert(3, 7);
        s.entries.lock().unwrap().insert(
            7,
            Entry {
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
            tcp.set_nodelay(true).ok();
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
                .set_read_timeout(Some(Duration::from_secs(10)))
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
        let mut stream = Xh2MemberStream {
            core: m.clone(),
            wake_rd: _rd,
        };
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
