//! A37: the generic mux layer's VMess dialect — `DLWV2raySession`'s mux.cool
//! framing, the `DLWV2rayFrame` marshaller, and `parseMuxBuffer:`'s byte-at-a-
//! time reader, cloned field for field.
//!
//! A mux session is one VMess connection whose request head carries command 3
//! and no destination (`sub_1001D2A88` with `a3 == 0`, the `flags & 0x800`
//! backend `sessionWithServer:` produces). Everything the session moves is a
//! frame:
//!
//! ```text
//! [metaLen:2BE][streamId:2BE][status:1][option:1][meta][chunkLen:2BE][data]...
//! ```
//!
//! `metaLen` counts everything after its own field up to the chunks (the fixed
//! four header bytes plus the metadata), is capped at 0x200 (`unmarshal:` and
//! `parseMuxBuffer:` both close the session on `>= 0x201`), and is always >= 4.
//! `option` bit 0 marks that data chunks follow. Statuses are 1 New, 2 Keep,
//! 3 End and 4 KeepAlive — the state machine accepts exactly that set
//! (`(status - 5) & 0xFF > 0xFB` continues, otherwise the session dies).
//!
//! A New frame's metadata is `[network:1][port:2BE][atype:1][addr]`; `marshal`
//! takes it from the head of the first payload the stream writes, so a stream's
//! opening write is `meta || data` and `marshal` splits it at the address
//! length (`atype` 1 -> 7 bytes, 2 -> `payload[3] + 4`, 3 -> 19). Payload past
//! the metadata is chunked at 0x2000 bytes; each continuation chunk re-emits a
//! `metaLen = 4` header (the `v12 = 1024` host-order trick writes `00 04`).
//! When `xudp` is negotiated a New frame's tail carries `[sid:4BE][sid:4BE]`.
//!
//! Inbound, only statuses 1 and 2 deliver payload to a stream; 3 disconnects
//! the stream and 4 is ignored. Datagram streams (network 2) reassemble a
//! packet across partial chunk deliveries through `fragPacket` before the
//! delegate ever sees it.
use std::collections::{HashMap, HashSet, VecDeque};
use std::io::{self, Read, Write};
use std::net::UdpSocket;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex};

use crate::io_util::Stream;

/// Session-status byte, the `DLWV2rayFrame sessionStatus` values.
pub const STATUS_NEW: u8 = 1;
pub const STATUS_KEEP: u8 = 2;
pub const STATUS_END: u8 = 3;
pub const STATUS_KEEPALIVE: u8 = 4;

/// `network` on a New frame: `isDatagram ? 2 : 1`.
pub const NET_TCP: u8 = 1;
pub const NET_UDP: u8 = 2;

/// `parseMuxBuffer:`'s metaLength ceiling — the session dies at `>= 0x201`.
const META_MAX: usize = 0x201;
/// `marshal`'s chunking quantum and `appendTodata:`'s 0x2000 stride.
const CHUNK: usize = 0x2000;

/// Split a New-frame payload into metadata and data the way `marshal` does:
/// the address family at `payload[2]` fixes the metadata length (1 -> 7,
/// 2 -> `payload[3] + 4`, 3 -> 19, anything else -> 0).
fn meta_len_of(payload: &[u8]) -> usize {
    if payload.len() < 3 {
        return 0;
    }
    match payload[2] {
        1 => 7,
        2 => 4 + payload.get(3).copied().unwrap_or(0) as usize,
        3 => 19,
        _ => 0,
    }
}

/// `-[DLWV2rayFrame marshal]` — one frame plus its continuation segments.
///
/// `payload` is the whole stream payload; for a New frame it begins with
/// `[port:2BE][atype:1][addr]`, which the marshaller lifts into the metadata
/// section, chunking whatever remains at 0x2000. `xudp` and `loopback` are
/// frame flags: the binary's `sub_1001414B8` sets them only on New frames
/// (`xudp = session.xudp && isDatagram`, `loopback = backend==nil ||
/// websocket`), but `marshal` emits their sections for any status — LABEL_13
/// sits past the New branch — so this does too.
pub fn marshal(
    sid: u16,
    status: u8,
    network: u8,
    payload: &[u8],
    xudp: bool,
    loopback: bool,
) -> Vec<u8> {
    let mut out = Vec::with_capacity(6 + payload.len() + 16);
    out.extend_from_slice(&[0, 0]); // metaLen placeholder, patched below
    out.extend_from_slice(&sid.to_be_bytes());
    out.push(status);
    out.push(0); // option, set to 1 once data exists
    let mut off = 0usize;
    if status == STATUS_NEW {
        out.push(network);
        if loopback {
            // The binary's self-connect marker — `2130771968`
            // (0x7F010000) and `16777343` (0x0100007F) overlapping at
            // byte 3, laid down little-endian: port 0 + IPv4 127.0.0.1.
            out.extend_from_slice(&[0x00, 0x00, 0x01, 0x7F, 0x00, 0x00, 0x01]);
        } else {
            let mlen = meta_len_of(payload).min(payload.len());
            out.extend_from_slice(&payload[..mlen]);
            off = mlen;
        }
    }
    if xudp {
        // LABEL_13: the session id twice, big-endian — reachable for every
        // status when the flag is set.
        let b = (sid as u32).to_be_bytes();
        out.extend_from_slice(&b);
        out.extend_from_slice(&b);
    }
    let metalen = (out.len() - 2) as u16;
    out[0..2].copy_from_slice(&metalen.to_be_bytes());
    if payload.len() > off {
        out[5] = 1;
        // First chunk rides inside the frame; each later chunk is a fresh
        // `metaLen = 4` header — `appendTodata:` emits `1024` host-order, i.e.
        // `00 04` on the wire, then the full four-byte header again.
        let mut first = true;
        while payload.len() - off > CHUNK {
            if !first {
                out.extend_from_slice(&4u16.to_be_bytes());
                out.extend_from_slice(&sid.to_be_bytes());
                out.push(status);
                out.push(1);
            }
            out.extend_from_slice(&(CHUNK as u16).to_be_bytes());
            out.extend_from_slice(&payload[off..off + CHUNK]);
            off += CHUNK;
            first = false;
        }
        if off < payload.len() {
            if !first {
                out.extend_from_slice(&4u16.to_be_bytes());
                out.extend_from_slice(&sid.to_be_bytes());
                out.push(status);
                out.push(1);
            }
            out.extend_from_slice(&((payload.len() - off) as u16).to_be_bytes());
            out.extend_from_slice(&payload[off..]);
        }
    }
    out
}

/// What one parsed frame boundary produces.
#[derive(Debug, PartialEq, Eq)]
pub enum Event {
    /// A completed data delivery for a stream (status 1 or 2). For datagram
    /// streams this is one whole reassembled packet, matching `fragPacket`.
    Data(u16, Vec<u8>),
    /// The peer sent status 3 for this stream (`didDisconnectWithStreamId:`).
    End(u16),
}

/// `parseMuxBuffer:` — the byte-at-a-time frame reader. State numbers match the
/// Objective-C `switch` cases so the two are easy to audit side by side.
pub struct Parser {
    state: u8,
    meta_len: u16,
    sid: u16,
    status: u8,
    option: u8,
    network: u8,
    addr_len: u16,
    chunk_len: u16,
    frag: Vec<u8>,
    has_frag: bool,
}

impl Parser {
    pub fn new() -> Parser {
        Parser {
            state: 0,
            meta_len: 0,
            sid: 0,
            status: 0,
            option: 0,
            network: NET_TCP,
            addr_len: 0,
            chunk_len: 0,
            frag: Vec::new(),
            has_frag: false,
        }
    }

    /// Feed bytes; returns the deliveries and stream-ends in arrival order.
    /// A protocol violation is the binary's `closeWithReason:` — reported once,
    /// fatally.
    pub fn feed(&mut self, buf: &[u8]) -> Result<Vec<Event>, String> {
        let mut events = Vec::new();
        let mut i = 0usize;
        while i < buf.len() {
            let b = buf[i];
            match self.state {
                0 => {
                    self.network = NET_TCP;
                    self.meta_len = (b as u16) << 8;
                    self.state = 1;
                }
                1 => {
                    self.meta_len |= b as u16;
                    self.state = 2;
                    if self.meta_len as usize >= META_MAX {
                        return Err(format!("invalid metalen => {}", self.meta_len));
                    }
                }
                2 => {
                    self.sid = (b as u16) << 8;
                    self.state = 3;
                }
                3 => {
                    self.sid |= b as u16;
                    self.state = 4;
                }
                4 => {
                    self.status = b;
                    self.state = 5;
                    // `(status - 5) & 0xFF > 0xFB` continues — i.e. only
                    // {1,2,3,4} are legal; the decompiler draws this backwards.
                    if !(1..=4).contains(&b) {
                        return Err(format!("unknown status => {b}"));
                    }
                }
                5 => {
                    self.option = b;
                    self.state = if self.meta_len <= 4 {
                        if self.option & 1 != 0 {
                            6
                        } else {
                            0
                        }
                    } else {
                        9
                    };
                    if self.status == STATUS_END {
                        events.push(Event::End(self.sid));
                    }
                }
                6 => {
                    self.chunk_len = (b as u16) << 8;
                    self.state = 7;
                }
                7 => {
                    self.chunk_len |= b as u16;
                    self.state = if self.chunk_len != 0 { 15 } else { 0 };
                }
                9 => {
                    if self.status == STATUS_NEW || b == 2 {
                        self.network = b;
                        self.state = 13;
                    } else {
                        self.chunk_len = (b as u16) << 8;
                        self.state = 7;
                    }
                }
                10 => match b {
                    1 => {
                        self.addr_len = 4;
                        self.state = 12;
                    }
                    2 => self.state = 11,
                    3 => {
                        self.addr_len = 16;
                        self.state = 12;
                    }
                    _ => return Err(format!("unknown network type => {b}")),
                },
                11 => {
                    self.addr_len = b as u16;
                    self.state = 12;
                }
                12 => {
                    let left = (buf.len() - i) as u16;
                    if left < self.addr_len {
                        self.addr_len -= left;
                        return Ok(events);
                    }
                    i += self.addr_len as usize;
                    self.addr_len = 0;
                    // The binary sets state 6 unconditionally — a meta-only
                    // New frame (option 0, which its own marshaller emits for
                    // the request write) would desync its reader. Deliberate
                    // superset: option 0 ends the frame here instead.
                    self.state = if self.option & 1 != 0 { 6 } else { 0 };
                    continue;
                }
                13 => self.state = 14,
                14 => self.state = 10,
                15 => {
                    let take = (buf.len() - i).min(self.chunk_len as usize);
                    if take > 0 && (self.status == STATUS_KEEP || self.status == STATUS_NEW) {
                        if self.network == NET_UDP {
                            // `fragPacket`: datagrams only surface once their
                            // chunk completes; partial pieces accumulate.
                            if take < self.chunk_len as usize || self.has_frag {
                                if !self.has_frag {
                                    self.frag.reserve(self.chunk_len as usize);
                                    self.has_frag = true;
                                }
                                self.frag.extend_from_slice(&buf[i..i + take]);
                                if take >= self.chunk_len as usize {
                                    events.push(Event::Data(
                                        self.sid,
                                        std::mem::take(&mut self.frag),
                                    ));
                                    self.has_frag = false;
                                }
                            } else {
                                events.push(Event::Data(self.sid, buf[i..i + take].to_vec()));
                            }
                        } else {
                            events.push(Event::Data(self.sid, buf[i..i + take].to_vec()));
                        }
                    }
                    i += take;
                    self.chunk_len -= take as u16;
                    if self.chunk_len == 0 {
                        self.state = 0;
                    }
                    continue;
                }
                _ => {}
            }
            i += 1;
        }
        Ok(events)
    }
}

/// The shared session: one `Stream` carrying every mux stream's frames.
///
/// `parseMuxBuffer:` runs on the session's serial read queue in the binary —
/// one reader feeds every stream's queue and the connections get callbacks.
/// Here that reader is a dedicated pump thread; a `Condvar` wakes blocking
/// readers and a per-stream loopback wake pipe gives `poll_socket` callers a
/// real descriptor, so one blocking read can never starve another stream the
/// way a shared read mutex would.
/// `-[DLWMuxSession window]` — 0xA00000 on iOS-on-Mac, 0x200000 on a
/// modern OS, 0x20000 on older ones; the Windows port takes the modern
/// value. Read flow control only: nothing goes on the wire for it.
const WINDOW: usize = 0x200000;

/// `-[DLWMuxSession maxReuseTimes]` — `xmmword_10055F460` low half; the
/// `isFull`/`shouldRemove` reuse cap is therefore inert but ported anyway.
const MAX_REUSE_TIMES: u64 = u64::MAX;

struct Core {
    state: Mutex<State>,
    /// Signalled on every delivery, stream end and session death.
    avail: Condvar,
    wr: Mutex<WriteCore>,
    next_sid: Mutex<u16>,
}

struct State {
    /// Byte streams' inbound data (network 1).
    queues: HashMap<u16, VecDeque<u8>>,
    /// Datagram streams' inbound packets (network 2) — the parser's
    /// `fragPacket` reassembly keeps each delivery a whole datagram.
    dqueues: HashMap<u16, VecDeque<Vec<u8>>>,
    /// Wake pipe write ends — one byte per delivery makes the stream's read
    /// end report readable to `poll`.
    wakes: HashMap<u16, UdpSocket>,
    /// Streams whose peer sent status 3 (`didDisconnectWithStreamId:`).
    ended: HashSet<u16>,
    /// Session-level EOF/error: every stream reports end from then on
    /// (`prepareDisconnect` / `muxSessionDidDisconnect`).
    dead: Option<String>,
    /// `markSessionIdle` — when the live-stream count dropped to zero.
    /// `None` while a stream is open or the session has just started.
    idle_since: Option<std::time::Instant>,
    /// `consumed` — bytes delivered into stream queues but not yet read
    /// by the app (`increaseConsumed:`/`ackWithConsumed:`).
    consumed: usize,
    /// `readsPaused` — the pump suspends the transport read while set.
    reads_paused: bool,
    /// `reuseTimes` — streams ever opened here; `isFull` compares it
    /// against `maxReuseTimes` (u64::MAX, so the cap never fires).
    reuse_times: u64,
}

struct WriteCore {
    io: Box<dyn Stream>,
    dead: bool,
}

/// One session = one transport connection. The pool/dedup lives in the
/// backend; this object only knows framing and routing.
pub struct MuxSession {
    core: Arc<Core>,
    /// `session.xudp` — negotiated once from `supportsXudp` (udp=3);
    /// `write_frame` ANDs it with the frame's datagram network.
    xudp: bool,
}

/// The session's reader thread: `parseMuxBuffer:` plus the dispatch of
/// `muxSession:didReadData:`/`didDisconnectWithStreamId:` to per-stream
/// queues. Runs until the transport ends or the parser rejects a frame.
fn pump(mut io: Box<dyn Stream>, core: Arc<Core>) {
    let mut parser = Parser::new();
    let mut tmp = [0u8; 16 * 1024];
    loop {
        // `readsPaused` — `setReadsPaused:` in the binary suspends the
        // socket's read source; here the pump parks instead of reading.
        {
            let mut st = core.state.lock().unwrap();
            while st.reads_paused && st.dead.is_none() {
                st = core.avail.wait(st).unwrap();
            }
            if st.dead.is_some() {
                return;
            }
        }
        let res = io.read(&mut tmp);
        let mut st = core.state.lock().unwrap();
        match res {
            Ok(0) => st.dead = Some("mux session EOF".into()),
            Ok(n) => match parser.feed(&tmp[..n]) {
                Ok(events) => {
                    for ev in events {
                        route(&mut st, ev);
                    }
                }
                Err(reason) => st.dead = Some(reason),
            },
            Err(e) if e.kind() == io::ErrorKind::Interrupted => {
                drop(st);
                continue;
            }
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                // A non-blocking transport (kcp's UDP socket) surfaces
                // WouldBlock where a blocking socket would wait — the
                // binary's read source just doesn't fire then. Park on
                // the descriptor; the bound lets a write-side kill
                // (`prepareDisconnect`) unwind the pump.
                drop(st);
                if let Some(sock) = io.poll_socket() {
                    let mut fds = [crate::poller::PollFd::new(sock, crate::poller::POLLIN)];
                    let _ = crate::poller::poll(&mut fds, 5000);
                } else {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                continue;
            }
            Err(e) => st.dead = Some(e.to_string()),
        }
        let done = st.dead.is_some();
        // Wake every waiter, not just the streams that got data: a session
        // death or a sibling's frame can change any stream's read answer.
        core.avail.notify_all();
        drop(st);
        if done {
            return;
        }
    }
}

/// `didReadData:`/`didDisconnectWithStreamId:` — deliver to the stream's
/// queue and poke its wake pipe so pollers see it.
fn route(st: &mut State, ev: Event) {
    match ev {
        Event::Data(sid, data) => {
            let n = data.len();
            let delivered = if let Some(q) = st.dqueues.get_mut(&sid) {
                q.push_back(data);
                true
            } else if let Some(q) = st.queues.get_mut(&sid) {
                q.extend(data);
                true
            } else {
                false
            };
            if delivered {
                // `increaseConsumed:` — the manager only counts a delivery
                // that actually reached a connection's queue.
                st.consumed += n;
                if !st.reads_paused && st.consumed > WINDOW {
                    st.reads_paused = true;
                }
                if let Some(w) = st.wakes.get(&sid) {
                    let _ = w.send(&[0]);
                }
            }
        }
        Event::End(sid) => {
            if st.queues.contains_key(&sid) || st.dqueues.contains_key(&sid) {
                st.ended.insert(sid);
                if let Some(w) = st.wakes.get(&sid) {
                    let _ = w.send(&[0]);
                }
            }
        }
    }
}

/// `ackWithConsumed:` — the app drained `n` queued bytes; once the backlog
/// falls below a quarter window (`window > 4 * consumed`) reads resume.
fn ack_consumed(st: &mut State, n: usize) {
    st.consumed = st.consumed.saturating_sub(n);
    if st.reads_paused && WINDOW > 4 * st.consumed {
        st.reads_paused = false;
    }
}

/// A loopback UDP socketpair — the portable wake pipe: the write end gets
/// one byte per delivery, the read end is the `poll`able descriptor a
/// `poll_pipe` relay watches.
pub(crate) fn wake_pair() -> io::Result<(UdpSocket, UdpSocket)> {
    let rd = UdpSocket::bind("127.0.0.1:0")?;
    let wr = UdpSocket::bind("127.0.0.1:0")?;
    rd.connect(wr.local_addr()?)?;
    wr.connect(rd.local_addr()?)?;
    rd.set_nonblocking(true)?;
    wr.set_nonblocking(true)?;
    Ok((rd, wr))
}

impl MuxSession {
    /// `io` is the VMess session transport (cmd-3 head already written). It is
    /// `dup`ed so the pump thread and the writers own independent halves.
    pub fn new(io: Box<dyn Stream>, xudp: bool) -> io::Result<Arc<MuxSession>> {
        let rd_io = io.dup()?;
        let sess = Arc::new(MuxSession {
            xudp,
            core: Arc::new(Core {
                state: Mutex::new(State {
                    queues: HashMap::new(),
                    dqueues: HashMap::new(),
                    wakes: HashMap::new(),
                    ended: HashSet::new(),
                    dead: None,
                    // `idleSince` stays 0 until the first
                    // `removeStreamId:` empties the session —
                    // `shouldCleanupAfterIdleTimeout:` requires it > 0,
                    // so a never-used session is never idle-eligible.
                    idle_since: None,
                    consumed: 0,
                    reads_paused: false,
                    reuse_times: 0,
                }),
                avail: Condvar::new(),
                wr: Mutex::new(WriteCore { io, dead: false }),
                next_sid: Mutex::new(1),
            }),
        });
        let pump_core = sess.core.clone();
        std::thread::Builder::new()
            .name("mux-cool-pump".into())
            .spawn(move || pump(rd_io, pump_core))?;
        Ok(sess)
    }

    /// Whether the session can still take a stream — the group's `shouldRemove`
    /// check reduced to "the transport has not failed".
    pub fn usable(&self) -> bool {
        let st = self.core.state.lock().unwrap();
        let wr = self.core.wr.lock().unwrap();
        st.dead.is_none() && !wr.dead
    }

    /// Allocate a stream id — `DLWMuxManager nextStreamId` per session,
    /// skipping ids that are still live.
    fn alloc_sid(&self) -> u16 {
        let mut n = self.core.next_sid.lock().unwrap();
        let st = self.core.state.lock().unwrap();
        loop {
            let sid = *n;
            *n = n.wrapping_add(1);
            if sid == 0 {
                continue;
            }
            if st.queues.contains_key(&sid) || st.dqueues.contains_key(&sid) {
                continue;
            }
            return sid;
        }
    }

    /// Open a mux stream. `meta` is `[port:2BE][atype:1][addr]` — the payload
    /// prefix `marshal` lifts into the New frame; `datagram` picks network 2
    /// and per-packet delivery.
    ///
    /// The member backend's `backendWriteRequest` emits the address head as
    /// the connection's write #0, so the New frame goes out here — meta-only
    /// (option 0) — and application writes are Keep frames from the start.
    pub fn open(self: &Arc<Self>, meta: Vec<u8>, datagram: bool) -> io::Result<MuxStream> {
        let sid = self.alloc_sid();
        let (wake_rd, wake_wr) = wake_pair()?;
        let network = if datagram { NET_UDP } else { NET_TCP };
        {
            let mut st = self.core.state.lock().unwrap();
            if datagram {
                st.dqueues.insert(sid, VecDeque::new());
            } else {
                st.queues.insert(sid, VecDeque::new());
            }
            st.wakes.insert(sid, wake_wr);
            st.idle_since = None; // `markSessionActive`
            st.reuse_times = st.reuse_times.saturating_add(1); // `addStream:`
        }
        if let Err(e) = self.write_frame(sid, STATUS_NEW, network, &meta) {
            let mut st = self.core.state.lock().unwrap();
            st.queues.remove(&sid);
            st.dqueues.remove(&sid);
            st.wakes.remove(&sid);
            return Err(e);
        }
        Ok(MuxStream {
            shared: Arc::new(StreamShared {
                sess: self.clone(),
                sid,
                datagram,
                ended: AtomicBool::new(false),
                nb: AtomicBool::new(false),
            }),
            wake_rd,
        })
    }

    /// `writeData:withTimeout:streamId:` — marshal then push through the
    /// transport's write half.
    fn write_frame(&self, sid: u16, status: u8, network: u8, payload: &[u8]) -> io::Result<()> {
        // `loopback` stays false: it marks the backend-less/websocket
        // generic sessions, which this module does not serve. `xudp` is
        // the session's negotiated flag ANDed with the datagram network
        // (`session.xudp && isDatagram` in `sub_1001414B8`).
        let frame = marshal(
            sid,
            status,
            network,
            payload,
            self.xudp && network == NET_UDP,
            false,
        );
        let mut wr = self.core.wr.lock().unwrap();
        if wr.dead {
            return Err(broken("mux session closed"));
        }
        match wr.io.write_all(&frame).and_then(|_| wr.io.flush()) {
            Ok(()) => Ok(()),
            Err(e) => {
                wr.dead = true;
                // A failed transport write kills the session read side too
                // (`prepareDisconnect`) — including a pump parked by
                // `readsPaused`, which otherwise waits forever.
                let mut st = self.core.state.lock().unwrap();
                st.dead = Some(e.to_string());
                self.core.avail.notify_all();
                Err(e)
            }
        }
    }

    /// `muxSession:didDisconnectWithStreamId:` — drop the stream's state so
    /// its id can be reused once it cycles round.
    fn end_stream(&self, sid: u16) {
        let mut st = self.core.state.lock().unwrap();
        st.queues.remove(&sid);
        st.dqueues.remove(&sid);
        st.wakes.remove(&sid);
        st.ended.insert(sid);
        // `removeStreamId:` — an emptied session marks itself idle, resumes
        // the group's idle timer, and force-clears `readsPaused` (the
        // binary clears the flag on empty even if `consumed` is nonzero).
        if st.queues.is_empty() && st.dqueues.is_empty() {
            st.idle_since = Some(std::time::Instant::now());
            st.reads_paused = false;
            self.core.avail.notify_all();
        }
    }

    /// `-[DLWMuxSession total]` — live streams on the session.
    pub fn stream_count(&self) -> usize {
        let st = self.core.state.lock().unwrap();
        st.queues.len() + st.dqueues.len()
    }

    /// `-[DLWMuxSession isFull]` — `reuseTimes > maxReuseTimes || total > 7`;
    /// the reuse half never fires (`u64::MAX`) but is checked anyway.
    pub fn is_full(&self) -> bool {
        let st = self.core.state.lock().unwrap();
        st.reuse_times > MAX_REUSE_TIMES || st.queues.len() + st.dqueues.len() > 7
    }

    /// `shouldCleanupAfterIdleTimeout:` — the session has carried no stream
    /// for `timeout` seconds. The group's `minIdleSession` (=1) floor is the
    /// pool's business, not the session's.
    pub fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        let st = self.core.state.lock().unwrap();
        match st.idle_since {
            Some(t) => st.queues.is_empty() && st.dqueues.is_empty() && t.elapsed() >= timeout,
            None => false,
        }
    }
}

struct StreamShared {
    sess: Arc<MuxSession>,
    sid: u16,
    datagram: bool,
    /// Local close: the End frame went out; further writes fail.
    ended: AtomicBool,
    /// `set_nonblocking` — reads report `WouldBlock` instead of waiting.
    nb: AtomicBool,
}

impl Drop for StreamShared {
    fn drop(&mut self) {
        if !self.ended.swap(true, Ordering::SeqCst) {
            let network = if self.datagram { NET_UDP } else { NET_TCP };
            let _ = self.sess.write_frame(self.sid, STATUS_END, network, &[]);
        }
        self.sess.end_stream(self.sid);
    }
}

/// A `Stream` over one mux stream id — `DLWMuxSocket`'s contract.
pub struct MuxStream {
    shared: Arc<StreamShared>,
    /// Wake pipe read end — what `poll_socket` hands a relay.
    wake_rd: UdpSocket,
}

impl MuxStream {
    /// Empty the wake pipe — called whenever the stream's queue ran dry, so
    /// the descriptor only reads readable while data is actually pending.
    fn drain_wake(&self) {
        let mut sink = [0u8; 512];
        while self.wake_rd.recv(&mut sink).is_ok() {}
    }
}

impl Read for MuxStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let sh = &self.shared;
        let mut st = sh.sess.core.state.lock().unwrap();
        loop {
            if sh.datagram {
                // One read = one datagram, truncated to the caller's buffer —
                // the same granularity `fragPacket` hands the delegate.
                if let Some(q) = st.dqueues.get_mut(&sh.sid) {
                    if let Some(d) = q.pop_front() {
                        let n = d.len().min(buf.len());
                        buf[..n].copy_from_slice(&d[..n]);
                        if q.is_empty() {
                            self.drain_wake();
                        }
                        ack_consumed(&mut st, d.len());
                        sh.sess.core.avail.notify_all();
                        return Ok(n);
                    }
                }
            } else if let Some(q) = st.queues.get_mut(&sh.sid) {
                let n = q.len().min(buf.len());
                for (i, b) in q.drain(..n).enumerate() {
                    buf[i] = b;
                }
                if n > 0 {
                    if q.is_empty() {
                        self.drain_wake();
                    }
                    ack_consumed(&mut st, n);
                    sh.sess.core.avail.notify_all();
                    return Ok(n);
                }
            }
            if st.ended.contains(&sh.sid) {
                self.drain_wake();
                return Ok(0);
            }
            if let Some(reason) = &st.dead {
                let reason = reason.clone();
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if sh.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            // `dispatchSource`-style wait: sleep until the pump delivers,
            // ends the stream, or kills the session.
            st = sh.sess.core.avail.wait(st).unwrap();
        }
    }
}

impl Write for MuxStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let sh = &self.shared;
        if sh.ended.load(Ordering::SeqCst) {
            return Err(broken("mux stream ended"));
        }
        let network = if sh.datagram { NET_UDP } else { NET_TCP };
        // `writePayload:...number:` — number 0 was the New frame `open` sent;
        // every write here is a Keep frame, including an empty one (marshal
        // emits a bare `[00 04][sid][02][00]` for it, as does the binary).
        sh.sess.write_frame(sh.sid, STATUS_KEEP, network, buf)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

impl Stream for MuxStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(MuxStream {
            shared: self.shared.clone(),
            wake_rd: self.wake_rd.try_clone()?,
        }))
    }

    /// `closeStreamWithId:` — emit the End frame once; reads keep working so
    /// in-flight data still arrives (the binary's half-close).
    fn shutdown_write(&self) -> io::Result<()> {
        let sh = &self.shared;
        if !sh.ended.swap(true, Ordering::SeqCst) {
            let network = if sh.datagram { NET_UDP } else { NET_TCP };
            sh.sess.write_frame(sh.sid, STATUS_END, network, &[])?;
        }
        Ok(())
    }

    /// Nonblocking lives on the stream, not the transport — the pump thread
    /// owns the session's read half and stays blocking.
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.shared.nb.store(on, Ordering::SeqCst);
        Ok(())
    }

    /// Locks make each direction independently safe; the pump thread is the
    /// only reader of the transport itself.
    fn shareable_across_threads(&self) -> bool {
        true
    }

    /// The wake pipe's read end — readable exactly while deliveries are
    /// pending for this stream.
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
    }
}

/// `Datagrams` over a network-2 mux stream — `DLWMuxSocket`'s UDP shape.
/// Each `send` is one Keep/New frame; each `recv` pops one reassembled
/// packet off the stream's datagram queue.
pub struct MuxDatagrams {
    stream: MuxStream,
}

impl MuxDatagrams {
    pub fn new(stream: MuxStream) -> io::Result<MuxDatagrams> {
        stream.set_nonblocking(true)?;
        Ok(MuxDatagrams { stream })
    }
}

impl crate::backend::Datagrams for MuxDatagrams {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        self.stream.write_all(data)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.stream.read(buf)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.stream.poll_socket()
    }
}

fn broken(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, msg.to_string())
}

#[cfg(test)]
mod tests {
    use super::*;

    /// `marshal` of a New frame with a domain meta and a small payload.
    #[test]
    fn new_frame_layout() {
        // meta: port 443 be16, atype 2, len 11, "example.com"
        let mut payload = vec![0x01, 0xbb, 0x02, 0x0b];
        payload.extend_from_slice(b"example.com");
        let meta_len = payload.len();
        payload.extend_from_slice(b"GET /");
        let f = marshal(0x0102, STATUS_NEW, NET_TCP, &payload, false, false);
        // metaLen = 4 (header) + 1 (network) + meta_len
        let ml = u16::from_be_bytes([f[0], f[1]]) as usize;
        assert_eq!(ml, 4 + 1 + meta_len);
        assert_eq!(&f[2..4], &[0x01, 0x02]);
        assert_eq!(f[4], STATUS_NEW);
        assert_eq!(f[5], 1); // data follows
        assert_eq!(f[6], NET_TCP);
        assert_eq!(&f[7..7 + meta_len], &payload[..meta_len]);
        let dlen = u16::from_be_bytes([f[7 + meta_len], f[8 + meta_len]]) as usize;
        assert_eq!(dlen, 5);
        assert_eq!(&f[9 + meta_len..], b"GET /");
    }

    /// `xudp` New frame: LABEL_13's session-id pair sits between the
    /// metadata section and the data chunks, big-endian twice.
    #[test]
    fn xudp_new_frame_carries_the_sid_pair() {
        let payload = vec![0, 80, 1, 1, 2, 3, 4];
        let f = marshal(0x0102, STATUS_NEW, NET_UDP, &payload, true, false);
        // meta = network(1) + dest(7) + sid pair(8)
        assert_eq!(u16::from_be_bytes([f[0], f[1]]), 4 + 1 + 7 + 8);
        assert_eq!(f[6], NET_UDP);
        assert_eq!(&f[14..22], &[0, 0, 1, 2, 0, 0, 1, 2]);
        // Keep frames get the pair too when the flag is up (LABEL_13 is
        // reachable for every status).
        let k = marshal(0x0102, STATUS_KEEP, NET_UDP, b"ab", true, false);
        assert_eq!(u16::from_be_bytes([k[0], k[1]]), 4 + 8);
        assert_eq!(&k[6..14], &[0, 0, 1, 2, 0, 0, 1, 2]);
    }

    /// A New frame carrying only metadata (no data bytes) keeps option 0.
    #[test]
    fn new_frame_meta_only() {
        let payload = vec![0, 80, 1, 1, 2, 3, 4]; // port 80, ipv4 1.2.3.4
        let f = marshal(9, STATUS_NEW, NET_TCP, &payload, false, false);
        assert_eq!(u16::from_be_bytes([f[0], f[1]]), 4 + 1 + 7);
        assert_eq!(f[5], 0);
        assert_eq!(f.len(), 6 + 1 + 7);
    }

    /// The loopback New frame substitutes the endpoint metadata with the
    /// binary's self-connect marker — `v18[0] = 0x7F010000` and
    /// `*(dword*)(v18+3) = 0x0100007F` overlapping at byte 3, little-endian:
    /// port 0, atype IPv4, `127.0.0.1`.
    #[test]
    fn new_frame_loopback_addr_marker() {
        let f = marshal(9, STATUS_NEW, NET_TCP, b"", false, true);
        assert_eq!(&f[..], &[0, 12, 0, 9, 1, 0, 1, 0, 0, 1, 0x7F, 0, 0, 1][..]);
    }

    /// Keep and End frames: `metaLen = 4`, option reflects data presence.
    #[test]
    fn keep_and_end_frames() {
        let k = marshal(7, STATUS_KEEP, NET_TCP, b"abc", false, false);
        assert_eq!(&k[..6], &[0, 4, 0, 7, 2, 1]);
        assert_eq!(&k[6..], &[0, 3, b'a', b'b', b'c']);
        let e = marshal(7, STATUS_END, NET_TCP, &[], false, false);
        assert_eq!(&e, &[0, 4, 0, 7, 3, 0]);
    }

    /// >0x2000 payload: continuation segments re-emit a `metaLen=4` header —
    /// the `v12 = 1024` host-order `00 04` on the wire.
    #[test]
    fn continuation_segments() {
        let data = vec![0xAAu8; CHUNK + 10];
        let f = marshal(3, STATUS_KEEP, NET_TCP, &data, false, false);
        // seg 0: [00 04][sid][2][1][2000][data]
        assert_eq!(&f[..8], &[0, 4, 0, 3, 2, 1, 0x20, 0x00]);
        // seg 1 at 8+0x2000: [00 04][sid][2][1][000a][data]
        let at = 8 + CHUNK;
        assert_eq!(&f[at..at + 8], &[0, 4, 0, 3, 2, 1, 0x00, 0x0A]);
        assert_eq!(f.len(), at + 8 + 10);
    }

    /// The parser round-trips marshal output — New+Keep+End on one stream.
    #[test]
    fn parser_round_trip() {
        let mut p = Parser::new();
        let mut payload = vec![0, 80, 1, 127, 0, 0, 1];
        payload.extend_from_slice(b"hi");
        let mut wire = marshal(4, STATUS_NEW, NET_TCP, &payload, false, false);
        wire.extend_from_slice(&marshal(4, STATUS_KEEP, NET_TCP, b"yo", false, false));
        wire.extend_from_slice(&marshal(4, STATUS_END, NET_TCP, &[], false, false));
        let ev = p.feed(&wire).unwrap();
        assert_eq!(
            ev,
            vec![
                Event::Data(4, b"hi".to_vec()),
                Event::Data(4, b"yo".to_vec()),
                Event::End(4),
            ]
        );
    }

    /// Byte-at-a-time feeding, matching `parseMuxBuffer:`'s contract.
    #[test]
    fn parser_byte_at_a_time() {
        let mut p = Parser::new();
        let mut payload = vec![0, 80, 1, 127, 0, 0, 1];
        payload.extend_from_slice(b"xyz");
        let wire = marshal(4, STATUS_NEW, NET_TCP, &payload, false, false);
        let mut got = Vec::new();
        for b in &wire {
            for ev in p.feed(&[*b]).unwrap() {
                if let Event::Data(_, d) = ev {
                    got.extend(d);
                }
            }
        }
        assert_eq!(got, b"xyz");
    }

    /// metaLen >= 0x201 and a status outside {1..4} are session-fatal.
    #[test]
    fn parser_rejects_bad_frames() {
        let mut p = Parser::new();
        assert!(p.feed(&[0x20, 0x01]).is_err()); // metaLen 0x2001 → invalid
        let mut p = Parser::new();
        assert!(p.feed(&[0, 4, 0, 1, 5, 0]).is_err()); // status 5 → unknown
        let mut p = Parser::new();
        assert!(p.feed(&[0, 4, 0, 1, 0, 0]).is_err()); // status 0 → unknown
    }

    /// Datagram frames reassemble a packet split across chunk deliveries.
    #[test]
    fn parser_udp_fragment() {
        let mut p = Parser::new();
        // New frame, network 2, meta plus one byte of data so the chunk
        // trailer exists the way `marshal` always emits it for real writes.
        let mut payload = vec![0, 53, 2, 4, b'd', b'n', b's', b'x'];
        payload.push(b'.');
        let new = marshal(8, STATUS_NEW, NET_UDP, &payload, false, false);
        assert_eq!(p.feed(&new).unwrap(), vec![Event::Data(8, b".".to_vec())]);
        // A datagram Keep's meta carries the source: `[2][port][atype][addr]`
        // — state 9's `byte == 2` branch re-arms network=2 for the frame.
        let mut keep = vec![0, 0, 0, 8, STATUS_KEEP, 1, 2, 0, 53, 1, 8, 8, 8, 8];
        let ml = (keep.len() - 2) as u16;
        keep[0..2].copy_from_slice(&ml.to_be_bytes());
        keep.extend_from_slice(&(9u16.to_be_bytes()));
        keep.extend_from_slice(b"payload!!");
        // split the keep frame mid-chunk
        let (a, b) = keep.split_at(keep.len() - 4);
        assert!(p.feed(a).unwrap().is_empty());
        let ev = p.feed(b).unwrap();
        assert_eq!(ev, vec![Event::Data(8, b"payload!!".to_vec())]);
    }

    /// A two-stream session over a loopback socket: outbound bytes carry the
    /// binary's wire shape and inbound frames route to the right stream.
    #[test]
    fn session_routes_streams() {
        use std::net::{TcpListener, TcpStream};
        use std::thread;

        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let srv = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut wire = Vec::new();
            let mut b = [0u8; 4096];
            // meta-only New ×2 (14 B each) then Keep "aa"/"bb" (10 B each)
            while wire.len() < 48 {
                let n = s.read(&mut b).unwrap();
                if n == 0 {
                    break;
                }
                wire.extend_from_slice(&b[..n]);
            }
            // server answers: Keep(sid1 "z") then End(sid1)
            let mut reply = marshal(1, STATUS_KEEP, NET_TCP, b"z", false, false);
            reply.extend_from_slice(&marshal(1, STATUS_END, NET_TCP, &[], false, false));
            s.write_all(&reply).unwrap();
            wire
        });
        let io = TcpStream::connect(addr).unwrap();
        io.set_nonblocking(false).unwrap();
        let sess = MuxSession::new(Box::new(crate::io_util::TcpStreamBox::new(io)), false).unwrap();
        let mut s1 = sess.open(vec![0, 80, 1, 10, 0, 0, 1], false).unwrap();
        let mut s2 = sess.open(vec![1, 187, 1, 10, 0, 0, 2], false).unwrap();
        s1.write_all(b"aa").unwrap();
        s2.write_all(b"bb").unwrap();
        let mut b = [0u8; 4];
        assert_eq!(s1.read(&mut b).unwrap(), 1);
        assert_eq!(b[0], b'z');
        assert_eq!(s1.read(&mut b).unwrap(), 0); // End → EOF
        let wire = srv.join().unwrap();
        // `open` emits the meta-only New (the member backend's write #0);
        // the payloads ride as Keep frames — `number==0 → New, else Keep`.
        let exp1 = marshal(
            1,
            STATUS_NEW,
            NET_TCP,
            &[0, 80, 1, 10, 0, 0, 1],
            false,
            false,
        );
        let exp2 = marshal(
            2,
            STATUS_NEW,
            NET_TCP,
            &[1, 187, 1, 10, 0, 0, 2],
            false,
            false,
        );
        let exp3 = marshal(1, STATUS_KEEP, NET_TCP, b"aa", false, false);
        let exp4 = marshal(2, STATUS_KEEP, NET_TCP, b"bb", false, false);
        let exp: Vec<u8> = [exp1, exp2, exp3, exp4].concat();
        assert_eq!(wire, exp);
    }

    /// A meta-only New frame parses to frame-end without a chunk trailer —
    /// the deliberate superset of the binary's state-12 behaviour.
    #[test]
    fn parser_meta_only_new() {
        let mut p = Parser::new();
        let wire = marshal(
            4,
            STATUS_NEW,
            NET_TCP,
            &[0, 80, 1, 10, 0, 0, 1],
            false,
            false,
        );
        assert!(p.feed(&wire).unwrap().is_empty());
        // The parser must be back at state 0 for the next frame.
        let keep = marshal(4, STATUS_KEEP, NET_TCP, b"ok", false, false);
        assert_eq!(p.feed(&keep).unwrap(), vec![Event::Data(4, b"ok".to_vec())]);
    }

    /// `isFull` fires past 8 live streams and the session reports idle once
    /// the last stream is dropped (`removeStreamId:` → `markSessionIdle`).
    #[test]
    fn session_fullness_and_idle() {
        use std::net::{TcpListener, TcpStream};
        use std::thread;
        use std::time::Duration;

        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 4096];
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)));
            while s.read(&mut b).map(|n| n > 0).unwrap_or(false) {}
        });
        let io = TcpStream::connect(addr).unwrap();
        let sess = MuxSession::new(Box::new(crate::io_util::TcpStreamBox::new(io)), false).unwrap();
        assert!(!sess.is_full());
        // `idleSince = 0` at init — a fresh session is never idle-eligible
        // (`shouldCleanupAfterIdleTimeout:` requires `idleSince > 0`).
        assert!(!sess.idle_expired(Duration::ZERO));
        let mut streams = Vec::new();
        for _ in 0..7 {
            streams.push(sess.open(vec![0, 80, 1, 10, 0, 0, 1], false).unwrap());
        }
        assert_eq!(sess.stream_count(), 7);
        assert!(!sess.is_full()); // `total > 7` — 7 live is not yet full
        assert!(!sess.idle_expired(Duration::ZERO));
        streams.push(sess.open(vec![0, 80, 1, 10, 0, 0, 1], false).unwrap());
        assert!(sess.is_full()); // the 8th stream tips `total > 7`
        drop(streams);
        assert_eq!(sess.stream_count(), 0);
        assert!(sess.idle_expired(Duration::ZERO));
    }

    /// `increaseConsumed:`/`ackWithConsumed:` — deliveries count against
    /// `window` until the app drains below a quarter of it.
    #[test]
    fn flow_control_pause_resume() {
        let mut st = State {
            queues: HashMap::from([(1u16, VecDeque::new())]),
            dqueues: HashMap::new(),
            wakes: HashMap::new(),
            ended: HashSet::new(),
            dead: None,
            idle_since: None,
            consumed: 0,
            reads_paused: false,
            reuse_times: 0,
        };
        route(&mut st, Event::Data(1, vec![0xAA; WINDOW]));
        assert_eq!(st.consumed, WINDOW);
        assert!(!st.reads_paused); // over the window, not at it
        route(&mut st, Event::Data(1, vec![0xAA]));
        assert!(st.reads_paused); // consumed = WINDOW + 1 → suspend
                                  // Drain to exactly a quarter window — `window > 4*consumed` is
                                  // strict, so the pause still holds.
        ack_consumed(&mut st, WINDOW / 4 * 3 + 1);
        assert_eq!(st.consumed, WINDOW / 4);
        assert!(st.reads_paused);
        ack_consumed(&mut st, 1);
        assert!(!st.reads_paused); // one byte under a quarter → resume
                                   // `removeStreamId:` on an emptied session force-clears the flag.
        st.reads_paused = true;
        st.consumed = WINDOW + 100;
        let sess = MuxSession {
            xudp: false,
            core: Arc::new(Core {
                state: Mutex::new(st),
                avail: Condvar::new(),
                wr: Mutex::new(WriteCore {
                    io: Box::new(Sink),
                    dead: false,
                }),
                next_sid: Mutex::new(1),
            }),
        };
        sess.end_stream(1);
        let st = sess.core.state.lock().unwrap();
        assert!(!st.reads_paused);
        assert!(st.idle_since.is_some());
    }

    /// Discards writes, EOFs reads — enough `Stream` for `Core` plumbing.
    struct Sink;

    impl Read for Sink {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Ok(0)
        }
    }
    impl Write for Sink {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            Ok(b.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Stream for Sink {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Sink))
        }
    }
}
