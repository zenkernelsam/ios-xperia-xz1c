//! `DLWHTTP2Session` — the multiplexed HTTP/2 session `supportsHTTP2`
//! servers get: one TCP/TLS connection running a client h2 engine where each
//! member connection (`addStream:`) is one stream. Members speak their own
//! protocol as DATA payload — for VMess/VLESS `obfs=h2|grpc` the full
//! per-conn head and body ride the stream (`backendConnectWithHost` clears
//! flags 0x400/0x1000 so the session supplies the transport only), which
//! makes this module framing and flow control, nothing else.
//!
//! Wire contract recovered from the binary:
//!
//!   - `muxSessionDidHandshake`: client preface + SETTINGS
//!     [ENABLE_PUSH=0, MAX_CONCURRENT_STREAMS=0x7fffffff,
//!      INITIAL_WINDOW_SIZE=0x400000, MAX_FRAME_SIZE=0xffffff], a
//!     connection WINDOW_UPDATE of 0x400000, then a 30s ping timer.
//!   - `submitRequestHeadersWithStreamId:` fires on a member's first write
//!     (`writePayload:` number==0 for a non-HTTP2 backend): `PUT` for h2,
//!     `POST` + gRPC headers for grpc, `:scheme https`, `:authority`/`:path`
//!     per `DLWServer HTTP2Authority`/`HTTP2Path`, `accept-encoding:
//!     identity`, the browser user-agent, then `obfsParams.headers`.
//!   - `submitPayload:withStreamId:`: raw DATA for h2; for grpc each DATA
//!     carries `00 || BE32(1+varint+len) || 0A || varint(len) || payload`
//!     (`sub_1000FDDB4` + `sub_1001BAB70`); with padding on, the stream's
//!     first eight writes are `[len:2BE][padlen:1][payload][rand]`.
//!   - Inbound: `parsePadding:`/`parseGrpc:` incremental deparse, `:status`
//!     must be 200 (`sub_1000FE9A4`), END_STREAM/RST →
//!     `didDisconnectWithStreamId:`, transport failure →
//!     `muxSessionDidDisconnect:`.
//!   - `isFull` = `reuseTimes > maxReuseTimes` (`arc4random_uniform(16)+16`)
//!     or more than 7 active streams.

use crate::backend::{obfs, Server};
use crate::h2::{self, hpack};
use crate::io_util::{Stream, TcpStreamBox};
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::net::{TcpStream, UdpSocket};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex, OnceLock, Weak};
use std::time::{Duration, Instant};

/// `+[NSURLSession browserUserAgent]` — the same Safari string the HTTP2
/// backend caches into `user-agent`.
const USER_AGENT: &str = "Mozilla/5.0 (iPhone; CPU iPhone OS 18_7_0 like Mac OS X) \
     AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.7 Mobile/15E148 Safari/604.1";

/// `nghttp2_submit_settings` iv in `muxSessionDidHandshake`.
const OUR_SETTINGS: [(u32, u32); 4] = [
    (2, 0),           // ENABLE_PUSH = 0
    (3, 0x7fff_ffff), // MAX_CONCURRENT_STREAMS
    (4, 0x40_0000),   // INITIAL_WINDOW_SIZE = 4 MiB
    (5, 0xff_ffff),   // MAX_FRAME_SIZE
];
/// `nghttp2_submit_window_update(session, 0, 0, 0x400000)` after SETTINGS.
const CONN_WINDOW_BUMP: u32 = 0x40_0000;
/// `startPingTimer` — `repeatInterval:` 30s.
const PING_EVERY: Duration = Duration::from_secs(30);

/// DLWMuxSession's modern-iOS delivery window (0x1000bb694). This is
/// application backlog, separate from the HTTP/2 connection/stream windows.
/// The legacy branch uses128KiB and iOS-on-Mac uses10MiB; Windows uses2MiB.
const MUX_READ_WINDOW: usize = 0x20_0000;

// Windows admission policy, not constants recovered from PacketTunnel.
// Charges survive framing and carrier acceptance until flush completes.
const MEMBER_SEND_LIMIT: usize = 256 * 1024;
const SESSION_SEND_LIMIT: usize = 2 * 1024 * 1024;
const SEND_CHUNK: usize = 32 * 1024;
const SEND_ITEM_OVERHEAD: usize = 128;
const WIRE_SEND_LIMIT: usize = 256 * 1024;

#[derive(Default)]
struct ReadBudget {
    consumed: usize,
    paused: bool,
}

impl ReadBudget {
    /// increaseConsumed:0x1000bbda4 pauses strictly above the window.
    fn receive(&mut self, bytes: usize) {
        self.consumed = self.consumed.saturating_add(bytes);
        if self.consumed > MUX_READ_WINDOW {
            self.paused = true;
        }
    }

    /// ackWithConsumed:0x1000bbe90 clamps at zero and resumes strictly
    /// below one quarter. Return true when the socket driver needs a wake.
    fn ack(&mut self, bytes: usize) -> bool {
        self.consumed = self.consumed.saturating_sub(bytes);
        if self.paused && self.consumed < MUX_READ_WINDOW / 4 {
            self.paused = false;
            true
        } else {
            false
        }
    }
}
/// `initWithDelegate:` — `maxReuseTimes = arc4random_uniform(16) + 16`.
fn max_reuse_times() -> u64 {
    16 + (getrandom::u32().unwrap_or(0) % 16) as u64
}
/// Padding wraps a stream's first eight writes, then turns off
/// (`submitPayload:`'s per-stream count gate).
const PAD_WRITES: u32 = 8;

/// `-[DLWHTTPSession grpc]` — `obfs=grpc` or plugin `mode=grpc`.
fn is_grpc(srv: &Server) -> bool {
    srv.obfs == "grpc" || srv.plugin_param_get("mode").as_deref() == Some("grpc")
}

/// `-[DLWServer HTTP2Authority]` — plugin host first; then `obfsHost` from
/// the obfs-param dict (`www.example.com` fallback only on `h2`), the
/// random-host pick for anything else; `peer`, then `host` when still empty.
fn authority(srv: &Server) -> String {
    let mut out = String::new();
    if srv.supports_plugin() {
        if let Some(h) = srv.plugin_param_get("host") {
            out = h;
        }
    }
    if out.is_empty() {
        // `-[DLWServer obfsHost]` — the parseDictionary-resolved host
        // (dict `Host` promotion, legacy flat keys, sanitize, bare string).
        let obfs_host = srv.obfs_host();
        out = match srv.obfs.as_str() {
            "h2" => {
                if obfs_host.is_empty() {
                    "www.example.com".to_string()
                } else {
                    obfs_host
                }
            }
            "grpc" => obfs_host,
            _ => obfs::random_host(srv),
        };
    }
    if out.is_empty() {
        out = srv.peer.clone();
    }
    if out.is_empty() {
        out = srv.host.clone();
    }
    out
}

/// `-[DLWServer HTTP2Path]` — plugin `mode=grpc` and non-plugin `obfs=grpc`
/// both take the service-name shape (`/{name}/Tun`, empty/`/` → `//Tun`);
/// plugin reads `pluginParam["serviceName"]`, non-plugin reuses `path`.
/// A name already starting `/` is a literal path: a `|tail` in its last
/// segment is cut and the rest is `escapedURLPath`-encoded. Other modes
/// (plugin `path`, server `path`) return the raw string verbatim — the
/// binary's `LABEL_10` arm retains `path` unchanged; only empty → `/`.
fn request_path(srv: &Server) -> String {
    if srv.supports_plugin() {
        // Plugin arm: `mode=grpc` takes `serviceName` through the
        // service-path grammar; every other mode (or none) reads
        // `pluginParam["path"]` raw, empty → `/`.
        if srv.plugin_param_get("mode").as_deref() == Some("grpc") {
            let name = srv.plugin_param_get("serviceName").unwrap_or_default();
            return service_path(&name);
        }
        let raw = srv.plugin_param_get("path").unwrap_or_default();
        return if raw.is_empty() { "/".into() } else { raw };
    }
    if srv.obfs == "grpc" {
        return service_path(&srv.path);
    }
    if srv.path.is_empty() {
        "/".into()
    } else {
        srv.path.clone()
    }
}

/// The `LABEL_5` arm of `HTTP2Path` — service-name → `:path`.
fn service_path(name: &str) -> String {
    if name.is_empty() || name == "/" {
        return "//Tun".into();
    }
    if name.starts_with('/') {
        let mut s = name;
        if let Some(seg) = s.rfind('/') {
            if let Some(rel) = s[seg..].find('|') {
                s = &s[..seg + rel];
            }
        }
        return escape_path(s);
    }
    format!("/{}/Tun", escape_path(name))
}

/// `-[NSString escapedURLPath]` — percent-encode every byte outside Apple's
/// `URLPathAllowedCharacterSet` bitmap (`kURLPathAllowedCharacters`):
/// alphanumerics plus `!$&'()*+,-./:=@_~`. `;` is deliberately absent —
/// CoreFoundation keeps it out of the path bitmap so it is always encoded.
/// UTF-8 bytes percent-encode individually, uppercase hex.
fn escape_path(s: &str) -> String {
    const EXTRA: &[u8] = b"!$&'()*+,-./:=@_~";
    let mut out = String::with_capacity(s.len());
    for &b in s.as_bytes() {
        if b.is_ascii_alphanumeric() || EXTRA.contains(&b) {
            out.push(b as char);
        } else {
            let _ = std::fmt::Write::write_fmt(&mut out, format_args!("%{b:02X}"));
        }
    }
    out
}

/// `buildCachedHeaders:` — the request block every stream re-submits. Order
/// matches the nva the binary hands nghttp2: pseudo-headers, the identity
/// codings (+ gRPC's own set on `POST`), user-agent, then `obfsParams
/// .headers` in document order.
fn request_fields(srv: &Server) -> Vec<(String, String)> {
    let grpc = is_grpc(srv);
    let mut f: Vec<(String, String)> = vec![
        (":method".into(), if grpc { "POST" } else { "PUT" }.into()),
        (":scheme".into(), "https".into()),
        (":authority".into(), authority(srv)),
        (":path".into(), request_path(srv)),
        ("accept-encoding".into(), "identity".into()),
    ];
    if grpc {
        f.push(("grpc-encoding".into(), "identity".into()));
        f.push(("content-type".into(), "application/grpc".into()));
        f.push(("te".into(), "trailers".into()));
    }
    f.push(("user-agent".into(), USER_AGENT.into()));
    f.extend(obfs::headers(srv));
    f
}

/// `sub_1001BABB0` — the largest payload whose gRPC wrap (`5 + 0x0A +
/// varint + payload`) fits in one provider budget.
fn grpc_payload_cap(budget: u64) -> u64 {
    if budget < 8 {
        return 0;
    }
    // `sub_1001BABB0` computes on uint64 — the subtractions wrap.
    let mut v1 = budget - 7;
    let mut v2 = budget - 8;
    let mut v3 = budget.wrapping_sub(9);
    if v3 >= 0x20_0000 {
        v3 = budget.wrapping_sub(10);
    }
    if v2 >= 0x4000 {
        v2 = v3;
    }
    if v1 >= 0x80 {
        v1 = v2;
    }
    v1
}

/// `sub_1001BAB70`'s frame layout: compression byte, big-endian message
/// length, the protobuf field-1 tag, a varint length, then the payload.
fn grpc_wrap(payload: &[u8]) -> Vec<u8> {
    let mut prefix = [0u8; 16];
    let len = grpc_prefix(payload.len(), &mut prefix);
    let mut out = Vec::with_capacity(len + payload.len());
    out.extend_from_slice(&prefix[..len]);
    out.extend_from_slice(payload);
    out
}

fn grpc_prefix(payload_len: usize, prefix: &mut [u8; 16]) -> usize {
    prefix[0] = 0;
    prefix[5] = 0x0a;
    let mut len = 6;
    let mut n = payload_len as u64;
    loop {
        let mut b = (n & 0x7f) as u8;
        n >>= 7;
        if n != 0 {
            b |= 0x80;
        }
        prefix[len] = b;
        len += 1;
        if n == 0 {
            break;
        }
    }
    prefix[1..5].copy_from_slice(&((len - 5 + payload_len) as u32).to_be_bytes());
    len
}

/// `submitPayload:`'s padding record — `[len:2BE][padlen][payload][rand]`.
/// The length field is a real u16 in the binary (bigger writes truncate).
fn pad_record(payload: &[u8]) -> Vec<u8> {
    let pad = (getrandom::u32().unwrap_or(0) & 0xff) as usize;
    let len = payload.len() as u16;
    let mut out = Vec::with_capacity(3 + payload.len() + pad);
    out.extend_from_slice(&len.to_be_bytes());
    out.push(pad as u8);
    out.extend_from_slice(payload);
    for offset in (0..pad).step_by(4) {
        let r = getrandom::u32().unwrap_or(0).to_be_bytes();
        out.extend_from_slice(&r[..(pad - offset).min(4)]);
    }
    out
}

/// `parseGrpc:bytes:length:`0x1001bbccc carries counters across network
/// reads, delivers each available payload prefix, then accepts another
/// field1 hunk in the same message. No complete-message buffer is needed.
#[derive(Default)]
struct GrpcParser {
    // 0: flag, 1..4: outer length, 5: field tag, 6: varint, 7: payload.
    state: u8,
    message_left: u32,
    field_left: u64,
    varint_bytes: u8,
}

impl GrpcParser {
    fn feed(&mut self, mut data: &[u8], out: &mut VecDeque<u8>) -> Result<(), &'static str> {
        while !data.is_empty() {
            if self.state == 7 {
                // field_left was checked against the remaining u32 envelope
                // before entering this state, including on32-bit targets.
                let n = data.len().min(self.field_left as usize);
                out.extend(data[..n].iter().copied());
                data = &data[n..];
                self.message_left -= n as u32;
                self.field_left -= n as u64;
                if self.field_left == 0 {
                    self.state = if self.message_left == 0 { 0 } else { 5 };
                }
                continue;
            }
            let byte = data[0];
            data = &data[1..];
            match self.state {
                0 => {
                    if byte != 0 {
                        return Err("grpc invalid compression identifier");
                    }
                    self.message_left = 0;
                    self.state = 1;
                }
                1..=4 => {
                    self.message_left = (self.message_left << 8) | u32::from(byte);
                    self.state = if self.state == 4 && self.message_left == 0 {
                        0 // native accepts empty outer messages
                    } else {
                        self.state + 1
                    };
                }
                5 => {
                    if byte != 0x0a {
                        return Err("grpc invalid field string type");
                    }
                    self.message_left -= 1;
                    self.field_left = 0;
                    self.varint_bytes = 0;
                    self.state = 6;
                    if self.message_left == 0 {
                        return Err("grpc binary.ReadUvarint: varint overflows a 64-bit integer");
                    }
                }
                6 => {
                    let index = self.varint_bytes;
                    if index >= 10 || (index == 9 && byte > 1) {
                        return Err("grpc binary.ReadUvarint: varint overflows a 64-bit integer");
                    }
                    self.message_left -= 1;
                    self.field_left |= u64::from(byte & 0x7f) << (7 * index);
                    self.varint_bytes += 1;
                    if byte & 0x80 == 0 {
                        // Compare remaining quantities, never add an untrusted
                        // u64 to a header offset or truncate it to usize first.
                        if self.field_left > u64::from(self.message_left) {
                            return Err("grpc chunk length less than payload length");
                        }
                        self.state = if self.field_left != 0 {
                            7
                        } else if self.message_left == 0 {
                            0
                        } else {
                            5
                        };
                    } else if self.message_left == 0 {
                        return Err("grpc binary.ReadUvarint: varint overflows a 64-bit integer");
                    }
                }
                _ => unreachable!("invalid gRPC parser state"),
            }
        }
        Ok(())
    }
}

/// `parsePadding:` — the first eight chunks arrive as
/// `[len:2BE][padlen][payload][rand]`; after that the bytes pass through
/// raw. Buffers until a whole record sits in `inbuf`.
fn pad_drain(inbuf: &mut Vec<u8>, out: &mut VecDeque<u8>, seen: &mut u32) {
    while *seen < PAD_WRITES {
        if inbuf.len() < 3 {
            return;
        }
        let len = u16::from_be_bytes([inbuf[0], inbuf[1]]) as usize;
        let pad = inbuf[2] as usize;
        if inbuf.len() < 3 + len + pad {
            return;
        }
        out.extend(&inbuf[3..3 + len]);
        inbuf.drain(..3 + len + pad);
        *seen += 1;
    }
    if !inbuf.is_empty() {
        out.extend(inbuf.drain(..));
    }
}

/// A member's pending egress item. Raw padding is applied at admission; gRPC
/// holds bare payload and frames it at emit. `end` is one END_STREAM marker.
struct Send {
    bytes: Vec<u8>,
    off: usize,
    end: bool,
    sequence: u64,
    charge: usize,
    last_wire_end: u64,
}

struct Completion {
    conn: u32,
    sequence: u64,
    charge: usize,
    wire_end: u64,
}

#[derive(Default)]
struct Egress {
    charge: usize,
    emitted: u64,
    confirmed: u64,
    completions: VecDeque<Completion>,
    profile: Option<Box<SendProfile>>,
}

#[derive(Debug, Default)]
struct SendProfile {
    writes: u64,
    short_writes: u64,
    accepted_bytes: u64,
    blocked_writes: u64,
    data_frames: u64,
    control_frames: u64,
    flush_rounds: u64,
    completed_writes: u64,
    receive_batches: u64,
    window_updates: u64,
}

// A nonblocking writer allocates this only when it needs a poll set. Each
// duplicated facade has its own notification, so one consumer cannot drain
// another's readiness. Blocking reads/writes share the existing state mutex
// but have independent Condvars so completion cannot wake unrelated readers.
struct WriteWake {
    rd: UdpSocket,
    wr: UdpSocket,
}

struct WriteWait {
    wake: Weak<WriteWake>,
    capacity: bool,
    need: usize,
    flush: Option<u64>,
    signaled: bool,
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum WriteCondition {
    Capacity(usize),
    Flushed(u64),
}

impl WriteWait {
    fn update(&mut self, ready: bool) -> bool {
        let Some(wake) = self.wake.upgrade() else {
            return false;
        };
        if ready && !self.signaled {
            self.signaled = matches!(wake.wr.send(&[0]), Ok(1));
        } else if !ready && self.signaled {
            let mut sink = [0u8; 32];
            while wake.rd.recv(&mut sink).is_ok() {}
            self.signaled = false;
        }
        true
    }
}

/// `struct StreamContext` — everything the binary hangs off the nghttp2
/// stream's user-data pointer plus the conn-side bookkeeping.
struct Slot {
    /// nghttp2 stream id once `submitRequestHeaders` ran (first write).
    h2sid: Option<u32>,
    /// Inbound payload bytes, post-deparse, for the member to read.
    q: VecDeque<u8>,
    /// Bytes returned by the last member read; acknowledged on the next
    /// read request or detach, like DLWMuxSocket's bytesToAck.
    delivered: usize,
    /// Partial padding records. gRPC carries only scalar parser state.
    inbuf: Vec<u8>,
    grpc_parser: GrpcParser,
    /// Per-stream writes padded so far (`PAD_WRITES` gate).
    pad_sent: u32,
    /// Padded records deparsed so far (inbound gate).
    pad_seen: u32,
    /// Egress waiting on flow control, in submission order.
    sendq: VecDeque<Send>,
    send_charge: usize,
    submitted: u64,
    completed: u64,
    write_failed: bool,
    blocking_writers: Vec<WriteCondition>,
    write_waits: Vec<WriteWait>,
    /// This stream's send window (peer's SETTINGS + WINDOW_UPDATEs).
    send_win: i64,
    recv_win: h2::receive::Window,
    /// END_STREAM submitted — writes refuse from here.
    end_sent: bool,
    /// Peer closed the stream (END_STREAM/RST/non-200) — read drains to EOF.
    ended: bool,
    /// Member dropped — inbound payload is discarded, the stream still
    /// counts against `total` until it closes, like the binary's ctx.
    detached: bool,
    /// Successful data notification, cleared when the receive queue drains.
    /// Failed sends remain eligible for a later retry.
    data_wake_pending: bool,
    /// Blocking readers of this member, independent of sibling streams.
    readable: Arc<Condvar>,
    writable: Arc<Condvar>,
    /// Wake pipe write end; end/death retain their existing notifications.
    wake: UdpSocket,
}

struct St {
    /// Last session/member owner left. The pump must release its I/O even
    /// when a pool retired the session while the peer remains connected.
    owner_gone: bool,
    read_budget: ReadBudget,
    recv_win_conn: h2::receive::Window,
    slots: HashMap<u32, Slot>,
    /// `map` — nghttp2 stream id → member conn id.
    h2map: HashMap<u32, u32>,
    /// One scheduling entry per member with queued egress. Native bufferList
    /// owns providers; nghttp2 schedules them by stream, not global FIFO.
    order: VecDeque<u32>,
    /// Serialized egress for the pump (headers, DATA, acks, pings).
    out: Vec<u8>,
    egress: Egress,
    /// Apply a complete transport-read batch before scheduling providers,
    /// matching nghttp2 receive followed by flushEgress in the native driver.
    defer_sends: bool,
    /// Incremental framing; DATA borrows the transport's existing scratch.
    inbound: h2::receive::Decoder,
    /// A HEADERS block still waiting on CONTINUATIONs.
    pending_hdr: Option<(u32, Vec<u8>, bool)>,
    hpack: hpack::Decoder,
    /// Connection-level send window.
    send_win_conn: i64,
    /// Peer's current INITIAL_WINDOW_SIZE — a new stream starts here.
    peer_init_win: i64,
    /// Peer's MAX_FRAME_SIZE for our DATA writes.
    peer_max_frame: u64,
    next_conn: u32,
    next_h2sid: u32,
    goaway: bool,
    dead: Option<String>,
    protocol_error: Option<u32>,
    idle_since: Option<Instant>,
    /// `reuseTimes` — conns whose first write submitted a stream here.
    reuse_times: u64,
    /// `maxReuseTimes` — 16 + arc4random_uniform(16) at init.
    max_reuse: u64,
    grpc: bool,
    padding: bool,
    /// `buildCachedHeaders:`'s block — identical for every stream.
    fields: Vec<(String, String)>,
}

struct Core {
    st: Mutex<St>,
    /// Poke for the pump's poll — writers signal fresh egress.
    kick_wr: UdpSocket,
}

/// Append one framed message to the session's egress buffer.
fn emit(st: &mut St, typ: u8, flags: u8, sid: u32, payload: &[u8]) {
    h2::frame_into(&mut st.out, typ, flags, sid, payload);
    st.egress.emitted += (9 + payload.len()) as u64;
    if let Some(profile) = &mut st.egress.profile {
        profile.control_frames += 1;
    }
}

fn send_overhead(st: &St, slot: &Slot) -> usize {
    SEND_ITEM_OVERHEAD
        + if !st.grpc && st.padding && slot.pad_sent < PAD_WRITES {
            258
        } else {
            0
        }
}

fn send_capacity(st: &St, slot: &Slot) -> usize {
    if st.egress.emitted - st.egress.confirmed >= WIRE_SEND_LIMIT as u64 {
        return 0;
    }
    MEMBER_SEND_LIMIT
        .saturating_sub(slot.send_charge)
        .min(SESSION_SEND_LIMIT.saturating_sub(st.egress.charge))
        .saturating_sub(send_overhead(st, slot))
        .min(SEND_CHUNK)
}

fn notify_writers(st: &mut St) {
    let global_free = SESSION_SEND_LIMIT.saturating_sub(st.egress.charge);
    let dead = st.dead.is_some();
    let wire_room = st.egress.emitted - st.egress.confirmed < WIRE_SEND_LIMIT as u64;
    for slot in st.slots.values_mut() {
        let overhead = SEND_ITEM_OVERHEAD
            + if !st.grpc && st.padding && slot.pad_sent < PAD_WRITES {
                258
            } else {
                0
            };
        let capacity = if wire_room && !slot.end_sent && !slot.ended {
            MEMBER_SEND_LIMIT
                .saturating_sub(slot.send_charge)
                .min(global_free)
                .saturating_sub(overhead)
                .min(SEND_CHUNK)
        } else {
            0
        };
        let terminal = dead || slot.ended;
        slot.write_waits.retain_mut(|wait| {
            wait.update(
                terminal
                    || (wait.capacity && capacity >= wait.need)
                    || wait.flush.is_some_and(|seq| slot.completed >= seq),
            )
        });
        if slot.blocking_writers.iter().any(|wait| {
            terminal
                || match wait {
                    WriteCondition::Capacity(need) => capacity >= *need,
                    WriteCondition::Flushed(sequence) => slot.completed >= *sequence,
                }
        }) {
            slot.writable.notify_all();
        }
    }
}

/// Socket completion, not peer ACK or merely copying a DATA frame to `out`.
fn confirm_writes(st: &mut St, wire_end: u64) {
    debug_assert!(wire_end >= st.egress.confirmed && wire_end <= st.egress.emitted);
    st.egress.confirmed = wire_end;
    st.recv_win_conn.confirm(wire_end);
    for slot in st.slots.values_mut() {
        slot.recv_win.confirm(wire_end);
    }
    queue_receive_updates(st);
    if let Some(profile) = &mut st.egress.profile {
        profile.flush_rounds += 1;
    }
    while st
        .egress
        .completions
        .front()
        .is_some_and(|c| c.wire_end <= wire_end)
    {
        let receipt = st.egress.completions.pop_front().unwrap();
        if let Some(profile) = &mut st.egress.profile {
            profile.completed_writes += 1;
        }
        st.egress.charge -= receipt.charge;
        if let Some(slot) = st.slots.get_mut(&receipt.conn) {
            slot.send_charge -= receipt.charge;
            slot.completed = slot.completed.max(receipt.sequence);
        }
    }
    notify_writers(st);
    drain_sends(st);
}

/// Discard only bytes still owned by the provider. A serialized prefix stays
/// charged until its carrier completion, even if its slot is removed.
fn cancel_sends(st: &mut St, conn: u32) {
    st.order.retain(|&c| c != conn);
    let Some(slot) = st.slots.get_mut(&conn) else {
        return;
    };
    slot.write_failed |= slot.submitted != slot.completed;
    for pending in slot.sendq.drain(..) {
        if pending.last_wire_end <= st.egress.confirmed {
            st.egress.charge -= pending.charge;
            slot.send_charge -= pending.charge;
        } else {
            // Use the current cursor to retain FIFO receipt ordering. This
            // can hold a canceled prefix longer, but never releases it early.
            st.egress.completions.push_back(Completion {
                conn,
                sequence: pending.sequence,
                charge: pending.charge,
                wire_end: st.egress.emitted,
            });
        }
    }
    notify_writers(st);
}

/// `submitRequestHeadersWithStreamId:` — allocate the nghttp2 stream id,
/// queue the cached header block, map the conn.
fn submit_headers(st: &mut St, conn: u32) {
    let h2sid = st.next_h2sid;
    st.next_h2sid = st.next_h2sid.wrapping_add(2).max(1);
    let fields: Vec<(&str, &str)> = st
        .fields
        .iter()
        .map(|(k, v)| (k.as_str(), v.as_str()))
        .collect();
    let block = hpack::encode(&fields);
    emit(st, h2::HEADERS, h2::FLAG_END_HEADERS, h2sid, &block);
    st.h2map.insert(h2sid, conn);
    if let Some(slot) = st.slots.get_mut(&conn) {
        slot.h2sid = Some(h2sid);
        slot.send_win = st.peer_init_win;
    }
    st.reuse_times += 1;
}

/// Visit eligible stream providers independently, preserving each member's
/// own FIFO. A stream-level window cannot block a ready sibling or a zero-byte
/// END_STREAM. One complete scan with no progress returns to await credit.
fn drain_sends(st: &mut St) {
    if st.defer_sends {
        return;
    }
    let mut blocked = 0;
    while let Some(conn) = st.order.pop_front() {
        let Some(slot) = st.slots.get(&conn) else {
            continue;
        };
        let Some(h2sid) = slot.h2sid else {
            continue;
        };
        if slot.sendq.is_empty() || slot.ended {
            continue;
        }
        let wire_free =
            WIRE_SEND_LIMIT.saturating_sub((st.egress.emitted - st.egress.confirmed) as usize);
        if wire_free < 9 {
            st.order.push_front(conn);
            break;
        }
        let pending = slot.sendq.front().unwrap();
        let empty = pending.end || (!st.grpc && pending.off == pending.bytes.len());
        let budget = st
            .send_win_conn
            .min(slot.send_win)
            .min(st.peer_max_frame as i64);
        let cap = if empty {
            0
        } else if st.grpc {
            grpc_payload_cap(budget.max(0) as u64) as usize
        } else {
            budget.max(0) as usize
        };
        if !empty && cap == 0 {
            st.order.push_back(conn);
            blocked += 1;
            if blocked >= st.order.len() {
                break;
            }
            continue;
        }
        let n = cap.min(pending.bytes.len() - pending.off);
        let mut prefix = [0u8; 16];
        let prefix_len = if st.grpc && !pending.end {
            grpc_prefix(n, &mut prefix)
        } else {
            0
        };
        if wire_free < 9 + prefix_len + n {
            // The peer's credit can require a short DATA frame. Our own
            // memory window must not create an additional tiny frame: wait
            // for carrier completion while visiting any smaller siblings.
            st.order.push_back(conn);
            blocked += 1;
            if blocked >= st.order.len() {
                break;
            }
            continue;
        }
        // Borrow the provider directly into the reusable frame buffer. Partial
        // progress advances an offset, with no drain/shift or temporary frame.
        let slot = st.slots.get_mut(&conn).unwrap();
        let pending = slot.sendq.front_mut().unwrap();
        let payload = &pending.bytes[pending.off..pending.off + n];
        let before = st.out.len();
        if st.grpc && !pending.end {
            h2::frame_header_into(&mut st.out, h2::DATA, 0, h2sid, prefix_len + n);
            st.out.extend_from_slice(&prefix[..prefix_len]);
            st.out.extend_from_slice(payload);
        } else {
            h2::frame_into(
                &mut st.out,
                h2::DATA,
                if pending.end { h2::FLAG_END_STREAM } else { 0 },
                h2sid,
                payload,
            );
        }
        let wire_len = st.out.len() - before;
        let wlen = (wire_len - 9) as i64;
        st.egress.emitted += wire_len as u64;
        if let Some(profile) = &mut st.egress.profile {
            profile.data_frames += 1;
        }
        pending.off += n;
        pending.last_wire_end = st.egress.emitted;
        st.send_win_conn -= wlen;
        slot.send_win -= wlen;
        if pending.off == pending.bytes.len() {
            let pending = slot.sendq.pop_front().unwrap();
            st.egress.completions.push_back(Completion {
                conn,
                sequence: pending.sequence,
                charge: pending.charge,
                wire_end: st.egress.emitted,
            });
        }
        if !slot.sendq.is_empty() {
            st.order.push_back(conn);
        }
        blocked = 0;
    }
}

/// One stream's inbound DATA payload through the session's deparser;
/// delivered bytes land on `slot.q` and wake the member.
fn deliver(st: &mut St, conn: u32, payload: &[u8]) -> Result<(), &'static str> {
    let (grpc, padding) = (st.grpc, st.padding);
    let Some(slot) = st.slots.get_mut(&conn) else {
        return Ok(()); // unknown conn — drop
    };
    // `ended`/detached — the binary's stream ctx is already gone, so late
    // DATA delivers nowhere.
    if slot.detached || slot.ended {
        return Ok(());
    }
    let before = slot.q.len();
    let result = if grpc {
        slot.grpc_parser.feed(payload, &mut slot.q)
    } else if padding {
        slot.inbuf.extend_from_slice(payload);
        let mut seen = slot.pad_seen;
        pad_drain(&mut slot.inbuf, &mut slot.q, &mut seen);
        slot.pad_seen = seen;
        Ok(())
    } else {
        slot.q.extend(payload.iter().copied());
        Ok(())
    };
    let delivered = slot.q.len() - before;
    if delivered != 0 {
        if before == 0 {
            slot.readable.notify_all();
        }
        if !slot.data_wake_pending {
            slot.data_wake_pending = matches!(slot.wake.send(&[0]), Ok(1));
        }
        st.read_budget.receive(delivered);
    }
    // A later malformed field must not leave already delivered bytes outside
    // the budget, or strand that valid prefix without a member wakeup.
    result
}

/// `on_stream_close` — the stream's ctx dies: unmap the conn, mark it ended
/// so the member drains then reads EOF, and free a detached slot outright.
fn close_stream(st: &mut St, h2sid: u32) {
    let Some(conn) = st.h2map.remove(&h2sid) else {
        return;
    };
    if let Some(slot) = st.slots.get_mut(&conn) {
        slot.ended = true;
        slot.readable.notify_all();
        let _ = slot.wake.send(&[0]);
    }
    cancel_sends(st, conn);
    if let Some(profile) = &st.egress.profile {
        eprintln!("[h2-profile] stream={h2sid} {profile:?}");
    }
    if st.slots.get(&conn).is_some_and(|slot| slot.detached) {
        st.slots.remove(&conn);
    }
    if st.slots.is_empty() {
        st.idle_since = Some(Instant::now());
    }
}

fn emit_receive_update(
    out: &mut Vec<u8>,
    egress: &mut Egress,
    window: &mut h2::receive::Window,
    sid: u32,
) {
    if let Some(n) = window.queue_update(egress.emitted + 13) {
        h2::frame_into(out, h2::WINDOW_UPDATE, 0, sid, &n.to_be_bytes());
        egress.emitted += 13;
        if let Some(profile) = &mut egress.profile {
            profile.control_frames += 1;
        }
    }
}

fn queue_receive_updates(st: &mut St) {
    if st.dead.is_some() {
        return;
    }
    emit_receive_update(&mut st.out, &mut st.egress, &mut st.recv_win_conn, 0);
    for slot in st.slots.values_mut() {
        if !slot.ended {
            if let Some(sid) = slot.h2sid {
                emit_receive_update(&mut st.out, &mut st.egress, &mut slot.recv_win, sid);
            }
        }
    }
}

fn receive_data(
    st: &mut St,
    sid: u32,
    payload: &[u8],
    flow_bytes: usize,
    end_stream: bool,
    frame_end: bool,
) -> io::Result<()> {
    if sid == 0 || sid & 1 == 0 || sid >= st.next_h2sid {
        return Err(h2::receive::fail(1, "DATA on an idle stream"));
    }
    st.recv_win_conn.receive(flow_bytes, true)?;
    let conn = st.h2map.get(&sid).copied();
    if let Some(conn) = conn {
        if let Some(slot) = st.slots.get_mut(&conn) {
            slot.recv_win.receive(flow_bytes, !end_stream)?;
        }
        deliver(st, conn, payload).map_err(h2::invalid_data)?;
        if end_stream && frame_end {
            close_stream(st, sid);
        }
    }
    emit_receive_update(&mut st.out, &mut st.egress, &mut st.recv_win_conn, 0);
    if let Some(slot) = conn.and_then(|conn| st.slots.get_mut(&conn)) {
        if !slot.ended {
            emit_receive_update(&mut st.out, &mut st.egress, &mut slot.recv_win, sid);
        }
    }
    Ok(())
}

/// One complete control frame, or a whole DATA frame in state-machine tests.
fn handle_frame(st: &mut St, typ: u8, flags: u8, sid: u32, payload: &[u8]) -> io::Result<()> {
    h2::receive::validate_header(typ, flags, sid, payload.len())?;
    let flow_bytes = payload.len();
    let mut payload = h2::receive::unpad(typ, flags, payload)?;
    if st.pending_hdr.is_some() && typ != h2::CONTINUATION {
        return Err(h2::receive::fail(1, "interrupted header block"));
    }
    match typ {
        h2::SETTINGS => {
            // RFC 9113 §6.5: connection-only, complete six-byte settings;
            // an ACK carries no settings of its own.
            if sid != 0
                || payload.len() % 6 != 0
                || (flags & h2::FLAG_ACK != 0 && !payload.is_empty())
            {
                return Err(h2::receive::fail(6, "invalid SETTINGS frame"));
            }
            if flags & h2::FLAG_ACK == 0 {
                for kv in payload.chunks_exact(6) {
                    let id = u16::from_be_bytes([kv[0], kv[1]]);
                    let val = u32::from_be_bytes([kv[2], kv[3], kv[4], kv[5]]) as i64;
                    match id {
                        4 => {
                            // RFC 9113 §6.9.2 permits negative windows after
                            // shrinking, but never a window above 2^31-1.
                            if val > i32::MAX as i64 {
                                return Err(h2::receive::fail(3, "initial window exceeds maximum"));
                            }
                            let delta = val - st.peer_init_win;
                            if st.slots.values().any(|slot| {
                                slot.h2sid.is_some()
                                    && !slot.ended
                                    && slot.send_win + delta > i32::MAX as i64
                            }) {
                                return Err(h2::receive::fail(3, "SETTINGS flow-control overflow"));
                            }
                            st.peer_init_win = val;
                            for slot in st.slots.values_mut() {
                                if slot.h2sid.is_some() && !slot.ended {
                                    slot.send_win += delta;
                                }
                            }
                        }
                        5 => {
                            if !(16_384..=0x00ff_ffff).contains(&val) {
                                return Err(h2::receive::fail(1, "invalid maximum frame size"));
                            }
                            st.peer_max_frame = val as u64;
                        }
                        _ => {}
                    }
                }
                emit(st, h2::SETTINGS, h2::FLAG_ACK, 0, &[]);
                // Native didReadData calls flushEgress after nghttp2 applies
                // the frame. Restored SETTINGS credit must release queued
                // DATA even if no new member write/WINDOW_UPDATE follows.
                drain_sends(st);
            }
        }
        h2::PING => {
            if flags & h2::FLAG_ACK == 0 {
                emit(st, h2::PING, h2::FLAG_ACK, 0, payload);
            }
        }
        h2::WINDOW_UPDATE => {
            if let Some(profile) = &mut st.egress.profile {
                profile.window_updates += 1;
            }
            if sid == 0 {
                h2::receive::add_send_credit(&mut st.send_win_conn, payload)?;
            } else if sid & 1 == 0 || sid >= st.next_h2sid {
                return Err(h2::receive::fail(1, "WINDOW_UPDATE on an idle stream"));
            } else if let Some(&conn) = st.h2map.get(&sid) {
                if let Some(slot) = st.slots.get_mut(&conn) {
                    h2::receive::add_send_credit(&mut slot.send_win, payload)?;
                }
            }
            drain_sends(st);
        }
        h2::HEADERS | h2::CONTINUATION => {
            let mut block = match (typ, st.pending_hdr.take()) {
                (h2::HEADERS, None) => (sid, Vec::new(), false),
                (h2::CONTINUATION, Some(p)) if p.0 == sid => p,
                _ => return Err(h2::receive::fail(1, "unexpected CONTINUATION")),
            };
            if typ == h2::HEADERS && flags & h2::FLAG_PRIORITY != 0 {
                if payload.len() < 5 {
                    return Err(h2::receive::fail(6, "short HEADERS priority"));
                }
                if u32::from_be_bytes(payload[..4].try_into().unwrap()) & 0x7fff_ffff == sid {
                    return Err(h2::receive::fail(1, "self-dependent HEADERS priority"));
                }
                payload = &payload[5..];
            }
            block.1.extend_from_slice(payload);
            if typ == h2::HEADERS && flags & h2::FLAG_END_STREAM != 0 {
                block.2 = true;
            }
            if flags & h2::FLAG_END_HEADERS != 0 {
                let fields = st
                    .hpack
                    .decode(&block.1)
                    .map_err(|_| h2::receive::fail(9, "invalid HPACK block"))?;
                // `sub_1000FE9A4` — only `:status` matters, and it must be
                // 200; anything else tears the member down.
                let ok = fields
                    .iter()
                    .any(|(k, v)| k == ":status" && (v == "200" || v == "HTTP/2 200"));
                if !ok || block.2 {
                    close_stream(st, sid);
                }
            } else {
                st.pending_hdr = Some(block);
            }
        }
        h2::DATA => {
            receive_data(
                st,
                sid,
                payload,
                flow_bytes,
                flags & h2::FLAG_END_STREAM != 0,
                true,
            )?;
        }
        h2::RST_STREAM => close_stream(st, sid),
        h2::GOAWAY => st.goaway = true,
        _ => {}
    }
    Ok(())
}

fn feed(st: &mut St, bytes: &[u8]) -> io::Result<()> {
    let mut inbound = std::mem::take(&mut st.inbound);
    let result = inbound.feed(bytes, |event| match event {
        h2::receive::Event::Frame {
            typ,
            flags,
            sid,
            payload,
        } => handle_frame(st, typ, flags, sid, payload),
        h2::receive::Event::Data {
            sid,
            payload,
            flow_bytes,
            end_stream,
            frame_end,
        } => receive_data(st, sid, payload, flow_bytes, end_stream, frame_end),
    });
    st.inbound = inbound;
    result
}

/// `muxSessionDidDisconnect:error:` — every member ends, the session stops
/// taking streams. A clean EOF (`err == nil`) ends members to `Ok(0)`; the
/// `dead` string is set either way so `usable()` is false.
fn die(_core: &Core, st: &mut St, reason: &str, clean: bool) {
    if st.dead.is_some() {
        return;
    }
    if clean {
        for slot in st.slots.values_mut() {
            slot.ended = true;
            let _ = slot.wake.send(&[0]);
        }
    }
    st.dead = Some(reason.to_string());
    st.out.clear();
    st.order.clear();
    st.egress.charge = 0;
    st.egress.completions.clear();
    for slot in st.slots.values_mut() {
        slot.sendq.clear();
        slot.send_charge = 0;
        slot.write_failed = true;
        slot.readable.notify_all();
        let _ = slot.wake.send(&[0]);
    }
    notify_writers(st);
}

fn receive_bytes(core: &Core, bytes: &[u8]) -> bool {
    let mut st = core.st.lock().unwrap();
    if let Some(profile) = &mut st.egress.profile {
        profile.receive_batches += 1;
    }
    st.defer_sends = true;
    let result = feed(&mut st, bytes);
    st.defer_sends = false;
    if let Err(reason) = result {
        st.protocol_error = Some(h2::receive::error_code(&reason));
        die(core, &mut st, &reason.to_string(), false);
        return false;
    }
    drain_sends(&mut st);
    drop(st);
    // The frame handlers notify members whose read predicate changed.
    // Partial frames and connection-level control traffic wake no readers.
    true
}

/// The session thread — `tcpSocket:didReadData:withTag:` plus the write
/// queue's drain. The transport runs nonblocking so a shared-state TLS
/// session never starves member writes; poll() waits on the descriptor,
/// the writer kick pipe, and the 30s ping deadline.
#[derive(Default)]
struct PumpWriter {
    inflight: Vec<u8>,
    off: usize,
    accepted: u64,
    flush_pending: bool,
}

impl PumpWriter {
    fn pending(&self) -> bool {
        self.off < self.inflight.len()
    }

    /// One nonblocking output pass. Swap whole buffers, retain the unwritten
    /// suffix in place, and confirm only what the carrier has actually flushed.
    fn drive(&mut self, io: &mut dyn Stream, core: &Core) -> io::Result<bool> {
        if !self.pending() {
            self.inflight.clear();
            self.off = 0;
            let mut st = core.st.lock().unwrap();
            std::mem::swap(&mut self.inflight, &mut st.out);
        }
        let mut progress = false;
        while self.pending() {
            match io.write(&self.inflight[self.off..]) {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => {
                    self.off += n;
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
                    let mut st = core.st.lock().unwrap();
                    if st.egress.confirmed != self.accepted {
                        confirm_writes(&mut st, self.accepted);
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

#[derive(Default)]
struct ReadBatch {
    bytes: usize,
    eof: bool,
    error: Option<io::Error>,
}

/// A TLS read may return one small plaintext record even when more records
/// are already available. Fill only the existing scratch buffer, without
/// waiting for more input, before applying its flow-control notifications.
fn read_available(io: &mut dyn Stream, out: &mut [u8]) -> ReadBatch {
    let mut batch = ReadBatch::default();
    while batch.bytes < out.len() {
        match io.read(&mut out[batch.bytes..]) {
            Ok(0) => {
                batch.eof = true;
                break;
            }
            Ok(n) => batch.bytes += n,
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
            Err(e) => {
                batch.error = Some(e);
                break;
            }
        }
    }
    batch
}

fn pump(mut io: Box<dyn Stream>, kick_rd: UdpSocket, core: Arc<Core>) {
    let mut writer = PumpWriter::default();
    let mut next_ping = Instant::now() + PING_EVERY;
    let mut tmp = [0u8; 16 * 1024];
    let mut fds = Vec::with_capacity(3);
    loop {
        {
            let st = core.st.lock().unwrap();
            if st.owner_gone || st.dead.is_some() {
                return;
            }
        }
        let wrote = match writer.drive(&mut *io, &core) {
            Ok(progress) => progress,
            Err(e) => {
                die(
                    &core,
                    &mut core.st.lock().unwrap(),
                    &format!("h2 session write: {e}"),
                    false,
                );
                return;
            }
        };
        let reads_enabled = {
            let st = core.st.lock().unwrap();
            // Control responses also need bounded space. One final input read
            // can append its responses, then egress must drain before more input.
            !st.read_budget.paused
                && st.egress.emitted - st.egress.confirmed < WIRE_SEND_LIMIT as u64
        };
        // Service input even when a write is blocked: SETTINGS/credit and
        // lower-carrier read progress must not be starved by an output suffix.
        if reads_enabled {
            let batch = read_available(&mut *io, &mut tmp);
            if batch.bytes != 0 && !receive_bytes(&core, &tmp[..batch.bytes]) {
                let code = core.st.lock().unwrap().protocol_error.unwrap_or(1);
                let _ = h2::receive::send_goaway(&mut *io, &writer.inflight[writer.off..], code);
                return;
            }
            if let Some(error) = batch.error {
                die(
                    &core,
                    &mut core.st.lock().unwrap(),
                    &format!("h2 session read: {error}"),
                    false,
                );
                return;
            }
            if batch.eof {
                let mut st = core.st.lock().unwrap();
                let partial = st.inbound.is_partial();
                die(
                    &core,
                    &mut st,
                    if partial {
                        "h2 session truncated inbound frame"
                    } else {
                        "h2 session EOF"
                    },
                    !partial,
                );
                return;
            }
            if batch.bytes != 0 {
                continue;
            }
        }
        if wrote {
            continue;
        }
        let now = Instant::now();
        if now >= next_ping {
            let mut st = core.st.lock().unwrap();
            if st.egress.emitted - st.egress.confirmed < WIRE_SEND_LIMIT as u64 {
                emit(&mut st, h2::PING, 0, 0, &[0u8; 8]);
            }
            next_ping = now + PING_EVERY;
            continue;
        }
        fds.clear();
        fds.push(crate::poller::PollFd::new(
            crate::poller::socket(&kick_rd),
            crate::poller::POLLIN,
        ));
        let wait = next_ping
            .saturating_duration_since(now)
            .as_millis()
            .min(i32::MAX as u128) as i32;
        if let Err(e) = io
            .poll_stream_set(&mut fds, reads_enabled, writer.pending())
            .and_then(|()| crate::poller::poll(&mut fds, wait).map(|_| ()))
        {
            die(
                &core,
                &mut core.st.lock().unwrap(),
                &format!("h2 session poll: {e}"),
                false,
            );
            return;
        }
        let mut sink = [0u8; 64];
        while kick_rd.recv(&mut sink).is_ok() {}
    }
}

/// The multiplexed session — `sessionWithServer:`'s pool entry. `open`
/// attaches a member; the member's first `write` submits the request
/// headers and payload together, matching `writePayload:` number==0.
pub(crate) struct H2MuxSession {
    core: Arc<Core>,
}

impl Drop for H2MuxSession {
    fn drop(&mut self) {
        if let Ok(mut st) = self.core.st.lock() {
            st.owner_gone = true;
        }
        // The pump watches this socket in both read and write parks. A
        // retired pool entry must not keep its transport and thread alive.
        let _ = self.core.kick_wr.send(&[0]);
    }
}

impl H2MuxSession {
    /// `muxSessionDidHandshake`'s eager half: dial the transport, TLS-wrap
    /// it with the h2 ALPN set when the server/plugin asks, write preface +
    /// SETTINGS + the connection WINDOW_UPDATE, spawn the pump.
    /// `socketWithServer:`'s h2 arm — a fresh TCP connect, TLS when armed,
    /// then the h2 preface. `tlsSettingsWithPeer`'s `supportsHTTP2` ALPN
    /// rule applies: `alpn=` config wins verbatim, otherwise the default
    /// `[h2, http/1.1]` — *except* the first connect of a
    /// `switchToHTTP2`-promoted node, which the binary negotiated
    /// pre-switch (no h2 default in `alpns`). Callers model that one
    /// connection with `connect_promoted`.
    pub fn connect(srv: &Server) -> io::Result<Arc<H2MuxSession>> {
        Self::connect_opt(srv, false)
    }

    /// The promoted node's *first* session — the socket that completed
    /// `tcpSocket:didConnectToHost:` and triggered `switchToHTTP2`. Its TLS
    /// handshake ran on the pre-switch server, so no h2 ALPN was offered;
    /// later sessions reconnect as h2 sockets and carry the default list.
    pub fn connect_promoted(srv: &Server) -> io::Result<Arc<H2MuxSession>> {
        Self::connect_opt(srv, true)
    }

    fn connect_opt(srv: &Server, suppress_alpn: bool) -> io::Result<Arc<H2MuxSession>> {
        let dial = srv.dial_addr();
        let addr = crate::dns_tunnel::resolve_dial(dial.host(), dial.port())?
            .into_iter()
            .next()
            .ok_or(io::ErrorKind::NotFound)?;
        let tcp = TcpStream::connect(addr)?;
        // Short H2/TLS frames must not wait behind Nagle while flow-control
        // progress depends on their delivery. The send queue is already bounded.
        tcp.set_nodelay(true)?;
        if std::env::var_os("SC_H2_PROFILE").is_some() {
            eprintln!("[h2-socket] nodelay={:?}", tcp.nodelay());
        }
        // Two TLS regimes: the *promoted* socket (`suppress_alpn`) was a
        // plain backend socket whose `maybeStartTLS` consulted the
        // backend's `backendTlsSettings` gate on the pre-switch server —
        // `Server::chain_leg_tls` mirrors those per-class gates. Every
        // other connect is the h2 session's own socket:
        // `-[DLWHTTP2Session tlsSettingsForTcpSocket:]` never answers an
        // empty dict (`supportsPlugin` → `backendPluginTlsSettings`, else
        // `backendTlsSettings`), so `startTLS:` always runs — `obfs=h2`
        // with `tls` off still negotiates TLS on the wire.
        let tls_on = !suppress_alpn || srv.chain_leg_tls();
        let (peer, insecure) = if suppress_alpn {
            // The backend's `backendTlsSettings` — `plugin=shadow-tls` on
            // a non-selfTLS kind routes to `_backendPluginTlsSettings`.
            if srv.plugin == "shadow-tls" && !srv.supports_self_tls() {
                srv.plugin_tls_peer()
            } else {
                srv.tls_peer()
            }
        } else if srv.supports_plugin() {
            // The session's `supportsPlugin` arm — plugin peer +
            // `pluginParam.allowInsecure`.
            srv.plugin_tls_peer()
        } else {
            srv.tls_peer()
        };
        let alpn = srv.h2_session_alpn(suppress_alpn);
        let roots = Arc::new(crate::tls::public_roots());
        let io: Box<dyn Stream> = if tls_on {
            Box::new(crate::tls::connect_resolved(
                tcp,
                &peer,
                &srv.host,
                roots,
                &alpn,
                insecure,
                &srv.fragment_cfg(),
                srv.pin_sha256(),
                srv.client_auth(),
            )?)
        } else {
            Box::new(TcpStreamBox::new(tcp))
        };
        Self::attach(io, srv)
    }

    /// `-[DLWChainSocket switchToHTTP2]` — the session re-parented onto an
    /// already-connected pipe: a chain leg whose forward hop reached the
    /// node, or the promoted socket itself. TLS state is the pipe's
    /// business (a tls-wrap forward link, or the caller's own wrap); this
    /// only speaks the h2 preface on it.
    pub fn attach(mut io: Box<dyn Stream>, srv: &Server) -> io::Result<Arc<H2MuxSession>> {
        // Chained/promoted sessions can arrive through transparent wrappers.
        // Their poll descriptor reaches TCP; virtual wake descriptors are skipped.
        if let Some(fd) = io.poll_socket() {
            crate::poller::enable_tcp_nodelay(fd)?;
        }
        let mut hello = Vec::new();
        hello.extend_from_slice(h2::PREFACE);
        let mut iv = Vec::with_capacity(OUR_SETTINGS.len() * 6);
        for (id, val) in OUR_SETTINGS {
            iv.extend_from_slice(&(id as u16).to_be_bytes());
            iv.extend_from_slice(&val.to_be_bytes());
        }
        hello.extend_from_slice(&h2::frame(h2::SETTINGS, 0, 0, &iv));
        hello.extend_from_slice(&h2::frame(
            h2::WINDOW_UPDATE,
            0,
            0,
            &CONN_WINDOW_BUMP.to_be_bytes(),
        ));
        io.write_all(&hello)?;
        io.flush()?;
        // Pump-driven like Snell's session: a blocking read on a shared TLS
        // lock would starve every member write.
        io.set_nonblocking(true)?;
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair()?;
        let sess = Arc::new(H2MuxSession {
            core: Arc::new(Core {
                st: Mutex::new(St {
                    owner_gone: false,
                    read_budget: ReadBudget::default(),
                    recv_win_conn: h2::receive::Window::new(h2::receive::CONNECTION_WINDOW),
                    slots: HashMap::new(),
                    h2map: HashMap::new(),
                    order: VecDeque::new(),
                    out: Vec::new(),
                    egress: Egress {
                        profile: std::env::var_os("SC_H2_PROFILE")
                            .is_some()
                            .then(|| Box::new(SendProfile::default())),
                        ..Egress::default()
                    },
                    defer_sends: false,
                    inbound: h2::receive::Decoder::default(),
                    pending_hdr: None,
                    hpack: hpack::Decoder::new(),
                    // RFC7540: our receive WINDOW_UPDATE grants the peer
                    // credit; it does not enlarge our own send window.
                    send_win_conn: 65_535,
                    peer_init_win: 65_535,
                    peer_max_frame: 16_384,
                    next_conn: 1,
                    next_h2sid: 1,
                    goaway: false,
                    dead: None,
                    protocol_error: None,
                    // `idleSince` stays 0 until the first emptied session —
                    // `shouldCleanupAfterIdleTimeout:` requires it > 0.
                    idle_since: None,
                    reuse_times: 0,
                    max_reuse: max_reuse_times(),
                    grpc: is_grpc(srv),
                    padding: srv.padding,
                    fields: request_fields(srv),
                }),
                kick_wr,
            }),
        });
        let pump_core = sess.core.clone();
        std::thread::Builder::new()
            .name("h2mux-pump".into())
            .spawn(move || pump(io, kick_rd, pump_core))?;
        Ok(sess)
    }

    /// `shouldRemove` reduced: the transport is still alive. `isFull` is the
    /// binary's own rule — `reuseTimes > maxReuseTimes` or >7 live streams.
    pub fn usable(&self) -> bool {
        self.core.st.lock().unwrap().dead.is_none()
    }

    pub fn is_full(&self) -> bool {
        let st = self.core.st.lock().unwrap();
        st.reuse_times > st.max_reuse || st.slots.len() > 7
    }

    /// `-[DLWMuxSession total]` — live streams, detached ones included
    /// (the binary's `streamIds` keeps them until the stream closes).
    pub fn stream_count(&self) -> usize {
        self.core.st.lock().unwrap().slots.len()
    }

    /// `shouldCleanupAfterIdleTimeout:` — empty for `timeout` seconds.
    pub fn idle_expired(&self, timeout: Duration) -> bool {
        let st = self.core.st.lock().unwrap();
        match st.idle_since {
            Some(t) => st.slots.is_empty() && t.elapsed() >= timeout,
            None => false,
        }
    }

    /// `addStream:` — register the member conn. Its h2 stream exists only
    /// after the first write (`submitRequestHeaders` rides `number==0`).
    pub fn open(self: &Arc<Self>) -> io::Result<H2MuxStream> {
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
        let mut st = self.core.st.lock().unwrap();
        if let Some(reason) = &st.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason.clone()));
        }
        let conn = st.next_conn;
        let readable = Arc::new(Condvar::new());
        let writable = Arc::new(Condvar::new());
        st.next_conn = st.next_conn.wrapping_add(1).max(1);
        st.slots.insert(
            conn,
            Slot {
                h2sid: None,
                q: VecDeque::new(),
                delivered: 0,
                inbuf: Vec::new(),
                grpc_parser: GrpcParser::default(),
                pad_sent: 0,
                pad_seen: 0,
                sendq: VecDeque::new(),
                send_charge: 0,
                submitted: 0,
                completed: 0,
                write_failed: false,
                blocking_writers: Vec::new(),
                write_waits: Vec::new(),
                send_win: 65_535,
                recv_win: h2::receive::Window::new(h2::receive::STREAM_WINDOW),
                end_sent: false,
                ended: false,
                detached: false,
                data_wake_pending: false,
                readable: Arc::clone(&readable),
                writable: Arc::clone(&writable),
                wake: wake_wr,
            },
        );
        st.idle_since = None; // `markSessionActive`
        Ok(H2MuxStream {
            shared: Arc::new(StreamShared {
                sess: self.clone(),
                conn,
                readable,
                writable,
                ended: AtomicBool::new(false),
                nb: AtomicBool::new(false),
                #[cfg(test)]
                wait_probe: None,
            }),
            wake_rd,
            write_wake: OnceLock::new(),
            write_need: 1,
        })
    }

    /// `writePayload:` — first write submits headers then payload; every
    /// later write submits payload only. Framing happens here (padding wrap
    /// at enqueue; gRPC re-chunked at emit). Member writes retain their own
    /// order while ready stream providers are scheduled independently.
    fn member_write(&self, shared: &StreamShared, buf: &[u8]) -> io::Result<usize> {
        let n = shared.wait_write(
            Some(WriteCondition::Capacity(buf.len().min(SEND_CHUNK))),
            |st| member_write_locked(st, shared.conn, buf),
        )?;
        let _ = self.core.kick_wr.send(&[0]);
        Ok(n)
    }

    /// `closeStreamWithId:` — queue the empty DATA+END_STREAM when the
    /// stream was opened and hasn't ended; `detached` marks member-drop so
    /// inbound payload is discarded while the stream stays counted until
    /// the peer closes it.
    fn close_member(&self, conn: u32, detach: bool) {
        let mut st = self.core.st.lock().unwrap();
        let kicked = close_member_locked(&mut st, conn, detach);
        drop(st);
        if kicked {
            let _ = self.core.kick_wr.send(&[0]);
        }
    }
}

/// `closeStreamWithId:` under the lock — queue the empty DATA+END_STREAM
/// when the stream was opened and hasn't ended; `detach` (member drop)
/// discards future inbound while the stream stays counted until the peer
/// closes it. Returns whether fresh egress or resumed reads need a pump kick.
fn close_member_locked(st: &mut St, conn: u32, detach: bool) -> bool {
    let Some(slot) = st.slots.get_mut(&conn) else {
        return false;
    };
    let mut resumed = false;
    if detach {
        resumed = st.read_budget.ack(slot.q.len() + slot.delivered);
        // No reader remains. Release both payload and partial-message storage
        // rather than keeping a slow member's allocation until peer FIN.
        slot.q = VecDeque::new();
        slot.inbuf = Vec::new();
        slot.grpc_parser = GrpcParser::default();
        slot.data_wake_pending = false;
        slot.delivered = 0;
    }
    if slot.h2sid.is_none() {
        // A reader can already be parked before the first write submits
        // HEADERS. Signal both blocking and descriptor-driven readers before
        // removing the slot; their shared signal outlives this map entry.
        slot.readable.notify_all();
        slot.writable.notify_all();
        let _ = slot.wake.send(&[0]);
        for wait in &mut slot.write_waits {
            wait.update(true);
        }
        st.slots.remove(&conn);
        if st.slots.is_empty() {
            st.idle_since = Some(Instant::now());
        }
        return resumed;
    }
    if detach {
        slot.detached = true;
        if slot.ended {
            slot.readable.notify_all();
            slot.writable.notify_all();
            let _ = slot.wake.send(&[0]);
            st.slots.remove(&conn);
            if st.slots.is_empty() {
                st.idle_since = Some(Instant::now());
            }
            return resumed;
        }
    }
    if !slot.end_sent && !slot.ended {
        slot.end_sent = true;
        slot.writable.notify_all();
        let needs_schedule = slot.sendq.is_empty();
        slot.submitted += 1;
        slot.sendq.push_back(Send {
            bytes: Vec::new(),
            off: 0,
            end: true,
            sequence: slot.submitted,
            charge: 0,
            last_wire_end: 0,
        });
        if needs_schedule {
            st.order.push_back(conn);
        }
        drain_sends(st);
        return true;
    }
    resumed
}

/// `writePayload:` under the session lock — split out so tests drive the
/// same state machine without a transport.
fn member_write_locked(st: &mut St, conn: u32, buf: &[u8]) -> io::Result<usize> {
    if let Some(reason) = &st.dead {
        return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason.clone()));
    }
    {
        let Some(slot) = st.slots.get(&conn) else {
            return Err(broken("h2 stream ended"));
        };
        if slot.ended || slot.end_sent {
            return Err(broken("h2 stream ended"));
        }
    }
    let slot = &st.slots[&conn];
    let n = buf.len().min(SEND_CHUNK);
    if send_capacity(st, slot) < n {
        if let Some(profile) = &mut st.egress.profile {
            profile.blocked_writes += 1;
        }
        return Err(io::ErrorKind::WouldBlock.into());
    }
    if let Some(profile) = &mut st.egress.profile {
        profile.writes += 1;
        profile.short_writes += u64::from(n < buf.len());
        profile.accepted_bytes += n as u64;
    }
    let charge = n + send_overhead(st, slot);
    if st.slots.get(&conn).unwrap().h2sid.is_none() {
        submit_headers(st, conn);
    }
    let needs_schedule = {
        let (grpc, padding) = (st.grpc, st.padding);
        let slot = st.slots.get_mut(&conn).unwrap();
        let was_empty = slot.sendq.is_empty();
        let bytes = if !grpc && padding && slot.pad_sent < PAD_WRITES {
            pad_record(&buf[..n])
        } else {
            buf[..n].to_vec()
        };
        slot.pad_sent = slot.pad_sent.saturating_add(1);
        slot.submitted += 1;
        slot.send_charge += charge;
        st.egress.charge += charge;
        slot.sendq.push_back(Send {
            bytes,
            off: 0,
            end: false,
            sequence: slot.submitted,
            charge,
            last_wire_end: 0,
        });
        was_empty
    };
    if needs_schedule {
        st.order.push_back(conn);
    }
    drain_sends(st);
    Ok(n)
}

struct StreamShared {
    sess: Arc<H2MuxSession>,
    conn: u32,
    readable: Arc<Condvar>,
    writable: Arc<Condvar>,
    /// Local write side closed (`shutdown_write` ran).
    ended: AtomicBool,
    /// `set_nonblocking` — reads report `WouldBlock`.
    nb: AtomicBool,
    #[cfg(test)]
    wait_probe: Option<std::sync::mpsc::Sender<(u32, bool)>>,
}

impl StreamShared {
    fn wait_write<T>(
        &self,
        mut condition: Option<WriteCondition>,
        mut operation: impl FnMut(&mut St) -> io::Result<T>,
    ) -> io::Result<T> {
        let mut st = self.sess.core.st.lock().unwrap();
        loop {
            match operation(&mut st) {
                Err(e)
                    if e.kind() == io::ErrorKind::WouldBlock && !self.nb.load(Ordering::SeqCst) => {
                }
                result => return result,
            }
            let Some(slot) = st.slots.get_mut(&self.conn) else {
                return Err(broken("h2 stream ended"));
            };
            // A flush captures its first submission barrier. A later write on
            // another facade must neither extend that wait nor steal its wake.
            let registered = *condition.get_or_insert(WriteCondition::Flushed(slot.submitted));
            slot.blocking_writers.push(registered);
            #[cfg(test)]
            if let Some(probe) = &self.wait_probe {
                let _ = probe.send((self.conn, true));
            }
            st = self.writable.wait(st).unwrap();
            if let Some(slot) = st.slots.get_mut(&self.conn) {
                // These are a multiset of predicates; equal predicates need
                // no per-wait allocation or extra identity/lock.
                if let Some(index) = slot
                    .blocking_writers
                    .iter()
                    .position(|&wait| wait == registered)
                {
                    slot.blocking_writers.swap_remove(index);
                }
            }
            #[cfg(test)]
            if let Some(probe) = &self.wait_probe {
                let _ = probe.send((self.conn, false));
            }
        }
    }

    fn flush(&self) -> io::Result<()> {
        let mut target = None;
        self.wait_write(None, |st| {
            if let Some(reason) = &st.dead {
                return Err(broken(reason));
            }
            let Some(slot) = st.slots.get(&self.conn) else {
                return Ok(());
            };
            if slot.write_failed {
                return Err(broken("h2 stream canceled before write completion"));
            }
            let sequence = *target.get_or_insert(slot.submitted);
            if slot.completed >= sequence {
                return Ok(());
            }
            if slot.ended {
                return Err(broken("h2 stream ended before write completion"));
            }
            Err(io::ErrorKind::WouldBlock.into())
        })
    }
}

#[cfg(test)]
impl StreamShared {
    fn test_wake_reader(&self) {
        self.readable.notify_all();
    }
}

impl Drop for StreamShared {
    fn drop(&mut self) {
        // `closeStreamWithId:` + conn teardown: END_STREAM once, then the
        // slot detaches (freed when the peer closes the stream).
        self.sess.close_member(self.conn, true);
    }
}

/// A `Stream` over one member conn — `DLWMuxSocket`'s shape on an h2 stream.
pub struct H2MuxStream {
    shared: Arc<StreamShared>,
    /// Wake pipe read end — what `poll_socket` hands a relay.
    wake_rd: UdpSocket,
    write_wake: OnceLock<Arc<WriteWake>>,
    /// Required space from this facade's last refused write. It is local to
    /// the facade, just like its independent nonblocking notification.
    write_need: usize,
}

impl Drop for H2MuxStream {
    fn drop(&mut self) {
        if let Some(wake) = self.write_wake.get() {
            if let Ok(mut st) = self.shared.sess.core.st.lock() {
                if let Some(slot) = st.slots.get_mut(&self.shared.conn) {
                    slot.write_waits
                        .retain(|wait| !wait.wake.ptr_eq(&Arc::downgrade(wake)));
                }
            }
        }
    }
}

impl H2MuxStream {
    fn drain_wake(&self, st: &mut St) {
        let mut sink = [0u8; 512];
        while self.wake_rd.recv(&mut sink).is_ok() {}
        // Queue consumption and rearming share the session lock; no producer
        // can publish data between clearing the socket and clearing this flag.
        if let Some(slot) = st.slots.get_mut(&self.shared.conn) {
            slot.data_wake_pending = false;
        }
    }
}

impl Read for H2MuxStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let sh = &self.shared;
        let mut st = sh.sess.core.st.lock().unwrap();
        let acknowledged = st
            .slots
            .get_mut(&sh.conn)
            .map(|slot| std::mem::take(&mut slot.delivered))
            .unwrap_or(0);
        if st.read_budget.ack(acknowledged) {
            // No peer packet is required to resume a paused socket.
            let _ = sh.sess.core.kick_wr.send(&[0]);
        }
        loop {
            if let Some(slot) = st.slots.get_mut(&sh.conn) {
                let n = slot.q.len().min(buf.len());
                if n > 0 {
                    for (i, b) in slot.q.drain(..n).enumerate() {
                        buf[i] = b;
                    }
                    slot.delivered += n;
                    if slot.q.is_empty() {
                        self.drain_wake(&mut st);
                    }
                    return Ok(n);
                }
                if slot.ended {
                    self.drain_wake(&mut st);
                    return Ok(0);
                }
            } else {
                // Slot freed — member outlived its stream.
                self.drain_wake(&mut st);
                return Ok(0);
            }
            if let Some(reason) = &st.dead {
                let reason = reason.clone();
                self.drain_wake(&mut st);
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if sh.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            #[cfg(test)]
            if let Some(probe) = &sh.wait_probe {
                let _ = probe.send((sh.conn, true));
            }
            st = sh.readable.wait(st).unwrap();
            #[cfg(test)]
            if let Some(probe) = &sh.wait_probe {
                let _ = probe.send((sh.conn, false));
            }
        }
    }
}

impl Write for H2MuxStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        self.write_need = buf.len().min(SEND_CHUNK);
        let sh = &self.shared;
        if sh.ended.load(Ordering::SeqCst) {
            return Err(broken("h2 stream ended"));
        }
        let result = sh.sess.member_write(sh, buf);
        if result.is_ok() {
            self.write_need = 1;
        }
        result
    }

    fn flush(&mut self) -> io::Result<()> {
        self.shared.flush()
    }
}

impl Stream for H2MuxStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(H2MuxStream {
            shared: self.shared.clone(),
            wake_rd: self.wake_rd.try_clone()?,
            write_wake: OnceLock::new(),
            write_need: 1,
        }))
    }

    /// `closeStreamWithId:` — END_STREAM once; reads still drain (the
    /// binary's half-close).
    fn shutdown_write(&self) -> io::Result<()> {
        self.shared.ended.store(true, Ordering::SeqCst);
        self.shared.sess.close_member(self.shared.conn, false);
        self.shared.flush()
    }

    fn kill(&self) -> io::Result<()> {
        self.shared.ended.store(true, Ordering::SeqCst);
        let mut st = self.shared.sess.core.st.lock().unwrap();
        if let Some(sid) = st
            .slots
            .get(&self.shared.conn)
            .filter(|slot| !slot.ended)
            .and_then(|slot| slot.h2sid)
        {
            close_stream(&mut st, sid);
            emit(&mut st, h2::RST_STREAM, 0, sid, &8u32.to_be_bytes());
        } else {
            close_member_locked(&mut st, self.shared.conn, false);
        }
        drop(st);
        let _ = self.shared.sess.core.kick_wr.send(&[0]);
        Ok(())
    }

    fn wants_write(&self) -> bool {
        let st = self.shared.sess.core.st.lock().unwrap();
        st.dead.is_none()
            && st
                .slots
                .get(&self.shared.conn)
                .is_some_and(|slot| !slot.write_failed && slot.submitted != slot.completed)
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.shared.nb.store(on, Ordering::SeqCst);
        Ok(())
    }

    /// The pump owns the transport; member state is all under the lock.
    fn shareable_across_threads(&self) -> bool {
        true
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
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
        use crate::poller::{socket, PollFd, POLLIN};
        let mut st = self.shared.sess.core.st.lock().unwrap();
        if readable {
            out.push(PollFd::new(socket(&self.wake_rd), POLLIN));
        }
        let slot = st.slots.get(&self.shared.conn);
        let terminal = st.dead.is_some() || slot.is_none_or(|slot| slot.ended || slot.write_failed);
        let capacity = writable && slot.is_some_and(|slot| !slot.end_sent);
        let flush = slot
            .filter(|slot| !slot.write_failed && slot.submitted != slot.completed)
            .map(|slot| slot.submitted);
        if !capacity && flush.is_none() && !(writable && terminal) {
            if let (Some(wake), Some(slot)) =
                (self.write_wake.get(), st.slots.get_mut(&self.shared.conn))
            {
                slot.write_waits.retain_mut(|wait| {
                    if wait.wake.ptr_eq(&Arc::downgrade(wake)) {
                        wait.update(false);
                        false
                    } else {
                        true
                    }
                });
            }
            return Ok(());
        }
        let ready = terminal
            || (capacity && slot.is_some_and(|slot| send_capacity(&st, slot) >= self.write_need));
        if self.write_wake.get().is_none() {
            let (rd, wr) = crate::mux_cool::wake_pair()?;
            let _ = self.write_wake.set(Arc::new(WriteWake { rd, wr }));
        }
        let wake = self.write_wake.get().unwrap();
        if let Some(slot) = st.slots.get_mut(&self.shared.conn) {
            let weak = Arc::downgrade(wake);
            let index = slot
                .write_waits
                .iter()
                .position(|wait| wait.wake.ptr_eq(&weak));
            let wait = match index {
                Some(index) => &mut slot.write_waits[index],
                None => {
                    slot.write_waits.push(WriteWait {
                        wake: weak,
                        capacity,
                        need: self.write_need,
                        flush,
                        signaled: false,
                    });
                    slot.write_waits.last_mut().unwrap()
                }
            };
            wait.capacity = capacity;
            wait.need = self.write_need;
            wait.flush = flush;
            wait.update(ready);
        } else {
            let _ = wake.wr.send(&[0]);
        }
        out.push(PollFd::new(socket(&wake.rd), POLLIN));
        Ok(())
    }
}

fn broken(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, msg.to_string())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::Server;
    use std::net::TcpListener;
    use std::sync::mpsc;
    use std::thread;

    #[test]
    fn read_budget_matches_native_pause_and_resume_thresholds() {
        let mut budget = ReadBudget::default();
        budget.receive(MUX_READ_WINDOW);
        assert!(!budget.paused);
        budget.receive(1);
        assert!(budget.paused);
        assert!(!budget.ack(3 * MUX_READ_WINDOW / 4 + 1));
        assert_eq!(budget.consumed, MUX_READ_WINDOW / 4);
        assert!(budget.paused, "equality at the low-water mark stays paused");
        assert!(budget.ack(1));
        assert!(!budget.paused);
        budget.ack(usize::MAX);
        assert_eq!(budget.consumed, 0);
    }

    #[test]
    fn next_member_read_acknowledges_delivery_and_wakes_paused_input() {
        let mut state = st(false, false);
        add_slot(&mut state, 1);
        member_write_locked(&mut state, 1, b"request").unwrap();
        deliver(&mut state, 1, &vec![0x5a; MUX_READ_WINDOW + 1]).unwrap();
        assert!(state.read_budget.paused);
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair().unwrap();
        state.slots.get_mut(&1).unwrap().wake = wake_wr;
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair().unwrap();
        let sess = Arc::new(H2MuxSession {
            core: Arc::new(Core {
                st: Mutex::new(state),
                kick_wr,
            }),
        });
        let core = sess.core.clone();
        let (readable, writable) = {
            let state = core.st.lock().unwrap();
            (
                Arc::clone(&state.slots[&1].readable),
                Arc::clone(&state.slots[&1].writable),
            )
        };
        let mut member = H2MuxStream {
            shared: Arc::new(StreamShared {
                sess,
                conn: 1,
                readable,
                writable,
                ended: AtomicBool::new(false),
                nb: AtomicBool::new(true),
                wait_probe: None,
            }),
            wake_rd,
            write_wake: OnceLock::new(),
            write_need: 1,
        };
        let mut body = vec![0; MUX_READ_WINDOW];
        assert_eq!(member.read(&mut body).unwrap(), MUX_READ_WINDOW);
        assert!(body.iter().all(|&b| b == 0x5a));
        // Returning bytes alone does not assume the caller has drained them
        // to its own downstream socket. The next read is the acknowledgement.
        assert_eq!(
            core.st.lock().unwrap().read_budget.consumed,
            MUX_READ_WINDOW + 1
        );
        assert_eq!(member.read(&mut [0u8; 1]).unwrap(), 1);
        assert!(!core.st.lock().unwrap().read_budget.paused);
        assert_eq!(core.st.lock().unwrap().read_budget.consumed, 1);
        assert_eq!(
            kick_rd.recv(&mut [0u8; 8]).unwrap(),
            1,
            "resuming must wake the driver without another peer packet"
        );
        assert_eq!(
            member.read(&mut [0u8; 1]).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert_eq!(core.st.lock().unwrap().read_budget.consumed, 0);
    }

    #[test]
    fn detaching_a_slow_member_releases_its_budget_and_storage() {
        let mut state = st(false, false);
        add_slot(&mut state, 1);
        member_write_locked(&mut state, 1, b"request").unwrap();
        deliver(&mut state, 1, &vec![7; MUX_READ_WINDOW + 1]).unwrap();
        state.slots.get_mut(&1).unwrap().end_sent = true;
        assert!(state.read_budget.paused);
        assert!(
            close_member_locked(&mut state, 1, true),
            "a budget resume needs a kick even with no new END_STREAM"
        );
        assert_eq!(state.read_budget.consumed, 0);
        assert!(!state.read_budget.paused);
        let slot = state.slots.get(&1).unwrap();
        assert!(slot.detached);
        assert_eq!(slot.q.capacity(), 0);
        assert_eq!(slot.inbuf.capacity(), 0);
    }

    /// A `St` with no transport behind it — the state machine tests drive
    /// `member_write_locked`/`handle_frame` directly.
    fn st(grpc: bool, padding: bool) -> St {
        St {
            owner_gone: false,
            read_budget: ReadBudget::default(),
            recv_win_conn: h2::receive::Window::new(h2::receive::CONNECTION_WINDOW),
            slots: HashMap::new(),
            h2map: HashMap::new(),
            order: VecDeque::new(),
            out: Vec::new(),
            egress: Egress::default(),
            defer_sends: false,
            inbound: h2::receive::Decoder::default(),
            pending_hdr: None,
            hpack: hpack::Decoder::new(),
            send_win_conn: 65_535,
            peer_init_win: 65_535,
            peer_max_frame: 16_384,
            next_conn: 1,
            next_h2sid: 1,
            goaway: false,
            dead: None,
            protocol_error: None,
            idle_since: None,
            reuse_times: 0,
            max_reuse: 16,
            grpc,
            padding,
            fields: Vec::new(),
        }
    }

    #[test]
    fn emit_reuses_the_session_buffer_without_per_frame_allocations() {
        let mut s = st(false, false);
        let payload = [0xa5u8; 1024];
        s.out.reserve(128 * (9 + payload.len()));
        let before = crate::alloc_count::count();
        for _ in 0..128 {
            emit(&mut s, h2::DATA, 0, 0x8000_0007, &payload);
        }
        assert_eq!(crate::alloc_count::count() - before, 0);
        let decoded = frames(&s.out);
        assert_eq!(decoded.len(), 128);
        for (typ, flags, sid, body) in decoded {
            assert_eq!((typ, flags, sid), (h2::DATA, 0, 7));
            assert_eq!(body, payload);
        }
    }

    fn add_slot(st: &mut St, conn: u32) {
        let (_rd, wr) = crate::mux_cool::wake_pair().unwrap();
        st.slots.insert(
            conn,
            Slot {
                h2sid: None,
                q: VecDeque::new(),
                delivered: 0,
                inbuf: Vec::new(),
                grpc_parser: GrpcParser::default(),
                pad_sent: 0,
                pad_seen: 0,
                sendq: VecDeque::new(),
                send_charge: 0,
                submitted: 0,
                completed: 0,
                write_failed: false,
                blocking_writers: Vec::new(),
                write_waits: Vec::new(),
                send_win: 65_535,
                recv_win: h2::receive::Window::new(h2::receive::STREAM_WINDOW),
                end_sent: false,
                ended: false,
                detached: false,
                data_wake_pending: false,
                readable: Arc::new(Condvar::new()),
                writable: Arc::new(Condvar::new()),
                wake: wr,
            },
        );
    }

    fn wake_test_member(grpc: bool) -> (H2MuxStream, Arc<Core>, UdpSocket) {
        let mut state = st(grpc, false);
        add_slot(&mut state, 1);
        state.slots.get_mut(&1).unwrap().h2sid = Some(1);
        state.h2map.insert(1, 1);
        state.next_conn = 2;
        state.next_h2sid = 3;
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair().unwrap();
        let probe = wake_rd.try_clone().unwrap();
        state.slots.get_mut(&1).unwrap().wake = wake_wr;
        let (_kick_rd, kick_wr) = crate::mux_cool::wake_pair().unwrap();
        let core = Arc::new(Core {
            st: Mutex::new(state),
            kick_wr,
        });
        let sess = Arc::new(H2MuxSession {
            core: Arc::clone(&core),
        });
        let (readable, writable) = {
            let state = core.st.lock().unwrap();
            (
                Arc::clone(&state.slots[&1].readable),
                Arc::clone(&state.slots[&1].writable),
            )
        };
        let member = H2MuxStream {
            shared: Arc::new(StreamShared {
                sess,
                conn: 1,
                readable,
                writable,
                ended: AtomicBool::new(false),
                nb: AtomicBool::new(true),
                wait_probe: None,
            }),
            wake_rd,
            write_wake: OnceLock::new(),
            write_need: 1,
        };
        (member, core, probe)
    }

    #[test]
    fn send_admission_stalled_member_has_a_byte_limit() {
        for grpc in [false, true] {
            let (mut member, core, _) = wake_test_member(grpc);
            member.set_nonblocking(true).unwrap();
            core.st.lock().unwrap().send_win_conn = 0;
            let data = [0x5a; 16 * 1024];
            let mut accepted = 0;
            let mut blocked = false;
            for _ in 0..256 {
                match member.write(&data) {
                    Ok(n) => {
                        assert!(n > 0);
                        accepted += n;
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                        blocked = true;
                        break;
                    }
                    Err(e) => panic!("unexpected write failure: {e}"),
                }
            }
            assert!(
                blocked && accepted <= 256 * 1024,
                "stalled member accepted {accepted} bytes without bounded backpressure"
            );
        }
    }

    #[test]
    fn send_admission_stalled_session_has_a_shared_limit() {
        let (first, core, _) = wake_test_member(false);
        let session = Arc::clone(&first.shared.sess);
        {
            let mut state = core.st.lock().unwrap();
            state.next_conn = 2;
            state.peer_init_win = 0;
            state.send_win_conn = 0;
        }
        let mut members = vec![first];
        for _ in 0..8 {
            members.push(session.open().unwrap());
        }
        let mut accepted = 0;
        let data = [0x5a; 16 * 1024];
        for member in &mut members {
            member.set_nonblocking(true).unwrap();
            for _ in 0..17 {
                match member.write(&data) {
                    Ok(n) => accepted += n,
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(e) => panic!("unexpected write failure: {e}"),
                }
                assert!(
                    accepted <= 2 * 1024 * 1024,
                    "stalled session accepted {accepted} bytes"
                );
            }
        }
        assert!(accepted > 0);
    }

    #[test]
    fn send_admission_serialization_is_not_write_completion() {
        let (mut member, core, _) = wake_test_member(false);
        member.set_nonblocking(true).unwrap();
        assert_eq!(member.write(b"owned").unwrap(), 5);
        assert!(!core.st.lock().unwrap().out.is_empty());
        assert_eq!(
            member.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock,
            "there is no carrier pump to complete this write"
        );
    }

    fn fill_sender(member: &mut H2MuxStream) -> usize {
        let data = [0x5a; SEND_CHUNK];
        let mut accepted = 0;
        let mut width = data.len();
        loop {
            match member.write(&data[..width]) {
                Ok(n) => {
                    assert!(n > 0);
                    accepted += n;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    // Fill residual space with actual small submissions, so
                    // callers of this fixture also refuse a one-byte write.
                    if width > 1 {
                        width = 1;
                    } else {
                        break;
                    }
                }
                Err(e) => panic!("unexpected admission failure: {e}"),
            }
            assert!(accepted <= MEMBER_SEND_LIMIT);
        }
        accepted
    }

    fn grant_send_credit(core: &Core) {
        let mut state = core.st.lock().unwrap();
        state.send_win_conn = 8 * 1024 * 1024;
        for slot in state.slots.values_mut() {
            slot.send_win = 8 * 1024 * 1024;
        }
        drain_sends(&mut state);
    }

    #[test]
    fn send_admission_carrier_acceptance_keeps_reservations_until_flush() {
        for grpc in [false, true] {
            let (mut member, core, _) = wake_test_member(grpc);
            grant_send_credit(&core);
            let accepted = fill_sender(&mut member);
            let reserved = core.st.lock().unwrap().egress.charge;
            assert!(accepted > MEMBER_SEND_LIMIT / 2);
            let (mut carrier, probe) = crate::io_util::buffered_probe::carrier();
            probe.lock().unwrap().flush_allowed = false;
            let mut writer = PumpWriter::default();
            assert!(writer.drive(&mut *carrier, &core).unwrap());
            assert_eq!(core.st.lock().unwrap().egress.charge, reserved);
            assert!(!probe.lock().unwrap().staged.is_empty());
            assert!(probe.lock().unwrap().delivered.is_empty());
            assert_eq!(
                member.write(b"held").unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            assert_eq!(
                member.flush().unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            probe.lock().unwrap().flush_allowed = true;
            assert!(writer.drive(&mut *carrier, &core).unwrap());
            assert_eq!(core.st.lock().unwrap().egress.charge, 0);
            member.flush().unwrap();
            let wire = probe.lock().unwrap().delivered.clone();
            let mut body = VecDeque::new();
            let mut parser = GrpcParser::default();
            for (kind, _, _, data) in frames(&wire) {
                if kind == h2::DATA {
                    if grpc {
                        parser.feed(&data, &mut body).unwrap();
                    } else {
                        body.extend(data);
                    }
                }
            }
            assert_eq!(body.len(), accepted);
            assert!(body.iter().all(|&byte| byte == 0x5a));
            assert_eq!(member.write(b"next").unwrap(), 4);
        }
    }

    #[test]
    fn send_admission_short_carrier_writes_preserve_the_original_buffer() {
        let (mut member, core, _) = wake_test_member(false);
        let data = vec![0xa5; SEND_CHUNK];
        assert_eq!(member.write(&data).unwrap(), data.len());
        let (mut carrier, probe) = crate::io_util::buffered_probe::carrier();
        {
            let mut p = probe.lock().unwrap();
            p.allowance = 17;
            p.flush_allowed = false;
        }
        let mut writer = PumpWriter::default();
        writer.drive(&mut *carrier, &core).unwrap();
        probe.lock().unwrap().allowance = 19;
        writer.drive(&mut *carrier, &core).unwrap();
        {
            let p = probe.lock().unwrap();
            assert_eq!(p.writes.len(), 2);
            assert_eq!(p.writes[1], (p.writes[0].0 + 17, 19));
        }
        assert_eq!(
            member.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        probe.lock().unwrap().allowance = usize::MAX;
        writer.drive(&mut *carrier, &core).unwrap();
        assert!(!writer.pending());
        assert!(member.wants_write());
        probe.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &core).unwrap();
        member.flush().unwrap();
        let wire = probe.lock().unwrap().delivered.clone();
        let got: Vec<u8> = frames(&wire)
            .into_iter()
            .filter(|f| f.0 == h2::DATA)
            .flat_map(|f| f.3)
            .collect();
        assert_eq!(got, data);
    }

    #[test]
    fn send_admission_local_quota_preserves_normal_write_units() {
        for grpc in [false, true] {
            let (mut member, core, _) = wake_test_member(grpc);
            core.st.lock().unwrap().send_win_conn = 0;
            for _ in 0..7 {
                assert_eq!(member.write(&[0xa5; SEND_CHUNK]).unwrap(), SEND_CHUNK);
            }
            let submitted = core.st.lock().unwrap().slots[&1].submitted;
            assert_eq!(
                member.write(&[0xa5; SEND_CHUNK]).unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
            assert_eq!(core.st.lock().unwrap().slots[&1].submitted, submitted);
            let mut fds = Vec::new();
            member.poll_stream_set(&mut fds, false, true).unwrap();
            assert_eq!(
                crate::poller::poll(&mut fds, 10).unwrap(),
                0,
                "write readiness must respect the refused submission's size"
            );
            // A smaller submission still fits; the policy is not an arbitrary
            // minimum batch size or a requirement to fill the whole window.
            assert_eq!(member.write(b"small").unwrap(), 5);
        }
    }

    #[test]
    fn send_admission_local_wire_limit_does_not_make_tiny_grpc_frames() {
        let (mut member, core, _) = wake_test_member(true);
        core.st.lock().unwrap().send_win_conn = 0;
        member.write_all(&[0xa5; SEND_CHUNK]).unwrap();
        let (before, after, consumed) = {
            let mut state = core.st.lock().unwrap();
            while state.egress.emitted + 17 <= (WIRE_SEND_LIMIT - 100) as u64 {
                emit(&mut state, h2::PING, h2::FLAG_ACK, 0, &[0; 8]);
            }
            let before = state.out.len();
            state.send_win_conn = 1024 * 1024;
            drain_sends(&mut state);
            (
                before,
                state.out.len(),
                state.slots[&1].sendq.front().unwrap().off,
            )
        };
        assert_eq!(
            after, before,
            "local wire quota must wait instead of cutting a frame"
        );
        assert_eq!(consumed, 0);
        let (mut carrier, _) = crate::io_util::buffered_probe::carrier();
        PumpWriter::default().drive(&mut *carrier, &core).unwrap();
        let state = core.st.lock().unwrap();
        let data = frames(&state.out);
        assert_eq!(data[0].3.len(), 16_384);
        assert!(state.egress.emitted - state.egress.confirmed <= WIRE_SEND_LIMIT as u64);
    }

    #[test]
    fn send_admission_receive_batch_combines_credit_before_scheduling() {
        let (mut member, core, _) = wake_test_member(true);
        core.st.lock().unwrap().slots.get_mut(&1).unwrap().send_win = 0;
        member.write_all(&[0x5a; 100]).unwrap();
        let credit = h2::frame(h2::WINDOW_UPDATE, 0, 1, &8u32.to_be_bytes());
        let input = [credit.as_slice(), credit.as_slice()].concat();
        assert!(receive_bytes(&core, &input));
        let combined = frames(&core.st.lock().unwrap().out);
        assert_eq!(combined, vec![(h2::DATA, 0, 1, grpc_wrap(&[0x5a; 9]))]);
        // A small peer window still progresses when it is the only credit.
        core.st.lock().unwrap().out.clear();
        assert!(receive_bytes(&core, &credit));
        let small = frames(&core.st.lock().unwrap().out);
        assert_eq!(small, vec![(h2::DATA, 0, 1, grpc_wrap(&[0x5a; 1]))]);
    }

    #[test]
    fn send_admission_pump_drains_owned_short_writes_before_flushing() {
        struct Chunked(Box<dyn Stream>);
        impl Read for Chunked {
            fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
                self.0.read(out)
            }
        }
        impl Write for Chunked {
            fn write(&mut self, data: &[u8]) -> io::Result<usize> {
                self.0.write(&data[..data.len().min(8192)])
            }
            fn flush(&mut self) -> io::Result<()> {
                self.0.flush()
            }
        }
        impl Stream for Chunked {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn wants_write(&self) -> bool {
                self.0.wants_write()
            }
        }
        let (mut member, core, _) = wake_test_member(false);
        member.write_all(&[0xa5; SEND_CHUNK]).unwrap();
        let (carrier, probe) = crate::io_util::buffered_probe::carrier();
        let mut carrier = Chunked(carrier);
        let mut writer = PumpWriter::default();
        assert!(writer.drive(&mut carrier, &core).unwrap());
        assert!(
            !writer.pending(),
            "a successful short write should continue the owned buffer"
        );
        member.flush().unwrap();
        let probe = probe.lock().unwrap();
        assert!(probe.writes.len() > 1);
        assert_eq!(probe.flushes, 1);
    }

    #[test]
    fn send_admission_read_batch_collects_available_records_and_keeps_terminal_state() {
        struct ReadChunks {
            inner: Box<dyn Stream>,
            terminal: Option<io::ErrorKind>,
        }
        impl Read for ReadChunks {
            fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
                let n = out.len().min(7);
                match self.inner.read(&mut out[..n]) {
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => match self.terminal {
                        Some(io::ErrorKind::UnexpectedEof) => Ok(0),
                        Some(kind) => Err(kind.into()),
                        None => Err(e),
                    },
                    result => result,
                }
            }
        }
        impl Write for ReadChunks {
            fn write(&mut self, data: &[u8]) -> io::Result<usize> {
                self.inner.write(data)
            }
            fn flush(&mut self) -> io::Result<()> {
                self.inner.flush()
            }
        }
        impl Stream for ReadChunks {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
        }
        for (count, terminal) in [
            (1, None),
            (2, None),
            (2, Some(io::ErrorKind::UnexpectedEof)),
            (2, Some(io::ErrorKind::ConnectionReset)),
        ] {
            let (mut member, core, _) = wake_test_member(true);
            core.st.lock().unwrap().slots.get_mut(&1).unwrap().send_win = 0;
            member.write_all(&[0x5a; 100]).unwrap();
            let wire = h2::frame(h2::WINDOW_UPDATE, 0, 1, &8u32.to_be_bytes()).repeat(count);
            let (inner, probe) = crate::io_util::buffered_probe::carrier();
            probe.lock().unwrap().incoming.extend(&wire);
            let mut io = ReadChunks { inner, terminal };
            let mut buf = [0u8; 64];
            let batch = read_available(&mut io, &mut buf);
            assert_eq!(batch.bytes, wire.len());
            assert_eq!(&buf[..batch.bytes], wire);
            assert_eq!(batch.eof, terminal == Some(io::ErrorKind::UnexpectedEof));
            assert_eq!(
                batch.error.as_ref().map(io::Error::kind),
                terminal.filter(|kind| *kind != io::ErrorKind::UnexpectedEof)
            );
            assert!(receive_bytes(&core, &buf[..batch.bytes]));
            let data = frames(&core.st.lock().unwrap().out);
            assert_eq!(
                data,
                vec![(
                    h2::DATA,
                    0,
                    1,
                    grpc_wrap(&vec![0x5a; if count == 2 { 9 } else { 1 }])
                )]
            );
        }
        // Available input cannot grow this operation past its caller-owned
        // buffer, even when the carrier can keep returning short reads.
        let (inner, probe) = crate::io_util::buffered_probe::carrier();
        probe.lock().unwrap().incoming.extend([7u8; 100]);
        let mut io = ReadChunks {
            inner,
            terminal: None,
        };
        let batch = read_available(&mut io, &mut [0u8; 16]);
        assert_eq!(batch.bytes, 16);
        assert_eq!(probe.lock().unwrap().incoming.len(), 84);
    }

    #[test]
    fn send_admission_serializing_raw_and_grpc_needs_no_temporary_allocations() {
        for grpc in [false, true] {
            let (mut member, core, _) = wake_test_member(grpc);
            core.st.lock().unwrap().send_win_conn = 0;
            member.write_all(&[0xa5; SEND_CHUNK]).unwrap();
            let mut state = core.st.lock().unwrap();
            state.out.reserve(64 * 1024);
            state.egress.completions.reserve(1);
            state.send_win_conn = 1024 * 1024;
            let before = crate::alloc_count::count();
            drain_sends(&mut state);
            assert_eq!(crate::alloc_count::count() - before, 0);
            assert!(state.slots[&1].sendq.is_empty());
        }
    }

    #[test]
    fn send_admission_unread_input_cannot_spin_or_erase_writer_notifications() {
        let (mut member, core, _) = wake_test_member(false);
        let mut duplicate = member.dup().unwrap();
        core.st.lock().unwrap().send_win_conn = 0;
        fill_sender(&mut member);
        deliver(&mut core.st.lock().unwrap(), 1, b"unread").unwrap();
        let mut first = Vec::new();
        let mut second = Vec::new();
        member.poll_stream_set(&mut first, false, true).unwrap();
        duplicate.poll_stream_set(&mut second, false, true).unwrap();
        assert_eq!(first.len(), 1);
        assert_ne!(first[0].fd, member.poll_socket().unwrap());
        assert_ne!(first[0].fd, second[0].fd);
        assert_eq!(crate::poller::poll(&mut first, 10).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 0);
        grant_send_credit(&core);
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 0);
        let (mut carrier, probe) = crate::io_util::buffered_probe::carrier();
        probe.lock().unwrap().flush_allowed = false;
        let mut writer = PumpWriter::default();
        writer.drive(&mut *carrier, &core).unwrap();
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 0);
        probe.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &core).unwrap();
        assert_eq!(member.read(&mut [0u8; 6]).unwrap(), 6);
        assert_eq!(crate::poller::poll(&mut first, 100).unwrap(), 1);
        assert_eq!(crate::poller::poll(&mut second, 100).unwrap(), 1);
        // Clearing this facade's completed interest cannot steal a duplicate's
        // already published completion notification.
        first.clear();
        member.poll_stream_set(&mut first, false, false).unwrap();
        assert!(first.is_empty());
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 1);
        duplicate.flush().unwrap();
    }

    #[test]
    fn send_admission_canceled_prefix_stays_charged_after_slot_removal() {
        let (mut member, core, _) = wake_test_member(false);
        let session = Arc::clone(&member.shared.sess);
        core.st.lock().unwrap().send_win_conn = 1;
        assert_eq!(member.write(&[7; SEND_CHUNK]).unwrap(), SEND_CHUNK);
        let reserved = core.st.lock().unwrap().egress.charge;
        member.kill().unwrap();
        assert_eq!(
            member.flush().unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        drop(member);
        assert!(!core.st.lock().unwrap().slots.contains_key(&1));
        assert_eq!(core.st.lock().unwrap().egress.charge, reserved);
        let (mut carrier, probe) = crate::io_util::buffered_probe::carrier();
        probe.lock().unwrap().flush_allowed = false;
        let mut writer = PumpWriter::default();
        writer.drive(&mut *carrier, &core).unwrap();
        assert_eq!(core.st.lock().unwrap().egress.charge, reserved);
        probe.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &core).unwrap();
        assert_eq!(core.st.lock().unwrap().egress.charge, 0);
        let wire = probe.lock().unwrap().delivered.clone();
        let sent = frames(&wire);
        assert_eq!(
            sent.iter()
                .filter(|f| f.0 == h2::DATA)
                .flat_map(|f| &f.3)
                .copied()
                .collect::<Vec<_>>(),
            [7]
        );
        assert_eq!(sent.iter().filter(|f| f.0 == h2::RST_STREAM).count(), 1);
        assert!(session.usable());
    }

    #[test]
    fn send_admission_repeated_cancellation_cannot_hide_unflushed_prefixes() {
        let (first, core, _) = wake_test_member(false);
        let session = Arc::clone(&first.shared.sess);
        drop(first);
        let mut stalled = false;
        for _ in 0..128 {
            let mut member = session.open().unwrap();
            member.set_nonblocking(true).unwrap();
            core.st.lock().unwrap().send_win_conn = 1;
            match member.write(&[0xa5; SEND_CHUNK]) {
                Ok(n) => assert!(n > 0),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    stalled = true;
                    break;
                }
                Err(e) => panic!("{e}"),
            }
            member.kill().unwrap();
            assert!(core.st.lock().unwrap().egress.charge <= SESSION_SEND_LIMIT);
        }
        assert!(
            stalled,
            "canceled wire prefixes still consume the shared budget"
        );
        let (mut carrier, _) = crate::io_util::buffered_probe::carrier();
        PumpWriter::default().drive(&mut *carrier, &core).unwrap();
        assert_eq!(core.st.lock().unwrap().egress.charge, 0);
    }

    #[test]
    fn send_admission_blocking_writer_releases_mutex_and_wakes_on_completion() {
        let (mut member, core, _) = wake_test_member(false);
        core.st.lock().unwrap().send_win_conn = 0;
        fill_sender(&mut member);
        let (park_tx, park_rx) = mpsc::channel();
        Arc::get_mut(&mut member.shared).unwrap().wait_probe = Some(park_tx);
        member.set_nonblocking(false).unwrap();
        let (done_tx, done_rx) = mpsc::channel();
        let thread = thread::spawn(move || {
            let _ = done_tx.send(member.write(b"resumed"));
        });
        let parked = park_rx.recv_timeout(Duration::from_secs(2));
        let pending = done_rx.try_recv().is_err();
        grant_send_credit(&core);
        let (mut carrier, _) = crate::io_util::buffered_probe::carrier();
        let driven = PumpWriter::default().drive(&mut *carrier, &core);
        let result = done_rx.recv_timeout(Duration::from_secs(2));
        die(
            &core,
            &mut core.st.lock().unwrap(),
            "fixture cleanup",
            false,
        );
        thread.join().unwrap();
        assert_eq!(parked.unwrap(), (1, true));
        assert!(pending);
        assert!(driven.unwrap());
        assert_eq!(result.unwrap().unwrap(), 7);
    }

    #[test]
    fn send_admission_control_flush_does_not_wake_a_capacity_waiter() {
        let (mut member, core, _) = wake_test_member(false);
        core.st.lock().unwrap().send_win_conn = 0;
        fill_sender(&mut member);
        let (park_tx, park_rx) = mpsc::channel();
        Arc::get_mut(&mut member.shared).unwrap().wait_probe = Some(park_tx);
        member.set_nonblocking(false).unwrap();
        let (done_tx, done_rx) = mpsc::channel();
        let thread = thread::spawn(move || {
            let _ = done_tx.send(member.write(b"x"));
        });
        let parked = park_rx.recv_timeout(crate::testscale::dur_secs(1));
        emit(
            &mut core.st.lock().unwrap(),
            h2::PING,
            h2::FLAG_ACK,
            0,
            &[0; 8],
        );
        let (mut carrier, _) = crate::io_util::buffered_probe::carrier();
        let mut writer = PumpWriter::default();
        let control = writer.drive(&mut *carrier, &core);
        let extra_wake = park_rx.recv_timeout(crate::testscale::dur_ms(50));
        let still_waiting = done_rx.try_recv().is_err();
        grant_send_credit(&core);
        let data = writer.drive(&mut *carrier, &core);
        let done = done_rx.recv_timeout(crate::testscale::dur_secs(1));
        die(
            &core,
            &mut core.st.lock().unwrap(),
            "fixture cleanup",
            false,
        );
        thread.join().unwrap();
        assert_eq!(parked.unwrap(), (1, true));
        assert!(control.unwrap() && data.unwrap());
        assert!(still_waiting);
        assert_eq!(done.unwrap().unwrap(), 1);
        assert!(
            matches!(extra_wake, Err(mpsc::RecvTimeoutError::Timeout)),
            "control-only completion woke a writer without freeing quota: {extra_wake:?}"
        );
    }

    #[test]
    fn send_admission_flush_keeps_its_barrier_when_a_duplicate_writes_later() {
        let (mut member, core, _) = wake_test_member(false);
        member.write_all(b"first").unwrap();
        let first_end = core.st.lock().unwrap().egress.emitted;
        let (park_tx, park_rx) = mpsc::channel();
        Arc::get_mut(&mut member.shared).unwrap().wait_probe = Some(park_tx);
        member.set_nonblocking(false).unwrap();
        let mut flusher = member.dup().unwrap();
        let (done_tx, done_rx) = mpsc::channel();
        let thread = thread::spawn(move || {
            let _ = done_tx.send(flusher.flush());
        });
        let parked = park_rx.recv_timeout(crate::testscale::dur_secs(1));
        member.write_all(b"later").unwrap();
        let (mut carrier, probe) = crate::io_util::buffered_probe::carrier();
        probe.lock().unwrap().allowance = first_end as usize;
        let driven = PumpWriter::default().drive(&mut *carrier, &core);
        let result = done_rx.recv_timeout(crate::testscale::dur_secs(1));
        let later_pending = member.wants_write();
        die(
            &core,
            &mut core.st.lock().unwrap(),
            "fixture cleanup",
            false,
        );
        thread.join().unwrap();
        assert_eq!(parked.unwrap(), (1, true));
        assert!(driven.unwrap());
        result.unwrap().unwrap();
        assert!(
            later_pending,
            "the later write was deliberately not flushed"
        );
    }

    #[test]
    fn send_admission_end_waits_for_flush_and_is_emitted_once() {
        let (mut member, core, _) = wake_test_member(false);
        member.write_all(b"tail").unwrap();
        assert_eq!(
            member.shutdown_write().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert_eq!(
            member.shutdown_write().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let mut fds = Vec::new();
        member.poll_stream_set(&mut fds, false, true).unwrap();
        assert_eq!(crate::poller::poll(&mut fds, 10).unwrap(), 0);
        let (mut carrier, probe) = crate::io_util::buffered_probe::carrier();
        probe.lock().unwrap().flush_allowed = false;
        let mut writer = PumpWriter::default();
        writer.drive(&mut *carrier, &core).unwrap();
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 0);
        probe.lock().unwrap().flush_allowed = true;
        writer.drive(&mut *carrier, &core).unwrap();
        assert_eq!(crate::poller::poll(&mut fds, 100).unwrap(), 1);
        member.shutdown_write().unwrap();
        let wire = probe.lock().unwrap().delivered.clone();
        assert_eq!(
            frames(&wire)
                .iter()
                .filter(|f| f.0 == h2::DATA && f.1 & h2::FLAG_END_STREAM != 0)
                .count(),
            1
        );
    }

    fn queued_wakes(socket: &UdpSocket) -> usize {
        let mut count = 0;
        loop {
            crate::poller::poll_one(crate::poller::socket(socket), crate::poller::POLLIN, 20)
                .unwrap();
            match socket.recv(&mut [0u8; 8]) {
                Ok(1) => count += 1,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return count,
                other => panic!("unexpected wake datagram: {other:?}"),
            }
            assert!(count < 32, "unbounded wake burst");
        }
    }

    #[test]
    fn data_wake_coalesces_a_burst_and_rearms_after_reading() {
        for grpc in [false, true] {
            let (mut member, core, probe) = wake_test_member(grpc);
            {
                let mut state = core.st.lock().unwrap();
                for value in 0..8u8 {
                    let payload = vec![value; 4096];
                    let wire = if grpc { grpc_wrap(&payload) } else { payload };
                    deliver(&mut state, 1, &wire).unwrap();
                }
            }
            let mut half = vec![0u8; 16384];
            assert_eq!(member.read(&mut half).unwrap(), half.len());
            assert!(half
                .chunks_exact(4096)
                .enumerate()
                .all(|(i, p)| p.iter().all(|b| *b == i as u8)));
            let wakes = queued_wakes(&probe);
            eprintln!("H2_WAKE_PROBE grpc={grpc} deliveries=8 notifications={wakes}");
            assert_eq!(
                wakes, 1,
                "a nonempty ready queue needs one data notification"
            );
            assert_eq!(member.read(&mut half).unwrap(), half.len());
            assert!(half
                .chunks_exact(4096)
                .enumerate()
                .all(|(i, p)| p.iter().all(|b| *b == (i + 4) as u8)));
            {
                let mut state = core.st.lock().unwrap();
                let wire = if grpc {
                    grpc_wrap(b"next")
                } else {
                    b"next".to_vec()
                };
                deliver(&mut state, 1, &wire).unwrap();
            }
            assert_eq!(
                queued_wakes(&probe),
                1,
                "reading the queue empty rearms data readiness"
            );
            assert_eq!(member.read(&mut half).unwrap(), 4);
            assert_eq!(&half[..4], b"next");
            close_stream(&mut core.st.lock().unwrap(), 1);
            assert_eq!(queued_wakes(&probe), 1, "EOF must remain observable");
            assert_eq!(member.read(&mut half).unwrap(), 0);
        }
    }

    #[test]
    fn data_wake_failure_can_retry_with_an_already_nonempty_queue() {
        let (mut member, core, probe) = wake_test_member(false);
        {
            let mut state = core.st.lock().unwrap();
            // An unconnected UDP socket gives a deterministic send failure;
            // restoration models the next successful notification attempt.
            let broken = UdpSocket::bind("127.0.0.1:0").unwrap();
            let live = std::mem::replace(&mut state.slots.get_mut(&1).unwrap().wake, broken);
            deliver(&mut state, 1, b"first").unwrap();
            state.slots.get_mut(&1).unwrap().wake = live;
            deliver(&mut state, 1, b"second").unwrap();
        }
        assert_eq!(queued_wakes(&probe), 1);
        let mut buf = [0u8; 32];
        assert_eq!(member.read(&mut buf).unwrap(), 11);
        assert_eq!(&buf[..11], b"firstsecond");
    }

    struct BlockedReader {
        shared: Arc<StreamShared>,
        result: mpsc::Receiver<Result<Vec<u8>, io::ErrorKind>>,
        worker: Option<thread::JoinHandle<()>>,
    }

    impl BlockedReader {
        fn start(member: &H2MuxStream) -> Self {
            let mut reader = member.dup().unwrap();
            let (tx, result) = mpsc::channel();
            let worker = thread::spawn(move || {
                let mut data = [0u8; 8];
                let result = reader
                    .read(&mut data)
                    .map(|n| data[..n].to_vec())
                    .map_err(|e| e.kind());
                let _ = tx.send(result);
            });
            Self {
                shared: Arc::clone(&member.shared),
                result,
                worker: Some(worker),
            }
        }
    }

    impl Drop for BlockedReader {
        fn drop(&mut self) {
            // Cleanup must also work on the deliberately failing baseline.
            // Change the predicate under the same lock before forcing a wake.
            if let Some(slot) = self
                .shared
                .sess
                .core
                .st
                .lock()
                .unwrap()
                .slots
                .get_mut(&self.shared.conn)
            {
                slot.ended = true;
            }
            self.shared.test_wake_reader();
            if let Some(worker) = self.worker.take() {
                let _ = worker.join();
            }
        }
    }

    fn blocking_test_members(
        opened: bool,
    ) -> (
        Arc<H2MuxSession>,
        Vec<H2MuxStream>,
        mpsc::Receiver<(u32, bool)>,
    ) {
        let (_kick_rd, kick_wr) = crate::mux_cool::wake_pair().unwrap();
        let sess = Arc::new(H2MuxSession {
            core: Arc::new(Core {
                st: Mutex::new(st(false, false)),
                kick_wr,
            }),
        });
        let (probe, parked) = mpsc::channel();
        let mut members = Vec::new();
        for _ in 0..2 {
            let mut member = sess.open().unwrap();
            Arc::get_mut(&mut member.shared).unwrap().wait_probe = Some(probe.clone());
            if opened {
                member.write_all(b"request").unwrap();
            }
            members.push(member);
        }
        (sess, members, parked)
    }

    fn wait_for_readers(parked: &mpsc::Receiver<(u32, bool)>, count: usize) {
        let deadline = Instant::now() + crate::testscale::dur_secs(1);
        let mut waiting = std::collections::HashSet::new();
        while waiting.len() != count {
            let (id, asleep) = parked
                .recv_timeout(deadline.saturating_duration_since(Instant::now()))
                .unwrap();
            if asleep {
                waiting.insert(id);
            } else {
                waiting.remove(&id);
            }
        }
    }

    #[test]
    fn reader_signal_unopened_shutdown_wakes_a_parked_reader() {
        let (_sess, members, parked) = blocking_test_members(false);
        let reader = BlockedReader::start(&members[0]);
        wait_for_readers(&parked, 1);
        members[0].shutdown_write().unwrap();
        let result = reader.result.recv_timeout(crate::testscale::dur_ms(250));
        drop(reader);
        assert_eq!(
            result.unwrap(),
            Ok(Vec::new()),
            "removed member must become EOF without network traffic"
        );
    }

    #[test]
    fn send_admission_completion_does_not_wake_a_parked_reader() {
        let (sess, mut members, parked) = blocking_test_members(true);
        members[0].set_nonblocking(true).unwrap();
        sess.core.st.lock().unwrap().send_win_conn = 0;
        fill_sender(&mut members[0]);
        members[0].set_nonblocking(false).unwrap();
        let reader = BlockedReader::start(&members[0]);
        wait_for_readers(&parked, 1);
        let mut member = members[0].dup().unwrap();
        let (done_tx, done_rx) = mpsc::channel();
        let writer_thread = thread::spawn(move || {
            let _ = done_tx.send(member.write(b"x"));
        });
        let writer_parked = parked.recv_timeout(crate::testscale::dur_secs(1));
        grant_send_credit(&sess.core);
        let (mut carrier, _) = crate::io_util::buffered_probe::carrier();
        let driven = PumpWriter::default().drive(&mut *carrier, &sess.core);
        let written = done_rx.recv_timeout(crate::testscale::dur_secs(1));
        let woke = parked.recv_timeout(crate::testscale::dur_secs(1));
        let extra_wake = parked.recv_timeout(crate::testscale::dur_ms(50));
        // Always retire both real threads before asserting, including on a
        // failing implementation that wakes the reader or strands the writer.
        die(
            &sess.core,
            &mut sess.core.st.lock().unwrap(),
            "fixture cleanup",
            false,
        );
        writer_thread.join().unwrap();
        drop(reader);
        assert_eq!(writer_parked.unwrap(), (1, true));
        assert!(driven.unwrap());
        assert_eq!(written.unwrap().unwrap(), 1);
        assert_eq!(woke.unwrap(), (1, false));
        assert!(
            matches!(extra_wake, Err(mpsc::RecvTimeoutError::Timeout)),
            "write completion woke the independent reader: {extra_wake:?}"
        );
    }

    #[test]
    fn reader_signal_unopened_shutdown_notifies_a_nonblocking_member() {
        let (_sess, mut members, _parked) = blocking_test_members(false);
        members[0].set_nonblocking(true).unwrap();
        assert_eq!(
            members[0].read(&mut [0u8; 1]).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let probe = members[0].wake_rd.try_clone().unwrap();
        members[0].shutdown_write().unwrap();
        assert_eq!(
            queued_wakes(&probe),
            1,
            "removed slot must wake descriptor-driven readers"
        );
        assert_eq!(members[0].read(&mut [0u8; 1]).unwrap(), 0);
    }

    #[test]
    fn reader_signal_data_and_terminal_paths_reach_parked_members() {
        for terminal in 0..5 {
            let (sess, members, parked) = blocking_test_members(true);
            let first = BlockedReader::start(&members[0]);
            let second = BlockedReader::start(&members[1]);
            wait_for_readers(&parked, 2);
            if terminal == 0 {
                // The blocking signal must not depend on UDP wake delivery.
                sess.core.st.lock().unwrap().slots.get_mut(&1).unwrap().wake =
                    UdpSocket::bind("127.0.0.1:0").unwrap();
            }
            assert!(receive_bytes(&sess.core, &h2::frame(h2::DATA, 0, 1, b"A")));
            assert_eq!(
                first
                    .result
                    .recv_timeout(crate::testscale::dur_secs(1))
                    .unwrap(),
                Ok(b"A".to_vec())
            );
            assert!(matches!(
                second.result.try_recv(),
                Err(mpsc::TryRecvError::Empty)
            ));
            match terminal {
                0 => assert!(receive_bytes(
                    &sess.core,
                    &h2::frame(h2::DATA, h2::FLAG_END_STREAM, 3, b"")
                )),
                1 => assert!(receive_bytes(
                    &sess.core,
                    &h2::frame(h2::RST_STREAM, 0, 3, &[0; 4])
                )),
                2 => assert!(receive_bytes(
                    &sess.core,
                    &h2::frame(
                        h2::HEADERS,
                        h2::FLAG_END_HEADERS,
                        3,
                        &hpack::encode(&[(":status", "404")])
                    )
                )),
                3 => die(
                    &sess.core,
                    &mut sess.core.st.lock().unwrap(),
                    "test EOF",
                    true,
                ),
                _ => die(
                    &sess.core,
                    &mut sess.core.st.lock().unwrap(),
                    "test error",
                    false,
                ),
            }
            let result = second
                .result
                .recv_timeout(crate::testscale::dur_secs(1))
                .unwrap();
            assert_eq!(
                result,
                if terminal == 4 {
                    Err(io::ErrorKind::BrokenPipe)
                } else {
                    Ok(Vec::new())
                }
            );
        }
    }

    /// Parse a byte buffer into h2 frames.
    fn frames(buf: &[u8]) -> Vec<(u8, u8, u32, Vec<u8>)> {
        let mut cur = io::Cursor::new(buf);
        let mut out = Vec::new();
        while (cur.position() as usize) < buf.len() {
            out.push(h2::read_frame(&mut cur).unwrap());
        }
        out
    }

    fn node(kind: &str) -> Server {
        Server {
            kind: kind.into(),
            host: "127.0.0.1".into(),
            port: 1,
            ..Server::default()
        }
    }

    // -- gRPC framing -------------------------------------------------------

    #[test]
    fn grpc_wrap_is_the_binarys_field1_len_prefix() {
        // `00 || BE32(1 + varint + len) || 0A || varint(len) || payload`.
        let w = grpc_wrap(b"hi");
        assert_eq!(w, b"\x00\x00\x00\x00\x04\x0a\x02hi");
        // 0x80+ needs a two-byte varint.
        let w = grpc_wrap(&vec![7u8; 0x80]);
        assert_eq!(&w[..7], b"\x00\x00\x00\x00\x83\x0a\x80");
        assert_eq!(w[7], 0x01);
    }

    #[test]
    fn grpc_payload_cap_matches_sub_1001bab70_budget() {
        // budget<8 refuses; the varint-length step boundaries 0x80 / 0x4000 /
        // 0x200000 pick the wider wrap.
        assert_eq!(grpc_payload_cap(7), 0);
        assert_eq!(grpc_payload_cap(8), 1);
        // payload 127 = budget 134 (5+1+1+127).
        assert_eq!(grpc_payload_cap(134), 127);
        // payload 128 needs a 2-byte varint: wrap = 5+1+2+128 = 136 fits.
        assert_eq!(grpc_payload_cap(136), 128);
        assert_eq!(grpc_payload_cap(137), 129);
        // payload 0x4000 needs a 3-byte varint: wrap = 5+1+3+0x4000 = 0x4009.
        assert_eq!(grpc_payload_cap(0x4008), 0x3fff);
        assert_eq!(grpc_payload_cap(0x4009), 0x4000);
    }

    #[test]
    fn grpc_drain_accepts_split_messages() {
        let w = grpc_wrap(b"hello");
        let mut parser = GrpcParser::default();
        let mut out = VecDeque::new();
        // Once the envelope/tag/varint are known, native delivers each
        // available prefix rather than waiting for the complete message.
        let header = w.len() - b"hello".len();
        for (i, &b) in w.iter().enumerate() {
            parser.feed(&[b], &mut out).unwrap();
            assert_eq!(
                out.iter().copied().collect::<Vec<_>>(),
                b"hello"[..(i + 1).saturating_sub(header)]
            );
        }
        assert_eq!(&out.iter().copied().collect::<Vec<_>>(), b"hello");
    }

    #[test]
    fn grpc_core_streams_a_large_message_into_the_delivery_budget() {
        let mut state = st(true, false);
        add_slot(&mut state, 1);
        // One64MiB protobuf bytes field, with only its first16KiB present.
        // The native state7 delivers this prefix immediately; no64MiB
        // reassembly allocation is required before the member can read.
        let mut prefix = vec![0];
        prefix.extend_from_slice(&(64u32 * 1024 * 1024 + 5).to_be_bytes());
        prefix.extend_from_slice(&[0x0a, 0x80, 0x80, 0x80, 0x20]);
        prefix.extend_from_slice(&[0x5a; 16384]);
        deliver(&mut state, 1, &prefix).unwrap();
        assert_eq!(
            state.slots[&1].q.len(),
            16384,
            "deliver before the message ends"
        );
        assert_eq!(state.read_budget.consumed, 16384);
        assert_eq!(
            state.slots[&1].inbuf.capacity(),
            0,
            "no retained message copy"
        );
        for _ in 0..MUX_READ_WINDOW / 16384 {
            deliver(&mut state, 1, &[0x5a; 16384]).unwrap();
        }
        assert!(
            state.read_budget.paused,
            "incomplete gRPC cannot bypass the budget"
        );
        assert_eq!(state.read_budget.consumed, MUX_READ_WINDOW + 16384);
        assert_eq!(state.slots[&1].inbuf.capacity(), 0);
        assert!(state.slots[&1].q.iter().all(|b| *b == 0x5a));
    }

    #[test]
    fn grpc_core_delivers_all_hunks_in_one_message() {
        let mut state = st(true, false);
        add_slot(&mut state, 1);
        // Repeated protobuf field1: "ab", "cde" in one9B message.
        let wire = [
            0, 0, 0, 0, 9, 0x0a, 2, b'a', b'b', 0x0a, 3, b'c', b'd', b'e',
        ];
        deliver(&mut state, 1, &wire).unwrap();
        assert_eq!(
            state.slots[&1].q.iter().copied().collect::<Vec<_>>(),
            b"abcde"
        );
        assert_eq!(state.read_budget.consumed, 5);
    }

    #[test]
    fn grpc_core_skips_empty_messages_before_the_next_payload() {
        let mut state = st(true, false);
        add_slot(&mut state, 1);
        let wire = [0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0x0a, 1, b'x'];
        deliver(&mut state, 1, &wire).unwrap();
        assert_eq!(state.slots[&1].q.iter().copied().collect::<Vec<_>>(), b"x");
    }

    #[test]
    fn grpc_core_rejects_u64_payload_length_without_arithmetic_overflow() {
        let mut state = st(true, false);
        add_slot(&mut state, 1);
        // Valid64-bit varint, impossible length within its12B outer message.
        let mut wire = vec![0, 0, 0, 0, 12, 0x0a];
        wire.extend_from_slice(&[0xff; 9]);
        wire.extend_from_slice(&[1, b'x']);
        assert_eq!(
            deliver(&mut state, 1, &wire),
            Err("grpc chunk length less than payload length")
        );
        assert!(state.slots[&1].q.is_empty());
    }

    #[test]
    fn grpc_core_accounts_valid_prefix_before_rejecting_a_bad_suffix() {
        let mut state = st(true, false);
        add_slot(&mut state, 1);
        let mut wire = grpc_wrap(b"kept");
        wire.extend_from_slice(&[1, 0, 0, 0, 0]);
        assert_eq!(
            deliver(&mut state, 1, &wire),
            Err("grpc invalid compression identifier")
        );
        assert_eq!(
            state.slots[&1].q.iter().copied().collect::<Vec<_>>(),
            b"kept"
        );
        assert_eq!(
            state.read_budget.consumed, 4,
            "already delivered bytes still own budget"
        );
    }

    #[test]
    fn grpc_drain_flags_the_binarys_errors() {
        let mut out = VecDeque::new();
        // Nonzero compression byte.
        let bad = vec![1, 0, 0, 0, 3, 0x0a, 0x01, b'x'];
        assert_eq!(
            GrpcParser::default().feed(&bad, &mut out),
            Err("grpc invalid compression identifier")
        );
        // Wrong protobuf field tag.
        let bad = vec![0, 0, 0, 0, 3, 0x12, 0x01, b'x'];
        assert_eq!(
            GrpcParser::default().feed(&bad, &mut out),
            Err("grpc invalid field string type")
        );
        // mlen smaller than the declared payload.
        let bad = vec![0, 0, 0, 0, 3, 0x0a, 0x05, b'x'];
        assert_eq!(
            GrpcParser::default().feed(&bad, &mut out),
            Err("grpc chunk length less than payload length")
        );
        // Varint past the 64-bit ceiling (10 continuation bytes then more).
        let mut bad = vec![0, 0, 0, 0, 12, 0x0a];
        bad.extend_from_slice(&[0xff; 9]);
        bad.extend_from_slice(&[0x7f, 0x00]);
        assert_eq!(
            GrpcParser::default().feed(&bad, &mut out),
            Err("grpc binary.ReadUvarint: varint overflows a 64-bit integer")
        );
    }

    // -- padding ------------------------------------------------------------

    #[test]
    fn pad_record_round_trips_and_switches_off_after_eight() {
        let mut inb = Vec::new();
        let mut out = VecDeque::new();
        let mut seen = 0;
        // Eight wrapped records depad; byte-split feeds must not lose data.
        for i in 0..8u8 {
            let rec = pad_record(&[i; 3]);
            for &b in &rec {
                inb.push(b);
                pad_drain(&mut inb, &mut out, &mut seen);
            }
        }
        assert_eq!(out.len(), 24);
        // The ninth write's bytes pass through raw.
        inb.extend_from_slice(b"raw-tail");
        pad_drain(&mut inb, &mut out, &mut seen);
        assert_eq!(out.len(), 32);
    }

    #[test]
    fn pad_record_layout_is_len_padlen_payload_pad() {
        let rec = pad_record(b"ab");
        assert_eq!(&rec[..2], &[0, 2]);
        let pad = rec[2] as usize;
        assert_eq!(rec.len(), 3 + 2 + pad);
        assert_eq!(&rec[3..5], b"ab");
    }

    // -- headers / authority / path ----------------------------------------

    fn fields_map(srv: &Server) -> Vec<(String, String)> {
        request_fields(srv)
    }

    #[test]
    fn h2_request_fields_are_put_over_https() {
        let mut s = node("Vmess");
        s.obfs = "h2".into();
        s.path = "/tun|junk".into();
        let f = fields_map(&s);
        let get = |k: &str| f.iter().find(|(n, _)| n == k).map(|(_, v)| v.clone());
        assert_eq!(get(":method").as_deref(), Some("PUT"));
        assert_eq!(get(":scheme").as_deref(), Some("https"));
        // `HTTP2Path` plain-path arm — the raw `path` string verbatim: `|`
        // is neither stripped nor encoded; no `/` is forced.
        assert_eq!(get(":path").as_deref(), Some("/tun|junk"));
        // `HTTP2Authority` — h2 defaults obfsHost to www.example.com.
        assert_eq!(get(":authority").as_deref(), Some("www.example.com"));
        assert_eq!(get("accept-encoding").as_deref(), Some("identity"));
        assert!(get("user-agent").unwrap().contains("Safari"));
        assert!(get("content-type").is_none());
    }

    #[test]
    fn grpc_request_fields_carry_the_grpc_block() {
        let mut s = node("Vmess");
        s.obfs = "grpc".into();
        let f = fields_map(&s);
        let get = |k: &str| f.iter().find(|(n, _)| n == k).map(|(_, v)| v.clone());
        assert_eq!(get(":method").as_deref(), Some("POST"));
        assert_eq!(get("grpc-encoding").as_deref(), Some("identity"));
        assert_eq!(get("content-type").as_deref(), Some("application/grpc"));
        assert_eq!(get("te").as_deref(), Some("trailers"));
        // grpc's empty obfsHost falls through to peer, then host.
        assert_eq!(get(":authority").as_deref(), Some("127.0.0.1"));
    }

    #[test]
    fn authority_prefers_plugin_host_then_obfs_host_then_peer() {
        let mut s = node("Vmess");
        s.obfs = "grpc".into();
        s.peer = "peer.example".into();
        s.obfs_param = r#"{"host":"obfs.example"}"#.into();
        assert_eq!(authority(&s), "obfs.example");
        s.plugin = "v2ray-plugin".into();
        s.plugin_param = r#"{"mode":"grpc","host":"plugin.example","serviceName":"S"}"#.into();
        assert_eq!(authority(&s), "plugin.example");
        assert_eq!(request_path(&s), "/S/Tun");
        s.plugin_param = r#"{"mode":"grpc"}"#.into();
        s.plugin = "v2ray-plugin".into();
        // Empty service name keeps the `//Tun` shape.
        assert_eq!(request_path(&s), "//Tun");
        s.plugin = String::new();
        s.obfs_param = String::new();
        assert_eq!(authority(&s), "peer.example");
    }

    /// `HTTP2Authority`/`HTTP2Path` plugin arms gate on `supportsPlugin`
    /// (the five-name plugin table) — an unknown/absent plugin name leaves
    /// `pluginParam` unread, and a supported plugin reads `path` for every
    /// non-grpc mode, `mode` key present or not.
    #[test]
    fn http2_plugin_arms_gate_on_supports_plugin() {
        let mut s = node("Vmess");
        s.peer = "peer.example".into();
        s.path = "svc".into();
        // `plugin="none"` (post-upgrade) is not a supported plugin.
        s.obfs = "grpc".into();
        s.plugin = "none".into();
        s.plugin_param =
            r#"{"host":"plugin.example","path":"/pp","mode":"grpc","serviceName":"S"}"#.into();
        assert_eq!(authority(&s), "peer.example");
        assert_eq!(request_path(&s), "/svc/Tun");
        // Supported plugin, no `mode` — `pluginParam["path"]` verbatim.
        s.plugin = "v2ray-plugin".into();
        s.plugin_param = r#"{"path":"/pp"}"#.into();
        assert_eq!(request_path(&s), "/pp");
    }

    /// `HTTP2Path` — `obfs=grpc` without a plugin treats `path` as the
    /// service name: bare → `/{name}/Tun`, empty/`/` → `//Tun`,
    /// `/`-prefixed → literal path with a `|tail` cut in the last segment.
    /// Every result is `escapedURLPath`-encoded.
    #[test]
    fn grpc_path_uses_service_name_semantics() {
        let mut s = node("Vmess");
        s.obfs = "grpc".into();
        assert_eq!(request_path(&s), "//Tun");
        s.path = "svc".into();
        assert_eq!(request_path(&s), "/svc/Tun");
        s.path = "svc name".into();
        assert_eq!(request_path(&s), "/svc%20name/Tun");
        s.path = "/pkg.Svc/Stream|junk".into();
        assert_eq!(request_path(&s), "/pkg.Svc/Stream");
        // `|` outside the last segment survives the strip, then encodes.
        s.path = "/a|b/c".into();
        assert_eq!(request_path(&s), "/a%7Cb/c");
        // The non-grpc path arm takes the value verbatim — unescaped, never
        // `/`-forced, never `|`-stripped.
        s.obfs = "h2".into();
        s.path = "raw|keep".into();
        assert_eq!(request_path(&s), "raw|keep");
    }

    #[test]
    fn custom_obfs_headers_append_after_the_standard_block() {
        let mut s = node("Vmess");
        s.obfs = "h2".into();
        s.obfs_param = r#"{"headers":{"X-Mark":"9"},"host":"h.example"}"#.into();
        let f = fields_map(&s);
        assert_eq!(
            f.iter()
                .find(|(k, _)| k.eq_ignore_ascii_case("x-mark"))
                .map(|(_, v)| v.as_str()),
            Some("9")
        );
        assert_eq!(authority(&s), "h.example");
    }

    // -- session state machine ----------------------------------------------

    #[test]
    fn first_write_submits_headers_then_data() {
        let mut s = st(false, false);
        s.fields = vec![(":method".into(), "PUT".into())];
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"ping").unwrap();
        let f = frames(&s.out);
        assert_eq!(f[0].0, h2::HEADERS);
        assert_eq!(f[0].2, 1); // first client stream id
        assert_eq!(f[1].0, h2::DATA);
        assert_eq!(f[1].2, 1);
        assert_eq!(f[1].3, b"ping");
        // Second write rides the same stream without new headers.
        s.out.clear();
        member_write_locked(&mut s, 1, b"pong").unwrap();
        let f = frames(&s.out);
        assert_eq!(f.len(), 1);
        assert_eq!(f[0].3, b"pong");
        assert_eq!(s.reuse_times, 1);
    }

    #[test]
    fn concurrent_members_get_distinct_streams_in_order() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        add_slot(&mut s, 2);
        member_write_locked(&mut s, 1, b"a").unwrap();
        member_write_locked(&mut s, 2, b"b").unwrap();
        let f = frames(&s.out);
        let sids: Vec<u32> = f.iter().map(|x| x.2).collect();
        assert_eq!(sids, [1, 1, 3, 3]); // odd client stream ids
                                        // `bufferList` FIFO: conn 1's second write lands after conn 2's
                                        // first but stays on its own stream.
        member_write_locked(&mut s, 1, b"a2").unwrap();
        let tail = frames(&s.out);
        let last = tail.last().unwrap();
        assert_eq!(last.2, 1);
        assert_eq!(last.3, b"a2");
    }

    #[test]
    fn grpc_member_payloads_wrap_per_frame() {
        let mut s = st(true, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"hello").unwrap();
        let f = frames(&s.out);
        assert_eq!(f[1].3, grpc_wrap(b"hello"));
    }

    #[test]
    fn window_update_resumes_a_starved_send() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, &vec![9u8; 100]).unwrap();
        // Consume the whole conn window — the next write must wait.
        s.send_win_conn = 0;
        s.out.clear();
        member_write_locked(&mut s, 1, b"tail").unwrap();
        assert!(s.out.is_empty(), "starved send emitted bytes anyway");
        // A conn-level WINDOW_UPDATE drains the pending item.
        handle_frame(&mut s, h2::WINDOW_UPDATE, 0, 0, &4u32.to_be_bytes()).unwrap();
        let new = frames(&s.out);
        assert_eq!(new.len(), 1);
        assert_eq!(new[0].3, b"tail");
    }

    #[test]
    fn initial_connection_credit_is_shared_across_members() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        add_slot(&mut s, 2);
        // Admission can accept a prefix. Keep the original 80,000-byte
        // workload, retrying only the unaccepted suffix as Write requires.
        for (conn, byte) in [(1, 1), (2, 2)] {
            let data = vec![byte; 40_000];
            let mut off = 0;
            while off < data.len() {
                let n = member_write_locked(&mut s, conn, &data[off..]).unwrap();
                assert!(n > 0);
                off += n;
            }
        }
        let sent: usize = frames(&s.out)
            .iter()
            .filter(|f| f.0 == h2::DATA)
            .map(|f| f.3.len())
            .sum();
        assert_eq!(
            sent, 65_535,
            "local receive credit cannot fund outgoing DATA"
        );
        s.out.clear();
        handle_frame(&mut s, h2::WINDOW_UPDATE, 0, 0, &20_000u32.to_be_bytes()).unwrap();
        let resumed: usize = frames(&s.out)
            .iter()
            .filter(|f| f.0 == h2::DATA)
            .map(|f| f.3.len())
            .sum();
        assert_eq!(sent + resumed, 80_000);
    }

    fn ready_stream_bypasses_a_blocked_member(grpc: bool) {
        let mut state = st(grpc, false);
        add_slot(&mut state, 1);
        add_slot(&mut state, 2);
        submit_headers(&mut state, 1);
        submit_headers(&mut state, 2);
        state.out.clear();
        state.slots.get_mut(&1).unwrap().send_win = 0;
        member_write_locked(&mut state, 1, b"first").unwrap();
        member_write_locked(&mut state, 1, b"second").unwrap();
        member_write_locked(&mut state, 2, b"other").unwrap();
        let sent = frames(&state.out);
        let expected = if grpc {
            grpc_wrap(b"other")
        } else {
            b"other".to_vec()
        };
        assert_eq!(
            sent,
            vec![(h2::DATA, 0, 3, expected)],
            "one blocked stream must not stop a ready sibling"
        );
        state.out.clear();
        handle_frame(&mut state, h2::WINDOW_UPDATE, 0, 1, &64u32.to_be_bytes()).unwrap();
        let expected = [b"first".as_slice(), b"second".as_slice()]
            .map(|p| (h2::DATA, 0, 1, if grpc { grpc_wrap(p) } else { p.to_vec() }));
        assert_eq!(
            frames(&state.out),
            expected,
            "the resumed member preserves its own write order"
        );
        assert!(state.order.is_empty());
    }

    #[test]
    fn send_schedule_raw_stream_window_does_not_block_a_sibling() {
        ready_stream_bypasses_a_blocked_member(false);
    }

    #[test]
    fn send_schedule_grpc_stream_window_does_not_block_a_sibling() {
        ready_stream_bypasses_a_blocked_member(true);
    }

    #[test]
    fn send_schedule_empty_end_stream_does_not_wait_for_data_credit() {
        for empty_write in [false, true] {
            let mut state = st(false, false);
            add_slot(&mut state, 1);
            add_slot(&mut state, 2);
            submit_headers(&mut state, 1);
            submit_headers(&mut state, 2);
            state.out.clear();
            state.send_win_conn = 0;
            member_write_locked(&mut state, 1, b"blocked").unwrap();
            let mut expected = Vec::new();
            if empty_write {
                member_write_locked(&mut state, 2, b"").unwrap();
                expected.push((h2::DATA, 0, 3, Vec::new()));
            }
            assert!(close_member_locked(&mut state, 2, false));
            expected.push((h2::DATA, h2::FLAG_END_STREAM, 3, Vec::new()));
            assert_eq!(frames(&state.out), expected);
            assert_eq!(
                state.slots[&1].sendq.len(),
                1,
                "blocked payload remains owned"
            );
        }
    }

    #[test]
    fn send_schedule_index_is_bounded_by_active_members() {
        let mut state = st(false, false);
        add_slot(&mut state, 1);
        submit_headers(&mut state, 1);
        state.out.clear();
        state.slots.get_mut(&1).unwrap().send_win = 0;
        for _ in 0..1024 {
            member_write_locked(&mut state, 1, b"x").unwrap();
        }
        assert_eq!(
            state.order.len(),
            1,
            "blocked-write scheduling must not scan one duplicate entry per payload"
        );
        handle_frame(&mut state, h2::WINDOW_UPDATE, 0, 1, &1024u32.to_be_bytes()).unwrap();
        let bytes: Vec<_> = frames(&state.out)
            .into_iter()
            .flat_map(|(_, _, _, p)| p)
            .collect();
        assert_eq!(bytes, vec![b'x'; 1024]);
        assert!(state.order.is_empty());
    }

    fn peer_setting(id: u16, value: u32) -> Vec<u8> {
        [id.to_be_bytes().as_slice(), value.to_be_bytes().as_slice()].concat()
    }

    fn settings_resume_queued_members(grpc: bool) {
        let mut s = st(grpc, false);
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 0)).unwrap();
        add_slot(&mut s, 1);
        add_slot(&mut s, 2);
        member_write_locked(&mut s, 1, b"first").unwrap();
        member_write_locked(&mut s, 1, b"second").unwrap();
        member_write_locked(&mut s, 2, b"other").unwrap();
        assert!(frames(&s.out).iter().all(|frame| frame.0 != h2::DATA));
        s.out.clear();
        // No new member write or WINDOW_UPDATE follows this SETTINGS.
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 128)).unwrap();
        let mut expected = vec![(h2::SETTINGS, h2::FLAG_ACK, 0, Vec::new())];
        for (sid, data) in [(1, &b"first"[..]), (3, &b"other"[..]), (1, &b"second"[..])] {
            expected.push((
                h2::DATA,
                0,
                sid,
                if grpc { grpc_wrap(data) } else { data.to_vec() },
            ));
        }
        assert_eq!(
            frames(&s.out),
            expected,
            "ACK is followed by eligible stream data"
        );
        assert!(s.order.is_empty());
    }

    #[test]
    fn send_window_settings_resume_raw_members() {
        settings_resume_queued_members(false);
    }

    #[test]
    fn send_window_settings_resume_grpc_members() {
        settings_resume_queued_members(true);
    }

    #[test]
    fn send_window_settings_preserve_negative_credit_then_resume() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"sent").unwrap();
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 0)).unwrap();
        assert_eq!(s.slots[&1].send_win, -4);
        s.out.clear();
        member_write_locked(&mut s, 1, b"later").unwrap();
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 4)).unwrap();
        assert_eq!(s.slots[&1].send_win, 0);
        assert!(frames(&s.out).iter().all(|frame| frame.0 == h2::SETTINGS));
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 9)).unwrap();
        assert_eq!(
            frames(&s.out).last(),
            Some(&(h2::DATA, 0, 1, b"later".to_vec()))
        );
        assert_eq!(s.slots[&1].send_win, 0);
        assert_eq!(
            s.send_win_conn,
            65_535 - 9,
            "SETTINGS never grants connection credit"
        );
    }

    #[test]
    fn send_window_settings_reject_out_of_range_values() {
        for (id, value) in [(4, 0x8000_0000), (5, 0), (5, 16_383), (5, 0x0100_0000)] {
            let mut s = st(false, false);
            assert!(handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(id, value)).is_err());
            assert_eq!((s.peer_init_win, s.peer_max_frame), (65_535, 16_384));
            assert!(s.out.is_empty(), "invalid settings cannot be acknowledged");
        }
    }

    #[test]
    fn send_window_settings_reject_live_window_overflow() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        submit_headers(&mut s, 1);
        s.slots.get_mut(&1).unwrap().send_win = 0x7fff_ffff;
        s.out.clear();
        assert!(handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 65_536)).is_err());
        assert_eq!(s.slots[&1].send_win, 0x7fff_ffff);
        assert_eq!(s.peer_init_win, 65_535);
        assert!(s.out.is_empty());
    }

    #[test]
    fn send_window_settings_validate_frame_boundaries() {
        for (flags, sid, payload) in [
            (0, 1, Vec::new()),
            (0, 0, vec![0]),
            (h2::FLAG_ACK, 0, peer_setting(4, 123)),
        ] {
            let mut s = st(false, false);
            assert!(handle_frame(&mut s, h2::SETTINGS, flags, sid, &payload).is_err());
            assert!(s.out.is_empty());
        }
    }

    #[test]
    fn settings_initial_window_shifts_live_streams() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"x").unwrap();
        // Peer advertises a bigger stream window — delta applies to the
        // already-open stream.
        let mut iv = Vec::new();
        iv.extend_from_slice(&4u16.to_be_bytes());
        iv.extend_from_slice(&(70_000u32).to_be_bytes());
        s.out.clear();
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &iv).unwrap();
        // The earlier one-byte DATA already consumed one window unit.
        assert_eq!(s.slots.get(&1).unwrap().send_win, 70_000 - 1);
        assert_eq!(s.peer_init_win, 70_000);
        // The ack went out.
        assert_eq!(frames(&s.out)[0].0, h2::SETTINGS);
        assert_eq!(frames(&s.out)[0].1, h2::FLAG_ACK);
    }

    #[test]
    fn send_window_settings_ignore_closed_members_and_unknown_ids() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        submit_headers(&mut s, 1);
        s.slots.get_mut(&1).unwrap().send_win = i32::MAX as i64;
        close_stream(&mut s, 1);
        add_slot(&mut s, 2);
        submit_headers(&mut s, 2);
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(4, 65_536)).unwrap();
        assert_eq!(s.slots[&1].send_win, i32::MAX as i64);
        assert_eq!(s.slots[&2].send_win, 65_536);
        handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(0x1234, u32::MAX)).unwrap();
        for size in [16_384, 0x00ff_ffff] {
            handle_frame(&mut s, h2::SETTINGS, 0, 0, &peer_setting(5, size)).unwrap();
            assert_eq!(s.peer_max_frame, size as u64);
        }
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
                let mut state = st(false, false);
                add_slot(&mut state, 1);
                member_write_locked(&mut state, 1, b"request").unwrap();
                let before = (state.send_win_conn, state.slots[&1].send_win);
                assert!(
                    handle_frame(&mut state, h2::WINDOW_UPDATE, 0, sid, &body).is_err(),
                    "sid={sid} body={body:?}"
                );
                assert_eq!((state.send_win_conn, state.slots[&1].send_win), before);
            }
        }
    }

    #[test]
    fn receive_flow_rejects_idle_window_update_and_ignores_closed_stream() {
        let mut state = st(false, false);
        add_slot(&mut state, 1);
        member_write_locked(&mut state, 1, b"request").unwrap();
        assert!(handle_frame(&mut state, h2::WINDOW_UPDATE, 0, 3, &1u32.to_be_bytes()).is_err());
        close_stream(&mut state, 1);
        handle_frame(&mut state, h2::WINDOW_UPDATE, 0, 1, &0u32.to_be_bytes()).unwrap();
    }

    #[test]
    fn receive_flow_rejects_bad_padding_without_delivering_payload() {
        for typ in [h2::DATA, h2::HEADERS] {
            for payload in [vec![], vec![2, 0]] {
                let mut state = st(false, false);
                add_slot(&mut state, 1);
                member_write_locked(&mut state, 1, b"request").unwrap();
                assert!(handle_frame(
                    &mut state,
                    typ,
                    h2::FLAG_PADDED | h2::FLAG_END_HEADERS,
                    1,
                    &payload
                )
                .is_err());
                assert!(state.slots[&1].q.is_empty());
            }
        }
    }

    #[test]
    fn receive_flow_batches_credit_at_the_native_half_window() {
        let mut state = st(false, false);
        add_slot(&mut state, 1);
        member_write_locked(&mut state, 1, b"request").unwrap();
        let emitted = state.egress.emitted;
        confirm_writes(&mut state, emitted);
        state.out.clear();
        let mut updates = Vec::new();
        for index in 1..=130 {
            handle_frame(&mut state, h2::DATA, 0, 1, &[0x5a; 16384]).unwrap();
            state.slots.get_mut(&1).unwrap().q.clear();
            state.read_budget.ack(16384);
            if index < 128 {
                assert!(state.out.is_empty(), "premature update at frame {index}");
            }
            updates.extend(frames(&state.out).into_iter().map(|(typ, _, sid, body)| {
                assert_eq!(typ, h2::WINDOW_UPDATE);
                (sid, u32::from_be_bytes(body.try_into().unwrap()))
            }));
            state.out.clear();
            let emitted = state.egress.emitted;
            confirm_writes(&mut state, emitted);
        }
        assert_eq!(updates, [(1, 2097152), (0, 2129920)]);
    }

    #[test]
    fn receive_flow_counts_padding_and_terminal_connection_bytes() {
        let mut state = st(false, false);
        add_slot(&mut state, 1);
        member_write_locked(&mut state, 1, b"request").unwrap();
        state.out.clear();
        let mut padded = vec![0x5a; 2097152];
        padded[0] = 255;
        handle_frame(&mut state, h2::DATA, h2::FLAG_PADDED, 1, &padded).unwrap();
        assert_eq!(state.slots[&1].q.len(), padded.len() - 256);
        let updates = frames(&state.out);
        assert_eq!(
            updates,
            [(h2::WINDOW_UPDATE, 0, 1, 2097152u32.to_be_bytes().to_vec())]
        );
        handle_frame(
            &mut state,
            h2::DATA,
            h2::FLAG_END_STREAM,
            1,
            &vec![0x66; 32767],
        )
        .unwrap();
        assert_eq!(
            frames(&state.out)[1],
            (h2::WINDOW_UPDATE, 0, 0, 2129919u32.to_be_bytes().to_vec())
        );
        assert!(state.slots[&1].ended);
    }

    #[test]
    fn receive_flow_delivers_data_before_the_frame_is_complete() {
        let (_member, core, _wake) = wake_test_member(false);
        let wire = h2::frame(h2::DATA, h2::FLAG_END_STREAM, 1, &vec![0x5a; 32768]);
        assert!(receive_bytes(&core, &wire[..109]));
        let (received, ended) = {
            let state = core.st.lock().unwrap();
            (state.slots[&1].q.len(), state.slots[&1].ended)
        };
        assert_eq!(received, 100);
        assert!(!ended);
        assert!(receive_bytes(&core, &wire[109..]));
        let (received, ended) = {
            let state = core.st.lock().unwrap();
            (state.slots[&1].q.len(), state.slots[&1].ended)
        };
        assert_eq!(received, 32768);
        assert!(ended);
    }

    #[test]
    fn receive_flow_rejects_invalid_control_header_before_buffering_body() {
        let (_member, core, _wake) = wake_test_member(false);
        assert!(!receive_bytes(
            &core,
            &[0xff, 0xff, 0xff, h2::PING, 0, 0, 0, 0, 0]
        ));
    }

    #[test]
    fn receive_flow_continuation_requires_an_uninterrupted_header_block() {
        let (_member, core, _wake) = wake_test_member(false);
        assert!(!receive_bytes(
            &core,
            &h2::frame(h2::CONTINUATION, h2::FLAG_END_HEADERS, 1, b"\x88")
        ));
        let (_member2, core2, _wake2) = wake_test_member(false);
        assert!(receive_bytes(&core2, &h2::frame(h2::HEADERS, 0, 1, &[])));
        assert!(!receive_bytes(&core2, &h2::frame(h2::PING, 0, 0, &[0; 8])));
    }

    #[test]
    fn receive_flow_data_batch_needs_no_intermediate_allocations() {
        let (_member, core, _wake) = wake_test_member(false);
        let wire = h2::frame(h2::DATA, 0, 1, &[0x5a; 128]).repeat(64);
        core.st
            .lock()
            .unwrap()
            .slots
            .get_mut(&1)
            .unwrap()
            .q
            .reserve(8192);
        let before = crate::alloc_count::count();
        assert!(receive_bytes(&core, &wire));
        assert_eq!(crate::alloc_count::count() - before, 0);
        assert_eq!(core.st.lock().unwrap().slots[&1].q.len(), 8192);
    }

    #[test]
    fn receive_flow_pump_sends_goaway_and_delivers_a_valid_prefix_before_error() {
        let (mut member, core, _wake) = wake_test_member(false);
        member.set_nonblocking(false).unwrap();
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let client = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        client.set_nonblocking(true).unwrap();
        let io = TcpStreamBox::new(client);
        io.set_nonblocking(true).unwrap();
        let (mut peer, _) = listener.accept().unwrap();
        peer.set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let (kick_rd, _kick_wr) = crate::mux_cool::wake_pair().unwrap();
        let pump_core = Arc::clone(&core);
        let task = std::thread::spawn(move || pump(Box::new(io), kick_rd, pump_core));
        let mut wire = h2::frame(h2::DATA, 0, 1, b"prefix");
        wire.extend(h2::frame(
            h2::WINDOW_UPDATE,
            0,
            1,
            &0x7fff_ffffu32.to_be_bytes(),
        ));
        peer.write_all(&wire).unwrap();
        let response = h2::read_frame(&mut peer).unwrap();
        let mut body = [0; 6];
        let prefix = member.read_exact(&mut body);
        let error = member.read(&mut [0; 1]);
        task.join().unwrap();
        assert_eq!(
            response,
            (
                h2::GOAWAY,
                0,
                0,
                [0u32.to_be_bytes(), 3u32.to_be_bytes()].concat()
            )
        );
        prefix.unwrap();
        assert_eq!(&body, b"prefix");
        assert!(error.is_err());
    }

    #[test]
    fn receive_flow_pump_reports_truncated_data_after_delivering_received_bytes() {
        let (mut member, core, _wake) = wake_test_member(false);
        member.set_nonblocking(false).unwrap();
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let client = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        client.set_nonblocking(true).unwrap();
        let io = TcpStreamBox::new(client);
        io.set_nonblocking(true).unwrap();
        let (mut peer, _) = listener.accept().unwrap();
        let (kick_rd, _kick_wr) = crate::mux_cool::wake_pair().unwrap();
        let pump_core = Arc::clone(&core);
        let task = std::thread::spawn(move || pump(Box::new(io), kick_rd, pump_core));
        let wire = h2::frame(h2::DATA, h2::FLAG_END_STREAM, 1, b"unfinished");
        peer.write_all(&wire[..12]).unwrap();
        peer.shutdown(std::net::Shutdown::Write).unwrap();
        let mut body = [0; 3];
        let prefix = member.read_exact(&mut body);
        let error = member.read(&mut [0; 1]);
        task.join().unwrap();
        prefix.unwrap();
        assert_eq!(&body, b"unf");
        assert!(error.is_err());
    }

    #[test]
    fn status_200_passes_and_other_codes_end_the_member() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        add_slot(&mut s, 2);
        member_write_locked(&mut s, 1, b"a").unwrap();
        member_write_locked(&mut s, 2, b"b").unwrap();
        let ok = hpack::encode(&[(":status", "200")]);
        let no = hpack::encode(&[(":status", "404")]);
        handle_frame(&mut s, h2::HEADERS, h2::FLAG_END_HEADERS, 1, &ok).unwrap();
        assert!(!s.slots.get(&1).unwrap().ended);
        handle_frame(&mut s, h2::HEADERS, h2::FLAG_END_HEADERS, 3, &no).unwrap();
        assert!(s.slots.get(&2).unwrap().ended);
        // A member whose status failed refuses further writes.
        assert!(member_write_locked(&mut s, 2, b"c").is_err());
    }

    #[test]
    fn data_routes_to_its_member_and_end_stream_ends_it() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        add_slot(&mut s, 2);
        member_write_locked(&mut s, 1, b"a").unwrap();
        member_write_locked(&mut s, 2, b"b").unwrap();
        s.out.clear();
        handle_frame(&mut s, h2::DATA, 0, 3, b"for-two").unwrap();
        // The conn-level and stream-level credits went out for the payload.
        let f = frames(&s.out);
        assert!(f.iter().all(|(t, _, _, _)| *t == h2::WINDOW_UPDATE));
        assert_eq!(
            s.slots
                .get(&2)
                .unwrap()
                .q
                .iter()
                .copied()
                .collect::<Vec<_>>(),
            b"for-two"
        );
        assert!(s.slots.get(&1).unwrap().q.is_empty());
        handle_frame(&mut s, h2::DATA, h2::FLAG_END_STREAM, 3, &[]).unwrap();
        assert!(s.slots.get(&2).unwrap().ended);
        // The stream's map entry is gone; a stray frame on it is dropped.
        assert!(!s.h2map.contains_key(&3));
    }

    /// A length-0 DATA (the peer's trailing END_STREAM) credits nothing — a
    /// WINDOW_UPDATE with increment 0 is a connection PROTOCOL_ERROR.
    #[test]
    fn empty_data_emits_no_window_update() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"a").unwrap();
        s.out.clear();
        handle_frame(&mut s, h2::DATA, h2::FLAG_END_STREAM, 1, &[]).unwrap();
        assert!(s.out.is_empty());
        assert!(s.slots.get(&1).unwrap().ended);
    }

    #[test]
    fn rst_stream_ends_the_member() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"a").unwrap();
        handle_frame(&mut s, h2::RST_STREAM, 0, 1, &8u32.to_be_bytes()).unwrap();
        assert!(s.slots.get(&1).unwrap().ended);
    }

    #[test]
    fn close_member_emits_end_stream_once() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"a").unwrap();
        s.out.clear();
        assert!(close_member_locked(&mut s, 1, false));
        let f = frames(&s.out);
        assert_eq!(f.len(), 1);
        assert_eq!(f[0].0, h2::DATA);
        assert_eq!(f[0].1, h2::FLAG_END_STREAM);
        assert!(f[0].3.is_empty());
        assert!(!close_member_locked(&mut s, 1, false));
        // A member closed before its first write leaves no stream at all.
        add_slot(&mut s, 2);
        assert!(!close_member_locked(&mut s, 2, true));
        assert!(!s.slots.contains_key(&2));
    }

    #[test]
    fn detached_member_still_counts_until_the_stream_closes() {
        let mut s = st(false, false);
        add_slot(&mut s, 1);
        member_write_locked(&mut s, 1, b"a").unwrap();
        close_member_locked(&mut s, 1, true);
        assert!(s.slots.contains_key(&1)); // `streamIds` keeps it
        assert!(s.slots.get(&1).unwrap().detached);
        // Peer closes the stream → the slot frees.
        handle_frame(&mut s, h2::DATA, h2::FLAG_END_STREAM, 1, &[]).unwrap();
        assert!(!s.slots.contains_key(&1));
    }

    #[test]
    fn full_after_seven_live_streams() {
        let mut s = st(false, false);
        for c in 1..=7 {
            add_slot(&mut s, c);
        }
        assert!(s.slots.len() <= 7);
        add_slot(&mut s, 8);
        // `isFull` counts `streamIds` — 8 members means full.
        assert!(s.slots.len() > 7);
    }

    // -- live loopback ------------------------------------------------------

    /// A minimal h2 server: consumes the preface + SETTINGS, answers every
    /// HEADERS with `:status`, echoes DATA payloads verbatim, and mirrors
    /// END_STREAM. After `max_datas` DATA frames (`0` = never) it sends a
    /// clean FIN (`shutdown(Write)`) and keeps draining until the client
    /// hangs up — a full close would RST the client's in-flight credits.
    /// Logs what it saw on a channel for assertions.
    fn echo_peer(
        status: &'static str,
        max_datas: usize,
        saw: mpsc::Sender<(u8, u32, Vec<u8>)>,
    ) -> (u16, thread::JoinHandle<()>) {
        fn send_or_closed(socket: &mut TcpStream, data: &[u8]) -> bool {
            match socket.write_all(data) {
                Ok(()) => true,
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::BrokenPipe
                            | io::ErrorKind::ConnectionAborted
                            | io::ErrorKind::ConnectionReset
                            | io::ErrorKind::WriteZero
                    ) =>
                {
                    false
                }
                Err(e) => panic!("h2 fixture write: {e}"),
            }
        }
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let h = thread::spawn(move || {
            let (mut c, _) = l.accept().unwrap();
            c.set_read_timeout(Some(crate::testscale::dur_secs(5)))
                .unwrap();
            c.set_write_timeout(Some(crate::testscale::dur_secs(5)))
                .unwrap();
            let mut pre = [0u8; 24];
            c.read_exact(&mut pre).unwrap();
            assert_eq!(&pre, h2::PREFACE);
            // Client SETTINGS must lead; answer ours + read on.
            let (t, _, _, _) = h2::read_frame(&mut c).unwrap();
            assert_eq!(t, h2::SETTINGS);
            if !send_or_closed(&mut c, &h2::frame(h2::SETTINGS, 0, 0, &[])) {
                return;
            }
            let mut dec = hpack::Decoder::new();
            let mut datas = 0usize;
            let mut fin_sent = false;
            loop {
                let (typ, flags, sid, payload) = match h2::read_frame(&mut c) {
                    Ok(f) => f,
                    Err(_) => return, // client went away
                };
                match typ {
                    h2::SETTINGS if flags & h2::FLAG_ACK == 0 => {
                        if !fin_sent
                            && !send_or_closed(
                                &mut c,
                                &h2::frame(h2::SETTINGS, h2::FLAG_ACK, 0, &[]),
                            )
                        {
                            return;
                        }
                    }
                    h2::HEADERS => {
                        let _ = dec.decode(&payload).unwrap();
                        let block = hpack::encode(&[(":status", status)]);
                        if !fin_sent
                            && !send_or_closed(
                                &mut c,
                                &h2::frame(h2::HEADERS, h2::FLAG_END_HEADERS, sid, &block),
                            )
                        {
                            return;
                        }
                        let _ = saw.send((typ, sid, payload));
                    }
                    h2::DATA => {
                        if !fin_sent
                            && !send_or_closed(&mut c, &h2::frame(h2::DATA, 0, sid, &payload))
                        {
                            return;
                        }
                        if !fin_sent && flags & h2::FLAG_END_STREAM != 0 {
                            // Final-owner cancellation may race this reply.
                            // It closes the real transport; it is not a
                            // fixture panic or evidence that the pump leaked.
                            if !send_or_closed(
                                &mut c,
                                &h2::frame(h2::DATA, h2::FLAG_END_STREAM, sid, &[]),
                            ) {
                                return;
                            }
                        }
                        let _ = saw.send((typ, sid, payload));
                        datas += 1;
                        if !fin_sent && max_datas != 0 && datas >= max_datas {
                            // FIN the peer→client half only — the client sees
                            // a clean EOF while its own writes still land.
                            let _ = c.shutdown(std::net::Shutdown::Write);
                            fin_sent = true;
                        }
                    }
                    _ => {}
                }
            }
        });
        (port, h)
    }

    fn live_srv(obfs: &str, port: u16) -> Server {
        let mut s = node("Vmess");
        s.port = port;
        s.obfs = obfs.into();
        s
    }

    #[test]
    fn session_multiplexes_two_members_over_one_socket() {
        let (tx, rx) = mpsc::channel();
        let (port, _h) = echo_peer("200", 0, tx);
        let srv = live_srv("h2", port);
        // A configured `connect` always TLSs (the session's
        // `tlsSettingsForTcpSocket:` never answers empty). The plaintext
        // loopback models the *promoted* socket: `chain_leg_tls` is off
        // for a `Vmess` `obfs=h2` node without `tls`, so the pre-switch
        // leg stayed cleartext — `connect_promoted` is that path.
        let sess = H2MuxSession::connect_promoted(&srv).unwrap();
        let mut m1 = sess.open().unwrap();
        let mut m2 = sess.open().unwrap();
        m1.write_all(b"one").unwrap();
        m2.write_all(b"two").unwrap();
        // Each member reads back only its own echo.
        let mut b1 = [0u8; 3];
        let mut b2 = [0u8; 3];
        m1.read_exact(&mut b1).unwrap();
        m2.read_exact(&mut b2).unwrap();
        assert_eq!(&b1, b"one");
        assert_eq!(&b2, b"two");
        // Two HEADERS + two DATA frames hit distinct stream ids.
        let mut heads = 0;
        let mut datas = 0;
        let mut sids = std::collections::HashSet::new();
        while let Ok((t, sid, _)) = rx.try_recv() {
            if t == h2::HEADERS {
                heads += 1;
            } else {
                datas += 1;
            }
            sids.insert(sid);
        }
        assert_eq!((heads, datas), (2, 2));
        assert!(sids.contains(&1) && sids.contains(&3));
        assert_eq!(sess.stream_count(), 2);
        assert!(!sess.is_full());
        // shutdown_write → an empty DATA+END_STREAM leaves this session.
        m1.shutdown_write().unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        let mut saw_end = false;
        while Instant::now() < deadline && !saw_end {
            if let Ok((t, _, p)) = rx.recv_timeout(crate::testscale::dur_ms(500 as u64)) {
                if t == h2::DATA && p.is_empty() {
                    saw_end = true;
                }
            }
        }
        assert!(saw_end, "END_STREAM never left the session");
        // The peer mirrored END_STREAM — m1 drains to EOF, m2 unaffected.
        let mut z = [0u8; 1];
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        loop {
            match m1.read(&mut z) {
                Ok(0) => break,
                Ok(_) => {
                    assert!(Instant::now() < deadline, "m1 never drained to EOF");
                }
                Err(e) => panic!("{e}"),
            }
        }
        drop(m1);
        drop(m2);
    }

    #[test]
    fn last_member_releases_a_session_retired_from_its_pool() {
        let (tx, rx) = mpsc::channel();
        let (port, peer) = echo_peer("200", 0, tx);
        let sess = H2MuxSession::connect_promoted(&live_srv("h2", port)).unwrap();
        let core = Arc::downgrade(&sess.core);
        let mut member = sess.open().unwrap();
        // Simulate removing a full/expired session from the pool. Its live
        // member still owns it and must continue exchanging bytes.
        drop(sess);
        member.write_all(b"still-live").unwrap();
        let mut reply = [0u8; 10];
        member.read_exact(&mut reply).unwrap();
        assert_eq!(&reply, b"still-live");
        drop(member);
        // The peer reports frames until it observes real transport closure.
        let deadline = Instant::now() + crate::testscale::dur_secs(2);
        loop {
            match rx.recv_timeout(deadline.saturating_duration_since(Instant::now())) {
                Ok(_) => {}
                Err(mpsc::RecvTimeoutError::Disconnected) => break,
                Err(mpsc::RecvTimeoutError::Timeout) => panic!("orphaned H2 transport stayed open"),
            }
        }
        peer.join().unwrap();
        while core.strong_count() != 0 {
            assert!(
                Instant::now() < deadline,
                "orphaned H2 pump retained its core"
            );
            thread::sleep(Duration::from_millis(1));
        }
    }

    #[test]
    fn grpc_session_wraps_data_and_non200_ends_the_member() {
        let (tx, _rx) = mpsc::channel();
        let (port, _h) = echo_peer("404", 0, tx);
        let srv = live_srv("grpc", port);
        let sess = H2MuxSession::connect_promoted(&srv).unwrap();
        let mut m = sess.open().unwrap();
        m.write_all(b"payload").unwrap();
        m.set_nonblocking(true).unwrap();
        // The peer's DATA echo arrives wrapped identically, but the 404
        // ends the member at the status check before payload matters.
        let mut buf = [0u8; 8];
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        loop {
            match m.read(&mut buf) {
                Ok(0) => break, // ended — correct
                Ok(_) => panic!("payload survived a 404"),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(Instant::now() < deadline, "member never ended");
                    crate::testscale::idle_pause();
                }
                Err(e) => panic!("{e}"),
            }
        }
    }

    #[test]
    fn session_eof_drains_members_to_eof() {
        let (tx, _rx) = mpsc::channel();
        // Serve exactly one DATA echo then FIN — the client's transport hits
        // EOF with the member mid-flight.
        let (port, h) = echo_peer("200", 1, tx);
        let srv = live_srv("h2", port);
        let sess = H2MuxSession::connect_promoted(&srv).unwrap();
        let mut m = sess.open().unwrap();
        m.write_all(b"x").unwrap();
        let mut buf = [0u8; 8];
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        loop {
            match m.read(&mut buf) {
                Ok(0) => break,
                Ok(_) => {
                    assert!(Instant::now() < deadline, "member never ended");
                }
                Err(e) => panic!("clean EOF must not error: {e}"),
            }
        }
        assert!(!sess.usable());
        drop(m);
        drop(sess);
        let _ = h.join();
    }
}
