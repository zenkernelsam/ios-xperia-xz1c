//! `DLWHTTP3Session` — the `type == "HTTP3"` mux session, and its subclass
//! `DLWTrustTunnel3Session` (selected for `TrustTunnel` when `alpn` contains
//! `h3`): one QUIC connection running HTTP/3 where every member is one
//! request stream carrying an HTTP CONNECT; member payloads ride DATA frames.
//!
//! Evidence (PacketTunnel):
//!
//!   - `init` (0x100055130): `quicVersion = 1`, `writeQueue`/`ackQueue`
//!     arrays, a 1500-byte read prebuffer, then `start`.
//!   - `setupQuic` (0x100055468): TLS ctx from the session cache; ALPN the
//!     3-byte blob `02 68 33` ("h3"); `allowInsecure` disables verify; SNI
//!     `peer || host`; keepalive `v < 5 ? 30 : v`, idle timeout `2 * v`s,
//!     max UDP payload 1200, 8-byte random SCID/DCID, stream windows
//!     `0x20000`, max-streams pair (0x400 / 0x14);
//!     `ngtcp2_conn_set_keep_alive_timeout(1e9 * v)`.
//!   - `notifyDidHandshake` (0x10005840c): `handshaked = 1` → `setupHTTP3` →
//!     `muxSessionDidHandshake:`.
//!   - `setupHTTP3` (0x100056190): requires `streams_uni_left >= 3`;
//!     `nghttp3_conn_client_new` (QPACK table 4096, blocked 100); open three
//!     uni streams — control bound via `bind_control_stream`, then
//!     `bind_qpack_streams` for encoder/decoder. All failures log-only.
//!   - `writePayload:` block (sub_1000571F0): `closed` → log-drop;
//!     `!handshaked` → log-drop; `isTrustTunnel || isHTTP3` → `number == 0`
//!     submits the proxy payload, else `submitPayload`.
//!   - `submitProxyPayload:` (0x100057958): blob =
//!     `[u16BE authorityLen][authority][u16BE authLen][auth]`; a zero
//!     authority length or `alen + authlen + 4 != blob.len` →
//!     `didDisconnect` + "submit invalid header" log. CONNECT nv list:
//!     `:method CONNECT`, `:authority`, `accept-encoding: identity`,
//!     `user-agent` (`TrustTunnel/1.0` when `isTrustTunnel`, else the
//!     browser UA), optional `proxy-authorization`, optional `padding`
//!     (16 hex nibbles + `~` fill to `16 + arc4random_uniform(16)` total).
//!     Then `ngtcp2_conn_open_bidi_stream` — failure is log-only
//!     ("open stream error: %d") — ctx ring-link, `nghttp3_conn_submit_request`
//!     — failure unlinks ctx + log-only ("submit connect error: %s") —
//!     and `map[logical] = sid` on success.
//!   - `submitPayload:` (0x100057f58): `map[logical]` missing → log
//!     "submit payload with invalid frame id". `padding` wraps the first
//!     eight payloads per stream ctx (counter at ctx+30) as
//!     `[len:2BE][padLen:1][payload][rand padLen]`; `grpc` prefixes
//!     `[0x0A][uvarint len]` (sub_1001BAB70 — protobuf field-1, NOT the
//!     5-byte gRPC envelope). Buffers → `DLWHTTP3WritePacket` →
//!     `writeQueue` → `maybeDequeueWrite`.
//!   - `maybeDequeueWrite`/`doWriteData` (0x1000587fc/0x1000582a0): one
//!     `currentWrite` at a time; `map[streamId]` missing → drop + next;
//!     `nghttp3_conn_resume_stream(sid)` — negative →
//!     `closeWithReason:"http3 session <%@> resume stream error: %s"`
//!     (the nghttp3 code fed to `ngtcp2_strerror`, which prints
//!     `(unknown)`) — else `flushEgress`; a packet still pending sets
//!     `flags |= 0x20` and suspends the socket write source.
//!   - `notifyDidWriteData` (0x1000584d0): `currentWrite` → `ackQueue`;
//!     `ackQueue >= 0x41` → `flags |= 0x80`, `canAcceptBytes = NO`,
//!     suspend write source, resume read source; then
//!     `didWriteDataWithStreamId:`.
//!   - `notifyAckWriteWithLength:` (0x100058714): consume `n` acked bytes
//!     from `ackQueue` front-to-back (`remaining = total - acked` per
//!     entry); `flags & 0x80` and `ackQueue <= 0x3f` → clear and dequeue.
//!   - `flushEgress` (0x100056c10): `send_quantum / max_tx_udp_payload`
//!     clamped to `[1, 32]` packets per burst; `writev_stream` loop with
//!     the ladder `-230` (WRITE_MORE) → continue, `-219` (SHUT_WR) →
//!     `nghttp3_conn_shutdown_stream_write`, `-208` (DATA_BLOCKED) →
//!     `nghttp3_conn_block_stream` + `flags |= 0x100`, any other error →
//!     `closeWithReason:"ngtcp2_conn_writev_stream returned error: %s"`;
//!     `nghttp3_conn_writev_stream`/`add_write_offset` errors kill with
//!     their own literals.
//!   - `handleSocketError` (0x100056fbc): errno 55/35 → log
//!     "sendmsg error => %s", clear lastError, `canAcceptBytes = NO`,
//!     resume write source; any other errno →
//!     `closeWithReason:"sendmsg returned error: %s"`.
//!   - `doReceiveDataWithSocket:` (0x100058950): datagrams →
//!     `ngtcp2_conn_read_pkt_versioned`; `-224`/`-223` (DRAINING/CLOSING)
//!     → `sendCloseFrame` + reconnect; `-222`/`-232` → reconnect; other
//!     errors → `sslError` ? "cert verify error => %s" kill :
//!     "ngtcp2_conn_read_pkt => %s" kill. Success → flag `0x20` ?
//!     `notifyDidAdjustWindow` : `flushEgress`, resume read source.
//!   - `doReceiveEOFWithSocket:` (0x100058c7c): reconnect "receive eof".
//!   - flushTimer block (sub_10005684C): `ngtcp2_conn_handle_expiry` —
//!     `-236` → `reconnectWithReason:@"ERR_HANDSHAKE_TIMEOUT"`; other error
//!     → "ngtcp2_conn_handle_expiry returned error: %s"; else flag `0x20`
//!     → `notifyDidAdjustWindow`, `currentWrite` → `doWriteDataWithSocket`,
//!     else `flushEgress`.
//!   - adjustTimer block (sub_100056964): `updateAdjustTimer` re-arms 2s
//!     while `flags & 0x20`; on fire it clears the flag, resumes the write
//!     source (or flushes).
//!   - nghttp3 callbacks (table off_1007E7400): `acked_stream_data` →
//!     `notifyAckWriteWithLength:`; `stream_close` → unlink ctx,
//!     `map.remove(logical)`, `didDisconnect`; `recv_data` →
//!     `notifyDidReadData:` + `extend_max_stream_offset`/`extend_max_offset`;
//!     `deferred_consume` → the same extends; `recv_header` → `:status`
//!     "200" → `didWriteDataWithStreamId:`, else "unexpected status => %.*s"
//!     log + `didDisconnect`; `shutdown` → log-only.
//!   - `closeStreamWithId:` block (sub_100057434): `map[logical]` →
//!     `nghttp3_conn_close_stream(sid, 0)` → `map.remove` → `flushEgress`.
//!   - `reconnectWithReason:` (0x100056478): `tries > 1` →
//!     `closeWithReason(reason)`; else `reconnect` — `tries++`, `cleanup`,
//!     `start` (two transport failures tolerated, the third kills).
//!   - `cleanup` (0x1000552a0): closed, unhandshaked, clear
//!     current/write/ack queues, timers, h3conn, conn (close frame), socket,
//!     TLS, ctx ring.
//!   - `DLWHTTPSession` shared bits (0x1001babe4): `padding` = server flag;
//!     `grpc` = `obfs == "grpc"` or `pluginParam.mode == "grpc"`;
//!     `maxReuseTimes = 16 + arc4random_uniform(16)`; `TrustTunnel` forces
//!     grpc/padding off and `udpStreamId = -1`.
//!   - Receive framing (`parseGrpc:`/`parsePadding:`): grpc envelopes are
//!     `[00][len:4BE]` + `0x0A uvarint` chunks with four kill literals;
//!     padding unwraps the first eight inbound payloads
//!     `[len:2BE][padLen][payload][pad]`, everything after is raw.
//!   - Pooling (`DLWMuxSessionGroup`): `isFull` =
//!     `reuseTimes > maxReuseTimes || total > 7`; `shouldRemove` =
//!     session-timeout or (`reuseTimes > max && no live streams`).
//!
//! The engine is quinn-proto (`crate::quic::Quic`) plus `crate::h3`'s
//! frame/QPACK layer, as with the XHTTP3 sibling. Accepted writes retain a
//! byte reservation through every shared Quinn slice; QUIC acceptance reports
//! write completion separately from ACK/reset releasing the allocation.

use super::{Backend, Datagrams, Server};
use crate::h3;
use crate::h3::request::{header_step, HeaderStep, Request as ReqSt};
use crate::h3::{control, message, receive};
use crate::io_util::Stream;
use crate::quic::Quic;
use crate::socks::encode_addr_parts;
use crate::xhttp::send;
use bytes::Bytes;
use quinn_proto::StreamId;
use std::cell::Cell;
use std::collections::{HashMap, HashSet, VecDeque};
use std::io::{self, Read, Write};
use std::sync::atomic::{AtomicBool, AtomicU32, AtomicUsize, Ordering};
use std::sync::{Arc, Condvar, Mutex, OnceLock, Weak};
use std::time::{Duration, Instant};

/// `notifyDidWriteData` — suspend member writes at `>= 0x41` ack-queued packets.
const ACK_HIGH: usize = 0x41;
/// `notifyAckWriteWithLength` — resume dequeueing at `<= 0x3f`.
const ACK_LOW: usize = 0x3f;
/// `submitProxyPayload`'s browser user-agent when `!isTrustTunnel` —
/// `+[NSURLSession browserUserAgent]` as the binary formats it (2-part OS
/// version when the patch component is zero).
const USER_AGENT: &str = "Mozilla/5.0 (iPhone; CPU iPhone OS 18_7 like Mac OS X) \
     AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.7 Mobile/15E148 Safari/604.1";
/// `isTrustTunnel`'s CONNECT `user-agent`.
const TT_USER_AGENT: &str = "TrustTunnel/1.0";
/// First-N payloads wrapped/unwrapped per stream (`ctx+30 <= 7` send side,
/// `HIBYTE(ctx->var3) > 7` receive side).
const PADDING_PACKETS: u8 = 8;

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

/// `arc4random`/`arc4random_uniform` replacement — the same xorshift64* the
/// http2 backend uses for padding bytes.
fn rand_u32() -> u32 {
    use std::time::{SystemTime, UNIX_EPOCH};
    static SEED: std::sync::atomic::AtomicU64 = std::sync::atomic::AtomicU64::new(0);
    let mut s = SEED.load(Ordering::Relaxed);
    if s == 0 {
        s = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map(|d| d.as_nanos() as u64)
            .unwrap_or(0x9e3779b97f4a7c15)
            | 1;
        SEED.store(s, Ordering::Relaxed);
    }
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    SEED.store(s, Ordering::Relaxed);
    ((s.wrapping_mul(0x2545F4914F6CDD1D)) >> 32) as u32
}

/// `-[DLWHTTPSession padding]`'s CONNECT header value: 16 hex nibbles then
/// `~` fill to `16 + arc4random_uniform(16)` total.
fn padding_value() -> String {
    let mut v = String::new();
    let mut r = rand_u32();
    for _ in 0..16 {
        v.push(char::from_digit(r & 0xf, 16).expect("hex"));
        r >>= 4;
    }
    let total = 16 + (rand_u32() % 16) as usize;
    while v.len() < total {
        v.push('~');
    }
    v
}

/// `backendHandshake`'s authority string: `host:port`, IPv6 bracketed.
fn authority(host: &str, port: u16) -> String {
    if host.contains(':') {
        format!("[{host}]:{port}")
    } else {
        format!("{host}:{port}")
    }
}

/// `settings->var0` — `base64(user:password)`, carried verbatim as the
/// `proxy-authorization` value (the `Basic ` prefix is part of it).
fn proxy_auth(user: &str, pass: &str) -> Option<String> {
    if user.is_empty() || pass.is_empty() {
        return None;
    }
    Some(format!(
        "Basic {}",
        base64(format!("{user}:{pass}").as_bytes())
    ))
}

fn base64(data: &[u8]) -> String {
    const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::with_capacity(data.len().div_ceil(3) * 4);
    for c in data.chunks(3) {
        let n = c.iter().fold(0u32, |a, &b| (a << 8) | b as u32);
        out.push(T[(n >> 18) as usize & 63] as char);
        out.push(T[(n >> 12) as usize & 63] as char);
        out.push(if c.len() > 1 {
            T[(n >> 6) as usize & 63] as char
        } else {
            '='
        });
        out.push(if c.len() > 2 {
            T[n as usize & 63] as char
        } else {
            '='
        });
    }
    out
}

/// `binary.Uvarint` — LEB128, the protobuf/grpc send length
/// (`sub_1001BAB70`; NOT the QUIC varint `h3::put_varint` writes).
fn uvarint(out: &mut Vec<u8>, mut v: u64) {
    while v >= 0x80 {
        out.push((v as u8 & 0x7f) | 0x80);
        v >>= 7;
    }
    out.push(v as u8);
}

/// The `backendHandshake` blob `submitProxyPayload:` decodes:
/// `[u16BE authorityLen][authority][u16BE authLen][auth]`.
fn proxy_blob(auth_str: &str, auth_val: &str) -> Vec<u8> {
    let mut b = Vec::with_capacity(auth_str.len() + auth_val.len() + 4);
    b.extend_from_slice(&(auth_str.len() as u16).to_be_bytes());
    b.extend_from_slice(auth_str.as_bytes());
    b.extend_from_slice(&(auth_val.len() as u16).to_be_bytes());
    b.extend_from_slice(auth_val.as_bytes());
    b
}

// ---------------------------------------------------------------------------
// `DLWHTTP3Backend`-side config (`initWithServer:`'s resolved fields).
// ---------------------------------------------------------------------------

struct Cfg {
    host: String,
    port: u16,
    /// `finalHost:finalPort` — fresh port pick per connect.
    dial: super::DialAddr,
    /// `setupQuic` SNI — `peer` when set else `host` (the binary never reads
    /// a separate sni field on the QUIC path).
    sni: String,
    insecure: bool,
    /// `GCDAsyncSocketSSLPinSHA256` — `DLWQuicSocket` honours the pin too.
    pin: Option<[u8; 32]>,
    keepalive: u64,
    /// `server.proto` → ngtcp2's congestion selector ("reno"|"cubic"|else→BBR).
    cc: String,
    /// `grpc` — `obfs == "grpc"` or `pluginParam.mode == "grpc"`; forced off
    /// for TrustTunnel.
    grpc: bool,
    /// `padding` — the server flag; forced off for TrustTunnel.
    padding: bool,
    /// `isTrustTunnel` — `type == "TrustTunnel"` (the DLWTrustTunnel3Session
    /// subclass surface: `TrustTunnel/1.0` UA, `_udp2` datagrams).
    trust_tunnel: bool,
    /// `settings->var0` — the CONNECT `proxy-authorization` value.
    auth: Option<String>,
    /// `uot` — the datagram authority dialect (`2` → `sp.v2.`).
    uot: u8,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err("http3: server needs host and port".into());
    }
    let trust_tunnel = srv.kind == "TrustTunnel";
    let grpc = !trust_tunnel
        && (srv.obfs == "grpc" || srv.plugin_param_get("mode").as_deref() == Some("grpc"));
    let sni = if !srv.peer.is_empty() {
        srv.peer.clone()
    } else {
        srv.host.clone()
    };
    Ok(Box::new(Http3 {
        cfg: Arc::new(Cfg {
            host: srv.host.clone(),
            port: srv.port,
            dial: srv.dial_addr(),
            sni,
            insecure: srv.allow_insecure,
            pin: srv.pin_sha256(),
            keepalive: srv.keepalive,
            cc: srv.proto.clone(),
            grpc,
            padding: !trust_tunnel && srv.padding,
            trust_tunnel,
            auth: proxy_auth(&srv.user, &srv.password),
            uot: srv.uot,
        }),
        pool: Arc::new(Mutex::new(VecDeque::new())),
        next_member: AtomicU32::new(1),
    }))
}

type SessionPool = Mutex<VecDeque<Arc<Session>>>;

struct Http3 {
    cfg: Arc<Cfg>,
    /// `DLWMuxSessionGroup`'s session map — pooled conns, first-fit reuse.
    pool: Arc<SessionPool>,
    /// `DLWMuxManager nextStreamId` — logical member ids.
    next_member: AtomicU32,
}

impl Http3 {
    /// `sessionWithServer:` — reuse the first non-full live session, else
    /// spawn. Pool-mode keeps full sessions listed; expired/dead ones drop.
    fn session(&self, pool: &mut VecDeque<Arc<Session>>) -> io::Result<Arc<Session>> {
        pool.retain(|s| s.alive());
        if let Some(s) = pool.iter().find(|s| !s.is_full()) {
            return Ok(s.clone());
        }
        let s = Session::spawn(&self.cfg, Arc::downgrade(&self.pool))?;
        pool.push_back(s.clone());
        Ok(s)
    }

    fn open_member(&self, auth_str: &str) -> io::Result<Box<dyn Stream>> {
        // Select and register under one pool lock so concurrent callers cannot
        // all take the eighth member slot. The pump never holds st while
        // removing a session from this pool.
        let mut pool = self.pool.lock().expect("h3 pool");
        loop {
            let sess = self.session(&mut pool)?;
            let id = self.next_member.fetch_add(1, Ordering::SeqCst).max(1);
            let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
            let member = Arc::new(Member {
                sess: sess.clone(),
                id,
                st: Mutex::new(MemberSt::default()),
                cv: Condvar::new(),
                wake_wr,
                closed: AtomicBool::new(false),
                opened: AtomicBool::new(false),
                nb: AtomicBool::new(false),
                write_closed: AtomicBool::new(false),
                facades: AtomicUsize::new(1),
                received: Arc::new(AtomicUsize::new(0)),
                writable: Arc::new(Condvar::new()),
                #[cfg(test)]
                wait_probe: OnceLock::new(),
            });
            if !sess.open_member(
                member.clone(),
                proxy_blob(auth_str, self.cfg.auth.as_deref().unwrap_or("")),
            ) {
                continue;
            }
            return Ok(Box::new(H3MemberStream::new(member, wake_rd)));
        }
    }
}

impl Backend for Http3 {
    fn name(&self) -> &str {
        // No `DLWHTTP3Backend` exists in the binary — `type == "HTTP3"`
        // instantiates `DLWHTTP2Backend`; the session class is what differs.
        "DLWHTTP2Backend"
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, "target must be host:port")
        })?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;
        self.open_member(&authority(host, port))
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        if self.cfg.trust_tunnel {
            let member = self.open_member("_udp2")?;
            return Ok(Box::new(Tt3Udp {
                s: member,
                addr: tt_addr(host, port)
                    .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?,
                buf: Vec::new(),
                packets: VecDeque::new(),
            }));
        }
        let v2 = self.cfg.uot == 2;
        let magic = if v2 {
            "sp.v2.udp-over-tcp.arpa"
        } else {
            "sp.udp-over-tcp.arpa"
        };
        let member = self.open_member(&format!("{magic}:0"))?;
        Ok(Box::new(H3Udp {
            s: member,
            v2,
            // `forwardBuffer:` serializes the request address with
            // `sub_1000C1C14` (std atyp) for v2 and `sub_1000C1CF4`
            // (mapped 0/1/2) for v1.
            addr: if v2 {
                encode_addr_parts(host, port)
            } else {
                uot_addr(host, port)
            }
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?,
            request_sent: false,
            state: if v2 { 0 } else { 3 },
            chunk_len: 0,
            chunk_off: 0,
            addr_skip: 0,
            chunk: Vec::new(),
            packets: VecDeque::new(),
        }))
    }
}

// ---------------------------------------------------------------------------
// Per-member write/read plumbing — `DLWHTTP3WritePacket` + the ctx ring.
// ---------------------------------------------------------------------------

/// Pump-serialized member work (`writePayload:`/`closeStreamWithId:`'s
/// `dispatch_async` onto the session queue).
enum Op {
    /// `submitProxyPayload:` — the CONNECT open.
    Open(u32, Vec<u8>),
    Write(u32, PendingWrite),
    /// `closeStreamWithId:` block.
    Close(u32),
    Reject(u32, u64),
    Finish(u32, u64),
    Detach(u32),
}

/// `DLWHTTP3WritePacket` — `buffers` flattened to the DATA payload the
/// nghttp3 read-data provider would scatter, plus the ids.
const SEND_HEADROOM: usize = 32;

struct PendingWrite {
    buffer: Vec<u8>,
    part: u64,
}

struct WritePkt {
    member: u32,
    sid: StreamId,
    data: Bytes,
    part: u64,
    finish: bool,
}

struct SendChunk {
    data: Bytes,
    off: usize,
    fin: bool,
    part: u64,
}

/// A whole encoded allocation retained through QUIC ACK/reset. Acceptance
/// completes its native write notification, not its memory ownership.
struct AckEnt {
    member: u32,
    sid: StreamId,
    part: u64,
    bytes: Bytes,
    accepted: bool,
}

fn write_capacity(cfg: &Cfg, bytes: usize) -> usize {
    bytes + SEND_HEADROOM + if cfg.padding { 255 } else { 0 }
}

fn write_charge(cfg: &Cfg, bytes: usize) -> usize {
    write_capacity(cfg, bytes) + send::ITEM_OVERHEAD
}

/// Per-request-stream inbound H3 frame-walk state (same shape as the
/// xhttp3 `ReqSt` — nghttp3's `recv_data` fires per extent, not per frame).
struct BlockedSection {
    sid: StreamId,
    prefix: h3::qpack::FieldPrefix,
}

/// The stream ctx `ngtcp2_conn_set_stream_user_data` points at — logical id,
/// quic sid, the first-eight padding counters, and the two inbound frame
/// parsers (`var3`/`var4`/`var7`/`var8` in the decompile).
struct Ctx {
    sid: StreamId,
    pad_tx: u8,
    pad_rx: PadRx,
    grpc_rx: GrpcRx,
}

/// `parsePadding:` state — unwraps the first eight inbound payloads
/// `[len:2BE][padLen][payload][pad]`, then passes everything raw.
#[derive(Default)]
struct PadRx {
    /// `HIBYTE(var3)` — framed packets started; `> 7` (checked pre-increment)
    /// switches the stream to raw forever.
    pkt: u8,
    /// `BYTE5(var3)` — 0 len-hi, 1 len-lo, 2 padLen, 3 payload, 4 padding.
    state: u8,
    /// `var4` — payload bytes remaining in the current frame.
    len: u32,
    /// `var7` — padding bytes remaining.
    pad: u64,
}

impl PadRx {
    /// Feed one inbound extent; `deliver` receives member-bound slices.
    /// `Some(reason)` returns the `closeWithReason` literal — `parsePadding`
    /// itself never kills, but the shape matches `GrpcRx`.
    fn feed(&mut self, data: &[u8], deliver: &mut dyn FnMut(&[u8])) {
        let mut i = 0usize;
        if self.pkt > PADDING_PACKETS {
            deliver(data);
            return;
        }
        while i < data.len() {
            let b = data[i];
            match self.state {
                0 => {
                    let prev = self.pkt;
                    self.pkt = self.pkt.saturating_add(1);
                    if prev > PADDING_PACKETS - 1 {
                        // 9th+ frame — the rest of this buffer (and every
                        // later one) is plain payload.
                        deliver(&data[i..]);
                        return;
                    }
                    self.state = 1;
                    self.len = (b as u32) << 8;
                }
                1 => {
                    self.len |= b as u32;
                    self.state = 2;
                }
                2 => {
                    self.pad = b as u64;
                    self.state = 3;
                    if self.len == 0 {
                        self.state = if self.pad != 0 { 4 } else { 0 };
                    }
                }
                3 => {
                    let take = ((data.len() - i) as u64).min(self.len as u64) as usize;
                    if take > 0 {
                        deliver(&data[i..i + take]);
                    }
                    i += take;
                    self.len -= take as u32;
                    if self.len == 0 {
                        self.state = if self.pad != 0 { 4 } else { 0 };
                    }
                    continue;
                }
                _ => {
                    let take = ((data.len() - i) as u64).min(self.pad) as usize;
                    i += take;
                    self.pad -= take as u64;
                    if self.pad == 0 {
                        self.state = 0;
                    }
                    continue;
                }
            }
            i += 1;
        }
    }
}

/// `parseGrpc:` state — `[00][len:4BE]` envelopes carrying
/// `0x0A uvarint` protobuf chunks; the four `closeWithReason` literals map
/// to `Err` returns.
#[derive(Default)]
struct GrpcRx {
    /// `BYTE5(var3)`: 0 flags, 1..4 length bytes, 5 field tag, 6 uvarint,
    /// 7 payload.
    state: u8,
    /// `var4` — envelope bytes remaining.
    len: u32,
    /// `HIBYTE(var3)` — uvarint shift.
    shift: u8,
    /// `var8` — accumulated uvarint = payload bytes remaining.
    varint: u64,
    /// `BYTE6(var3)` — uvarint bytes consumed.
    nread: u8,
}

impl GrpcRx {
    /// Feed one inbound extent; `Err` is the session-kill literal.
    fn feed(&mut self, data: &[u8], deliver: &mut dyn FnMut(&[u8])) -> Result<(), &'static str> {
        let mut i = 0usize;
        while i < data.len() {
            let b = data[i];
            match self.state {
                0 => {
                    if b != 0 {
                        return Err("grpc invalid compression identifier");
                    }
                    self.state = 1;
                }
                1 => {
                    self.len = (b as u32) << 24;
                    self.state = 2;
                }
                2 => {
                    self.len |= (b as u32) << 16;
                    self.state = 3;
                }
                3 => {
                    self.len |= (b as u32) << 8;
                    self.state = 4;
                }
                4 => {
                    self.len |= b as u32;
                    self.state = if self.len != 0 { 5 } else { 0 };
                }
                5 => {
                    if b != 0x0A {
                        return Err("grpc invalid field string type");
                    }
                    self.state = 6;
                    self.shift = 0;
                    self.nread = 0;
                    self.varint = 0;
                    self.len -= 1;
                }
                6 => {
                    if self.nread > 9 || self.len == 0 {
                        return Err("grpc binary.ReadUvarint: varint overflows a 64-bit integer");
                    }
                    self.len -= 1;
                    self.nread += 1;
                    if b & 0x80 != 0 {
                        self.varint |= ((b & 0x7f) as u64) << self.shift;
                        self.shift += 7;
                    } else {
                        if self.nread == 10 && b > 1 {
                            return Err(
                                "grpc binary.ReadUvarint: varint overflows a 64-bit integer",
                            );
                        }
                        self.varint |= (b as u64) << self.shift;
                        self.state = 7;
                    }
                }
                _ => {
                    // The declared chunk can't outlive its envelope.
                    if self.varint > self.len as u64 {
                        return Err("grpc chunk length less than payload length");
                    }
                    let take = ((data.len() - i) as u64).min(self.varint) as usize;
                    if take > 0 {
                        deliver(&data[i..i + take]);
                    }
                    i += take;
                    self.len -= take as u32;
                    self.varint -= take as u64;
                    if self.len == 0 {
                        self.state = 0;
                    } else if self.varint == 0 {
                        self.state = 5;
                    }
                    continue;
                }
            }
            i += 1;
        }
        Ok(())
    }
}

// ---------------------------------------------------------------------------
// `Session` — one QUIC conn + the nghttp3-equivalent state.
// ---------------------------------------------------------------------------

struct SessionSt {
    empty_since: Option<Instant>,
    send: send::Budget,
    ops: VecDeque<Op>,
    /// `writeQueue`.
    write_q: VecDeque<WritePkt>,
    /// `currentWrite`.
    current: Option<WritePkt>,
    /// `ackQueue` — byte-retired in `notify_ack`.
    ack_q: VecDeque<AckEnt>,
    /// `flags & 0x80` — `canAcceptBytes = NO`.
    write_blocked: bool,
    /// `flags` — `0x20` write-pending (resume suspended), `0x100` h3
    /// stream-blocked.
    flags: u32,
    send_bufs: HashMap<StreamId, VecDeque<SendChunk>>,
    req: HashMap<StreamId, ReqSt>,
    /// `map` — logical member id → QUIC stream id.
    map: HashMap<u32, StreamId>,
    /// `stream_user_data` — QUIC sid → logical member id.
    sid_member: HashMap<StreamId, u32>,
    /// `contextList` — logical id → stream ctx.
    ctxs: HashMap<u32, Ctx>,
    uni_pending: HashMap<StreamId, Vec<u8>>,
    uni_role: HashMap<StreamId, u64>,
    control: control::Parser,
    peer_uni_seen: u8,
    decoder_input: Vec<u8>,
    encoder_work: usize,
    resume_reads: HashSet<StreamId>,
    paused_reads: HashSet<StreamId>,
    receive: Arc<receive::Quota>,
    got_peer_settings: bool,
    enc_buf: Vec<u8>,
    qpdec: h3::qpack::Decoder,
    /// Field blocks stashed on `insert_count` (blocked streams).
    blocked: VecDeque<BlockedSection>,
    qp_known_received: u64,
    dec_out: Vec<u8>,
    dec_sid: Option<StreamId>,
    ctrl_sid: Option<StreamId>,
    enc_sid: Option<StreamId>,
    goaway: bool,
    dead: Option<String>,
    protocol_error: Option<u64>,
    last_ingress: Instant,
    rx_seen: u64,
}

impl SessionSt {
    fn new() -> Self {
        SessionSt {
            empty_since: Some(Instant::now()),
            send: send::Budget::default(),
            ops: VecDeque::new(),
            write_q: VecDeque::new(),
            current: None,
            ack_q: VecDeque::new(),
            write_blocked: false,
            flags: 0,
            send_bufs: HashMap::new(),
            req: HashMap::new(),
            map: HashMap::new(),
            sid_member: HashMap::new(),
            ctxs: HashMap::new(),
            uni_pending: HashMap::new(),
            uni_role: HashMap::new(),
            control: control::Parser::default(),
            peer_uni_seen: 0,
            decoder_input: Vec::new(),
            encoder_work: 0,
            resume_reads: HashSet::new(),
            paused_reads: HashSet::new(),
            receive: Arc::new(receive::Quota::default()),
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
            last_ingress: Instant::now(),
            rx_seen: 0,
        }
    }
}

struct Session {
    cfg: Arc<Cfg>,
    pool: Weak<SessionPool>,
    st: Mutex<SessionSt>,
    /// `contextList`'s live member set — every ctx's logical owner.
    members: Mutex<HashMap<u32, Arc<Member>>>,
    kick_wr: Mutex<Option<std::net::UdpSocket>>,
    closed: AtomicBool,
    handshaked: AtomicBool,
    read_ready: AtomicBool,
    /// `tries` — `reconnect`/`reconnectWithReason:`'s counter.
    tries: AtomicU32,
    /// `reuseTimes` — opens served; `isFull` compares against `max_reuse`.
    reuse_times: AtomicU32,
    /// `maxReuseTimes` — `16 + arc4random_uniform(16)`.
    max_reuse: u32,
}

/// `idleTimeout` — the binary's default ten seconds.
const IDLE_TIMEOUT: Duration = Duration::from_secs(10);

#[derive(Default)]
struct MemberSt {
    q: VecDeque<receive::Chunk>,
    queued_bytes: usize,
    read_signaled: bool,
    ended: bool,
    err: Option<String>,
}

struct Member {
    sess: Arc<Session>,
    id: u32,
    st: Mutex<MemberSt>,
    cv: Condvar,
    wake_wr: std::net::UdpSocket,
    closed: AtomicBool,
    /// `:status 200` seen — `didWriteDataWithStreamId:` bookkeeping.
    opened: AtomicBool,
    nb: AtomicBool,
    write_closed: AtomicBool,
    facades: AtomicUsize,
    received: Arc<AtomicUsize>,
    writable: Arc<Condvar>,
    #[cfg(test)]
    wait_probe: OnceLock<std::sync::mpsc::Sender<send::Condition>>,
}

impl Member {
    fn wait_write<T>(
        &self,
        condition: send::Condition,
        mut operation: impl FnMut(&mut SessionSt) -> io::Result<T>,
    ) -> io::Result<T> {
        let mut st = self.sess.st.lock().unwrap();
        loop {
            if st.dead.is_some()
                || (matches!(condition, send::Condition::Capacity(_))
                    && (self.closed.load(Ordering::Acquire)
                        || self.write_closed.load(Ordering::Acquire)))
            {
                return Err(send::broken());
            }
            match operation(&mut st) {
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => {
                    if self.closed.load(Ordering::Acquire) {
                        return Err(send::broken());
                    }
                    if self.nb.load(Ordering::Acquire) {
                        return Err(error);
                    }
                }
                result => return result,
            }
            st.send
                .accounts
                .get_mut(&self.id)
                .ok_or_else(send::broken)?
                .blocking
                .push(condition);
            #[cfg(test)]
            if let Some(probe) = self.wait_probe.get() {
                let _ = probe.send(condition);
            }
            st = self.writable.wait(st).unwrap();
            if let Some(account) = st.send.accounts.get_mut(&self.id) {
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

    fn signal_read(&self, st: &mut MemberSt) {
        if !st.read_signaled && (st.queued_bytes != 0 || st.ended || st.err.is_some()) {
            st.read_signaled = true;
            let _ = self.wake_wr.send(&[0]);
        }
    }

    fn deliver_chunk(&self, chunk: receive::Chunk) {
        let mut st = self.st.lock().unwrap();
        if self.closed.load(Ordering::Acquire) {
            return;
        }
        st.queued_bytes += chunk.remaining().len();
        st.q.push_back(chunk);
        self.signal_read(&mut st);
        self.cv.notify_all();
    }

    fn eof(&self) {
        let mut st = self.st.lock().unwrap();
        st.ended = true;
        self.signal_read(&mut st);
        self.cv.notify_all();
    }

    /// Session-level kill — `muxSessionDidDisconnect:withError:` per member.
    fn fail(&self, reason: &str) {
        self.closed.store(true, Ordering::Release);
        let mut st = self.st.lock().unwrap();
        st.ended = true;
        st.err = Some(reason.to_string());
        self.signal_read(&mut st);
        self.cv.notify_all();
        self.writable.notify_all();
    }

    fn mark_closed(&self) {
        self.closed.store(true, Ordering::SeqCst);
        self.eof();
        self.writable.notify_all();
    }
}

impl receive::Wake for Session {
    fn wake_readers(&self) {
        if !self.closed.load(Ordering::Acquire) {
            self.read_ready.store(true, Ordering::Release);
            self.kick();
        }
    }
}

impl Session {
    /// `init` + `start` — build the conn state and spawn the pump.
    fn spawn(cfg: &Arc<Cfg>, pool: Weak<SessionPool>) -> io::Result<Arc<Session>> {
        let sess = Arc::new(Session {
            cfg: cfg.clone(),
            pool,
            st: Mutex::new(SessionSt::new()),
            members: Mutex::new(HashMap::new()),
            kick_wr: Mutex::new(None),
            closed: AtomicBool::new(false),
            handshaked: AtomicBool::new(false),
            read_ready: AtomicBool::new(false),
            tries: AtomicU32::new(0),
            reuse_times: AtomicU32::new(0),
            max_reuse: 16 + rand_u32() % 16,
        });
        sess.start()?;
        Ok(sess)
    }

    /// `start` (0x10005654c): UDP socket + `setupQuic` + pump thread.
    fn start(self: &Arc<Self>) -> io::Result<()> {
        let remote =
            crate::dns_tunnel::resolve_udp_dial(self.cfg.dial.host(), self.cfg.dial.port())?;
        let mut tls = if self.cfg.insecure {
            crate::tls::insecure_config()
        } else if let Some(pin) = self.cfg.pin {
            rustls::ClientConfig::builder()
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(crate::tls::PinVerify::new(pin)))
                .with_no_client_auth()
        } else {
            rustls::ClientConfig::builder()
                .with_root_certificates(crate::tls::public_roots())
                .with_no_client_auth()
        };
        // `setupQuic` hardcodes ALPN "h3" (`02 68 33`).
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let q = Quic::new(
            remote,
            &self.cfg.sni,
            Arc::new(tls),
            crate::quic::transport_config_h3(self.cfg.keepalive, &self.cfg.cc),
        )?;
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair()?;
        *self.kick_wr.lock().unwrap() = Some(kick_wr);
        let c = self.clone();
        std::thread::Builder::new()
            .name("http3-pump".into())
            .spawn(move || h3s_pump(q, kick_rd, c))?;
        Ok(())
    }

    /// `isFull` — `reuseTimes > maxReuseTimes || total > 7`.
    fn is_full(&self) -> bool {
        self.reuse_times.load(Ordering::SeqCst) > self.max_reuse || self.total() > 7
    }

    /// Native active/queued sets are disjoint. Our registry already includes
    /// queued opens, so counting Op::Open again would halve pool capacity.
    fn total(&self) -> usize {
        self.members.lock().unwrap().len()
    }

    /// Pool-pick eligibility — `closed`/`dead`/`shouldRemove` gates:
    /// `idleTimeout` once empty, or `reuseTimes > max` with nothing live.
    fn alive(&self) -> bool {
        let st = self.st.lock().unwrap();
        !self.closed.load(Ordering::Acquire) && st.dead.is_none() && !st.goaway
    }

    /// The existing pump owns this deadline. Pending work and lower-owned
    /// allocations keep the session active even after its last facade drops.
    /// Checking expiry and blocking new registration share the state lock.
    fn check_idle(&self, now: Instant) -> Result<Option<Instant>, ()> {
        let mut st = self.st.lock().unwrap();
        if st.dead.is_some() || self.closed.load(Ordering::Acquire) {
            return Err(());
        }
        let active = !self.members.lock().unwrap().is_empty()
            || !st.ops.is_empty()
            || !st.req.is_empty()
            || !st.write_q.is_empty()
            || st.current.is_some()
            || !st.send_bufs.is_empty()
            || !st.ack_q.is_empty()
            || st.send.charged != 0
            || !st.dec_out.is_empty();
        if active {
            st.empty_since = None;
            return Ok(None);
        }
        let since = *st.empty_since.get_or_insert(now);
        let deadline = if st.goaway || self.reuse_times.load(Ordering::Acquire) > self.max_reuse {
            now
        } else {
            since + IDLE_TIMEOUT
        };
        if now >= deadline {
            st.dead = Some("HTTP/3 idle session retired".into());
            Err(())
        } else {
            Ok(Some(deadline))
        }
    }

    fn kick(&self) {
        if let Some(w) = self.kick_wr.lock().unwrap().as_ref() {
            let _ = w.send(&[0]);
        }
    }

    /// `addStream:` → member registered, `submitProxyPayload:` queued.
    fn open_member(&self, member: Arc<Member>, blob: Vec<u8>) -> bool {
        {
            let mut st = self.st.lock().unwrap();
            if self.closed.load(Ordering::Acquire) || st.dead.is_some() || st.goaway {
                return false;
            }
            self.members
                .lock()
                .unwrap()
                .insert(member.id, member.clone());
            self.reuse_times.fetch_add(1, Ordering::SeqCst);
            st.empty_since = None;
            st.send.attach(member.id, member.writable.clone());
            st.ops.push_back(Op::Open(member.id, blob));
        }
        self.kick();
        true
    }

    fn write_member(&self, member: &Member, data: &[u8]) -> io::Result<usize> {
        let n = data.len().min(send::CHUNK);
        let charge = write_charge(&self.cfg, n);
        let result = member.wait_write(send::Condition::Capacity(charge), |st| {
            let room = !st.write_blocked;
            let reservation = st.send.reserve(member.id, charge, 1, room, false)?;
            let mut buffer = Vec::with_capacity(write_capacity(&self.cfg, n));
            buffer.resize(SEND_HEADROOM, 0);
            buffer.extend_from_slice(&data[..n]);
            st.ops.push_back(Op::Write(
                member.id,
                PendingWrite {
                    buffer,
                    part: reservation.first_part,
                },
            ));
            st.send.notify(room);
            Ok(n)
        });
        if result.is_ok() {
            self.kick();
        }
        result
    }

    /// `closeStreamWithId:` — queued onto the pump; the member half is
    /// already torn down by the caller (`mark_closed`).
    fn close_member(&self, id: u32) {
        {
            let mut st = self.st.lock().unwrap();
            self.members.lock().unwrap().remove(&id);
            if self.closed.load(Ordering::SeqCst) {
                return;
            }
            cancel_queued(&mut st, id, true);
            st.ops.push_back(Op::Close(id));
        }
        self.kick();
    }

    /// `reconnectWithReason:` — `tries > 1` → `closeWithReason`; else
    /// `reconnect` (cleanup + start on a fresh conn).
    fn conn_gone(self: &Arc<Self>, reason: String) {
        if self.closed.load(Ordering::SeqCst) {
            return;
        }
        if self.tries.load(Ordering::SeqCst) > 1 {
            self.kill_reason(&reason);
            return;
        }
        self.tries.fetch_add(1, Ordering::SeqCst);
        // `cleanup` — every queue/map/engine goes with the dead conn; the
        // ctx ring's members see `stream_close` → `didDisconnect`.
        {
            let mut st = self.st.lock().unwrap();
            st.send.kill();
            *st = SessionSt::new();
        }
        let members: Vec<Arc<Member>> = self
            .members
            .lock()
            .unwrap()
            .drain()
            .map(|(_, m)| m)
            .collect();
        for m in members {
            m.mark_closed();
        }
        self.handshaked.store(false, Ordering::SeqCst);
        self.read_ready.store(false, Ordering::Release);
        if let Err(e) = self.start() {
            self.kill_reason(&e.to_string());
        }
    }

    /// `closeWithReason:` — `muxSessionDidDisconnect:withError:` for every
    /// member, session dead.
    fn kill_reason(&self, reason: &str) {
        if self.closed.swap(true, Ordering::SeqCst) {
            return;
        }
        {
            let mut st = self.st.lock().unwrap();
            st.dead = Some(reason.to_string());
            st.ops.clear();
            st.write_q.clear();
            st.current = None;
            st.send_bufs.clear();
            st.ack_q.clear();
            st.send.kill();
        }
        let members: Vec<Arc<Member>> = self
            .members
            .lock()
            .unwrap()
            .drain()
            .map(|(_, m)| m)
            .collect();
        for m in members {
            m.fail(reason);
        }
        self.kick();
        if let Some(pool) = self.pool.upgrade() {
            let mut pool = pool.lock().unwrap();
            pool.retain(|session| !std::ptr::eq(session.as_ref(), self));
            if pool.is_empty() {
                *pool = VecDeque::new();
            }
        }
    }
}

impl Drop for Session {
    fn drop(&mut self) {
        self.closed.store(true, Ordering::SeqCst);
        if let Some(w) = self.kick_wr.lock().unwrap().as_ref() {
            let _ = w.send(&[0]);
        }
    }
}

/// The member-facing `Stream` — same shape as `Xh3MemberStream`.
struct H3MemberStream {
    core: Arc<Member>,
    wake_rd: std::net::UdpSocket,
    write_wake: OnceLock<Arc<send::Wake>>,
    write_need: usize,
    flush_target: Cell<Option<u64>>,
}

impl H3MemberStream {
    fn new(core: Arc<Member>, wake_rd: std::net::UdpSocket) -> Self {
        Self {
            core,
            wake_rd,
            write_wake: OnceLock::new(),
            write_need: 0,
            flush_target: Cell::new(None),
        }
    }

    fn finish_write(&self, close: bool) -> io::Result<()> {
        let sess = &self.core.sess;
        let target = {
            let mut st = sess.st.lock().unwrap();
            if close {
                if let Some(sequence) = st
                    .send
                    .accounts
                    .get(&self.core.id)
                    .and_then(|a| a.close_sequence)
                {
                    sequence
                } else {
                    let reservation = st.send.reserve(self.core.id, 0, 1, true, true)?;
                    self.core.write_closed.store(true, Ordering::Release);
                    st.ops
                        .push_back(Op::Finish(self.core.id, reservation.first_part));
                    let room = !st.write_blocked;
                    st.send.notify(room);
                    reservation.sequence
                }
            } else {
                self.flush_target.get().unwrap_or(
                    st.send
                        .accounts
                        .get(&self.core.id)
                        .ok_or_else(send::broken)?
                        .submitted,
                )
            }
        };
        self.flush_target.set(Some(target));
        sess.kick();
        let result = self
            .core
            .wait_write(send::Condition::Flushed(target), |st| {
                st.send.flush(self.core.id, target)
            });
        if !matches!(&result,Err(error) if error.kind()==io::ErrorKind::WouldBlock) {
            self.flush_target.set(None);
        }
        result
    }

    fn drain_wake(&self) {
        let mut b = [0u8; 64];
        while self.wake_rd.recv(&mut b).is_ok() {}
    }
}

impl Read for H3MemberStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let core = &self.core;
        let mut st = core.st.lock().unwrap();
        loop {
            self.drain_wake();
            st.read_signaled = false;
            if st.queued_bytes != 0 {
                let mut used = 0;
                while used < buf.len() {
                    let Some(front) = st.q.front_mut() else { break };
                    let n = front.remaining().len().min(buf.len() - used);
                    buf[used..used + n].copy_from_slice(&front.remaining()[..n]);
                    front.offset += n;
                    used += n;
                    if front.remaining().is_empty() {
                        st.q.pop_front();
                    }
                }
                st.queued_bytes -= used;
                if st.q.is_empty() && st.q.capacity() > 4 {
                    st.q = VecDeque::new();
                }
                core.signal_read(&mut st);
                return Ok(used);
            }
            if let Some(reason) = st.err.clone() {
                core.signal_read(&mut st);
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if st.ended {
                core.signal_read(&mut st);
                return Ok(0);
            }
            if core.sess.closed.load(Ordering::Acquire) {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    "HTTP/3 session closed",
                ));
            }
            if core.nb.load(Ordering::Acquire) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = core.cv.wait(st).unwrap();
        }
    }
}

impl Write for H3MemberStream {
    fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        if data.is_empty() {
            return Ok(0);
        }
        self.flush_target.set(None);
        self.write_need = write_charge(&self.core.sess.cfg, data.len().min(send::CHUNK));
        let result = self.core.sess.write_member(&self.core, data);
        if result.is_ok() {
            self.write_need = 0;
        }
        result
    }
    fn flush(&mut self) -> io::Result<()> {
        self.finish_write(false)
    }
}

impl Stream for H3MemberStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        let wake_rd = self.wake_rd.try_clone()?;
        self.core.facades.fetch_add(1, Ordering::Relaxed);
        Ok(Box::new(Self::new(self.core.clone(), wake_rd)))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.finish_write(true)
    }

    fn kill(&self) -> io::Result<()> {
        self.core.mark_closed();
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
        self.core
            .sess
            .st
            .lock()
            .unwrap()
            .send
            .accounts
            .get(&self.core.id)
            .is_some_and(|account| !account.failed && account.completed != account.submitted)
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
        if readable {
            out.push(PollFd::new(socket(&self.wake_rd), POLLIN));
        }
        let mut st = self.core.sess.st.lock().unwrap();
        let account = st.send.accounts.get(&self.core.id);
        let terminal = self.core.closed.load(Ordering::Acquire)
            || account.is_none_or(|a| a.failed || a.detached);
        let flush = self.flush_target.get().or_else(|| {
            account
                .filter(|a| a.completed != a.submitted)
                .map(|a| a.submitted)
        });
        let capacity = (writable && self.flush_target.get().is_none())
            .then(|| self.write_need.max(write_charge(&self.core.sess.cfg, 1)));
        if capacity.is_none() && flush.is_none() && !(writable && terminal) {
            if let Some(wake) = self.write_wake.get() {
                st.send.unwatch(self.core.id, wake);
            }
            return Ok(());
        }
        if self.write_wake.get().is_none() {
            let (rd, wr) = crate::mux_cool::wake_pair()?;
            let _ = self.write_wake.set(Arc::new(send::Wake { rd, wr }));
        }
        let wake = self.write_wake.get().unwrap();
        let room = !st.write_blocked;
        st.send
            .watch(self.core.id, wake, send::Interest { capacity, flush }, room);
        out.push(PollFd::new(socket(&wake.rd), POLLIN));
        Ok(())
    }
}

impl Drop for H3MemberStream {
    fn drop(&mut self) {
        if let Some(wake) = self.write_wake.get() {
            self.core
                .sess
                .st
                .lock()
                .unwrap()
                .send
                .unwatch(self.core.id, wake);
        }
        if self.core.facades.fetch_sub(1, Ordering::AcqRel) != 1 {
            return;
        }
        let graceful = self.core.write_closed.load(Ordering::Acquire)
            && !self.core.closed.load(Ordering::Acquire);
        self.core.mark_closed();
        if graceful {
            {
                let mut st = self.core.st.lock().unwrap();
                st.q.clear();
                st.queued_bytes = 0;
            }
            self.core
                .sess
                .st
                .lock()
                .unwrap()
                .ops
                .push_back(Op::Detach(self.core.id));
            self.core.sess.kick();
        } else {
            self.core.sess.close_member(self.core.id);
        }
    }
}

// ---------------------------------------------------------------------------
// Op application — `submitProxyPayload:` / `submitPayload:` /
// `closeStreamWithId:` on the pump thread.
// ---------------------------------------------------------------------------

fn apply_ops(sess: &Arc<Session>, q: &mut Quic) {
    loop {
        let op = {
            let mut st = sess.st.lock().unwrap();
            if st.dead.is_some() {
                return;
            }
            match st.ops.pop_front() {
                Some(Op::Write(id, pending)) => {
                    submit_payload_locked(&sess.cfg, &mut st, id, pending);
                    continue;
                }
                Some(Op::Finish(id, part)) => {
                    if st.send.pending(part) {
                        if let Some(sid) = st.map.get(&id).copied() {
                            st.write_q.push_back(WritePkt {
                                member: id,
                                sid,
                                data: Bytes::new(),
                                part,
                                finish: true,
                            });
                        } else {
                            st.send.cancel_part(part, 0, 0);
                        }
                    }
                    continue;
                }
                Some(op) => op,
                None => return,
            }
        };
        match op {
            Op::Open(id, blob) => submit_proxy_payload(sess, q, id, blob),
            Op::Close(id) => close_stream(sess, q, id, 0),
            Op::Reject(id, code) => close_stream(sess, q, id, code),
            Op::Detach(id) => detach_reader(sess, q, id),
            Op::Write(..) | Op::Finish(..) => unreachable!(),
        }
    }
}

fn submit_proxy_payload(sess: &Arc<Session>, q: &mut Quic, id: u32, blob: Vec<u8>) {
    let member = sess.members.lock().unwrap().get(&id).cloned();
    let bad = |sess: &Arc<Session>| {
        if let Some(m) = &member {
            m.eof();
        }
        // "http3 session <%@> submit invalid header stream id => %u" (log-only).
        let _ = sess;
    };
    let alen = u16::from_be_bytes([blob[0], blob[1]]) as usize;
    if alen == 0 {
        return bad(sess);
    }
    let authlen = u16::from_be_bytes([blob[2 + alen], blob[3 + alen]]) as usize;
    if alen + authlen + 4 != blob.len() {
        return bad(sess);
    }
    let authority = String::from_utf8_lossy(&blob[2..2 + alen]).into_owned();
    let auth = String::from_utf8_lossy(&blob[4 + alen..]).into_owned();
    let mut fields: Vec<(String, String)> = vec![
        (":method".into(), "CONNECT".into()),
        (":authority".into(), authority),
        ("accept-encoding".into(), "identity".into()),
        (
            "user-agent".into(),
            if sess.cfg.trust_tunnel {
                TT_USER_AGENT.into()
            } else {
                USER_AGENT.into()
            },
        ),
    ];
    if authlen != 0 {
        fields.push(("proxy-authorization".into(), auth));
    }
    if sess.cfg.padding {
        fields.push(("padding".into(), padding_value()));
    }
    // `ngtcp2_conn_open_bidi_stream` — failure logs "open stream error: %d"
    // and leaves the member unopened (no map entry, no disconnect).
    let Some(sid) = q.open_bidi() else {
        return;
    };
    let block = h3::qpack::encode_block(
        &fields
            .iter()
            .map(|(a, b)| (a.as_str(), b.as_str()))
            .collect::<Vec<_>>(),
    );
    let data = h3::frame(h3::FRAME_HEADERS, &block);
    let mut st = sess.st.lock().unwrap();
    if st.dead.is_some() {
        return;
    }
    st.send_bufs.entry(sid).or_default().push_back(SendChunk {
        data: data.into(),
        off: 0,
        fin: false,
        part: 0,
    });
    st.sid_member.insert(sid, id);
    st.req.insert(sid, ReqSt::connect());
    st.map.insert(id, sid);
    st.ctxs.insert(
        id,
        Ctx {
            sid,
            pad_tx: 0,
            pad_rx: PadRx::default(),
            grpc_rx: GrpcRx::default(),
        },
    );
}

/// `submitPayload:` — `map[logical]` → sid, then wrap per `padding`/`grpc`
/// and queue a `WritePkt`.
#[cfg(test)]
fn submit_payload(sess: &Arc<Session>, id: u32, data: Vec<u8>) {
    let mut buffer = Vec::with_capacity(write_capacity(&sess.cfg, data.len()));
    buffer.resize(SEND_HEADROOM, 0);
    buffer.extend_from_slice(&data);
    submit_payload_owned(sess, id, PendingWrite { buffer, part: 0 });
}

/// Fill framing in reserved headroom. The accepted payload never moves or
/// gets copied again when padding/protobuf and the DATA frame are added.
#[cfg(test)]
fn submit_payload_owned(sess: &Arc<Session>, id: u32, pending: PendingWrite) {
    submit_payload_locked(&sess.cfg, &mut sess.st.lock().unwrap(), id, pending);
}

fn submit_payload_locked(cfg: &Cfg, st: &mut SessionSt, id: u32, mut pending: PendingWrite) {
    if !st.send.pending(pending.part) {
        return;
    }
    let Some(sid) = st.map.get(&id).copied() else {
        st.send.cancel_part(pending.part, 0, 0);
        return;
    };
    let n = pending.buffer.len() - SEND_HEADROOM;
    let mut prefix = Vec::with_capacity(SEND_HEADROOM);
    let mut padding = 0usize;
    let mut inner = Vec::with_capacity(11);
    if cfg.padding {
        let Some(ctx) = st.ctxs.get_mut(&id) else {
            st.send.cancel_part(pending.part, 0, 0);
            return;
        };
        if ctx.pad_tx < PADDING_PACKETS {
            ctx.pad_tx += 1;
            padding = (rand_u32() % 256) as usize;
            inner.extend_from_slice(&(n as u16).to_be_bytes());
            inner.push(padding as u8);
        }
    } else if cfg.grpc {
        inner.push(0x0a);
        uvarint(&mut inner, n as u64);
    }
    h3::put_varint(&mut prefix, h3::FRAME_DATA);
    h3::put_varint(&mut prefix, (inner.len() + n + padding) as u64);
    prefix.extend_from_slice(&inner);
    let start = SEND_HEADROOM - prefix.len();
    pending.buffer[start..SEND_HEADROOM].copy_from_slice(&prefix);
    for _ in 0..padding {
        pending.buffer.push((rand_u32() & 0xff) as u8);
    }
    let bytes = Bytes::from(pending.buffer).slice(start..);
    st.write_q.push_back(WritePkt {
        member: id,
        sid,
        data: bytes,
        part: pending.part,
        finish: false,
    });
}

fn cancel_queued(st: &mut SessionSt, id: u32, detach: bool) {
    // Drop unsent allocations before releasing their reservations. Framed
    // receipts remain charged while Quinn holds any shared slice.
    st.ops.retain(|op|!matches!(op,Op::Open(member,_)|Op::Write(member,_)|Op::Finish(member,_) if *member==id));
    st.write_q.retain(|packet| packet.member != id);
    if st
        .current
        .as_ref()
        .is_some_and(|packet| packet.member == id)
    {
        st.current = None;
    }
    if let Some(sid) = st.map.get(&id).copied() {
        st.send_bufs.remove(&sid);
    }
    for receipt in &mut st.ack_q {
        if receipt.member == id {
            receipt.accepted = true;
        }
    }
    st.send.fail(id, detach, 0, 0);
    retire_acked(st);
}

fn close_stream(sess: &Arc<Session>, q: &mut Quic, id: u32, code: u64) {
    let sid = {
        let mut st = sess.st.lock().unwrap();
        cancel_queued(&mut st, id, false);
        let sid = st.map.remove(&id);
        if let Some(s) = sid {
            st.sid_member.remove(&s);
            retire_request(&mut st, s);
            st.send_bufs.remove(&s);
            st.ctxs.remove(&id);
            st.write_q.retain(|packet| packet.member != id);
            if st
                .current
                .as_ref()
                .is_some_and(|packet| packet.member == id)
            {
                st.current = None;
            }
        }
        sid
    };
    if let Some(sid) = sid {
        let _ = q.stream_reset(sid, code);
        let _ = q.stream_stop(sid, code);
        q.retire_receive(sid);
        retire_acked(&mut sess.st.lock().unwrap());
        if let Some(m) = sess.members.lock().unwrap().remove(&id) {
            if code == 0 {
                m.mark_closed();
            } else {
                m.fail("HTTP/3 request failed");
            }
        }
    }
}

fn detach_reader(sess: &Arc<Session>, q: &mut Quic, id: u32) {
    let detached = {
        let mut st = sess.st.lock().unwrap();
        if let Some(account) = st.send.accounts.get_mut(&id) {
            account.detached = true;
        }
        let room = !st.write_blocked;
        st.send.notify(room);
        st.map.get(&id).copied().and_then(|sid| {
            let request = st.req.get_mut(&sid)?;
            let cancel = !request.recv_ended || request.headers_blocked;
            request.recv_ended = true;
            request.headers_blocked = false;
            request.buf = Vec::new();
            let closed = request.send_ended;
            if cancel {
                decoder_instruction(&mut st, u64::from(sid), 6, 0x40);
            }
            st.blocked.retain(|section| section.sid != sid);
            st.resume_reads.remove(&sid);
            st.paused_reads.remove(&sid);
            st.paused_reads.remove(&sid);
            Some((sid, closed))
        })
    };
    if let Some((sid, closed)) = detached {
        let _ = q.stream_stop(sid, 0);
        q.retire_receive(sid);
        if closed {
            on_stream_close(sess, sid);
        }
    } else {
        sess.members.lock().unwrap().remove(&id);
    }
}

// ---------------------------------------------------------------------------
// The writeQueue engine — `maybeDequeueWrite`/`doWriteData`/`flushEgress`.
// ---------------------------------------------------------------------------

/// `doWriteData`'s outcome on one `currentWrite`.
enum Serve {
    Done,
    /// `closeWithReason` pending — drop `st` before `kill_reason`.
    Kill(String),
}

/// `doWriteData` — `map[streamId]` → `resume_stream`; the packet's payload
/// becomes a DATA extent on the stream and an `ackQueue` entry.
fn do_write(sess: &Arc<Session>, st: &mut SessionSt, pkt: WritePkt) -> Serve {
    let Some(sid) = st.map.get(&pkt.member).copied() else {
        st.send.cancel_part(pkt.part, 0, 0);
        return Serve::Done;
    };
    if !st.req.contains_key(&sid) {
        return Serve::Kill(format!(
            "http3 session <{}> resume stream error: (unknown)",
            sess.cfg.host
        ));
    }
    if pkt.finish {
        st.send_bufs.entry(sid).or_default().push_back(SendChunk {
            data: Bytes::new(),
            off: 0,
            fin: true,
            part: pkt.part,
        });
        return Serve::Done;
    }
    st.send.retain_part(pkt.part);
    st.send_bufs.entry(sid).or_default().push_back(SendChunk {
        data: pkt.data.clone(),
        off: 0,
        fin: pkt.finish,
        part: pkt.part,
    });
    st.ack_q.push_back(AckEnt {
        member: pkt.member,
        sid,
        part: pkt.part,
        bytes: pkt.data,
        accepted: false,
    });
    if st.ack_q.len() >= ACK_HIGH {
        st.write_blocked = true;
        st.flags |= 0x80;
    }
    Serve::Done
}

/// `maybeDequeueWrite` — one `currentWrite` at a time.
fn maybe_dequeue(sess: &Arc<Session>) {
    loop {
        let mut st = sess.st.lock().unwrap();
        if st.write_blocked || st.dead.is_some() {
            return;
        }
        if st.current.is_none() {
            st.current = st.write_q.pop_front();
        }
        let Some(pkt) = st.current.take() else {
            return;
        };
        match do_write(sess, &mut st, pkt) {
            Serve::Done => {
                st.current = None;
            }
            Serve::Kill(reason) => {
                drop(st);
                sess.kill_reason(&reason);
                return;
            }
        }
        drop(st);
    }
}

fn retire_acked(st: &mut SessionSt) {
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
        st.flags &= !0x80;
    }
    st.send.notify(!st.write_blocked);
}

fn flush_send(sess: &Arc<Session>, q: &mut Quic) {
    let mut st = sess.st.lock().unwrap();
    let sids: Vec<_> = st.send_bufs.keys().copied().collect();
    for sid in sids {
        let Some(mut queue) = st.send_bufs.remove(&sid) else {
            continue;
        };
        loop {
            let Some(chunk) = queue.front_mut() else {
                break;
            };
            if chunk.off < chunk.data.len() {
                let mut pending = [chunk.data.slice(chunk.off..)];
                match q.stream_write_chunks(sid, &mut pending) {
                    Ok(0) => break,
                    Ok(n) => {
                        chunk.off += n;
                        continue;
                    }
                    Err(error) if error.kind() == io::ErrorKind::WouldBlock => break,
                    Err(error) => {
                        drop(st);
                        sess.kill_reason(&format!("http3 stream write: {error}"));
                        return;
                    }
                }
            }
            let part = chunk.part;
            let fin = chunk.fin;
            if fin {
                if let Err(error) = q.stream_finish(sid) {
                    drop(st);
                    sess.kill_reason(&format!("http3 stream finish: {error}"));
                    return;
                }
            }
            queue.pop_front();
            if fin {
                st.send.complete_part(part);
            } else if part != 0 {
                if let Some(receipt) = st.ack_q.iter_mut().find(|receipt| receipt.part == part) {
                    receipt.accepted = true;
                }
                st.send.deliver_part(part);
            }
        }
        if !queue.is_empty() {
            st.send_bufs.insert(sid, queue);
        }
    }
    retire_acked(&mut st);
}

fn on_send_done(sess: &Arc<Session>, sid: StreamId) {
    let closed = {
        let mut st = sess.st.lock().unwrap();
        st.send_bufs.remove(&sid);
        for receipt in &mut st.ack_q {
            if receipt.sid == sid {
                receipt.accepted = true;
            }
        }
        retire_acked(&mut st);
        st.req.get_mut(&sid).is_some_and(|request| {
            request.send_ended = true;
            request.recv_ended
        })
    };
    if closed {
        on_stream_close(sess, sid);
    }
}

// ---------------------------------------------------------------------------
// Inbound — `recv_header`/`recv_data`/`stream_close`/`end_stream`.
// ---------------------------------------------------------------------------

const QPACK_ENCODER_STREAM_ERROR: u64 = 0x201;

fn frame_error(st: &mut SessionSt, code: u64, reason: &str) {
    if st.dead.is_none() {
        st.dead = Some(format!("HTTP/3 {reason} (0x{code:x})"));
        st.protocol_error = Some(code);
    }
}

fn send_protocol_error(sess: &Arc<Session>, q: &mut Quic) -> bool {
    let error = {
        let mut st = sess.st.lock().unwrap();
        st.protocol_error
            .take()
            .map(|code| (code, st.dead.clone().unwrap_or_default()))
    };
    if let Some((code, reason)) = error {
        q.close_application(code, &reason);
        sess.kill_reason(&reason);
        true
    } else {
        false
    }
}

fn decoder_instruction(st: &mut SessionSt, value: u64, bits: u8, prefix: u8) -> bool {
    if st.dead.is_some() {
        return false;
    }
    if st.dec_out.len() > 2000 {
        frame_error(st, 0x107, "QPACK feedback not draining");
        return false;
    }
    pint(&mut st.dec_out, value, bits, prefix);
    true
}

fn acknowledge_section(st: &mut SessionSt, sid: StreamId, required: u64) {
    if required != 0 && decoder_instruction(st, u64::from(sid), 7, 0x80) {
        st.qp_known_received = st.qp_known_received.max(required);
    }
}

fn retire_request(st: &mut SessionSt, sid: StreamId) {
    if let Some(request) = st.req.remove(&sid) {
        if !request.recv_ended || request.headers_blocked {
            decoder_instruction(st, u64::from(sid), 6, 0x40);
        }
    }
    st.blocked.retain(|section| section.sid != sid);
    st.resume_reads.remove(&sid);
}

fn message_error(st: &mut SessionSt, sid: StreamId, error: message::Error) {
    match error {
        message::Error::Sequence => frame_error(st, 0x105, "invalid CONNECT response frame order"),
        message::Error::Malformed(_) => {
            if let Some(request) = st.req.get_mut(&sid) {
                if !request.message_failed {
                    request.message_failed = true;
                    if let Some(id) = st.sid_member.get(&sid).copied() {
                        st.ops.push_back(Op::Reject(id, 0x10e));
                    }
                }
            }
        }
    }
}

struct ReadContext {
    reader: Option<Arc<Member>>,
    quota: Arc<receive::Quota>,
}

impl ReadContext {
    fn member(&self) -> Option<&Arc<Member>> {
        self.reader
            .as_ref()
            .filter(|member| !member.closed.load(Ordering::Acquire))
    }
    fn abandoned(&self) -> bool {
        self.reader
            .as_ref()
            .is_some_and(|member| member.closed.load(Ordering::Acquire))
    }
    fn room(&self) -> usize {
        self.member().map_or(usize::MAX, |member| {
            self.quota.available_or_arm(&member.received)
        })
    }
}

fn read_context(sess: &Arc<Session>, sid: StreamId) -> ReadContext {
    let (reader, quota) = {
        let st = sess.st.lock().unwrap();
        let reader = st
            .sid_member
            .get(&sid)
            .and_then(|id| sess.members.lock().unwrap().get(id).cloned());
        (reader, st.receive.clone())
    };
    quota.bind(sess);
    ReadContext { reader, quota }
}

fn unwrap_data(cfg: &Cfg, ctx: Option<&mut Ctx>, data: &[u8]) -> Result<Vec<u8>, &'static str> {
    let mut out = Vec::with_capacity(data.len());
    if cfg.grpc {
        let ctx = ctx.ok_or("http3 missing grpc receive context")?;
        ctx.grpc_rx
            .feed(data, &mut |chunk| out.extend_from_slice(chunk))?;
    } else if cfg.padding {
        let ctx = ctx.ok_or("http3 missing padding receive context")?;
        ctx.pad_rx
            .feed(data, &mut |chunk| out.extend_from_slice(chunk));
    } else {
        out.extend_from_slice(data);
    }
    debug_assert!(out.capacity() <= data.len());
    Ok(out)
}

fn on_req_readable(sess: &Arc<Session>, q: &mut Quic, sid: StreamId) {
    if sid.initiator() == quinn_proto::Side::Server {
        frame_error(
            &mut sess.st.lock().unwrap(),
            0x103,
            "peer bidirectional stream",
        );
        send_protocol_error(sess, q);
        return;
    }
    sess.st.lock().unwrap().resume_reads.remove(&sid);
    if q.stream_received_reset(sid).is_some() {
        let id = sess.st.lock().unwrap().sid_member.get(&sid).copied();
        if let Some(id) = id {
            close_stream(sess, q, id, 0x10c);
        }
        return;
    }
    let context = read_context(sess, sid);
    let mut scratch = [0; 16384];
    loop {
        let paused = req_parse_with(sess, sid, &context);
        if send_protocol_error(sess, q) {
            return;
        }
        if paused
            || context.abandoned()
            || sess
                .st
                .lock()
                .unwrap()
                .req
                .get(&sid)
                .is_none_or(|r| r.message_failed || r.recv_ended)
        {
            return;
        }
        let room = context.room().min(scratch.len());
        if room == 0 {
            sess.st.lock().unwrap().paused_reads.insert(sid);
            return;
        }
        match q.stream_read(sid, &mut scratch[..room]) {
            Ok(0) => {
                on_response_end(sess, sid);
                send_protocol_error(sess, q);
                q.retire_receive(sid);
                return;
            }
            Ok(n) => {
                if let Some(r) = sess.st.lock().unwrap().req.get_mut(&sid) {
                    r.buf.extend_from_slice(&scratch[..n]);
                }
            }
            Err(error) if error.kind() == io::ErrorKind::WouldBlock => return,
            Err(_) => {
                let id = sess.st.lock().unwrap().sid_member.get(&sid).copied();
                if let Some(id) = id {
                    close_stream(sess, q, id, 0x10c);
                }
                return;
            }
        }
    }
}

fn on_response_end(sess: &Arc<Session>, sid: StreamId) {
    let (id, closed) = {
        let mut st = sess.st.lock().unwrap();
        let Some(request) = st.req.get_mut(&sid) else {
            return;
        };
        if request.headers_blocked || request.message_failed {
            return;
        }
        if request.data_rem != 0 || request.cur.is_some() || !request.buf.is_empty() {
            frame_error(&mut st, 0x106, "truncated response frame at FIN");
            return;
        }
        if let Err(error) = request.message.finish() {
            message_error(&mut st, sid, error);
            return;
        }
        request.recv_ended = true;
        let closed = request.send_ended;
        st.paused_reads.remove(&sid);
        (st.sid_member.get(&sid).copied(), closed)
    };
    if let Some(member) = id.and_then(|id| sess.members.lock().unwrap().get(&id).cloned()) {
        member.eof();
    }
    if closed {
        on_stream_close(sess, sid);
    }
}

fn req_parse(sess: &Arc<Session>, sid: StreamId) -> bool {
    req_parse_with(sess, sid, &read_context(sess, sid))
}

fn req_parse_with(sess: &Arc<Session>, sid: StreamId, context: &ReadContext) -> bool {
    loop {
        if context.abandoned() {
            return false;
        }
        enum Ev {
            Data(Arc<Member>, receive::Chunk),
            Fatal(&'static str),
            Header(HeaderStep),
            Error(u64, &'static str),
            Message(message::Error),
            Wait,
            Again,
        }
        let event = {
            let mut st = sess.st.lock().unwrap();
            if st.dead.is_some() {
                return false;
            }
            st.paused_reads.remove(&sid);
            let SessionSt {
                req, qpdec, ctxs, ..
            } = &mut *st;
            let Some(r) = req.get_mut(&sid) else {
                return false;
            };
            if r.message_failed || r.recv_ended {
                return false;
            }
            if r.headers_blocked {
                st.paused_reads.insert(sid);
                return true;
            }
            if r.data_rem > 0 {
                let n = r.data_rem.min(r.buf.len() as u64) as usize;
                if n == 0 {
                    Ev::Wait
                } else if let Some(member) = context.member() {
                    let room = context.quota.available_or_arm(&member.received);
                    let n = n.min(room);
                    if n == 0 {
                        st.paused_reads.insert(sid);
                        return true;
                    }
                    let transfer = !sess.cfg.grpc
                        && !sess.cfg.padding
                        && n == r.buf.len()
                        && r.buf.capacity() <= room
                        && r.buf.capacity() <= n.saturating_mul(2);
                    let retained = if transfer { r.buf.capacity() } else { n };
                    let credit = context
                        .quota
                        .reserve(&member.received, retained)
                        .expect("one receive producer; readers only return credit");
                    let output = if transfer {
                        Ok(std::mem::take(&mut r.buf))
                    } else {
                        let result = unwrap_data(&sess.cfg, ctxs.get_mut(&member.id), &r.buf[..n]);
                        r.buf.drain(..n);
                        result
                    };
                    r.data_rem -= n as u64;
                    match output {
                        Ok(data) if !data.is_empty() => {
                            Ev::Data(member.clone(), receive::Chunk::new(data, credit))
                        }
                        Ok(_) => {
                            drop(credit);
                            Ev::Again
                        }
                        Err(reason) => {
                            drop(credit);
                            Ev::Fatal(reason)
                        }
                    }
                } else {
                    r.buf.drain(..n);
                    r.data_rem -= n as u64;
                    Ev::Again
                }
            } else if let Some((typ, len)) = r.cur {
                if typ == h3::FRAME_HEADERS {
                    match header_step(qpdec, r) {
                        Ok(step) => Ev::Header(step),
                        Err(error) => Ev::Error(
                            if h3::qpack::is_size_error(&error) {
                                0x107
                            } else {
                                0x200
                            },
                            "invalid QPACK response field",
                        ),
                    }
                } else {
                    let n = len.min(r.buf.len() as u64) as usize;
                    if n == 0 {
                        Ev::Wait
                    } else {
                        r.buf.drain(..n);
                        r.cur = (len != n as u64).then_some((typ, len - n as u64));
                        Ev::Again
                    }
                }
            } else if let Some((typ, len, used)) = frame_hdr(&r.buf) {
                r.buf.drain(..used);
                if matches!(typ, 2 | 3 | 4 | 6 | 7 | 8 | 9 | 13) {
                    Ev::Error(0x105, "invalid response frame type")
                } else if typ == 5 {
                    Ev::Error(0x108, "PUSH_PROMISE without push credit")
                } else if typ == h3::FRAME_DATA {
                    match r.message.data(len) {
                        Ok(()) => {
                            r.data_rem = len;
                            Ev::Again
                        }
                        Err(error) => Ev::Message(error),
                    }
                } else if typ == h3::FRAME_HEADERS {
                    match r.message.begin_headers() {
                        Ok(()) => {
                            r.cur = Some((typ, len));
                            Ev::Again
                        }
                        Err(error) => Ev::Message(error),
                    }
                } else {
                    if len != 0 {
                        r.cur = Some((typ, len));
                    }
                    Ev::Again
                }
            } else {
                Ev::Wait
            }
        };
        match event {
            Ev::Wait => return false,
            Ev::Again | Ev::Header(HeaderStep::Again) => {}
            Ev::Error(code, reason) => {
                frame_error(&mut sess.st.lock().unwrap(), code, reason);
                return false;
            }
            Ev::Message(error) | Ev::Header(HeaderStep::MessageError(error)) => {
                message_error(&mut sess.st.lock().unwrap(), sid, error);
                return false;
            }
            Ev::Data(member, chunk) => member.deliver_chunk(chunk),
            Ev::Fatal(reason) => {
                sess.kill_reason(reason);
                return false;
            }
            Ev::Header(HeaderStep::Wait) => return false,
            Ev::Header(HeaderStep::RejectStatus) => {
                on_bad_status(sess, sid);
                return false;
            }
            Ev::Header(HeaderStep::Done(required, outcome)) => {
                {
                    let mut st = sess.st.lock().unwrap();
                    acknowledge_section(&mut st, sid, required);
                    st.encoder_work = 0;
                }
                match outcome {
                    Ok(()) => on_headers_ready(sess, sid),
                    Err(error) => {
                        message_error(&mut sess.st.lock().unwrap(), sid, error);
                        return false;
                    }
                }
            }
            Ev::Header(HeaderStep::Blocked(prefix)) => {
                let mut st = sess.st.lock().unwrap();
                if st.blocked.len() >= 100 {
                    frame_error(&mut st, 0x200, "too many QPACK blocked streams");
                    return false;
                }
                st.blocked.push_back(BlockedSection { sid, prefix });
                st.paused_reads.insert(sid);
                return true;
            }
        }
    }
}

#[cfg(test)]
fn on_req_data(sess: &Arc<Session>, sid: StreamId, data: &[u8]) {
    if data.is_empty() {
        return;
    }
    let context = read_context(sess, sid);
    let Some(member) = context.member() else {
        return;
    };
    let credit = context.quota.reserve(&member.received, data.len()).unwrap();
    let output = {
        let mut st = sess.st.lock().unwrap();
        unwrap_data(&sess.cfg, st.ctxs.get_mut(&member.id), data)
    };
    match output {
        Ok(data) if !data.is_empty() => member.deliver_chunk(receive::Chunk::new(data, credit)),
        Ok(_) => {}
        Err(reason) => sess.kill_reason(reason),
    }
}

fn on_headers_ready(sess: &Arc<Session>, sid: StreamId) {
    let id = sess.st.lock().unwrap().sid_member.get(&sid).copied();
    if let Some(member) = id.and_then(|id| sess.members.lock().unwrap().get(&id).cloned()) {
        member.opened.store(true, Ordering::SeqCst);
    }
}

fn on_bad_status(sess: &Arc<Session>, sid: StreamId) {
    let id = {
        let mut st = sess.st.lock().unwrap();
        if let Some(r) = st.req.get_mut(&sid) {
            r.message_failed = true;
        }
        st.sid_member.get(&sid).copied()
    };
    if let Some(id) = id {
        if let Some(member) = sess.members.lock().unwrap().get(&id).cloned() {
            member.mark_closed();
        }
        sess.close_member(id);
    }
}

#[cfg(test)]
fn on_fields(sess: &Arc<Session>, sid: StreamId, fields: &[(String, String)]) {
    for (name, value) in fields {
        if name == ":status" {
            if value == "200" {
                on_headers_ready(sess, sid);
            } else {
                on_bad_status(sess, sid);
            }
        }
    }
}

/// `stream_close` — unlink the ctx, drop `map[logical]`, `didDisconnect`.
fn on_stream_close(sess: &Arc<Session>, sid: StreamId) {
    let member = {
        let mut st = sess.st.lock().unwrap();
        let id = st.sid_member.remove(&sid);
        retire_request(&mut st, sid);
        st.send_bufs.remove(&sid);
        if let Some(i) = id {
            st.map.remove(&i);
            st.ctxs.remove(&i);
            sess.members.lock().unwrap().remove(&i)
        } else {
            None
        }
    };
    if let Some(m) = member {
        m.mark_closed();
    }
}

fn retry_blocked(sess: &Arc<Session>) {
    let count = sess.st.lock().unwrap().blocked.len();
    for _ in 0..count {
        let ready = {
            let mut st = sess.st.lock().unwrap();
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
            req_parse(sess, sid);
            sess.st.lock().unwrap().resume_reads.insert(sid);
        }
    }
}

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

/// `Readable` on a uni stream — classify (control/qpack-enc/qpack-dec),
/// then serve control frames and encoder instructions.
fn on_uni_readable(sess: &Arc<Session>, q: &mut Quic, sid: StreamId) {
    let mut scratch = [0; 8192];
    loop {
        match q.stream_read(sid, &mut scratch) {
            Ok(0) => {
                end_uni(sess, sid);
                q.retire_receive(sid);
                send_protocol_error(sess, q);
                return;
            }
            Ok(n) => {
                let stop_unknown = feed_uni_data(sess, sid, &scratch[..n]);
                if send_protocol_error(sess, q) {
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
                end_uni(sess, sid);
                q.retire_receive(sid);
                send_protocol_error(sess, q);
                return;
            }
        }
    }
}

/// Return true for an unknown stream type, which the native client stops
/// with 0x103. Retain at most one partial eight-byte stream-type varint.
fn feed_uni_data(sess: &Arc<Session>, sid: StreamId, mut data: &[u8]) -> bool {
    let encoder = {
        let mut st = sess.st.lock().unwrap();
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
        feed_qpack_encoder(sess);
    }
    false
}

fn end_uni(sess: &Arc<Session>, sid: StreamId) {
    let mut st = sess.st.lock().unwrap();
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

fn feed_qpack_encoder(sess: &Arc<Session>) {
    let fed = {
        let mut st = sess.st.lock().unwrap();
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
        retry_blocked(sess);
        let mut st = sess.st.lock().unwrap();
        let received = st.qpdec.insert_count();
        if st.dead.is_none() && received > st.qp_known_received {
            let increment = received - st.qp_known_received;
            if decoder_instruction(&mut st, increment, 6, 0) {
                st.qp_known_received = received;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// `setupHTTP3` + the pump.
// ---------------------------------------------------------------------------

/// `setupHTTP3` — our three uni streams: control + SETTINGS, QPACK encoder,
/// QPACK decoder (`streams_uni_left >= 3` gate first).
fn setup_h3(sess: &Arc<Session>, q: &mut Quic) -> io::Result<()> {
    let ctrl = q
        .open_uni()
        .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "http3 uni streams exhausted"))?;
    q.stream_write(ctrl, &[0x00])
        .map_err(|e| io::Error::new(e.kind(), format!("http3 control stream: {e}")))?;
    // The binary's fixed pair: QPACK_MAX_TABLE_CAPACITY=4096,
    // QPACK_BLOCKED_STREAMS=100 (`nghttp3_settings_default` overrides).
    let settings = h3::frame(h3::FRAME_SETTINGS, &h3::settings_payload());
    q.stream_write(ctrl, &settings)
        .map_err(|e| io::Error::new(e.kind(), format!("http3 settings: {e}")))?;
    let enc = q
        .open_uni()
        .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "http3 uni streams exhausted"))?;
    q.stream_write(enc, &[0x02])
        .map_err(|e| io::Error::new(e.kind(), format!("http3 encoder stream: {e}")))?;
    let dec = q
        .open_uni()
        .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "http3 uni streams exhausted"))?;
    q.stream_write(dec, &[0x03])
        .map_err(|e| io::Error::new(e.kind(), format!("http3 decoder stream: {e}")))?;
    let mut st = sess.st.lock().unwrap();
    st.ctrl_sid = Some(ctrl);
    st.enc_sid = Some(enc);
    st.dec_sid = Some(dec);
    Ok(())
}

fn frame_hdr(buf: &[u8]) -> Option<(u64, u64, usize)> {
    let (typ, tn) = h3::get_varint(buf)?;
    let (len, ln) = h3::get_varint(&buf[tn..])?;
    Some((typ, len, tn + ln))
}

/// The QUIC pump — `doReceiveDataWithSocket:` + `flushEgress` +
/// `updateFlushTimer` in one loop.
fn h3s_pump(mut q: Quic, kick_rd: std::net::UdpSocket, sess: Arc<Session>) {
    if let Err(e) = q.wait_connected(crate::quic::HANDSHAKE_TIMEOUT) {
        let reason = q
            .lost()
            .map(str::to_string)
            .unwrap_or_else(|| e.to_string());
        if q.lost_crypto() {
            sess.kill_reason(&format!("cert verify error => {reason}"));
        } else {
            sess.conn_gone(format!("ngtcp2_conn_read_pkt => {reason}"));
        }
        return;
    }
    if let Err(e) = setup_h3(&sess, &mut q) {
        sess.conn_gone(e.to_string());
        return;
    }
    // `notifyDidHandshake` — `setupHTTP3` then `muxSessionDidHandshake:`.
    sess.handshaked.store(true, Ordering::SeqCst);
    let mut tmp = [0u8; 64];
    loop {
        if sess.closed.load(Ordering::SeqCst) {
            return;
        }
        retire_acked(&mut sess.st.lock().unwrap());
        apply_ops(&sess, &mut q);
        let resumed = {
            let mut st = sess.st.lock().unwrap();
            let mut ready: HashSet<_> = st.resume_reads.drain().collect();
            if sess.read_ready.swap(false, Ordering::AcqRel) {
                ready.extend(st.paused_reads.iter().copied());
            }
            ready
        };
        for sid in resumed {
            on_req_readable(&sess, &mut q, sid);
        }
        {
            let st = sess.st.lock().unwrap();
            if st.paused_reads.is_empty() {
                st.receive.waiting.store(false, Ordering::Release);
            }
        }
        maybe_dequeue(&sess);
        flush_send(&sess, &mut q);
        // Decoder-stream bytes (section acks).
        {
            let mut st = sess.st.lock().unwrap();
            if !st.dec_out.is_empty() {
                if let Some(dsid) = st.dec_sid {
                    if let Ok(n) = q.stream_write(dsid, &st.dec_out) {
                        st.dec_out.drain(..n);
                    }
                } else {
                    st.dec_out.clear();
                }
            }
        }
        if send_protocol_error(&sess, &mut q) {
            return;
        }
        let idle_deadline = match sess.check_idle(Instant::now()) {
            Ok(deadline) => deadline,
            Err(()) => {
                let reason = sess
                    .st
                    .lock()
                    .unwrap()
                    .dead
                    .clone()
                    .unwrap_or_else(|| "HTTP/3 session closed".into());
                q.close_application(0, &reason);
                sess.kill_reason(&reason);
                return;
            }
        };
        // Poll once for the earlier transport or empty-session deadline.
        let timeout_ms = q
            .poll_timeout()
            .into_iter()
            .chain(idle_deadline)
            .min()
            .map(|t| {
                t.saturating_duration_since(Instant::now())
                    .as_millis()
                    .min(i32::MAX as u128) as i32
            })
            .unwrap_or(-1);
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
            if !sess.closed.load(Ordering::SeqCst) {
                sess.kill_reason(&format!("ngtcp2_conn_read_pkt => {e}"));
            }
            return;
        }
        if let Some(e) = q.send_err() {
            if !sess.closed.load(Ordering::SeqCst) {
                // `handleSocketError` — non-transient `sendmsg` errno.
                sess.kill_reason(&format!("sendmsg returned error: {e}"));
            }
            return;
        }
        if !q.is_connected() {
            if !sess.closed.load(Ordering::SeqCst) {
                let r = q.lost().unwrap_or("connection lost").to_string();
                if q.lost_crypto() {
                    sess.kill_reason(&format!("cert verify error => {r}"));
                } else {
                    // The retriable `ngtcp2_conn_read_pkt` codes route
                    // through `reconnectWithReason:` (tries ladder).
                    sess.conn_gone(format!("ngtcp2_conn_read_pkt => {r}"));
                }
            }
            return;
        }
        {
            let mut st = sess.st.lock().unwrap();
            let rx = q.rx_count();
            if rx != st.rx_seen {
                st.rx_seen = rx;
                st.last_ingress = Instant::now();
            }
        }
        while let Some(sid) = q.take_readable() {
            if sid.dir() == quinn_proto::Dir::Uni {
                on_uni_readable(&sess, &mut q, sid);
            } else {
                on_req_readable(&sess, &mut q, sid);
            }
        }
        while let Some(sid) = q.take_finished() {
            on_send_done(&sess, sid);
        }
        while let Some(sid) = q.take_stopped() {
            let (critical, id) = {
                let st = sess.st.lock().unwrap();
                (
                    [st.ctrl_sid, st.enc_sid, st.dec_sid].contains(&Some(sid)),
                    st.sid_member.get(&sid).copied(),
                )
            };
            if critical {
                frame_error(
                    &mut sess.st.lock().unwrap(),
                    0x104,
                    "peer stopped a critical stream",
                );
            } else if let Some(id) = id {
                close_stream(&sess, &mut q, id, 0x10c);
            }
        }
        while q.take_writable().is_some() {}
        while let Some(sid) = q.accept_uni() {
            if sid.dir() == quinn_proto::Dir::Uni {
                on_uni_readable(&sess, &mut q, sid);
            } else {
                frame_error(
                    &mut sess.st.lock().unwrap(),
                    0x103,
                    "peer bidirectional stream",
                );
            }
        }
        if send_protocol_error(&sess, &mut q) {
            return;
        }
        {
            let dead = sess.st.lock().unwrap().dead.clone();
            if let Some(reason) = dead {
                if !sess.closed.load(Ordering::SeqCst) {
                    sess.kill_reason(&reason);
                }
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Datagram channels — `DLWUoTBackend`'s framing on a member stream.
// ---------------------------------------------------------------------------

/// `DLWUoTBackend`'s wire address: `0‖ip4‖port`, `1‖ip6‖port`,
/// `2‖dlen‖dom‖port`.
fn uot_addr(host: &str, port: u16) -> Result<Vec<u8>, String> {
    let mut a = Vec::new();
    match host.parse::<std::net::IpAddr>() {
        Ok(std::net::IpAddr::V4(ip)) => {
            a.push(0u8);
            a.extend_from_slice(&ip.octets());
        }
        Ok(std::net::IpAddr::V6(ip)) => {
            a.push(1u8);
            a.extend_from_slice(&ip.octets());
        }
        Err(_) => {
            if host.len() > 255 {
                return Err(format!("udp destination {host:?} is too long"));
            }
            a.push(2u8);
            a.push(host.len() as u8);
            a.extend_from_slice(host.as_bytes());
        }
    }
    a.extend_from_slice(&port.to_be_bytes());
    Ok(a)
}

/// The TrustTunnel 37-byte destination header — v4 at offset 34 (raw, 30
/// relative), v6 at 22 (18 relative), port at 38 (34 relative).
fn tt_addr(host: &str, port: u16) -> Result<[u8; 37], String> {
    let mut h = [0u8; 37];
    match host.parse::<std::net::IpAddr>() {
        Ok(std::net::IpAddr::V4(ip)) => h[30..34].copy_from_slice(&ip.octets()),
        Ok(std::net::IpAddr::V6(ip)) => h[18..34].copy_from_slice(&ip.octets()),
        Err(_) => return Err(format!("trusttunnel udp needs an IP, not {host:?}")),
    }
    h[34..36].copy_from_slice(&port.to_be_bytes());
    Ok(h)
}

/// The UoT datagram channel — `forwardBuffer:`/`parseWithBytes:` states
/// 0..5 identical to the h2 backend's, on an h3 member stream.
struct H3Udp {
    s: Box<dyn Stream>,
    v2: bool,
    addr: Vec<u8>,
    request_sent: bool,
    state: u8,
    chunk_len: u32,
    chunk_off: usize,
    addr_skip: usize,
    chunk: Vec<u8>,
    packets: VecDeque<Vec<u8>>,
}

impl H3Udp {
    fn feed(&mut self, data: &[u8]) -> io::Result<()> {
        let mut i = 0;
        while i < data.len() {
            let b = data[i];
            match self.state {
                0 => {
                    self.chunk_off = 0;
                    self.chunk_len = (b as u32) << 8;
                    self.state = 1;
                    i += 1;
                }
                1 => {
                    self.chunk_len |= b as u32;
                    self.chunk = Vec::with_capacity(self.chunk_len as usize);
                    self.state = 2;
                    i += 1;
                }
                2 => {
                    let take = (self.chunk_len as usize - self.chunk_off).min(data.len() - i);
                    self.chunk.extend_from_slice(&data[i..i + take]);
                    self.chunk_off += take;
                    i += take;
                    if self.chunk_off == self.chunk_len as usize {
                        self.packets.push_back(std::mem::take(&mut self.chunk));
                        self.state = if self.v2 { 0 } else { 3 };
                    }
                }
                3 => {
                    match b {
                        0 => {
                            self.addr_skip = 6;
                            self.state = 5;
                        }
                        1 => {
                            self.addr_skip = 18;
                            self.state = 5;
                        }
                        2 => self.state = 4,
                        _ => {}
                    }
                    i += 1;
                }
                4 => {
                    self.addr_skip = b as usize + 2;
                    self.state = 5;
                    i += 1;
                }
                5 => {
                    let take = self.addr_skip.min(data.len() - i);
                    self.addr_skip -= take;
                    i += take;
                    if self.addr_skip == 0 {
                        self.state = 0;
                    }
                }
                _ => return Err(invalid("h3 uot: parser state")),
            }
        }
        Ok(())
    }
}

impl Datagrams for H3Udp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut out = Vec::with_capacity(self.addr.len() + data.len() + 4);
        if self.v2 {
            if !self.request_sent {
                self.request_sent = true;
                out.push(0x01);
                out.extend_from_slice(&self.addr);
            }
        } else {
            out.extend_from_slice(&self.addr);
        }
        out.extend_from_slice(&(data.len() as u16).to_be_bytes());
        out.extend_from_slice(data);
        self.s.write_all(&out)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        loop {
            if let Some(pkt) = self.packets.pop_front() {
                if pkt.len() > buf.len() {
                    return Err(invalid("h3 uot reply larger than the caller's buffer"));
                }
                buf[..pkt.len()].copy_from_slice(&pkt);
                return Ok(pkt.len());
            }
            let mut tmp = [0u8; 16384];
            let n = self.s.read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "h3 uot channel closed",
                ));
            }
            self.feed(&tmp[..n])?;
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.s.poll_socket()
    }
}

/// `DLWTrustTunnelSession`'s datagram dialect — send
/// `[BE32(payload+37)][37B hdr][payload]`; recv `[BE32(hdr+payload)][36B
/// hdr][payload]`.
struct Tt3Udp {
    s: Box<dyn Stream>,
    addr: [u8; 37],
    buf: Vec<u8>,
    packets: VecDeque<Vec<u8>>,
}

impl Datagrams for Tt3Udp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut out = Vec::with_capacity(data.len() + 41);
        out.extend_from_slice(&((data.len() + 37) as u32).to_be_bytes());
        out.extend_from_slice(&self.addr);
        out.extend_from_slice(data);
        self.s.write_all(&out)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        loop {
            if let Some(pkt) = self.packets.pop_front() {
                if pkt.len() > buf.len() {
                    return Err(invalid("trusttunnel reply larger than the caller's buffer"));
                }
                buf[..pkt.len()].copy_from_slice(&pkt);
                return Ok(pkt.len());
            }
            let mut tmp = [0u8; 16384];
            let n = self.s.read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "trusttunnel udp channel closed",
                ));
            }
            self.buf.extend_from_slice(&tmp[..n]);
            while self.buf.len() >= 0x28 {
                let len = u32::from_be_bytes(self.buf[..4].try_into().unwrap()) as usize;
                if self.buf.len() < len + 4 || len < 36 {
                    break;
                }
                self.packets.push_back(self.buf[40..len + 4].to_vec());
                self.buf.drain(..len + 4);
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.s.poll_socket()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::Server;
    use quinn_proto::{Connection, ConnectionHandle, DatagramEvent, Dir, Endpoint};
    use rustls::pki_types::{CertificateDer, PrivateKeyDer};
    use std::net::UdpSocket;
    use std::sync::mpsc;
    use std::time::Duration;

    /// The minted CA + `quic.test` leaf shared with the quic/xhttp3 tests.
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

    /// `type == "HTTP3"` — `peer` feeds the QUIC SNI (`setupQuic`).
    fn srv(port: u16) -> Server {
        Server {
            kind: "HTTP3".into(),
            host: "127.0.0.1".into(),
            port,
            peer: "quic.test".into(),
            hpkp: ca_pin(),
            ..Server::default()
        }
    }

    // ---- pure helpers ---------------------------------------------------

    #[test]
    fn proxy_blob_layout() {
        let b = proxy_blob("example.com:443", "Basic dTpw");
        assert_eq!(&b[..2], &[0, 15]);
        assert_eq!(&b[2..17], b"example.com:443");
        assert_eq!(&b[17..19], &[0, 10]);
        assert_eq!(&b[19..], b"Basic dTpw");
        let b2 = proxy_blob("h:1", "");
        assert_eq!(b2.len(), 3 + 4);
        assert_eq!(&b2[5..7], &[0, 0]);
    }

    #[test]
    fn authority_and_auth() {
        assert_eq!(authority("example.com", 443), "example.com:443");
        assert_eq!(authority("::1", 443), "[::1]:443");
        assert_eq!(proxy_auth("u", "p"), Some("Basic dTpw".into()));
        assert_eq!(proxy_auth("", "p"), None);
    }

    #[test]
    fn padding_value_shape() {
        for _ in 0..32 {
            let v = padding_value();
            assert!((16..=31).contains(&v.len()));
            assert!(v[..16].chars().all(|c| c.is_ascii_hexdigit()));
            assert!(v[16..].chars().all(|c| c == '~'));
        }
    }

    #[test]
    fn grpc_send_prefix() {
        // sub_1001BAB70 — `0x0A` then `binary.Uvarint` (LEB128) length:
        // 300 = 0b1_0101100 → `AC 02`.
        let mut p = vec![0x0Au8];
        uvarint(&mut p, 300);
        assert_eq!(p, vec![0x0A, 0xAC, 0x02]);
        let mut p = vec![0x0Au8];
        uvarint(&mut p, 3);
        assert_eq!(p, vec![0x0A, 0x03]);
    }

    fn meta_fixture() -> (Arc<Session>, H3MemberStream, StreamId) {
        meta_fixture_mode(false, false)
    }

    fn meta_fixture_mode(padding: bool, grpc: bool) -> (Arc<Session>, H3MemberStream, StreamId) {
        meta_fixture_pool(padding, grpc, Weak::new())
    }

    fn meta_fixture_pool(
        padding: bool,
        grpc: bool,
        pool: Weak<SessionPool>,
    ) -> (Arc<Session>, H3MemberStream, StreamId) {
        let sess = Arc::new(Session {
            cfg: Arc::new(Cfg {
                host: "h".into(),
                port: 1,
                dial: srv(1).dial_addr(),
                sni: "h".into(),
                insecure: true,
                pin: None,
                keepalive: 30,
                cc: String::new(),
                grpc,
                padding,
                trust_tunnel: false,
                auth: None,
                uot: 0,
            }),
            pool,
            st: Mutex::new(SessionSt::new()),
            members: Mutex::new(HashMap::new()),
            kick_wr: Mutex::new(None),
            closed: AtomicBool::new(false),
            handshaked: AtomicBool::new(true),
            read_ready: AtomicBool::new(false),
            tries: AtomicU32::new(0),
            reuse_times: AtomicU32::new(0),
            max_reuse: 31,
        });
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair().unwrap();
        let member = Arc::new(Member {
            sess: sess.clone(),
            id: 7,
            st: Mutex::new(MemberSt::default()),
            cv: Condvar::new(),
            wake_wr,
            closed: AtomicBool::new(false),
            opened: AtomicBool::new(false),
            nb: AtomicBool::new(true),
            write_closed: AtomicBool::new(false),
            facades: AtomicUsize::new(1),
            received: Arc::new(AtomicUsize::new(0)),
            writable: Arc::new(Condvar::new()),
            #[cfg(test)]
            wait_probe: OnceLock::new(),
        });
        sess.members.lock().unwrap().insert(7, member.clone());
        sess.st
            .lock()
            .unwrap()
            .send
            .attach(7, member.writable.clone());
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        {
            let mut st = sess.st.lock().unwrap();
            st.map.insert(7, sid);
            st.sid_member.insert(sid, 7);
            st.req.insert(sid, ReqSt::connect());
            st.ctxs.insert(
                7,
                Ctx {
                    sid,
                    pad_tx: 0,
                    pad_rx: PadRx::default(),
                    grpc_rx: GrpcRx::default(),
                },
            );
        }
        (sess, H3MemberStream::new(member, wake_rd), sid)
    }

    #[test]
    fn http3_idle_queued_open_counts_once() {
        let (sess, stream, _) = meta_fixture();
        sess.st
            .lock()
            .unwrap()
            .ops
            .push_back(Op::Open(7, proxy_blob("h:1", "")));
        let total = sess.total();
        sess.kill_reason("test complete");
        drop(stream);
        assert_eq!(total, 1, "registered queued member was counted twice");
    }

    #[test]
    fn http3_idle_concurrent_pool_opens_keep_eight_members_per_session() {
        let fixtures: Vec<_> = (0..3).map(|_| meta_fixture()).collect();
        let backend = Http3 {
            cfg: fixtures[0].0.cfg.clone(),
            pool: Arc::new(Mutex::new(fixtures.iter().map(|f| f.0.clone()).collect())),
            next_member: AtomicU32::new(100),
        };
        let barrier = std::sync::Barrier::new(16);
        let streams = std::thread::scope(|scope| {
            let jobs: Vec<_> = (0..16)
                .map(|_| {
                    scope.spawn(|| {
                        barrier.wait();
                        backend.open_member("example.com:443").unwrap()
                    })
                })
                .collect();
            jobs.into_iter()
                .map(|job| job.join().unwrap())
                .collect::<Vec<_>>()
        });
        let counts: Vec<_> = fixtures.iter().map(|f| f.0.total()).collect();
        for (session, _, _) in &fixtures {
            session.kill_reason("test complete");
        }
        drop(streams);
        assert_eq!(counts, vec![8, 8, 3]);
    }

    #[test]
    fn http3_idle_deadline_restarts_after_activity_and_rejects_late_open() {
        let (sess, stream, _) = meta_fixture();
        let now = Instant::now();
        sess.members.lock().unwrap().clear();
        *sess.st.lock().unwrap() = SessionSt::new();
        sess.st.lock().unwrap().empty_since = None;
        assert_eq!(sess.check_idle(now), Ok(Some(now + IDLE_TIMEOUT)));
        assert_eq!(
            sess.check_idle(now + Duration::from_secs(9)),
            Ok(Some(now + IDLE_TIMEOUT))
        );
        assert!(sess.open_member(stream.core.clone(), proxy_blob("h:1", "")));
        assert_eq!(sess.check_idle(now + Duration::from_secs(13)), Ok(None));
        sess.close_member(7);
        {
            let mut st = sess.st.lock().unwrap();
            st.ops.clear();
            st.send.kill();
        }
        let ended = now + Duration::from_secs(14);
        assert_eq!(sess.check_idle(ended), Ok(Some(ended + IDLE_TIMEOUT)));
        assert_eq!(sess.check_idle(ended + IDLE_TIMEOUT), Err(()));
        assert!(!sess.open_member(stream.core.clone(), proxy_blob("h:1", "")));
        sess.kill_reason("test complete");
    }

    #[test]
    fn http3_idle_ack_owned_output_survives_without_member_registry() {
        let (sess, mut stream, _) = meta_fixture();
        stream.write_all(&[0x5a; 32768]).unwrap();
        {
            let mut st = sess.st.lock().unwrap();
            let Some(Op::Write(id, pending)) = st.ops.pop_front() else {
                panic!()
            };
            submit_payload_locked(&sess.cfg, &mut st, id, pending);
        }
        maybe_dequeue(&sess);
        let retained = {
            let mut st = sess.st.lock().unwrap();
            let retained = st.ack_q.front().unwrap().bytes.clone();
            st.ack_q.front_mut().unwrap().accepted = true;
            st.send_bufs.clear();
            st.req.clear();
            retained
        };
        sess.members.lock().unwrap().clear();
        let now = Instant::now();
        assert_eq!(sess.check_idle(now + Duration::from_secs(13)), Ok(None));
        drop(retained);
        retire_acked(&mut sess.st.lock().unwrap());
        assert_eq!(
            sess.check_idle(now + Duration::from_secs(14)),
            Ok(Some(now + Duration::from_secs(24)))
        );
        sess.kill_reason("test complete");
    }

    #[test]
    fn http3_idle_retirement_clears_the_pool_without_another_lookup() {
        let pool = Arc::new(Mutex::new(VecDeque::new()));
        let (sess, stream, _) = meta_fixture_pool(false, false, Arc::downgrade(&pool));
        pool.lock().unwrap().push_back(sess.clone());
        let weak = Arc::downgrade(&sess);
        sess.kill_reason("test complete");
        assert!(pool.lock().unwrap().is_empty());
        drop(stream);
        drop(sess);
        assert!(weak.upgrade().is_none());
    }

    #[test]
    fn http3_idle_reuse_limit_and_goaway_wait_for_active_streams() {
        for goaway in [false, true] {
            let (sess, stream, _) = meta_fixture();
            if goaway {
                sess.st.lock().unwrap().goaway = true;
            } else {
                sess.reuse_times
                    .store(sess.max_reuse + 1, Ordering::Release);
            }
            let now = Instant::now();
            assert_eq!(sess.check_idle(now + Duration::from_secs(13)), Ok(None));
            sess.members.lock().unwrap().clear();
            {
                let mut st = sess.st.lock().unwrap();
                st.req.clear();
                st.send.kill();
            }
            assert_eq!(sess.check_idle(now + Duration::from_secs(14)), Err(()));
            sess.kill_reason("test complete");
            drop(stream);
        }
    }

    fn meta_headers(sess: &Arc<Session>, sid: StreamId, block: &[u8]) {
        sess.st
            .lock()
            .unwrap()
            .req
            .get_mut(&sid)
            .unwrap()
            .buf
            .extend_from_slice(&h3::frame(1, block));
        req_parse(sess, sid);
    }

    #[test]
    fn http3_meta_static_sections_do_not_ack() {
        let (sess, stream, sid) = meta_fixture();
        meta_headers(&sess, sid, &[0, 0, 0xd9]);
        let output = sess.st.lock().unwrap().dec_out.clone();
        assert!(output.is_empty());
        assert!(stream.core.opened.load(Ordering::Acquire));
    }

    #[test]
    fn http3_meta_blocked_headers_pause_body_and_resume_after_insert() {
        let (sess, mut stream, sid) = meta_fixture();
        let mut wire = h3::frame(1, &[2, 0x80, 0x10]);
        wire.extend_from_slice(&h3::frame(0, b"PONG"));
        sess.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        assert!(req_parse(&sess, sid));
        assert_eq!(
            stream.read(&mut [0; 4]).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let mut insert = vec![0x3f, 0x45, 0x47];
        insert.extend_from_slice(b":status");
        insert.extend_from_slice(&[3, b'2', b'0', b'0']);
        sess.st.lock().unwrap().enc_buf = insert;
        feed_qpack_encoder(&sess);
        let mut data = [0; 4];
        stream.read_exact(&mut data).unwrap();
        assert_eq!(&data, b"PONG");
        let output = sess.st.lock().unwrap().dec_out.clone();
        assert_eq!(output, [0x80]);
    }

    #[test]
    fn http3_meta_malformed_headers_do_not_release_body() {
        let (sess, stream, sid) = meta_fixture();
        let mut wire = h3::frame(1, &[0xff]);
        wire.extend_from_slice(&h3::frame(0, b"secret"));
        sess.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        req_parse(&sess, sid);
        let code = sess.st.lock().unwrap().protocol_error;
        let queued = stream.core.st.lock().unwrap().q.len();
        assert_eq!(code, Some(0x200));
        assert_eq!(queued, 0);
    }

    #[test]
    fn http3_meta_connect_ignores_length_and_preserves_upload_after_response_fin() {
        let (sess, mut stream, sid) = meta_fixture();
        let mut wire = h3::frame(
            1,
            &h3::qpack::encode_block(&[(":status", "200"), ("content-length", "1")]),
        );
        wire.extend_from_slice(&h3::frame(0, b"body"));
        sess.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = wire;
        req_parse(&sess, sid);
        on_response_end(&sess, sid);
        let mut data = [0; 4];
        stream.read_exact(&mut data).unwrap();
        assert_eq!(&data, b"body");
        assert_eq!(stream.read(&mut [0]).unwrap(), 0);
        stream.write_all(b"upload after response FIN").unwrap();
        let live = sess.st.lock().unwrap().req.contains_key(&sid);
        assert!(live);
        sess.kill_reason("test complete");
    }

    #[test]
    fn http3_meta_duplicate_facade_and_write_fin_are_independent() {
        let (sess, mut stream, _) = meta_fixture();
        drop(stream.dup().unwrap());
        assert!(!stream.core.closed.load(Ordering::Acquire));
        stream.write_all(b"queued").unwrap();
        assert_eq!(
            stream.shutdown_write().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert_eq!(
            stream.shutdown_write().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert_eq!(
            stream.write(b"late").unwrap_err().kind(),
            io::ErrorKind::BrokenPipe
        );
        let shape = {
            let st = sess.st.lock().unwrap();
            (
                st.ops.len(),
                matches!(st.ops.front(), Some(Op::Write(7, _))),
                matches!(st.ops.back(), Some(Op::Finish(7, _))),
            )
        };
        assert_eq!(shape, (2, true, true));
        sess.kill_reason("test complete");
    }

    #[test]
    fn http3_meta_fin_follows_payload_and_retirement_waits_for_both_directions() {
        let (sess, stream, sid) = meta_fixture();
        meta_headers(&sess, sid, &[0, 0, 0xd9]);
        submit_payload(&sess, 7, b"payload".to_vec());
        sess.st.lock().unwrap().write_q.push_back(WritePkt {
            member: 7,
            sid,
            data: Bytes::new(),
            part: 0,
            finish: true,
        });
        maybe_dequeue(&sess);
        let shape = {
            let st = sess.st.lock().unwrap();
            let queue = &st.send_bufs[&sid];
            (
                queue.len(),
                queue.front().unwrap().fin,
                queue.back().unwrap().fin,
                st.ack_q.len(),
            )
        };
        assert_eq!(shape, (2, false, true, 1));
        on_response_end(&sess, sid);
        let live = sess.st.lock().unwrap().map.contains_key(&7);
        assert!(live);
        on_send_done(&sess, sid);
        let remaining = sess.st.lock().unwrap().req.len();
        assert_eq!(remaining, 0);
        assert!(stream.core.closed.load(Ordering::Acquire));
    }

    #[test]
    fn http3_receive_body_queue_pauses_and_recovers() {
        let (sess, mut stream, sid) = meta_fixture();
        meta_headers(&sess, sid, &[0, 0, 0xd9]);
        let payload: Vec<_> = (0..400_000).map(|n| (n % 251) as u8).collect();
        sess.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = h3::frame(0, &payload);
        assert!(
            req_parse(&sess, sid),
            "the application queue must stop granting receive credit"
        );
        let mut actual = Vec::new();
        let mut chunk = [0; 32768];
        while actual.len() < payload.len() {
            let n = stream.read(&mut chunk).unwrap();
            assert!(n > 0);
            actual.extend_from_slice(&chunk[..n]);
            req_parse(&sess, sid);
        }
        assert_eq!(actual, payload);
    }

    #[test]
    fn http3_receive_partial_read_keeps_credit_and_level_readiness() {
        let (sess, mut stream, sid) = meta_fixture();
        meta_headers(&sess, sid, &[0, 0, 0xd9]);
        let data = vec![0x5a; 32768];
        let pointer = data.as_ptr() as usize;
        {
            let mut st = sess.st.lock().unwrap();
            let r = st.req.get_mut(&sid).unwrap();
            r.data_rem = data.len() as u64;
            r.buf = data;
        }
        assert!(!req_parse(&sess, sid));
        let retained = stream
            .core
            .st
            .lock()
            .unwrap()
            .q
            .front()
            .unwrap()
            .data
            .as_ptr() as usize;
        assert_eq!(retained, pointer);
        stream.read_exact(&mut [0; 1]).unwrap();
        assert_eq!(
            stream.core.received.load(Ordering::Acquire),
            32768 + receive::OVERHEAD
        );
        let mut fds = Vec::new();
        stream.poll_stream_set(&mut fds, true, false).unwrap();
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 1);
        stream.read_exact(&mut [0; 32767]).unwrap();
        assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 0);
        stream.core.eof();
        assert_eq!(stream.read(&mut [0]).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut fds, 0).unwrap(), 1);
    }

    #[test]
    fn http3_receive_transformed_fragments_coalesce_under_one_credit() {
        for (padding, grpc) in [(true, false), (false, true)] {
            let (sess, mut stream, sid) = meta_fixture_mode(padding, grpc);
            meta_headers(&sess, sid, &[0, 0, 0xd9]);
            let (wire, expected) = if padding {
                let mut wire = [0, 1, 2, b'x', 0, 0].repeat(8);
                wire.extend_from_slice(b"raw");
                let mut expected = vec![b'x'; 8];
                expected.extend_from_slice(b"raw");
                (wire, expected)
            } else {
                (
                    [0, 0, 0, 0, 3, 0x0a, 1, b'x'].repeat(5000),
                    vec![b'x'; 5000],
                )
            };
            sess.st.lock().unwrap().req.get_mut(&sid).unwrap().buf = h3::frame(0, &wire);
            assert!(!req_parse(&sess, sid));
            let chunks = stream.core.st.lock().unwrap().q.len();
            assert_eq!(chunks, 1);
            assert!(stream.core.received.load(Ordering::Acquire) <= receive::MEMBER_LIMIT);
            let mut data = vec![0; expected.len()];
            stream.read_exact(&mut data).unwrap();
            assert_eq!(data, expected);
            assert_eq!(stream.core.received.load(Ordering::Acquire), 0);
        }
    }

    #[test]
    fn http3_send_large_write_admits_a_bounded_prefix() {
        let (_sess, mut stream, _) = meta_fixture();
        let accepted = stream.write(&vec![0x5a; 1024 * 1024]).unwrap();
        assert!(
            accepted > 0 && accepted <= 32768,
            "accepted {accepted} bytes in one write"
        );
    }

    #[test]
    fn http3_send_prehandshake_backlog_has_a_byte_limit() {
        let (sess, mut stream, _) = meta_fixture();
        sess.handshaked.store(false, Ordering::Release);
        let mut accepted = 0;
        for _ in 0..64 {
            match stream.write(&[0x5a; 32768]) {
                Ok(n) => accepted += n,
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => {
                    assert!(accepted > 0 && accepted <= 256 * 1024);
                    return;
                }
                Err(error) => panic!("unexpected write error: {error}"),
            }
        }
        panic!("queued {accepted} bytes before any transport progress");
    }

    #[test]
    fn http3_send_flush_waits_for_transport_acceptance() {
        let (_sess, mut stream, _) = meta_fixture();
        stream.write_all(b"queued").unwrap();
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }

    #[test]
    fn http3_send_framing_keeps_the_accepted_payload_allocation() {
        for (padding, grpc) in [(false, false), (true, false), (false, true)] {
            let (sess, mut stream, sid) = meta_fixture_mode(padding, grpc);
            stream.write_all(&[0x5a; 32768]).unwrap();
            let pointer = {
                let mut st = sess.st.lock().unwrap();
                let Some(Op::Write(id, pending)) = st.ops.pop_front() else {
                    panic!("missing accepted write")
                };
                let pointer = pending.buffer.as_ptr().wrapping_add(SEND_HEADROOM) as usize;
                submit_payload_locked(&sess.cfg, &mut st, id, pending);
                pointer
            };
            let snapshot = {
                let st = sess.st.lock().unwrap();
                let packet = st.write_q.front().unwrap();
                let (typ, _, header) = frame_hdr(&packet.data).unwrap();
                assert_eq!(typ, h3::FRAME_DATA);
                let prefix = if padding {
                    3
                } else if grpc {
                    let mut p = vec![0x0a];
                    uvarint(&mut p, 32768);
                    p.len()
                } else {
                    0
                };
                (
                    packet.data[header + prefix..].as_ptr() as usize,
                    packet.sid == sid,
                )
            };
            assert_eq!(snapshot, (pointer, true));
        }
    }

    #[test]
    fn http3_send_flush_snapshot_ignores_later_duplicate_writes() {
        let (sess, mut stream, _) = meta_fixture();
        stream.write_all(b"first").unwrap();
        let part = {
            let st = sess.st.lock().unwrap();
            let Some(Op::Write(_, pending)) = st.ops.front() else {
                panic!()
            };
            pending.part
        };
        assert_eq!(
            stream.flush().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let mut other = stream.dup().unwrap();
        other.write_all(b"later").unwrap();
        sess.st.lock().unwrap().send.deliver_part(part);
        stream.flush().unwrap();
        assert_eq!(other.flush().unwrap_err().kind(), io::ErrorKind::WouldBlock);
        sess.kill_reason("test complete");
    }

    #[test]
    fn http3_send_cancel_keeps_credit_until_last_shared_slice_is_dropped() {
        let (sess, mut stream, sid) = meta_fixture();
        stream.write_all(&[0x5a; 32768]).unwrap();
        {
            let mut st = sess.st.lock().unwrap();
            let Some(Op::Write(id, pending)) = st.ops.pop_front() else {
                panic!()
            };
            submit_payload_locked(&sess.cfg, &mut st, id, pending);
        }
        maybe_dequeue(&sess);
        let retained = {
            let st = sess.st.lock().unwrap();
            st.send_bufs[&sid].front().unwrap().data.clone()
        };
        stream.kill().unwrap();
        let charged = sess.st.lock().unwrap().send.charged;
        assert!(charged > 0);
        drop(retained);
        retire_acked(&mut sess.st.lock().unwrap());
        let charged = sess.st.lock().unwrap().send.charged;
        assert_eq!(charged, 0);
    }

    #[test]
    fn http3_send_duplicate_writer_notifications_are_independent() {
        let (sess, mut stream, _) = meta_fixture();
        while stream.write(&[0x5a; 32768]).is_ok() {}
        let mut other = stream.dup().unwrap();
        assert_eq!(
            other.write(&[0x5a; 32768]).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        let mut first = Vec::new();
        let mut second = Vec::new();
        stream.poll_stream_set(&mut first, false, true).unwrap();
        other.poll_stream_set(&mut second, false, true).unwrap();
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 0);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 0);
        {
            let mut st = sess.st.lock().unwrap();
            let Some(Op::Write(_, pending)) = st.ops.pop_front() else {
                panic!()
            };
            let part = pending.part;
            drop(pending);
            st.send.complete_part(part);
            st.send.notify(true);
        }
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 1);
        assert_eq!(crate::poller::poll(&mut second, 0).unwrap(), 1);
        drop(other);
        assert_eq!(crate::poller::poll(&mut first, 0).unwrap(), 1);
        sess.kill_reason("test complete");
    }

    #[test]
    fn http3_send_cancellation_wakes_a_blocked_writer() {
        let (sess, mut stream, _) = meta_fixture();
        while stream.write(&[0x5a; 32768]).is_ok() {}
        let (wait_tx, wait_rx) = mpsc::channel();
        stream.core.wait_probe.set(wait_tx).unwrap();
        let mut blocked = stream.dup().unwrap();
        blocked.set_nonblocking(false).unwrap();
        let (tx, rx) = mpsc::channel();
        let worker = std::thread::spawn(move || {
            tx.send(blocked.write(&[0x5a; 32768]).map_err(|e| e.kind()))
                .unwrap()
        });
        wait_rx.recv_timeout(crate::testscale::dur_secs(3)).unwrap();
        stream.kill().unwrap();
        assert_eq!(
            rx.recv_timeout(crate::testscale::dur_secs(3)).unwrap(),
            Err(io::ErrorKind::BrokenPipe)
        );
        worker.join().unwrap();
        let charged = sess.st.lock().unwrap().send.charged;
        assert_eq!(charged, 0);
    }

    #[test]
    fn http3_send_real_quic_acceptance_retains_memory_until_ack() {
        let (port, _rx) = spawn_server();
        let (sess, mut stream, sid) = meta_fixture();
        let mut tls = crate::tls::insecure_config();
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let mut q = Quic::new(
            format!("127.0.0.1:{port}").parse().unwrap(),
            "quic.test",
            Arc::new(tls),
            crate::quic::transport_config_h3(5, ""),
        )
        .unwrap();
        q.wait_connected(crate::testscale::dur_secs(5)).unwrap();
        setup_h3(&sess, &mut q).unwrap();
        assert_eq!(q.open_bidi(), Some(sid));
        let headers = h3::frame(
            1,
            &h3::qpack::encode_block(&[(":method", "CONNECT"), (":authority", "example.com:443")]),
        );
        sess.st
            .lock()
            .unwrap()
            .send_bufs
            .entry(sid)
            .or_default()
            .push_back(SendChunk {
                data: headers.into(),
                off: 0,
                fin: false,
                part: 0,
            });
        stream.write_all(&[0x5a; 32768]).unwrap();
        apply_ops(&sess, &mut q);
        maybe_dequeue(&sess);
        flush_send(&sess, &mut q);
        stream.flush().unwrap();
        let charged = sess.st.lock().unwrap().send.charged;
        assert!(charged > 0, "QUIC acceptance is not ACK release");
        let deadline = Instant::now() + crate::testscale::dur_secs(5);
        while sess.st.lock().unwrap().send.charged != 0 {
            assert!(
                Instant::now() < deadline,
                "ACK did not release retained memory"
            );
            q.pump().unwrap();
            retire_acked(&mut sess.st.lock().unwrap());
            std::thread::sleep(Duration::from_millis(1));
        }
        q.close_application(0, "test complete");
        sess.kill_reason("test complete");
    }

    #[test]
    fn padding_send_wrap() {
        // First eight payloads get `[len:2BE][padLen][payload][pad]`; the
        // ninth goes raw — submitPayload's ctx+30 counter.
        let sess = Session {
            cfg: Arc::new(Cfg {
                host: "h".into(),
                port: 1,
                dial: srv(1).dial_addr(),
                sni: "h".into(),
                insecure: true,
                pin: None,
                keepalive: 30,
                cc: String::new(),
                grpc: false,
                padding: true,
                trust_tunnel: false,
                auth: None,
                uot: 0,
            }),
            st: Mutex::new(SessionSt::new()),
            members: Mutex::new(HashMap::new()),
            kick_wr: Mutex::new(None),
            closed: AtomicBool::new(false),
            handshaked: AtomicBool::new(true),
            read_ready: AtomicBool::new(false),
            tries: AtomicU32::new(0),
            reuse_times: AtomicU32::new(0),
            max_reuse: 31,
            pool: Weak::new(),
        };
        let sess = Arc::new(sess);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        {
            let mut st = sess.st.lock().unwrap();
            st.map.insert(7, sid);
            st.ctxs.insert(
                7,
                Ctx {
                    sid,
                    pad_tx: 0,
                    pad_rx: PadRx::default(),
                    grpc_rx: GrpcRx::default(),
                },
            );
        }
        for i in 0..9 {
            submit_payload(&sess, 7, b"xy".to_vec());
            let st = sess.st.lock().unwrap();
            let mut wire = st.write_q[i].data.to_vec();
            let (typ, p) = h3::pop_frame(&mut wire).unwrap();
            assert_eq!(typ, h3::FRAME_DATA);
            if i < 8 {
                let padlen = p[2] as usize;
                assert_eq!(&p[..2], &2u16.to_be_bytes());
                assert_eq!(&p[3..5], b"xy");
                assert_eq!(p.len(), 3 + 2 + padlen);
            } else {
                assert_eq!(p.as_slice(), b"xy");
            }
        }
    }

    #[test]
    fn pad_rx_unwraps_eight_then_raw() {
        let mut rx = PadRx::default();
        let mut out = Vec::new();
        for _ in 0..8 {
            // [len=3][pad=2]["abc"]["PP"]
            rx.feed(&[0, 3, 2, b'a', b'b', b'c', 0xFF, 0xFF], &mut |d| {
                out.extend_from_slice(d)
            });
        }
        assert_eq!(out, b"abc".repeat(8));
        out.clear();
        // Ninth framed payload arrives raw — header byte included.
        rx.feed(&[0, 3, 2, b'x', b'y', b'z'], &mut |d| {
            out.extend_from_slice(d)
        });
        assert_eq!(out, vec![0, 3, 2, b'x', b'y', b'z']);
    }

    #[test]
    fn pad_rx_split_frames() {
        let mut rx = PadRx::default();
        let mut out = Vec::new();
        rx.feed(&[0], &mut |d| out.extend_from_slice(d));
        rx.feed(&[3, 2, b'a'], &mut |d| out.extend_from_slice(d));
        rx.feed(&[b'b', b'c', 0xFF], &mut |d| out.extend_from_slice(d));
        rx.feed(&[0xFF], &mut |d| out.extend_from_slice(d));
        assert_eq!(out, b"abc");
    }

    #[test]
    fn grpc_rx_envelope_and_chunks() {
        // Envelope `[00][len:4BE=5]` covers tag(1) + varint(1) + payload(3).
        let wire = [0x00, 0, 0, 0, 5, 0x0A, 3, b'a', b'b', b'c'];
        let mut rx = GrpcRx::default();
        let mut out = Vec::new();
        rx.feed(&wire, &mut |d| out.extend_from_slice(d)).unwrap();
        assert_eq!(out, b"abc");
        // Split across feeds.
        let mut rx = GrpcRx::default();
        let mut out = Vec::new();
        rx.feed(&wire[..4], &mut |d| out.extend_from_slice(d))
            .unwrap();
        rx.feed(&wire[4..], &mut |d| out.extend_from_slice(d))
            .unwrap();
        assert_eq!(out, b"abc");
    }

    #[test]
    fn grpc_rx_kills() {
        // Compression flag nonzero.
        let mut rx = GrpcRx::default();
        assert_eq!(
            rx.feed(&[1, 0, 0, 0, 5], &mut |_| {}).unwrap_err(),
            "grpc invalid compression identifier"
        );
        // Field tag != 0x0A.
        let mut rx = GrpcRx::default();
        assert_eq!(
            rx.feed(&[0, 0, 0, 0, 5, 0x20], &mut |_| {}).unwrap_err(),
            "grpc invalid field string type"
        );
        // Varint overruns the envelope.
        let mut rx = GrpcRx::default();
        assert_eq!(
            rx.feed(&[0, 0, 0, 0, 1, 0x0A, 0x80], &mut |_| {})
                .unwrap_err(),
            "grpc binary.ReadUvarint: varint overflows a 64-bit integer"
        );
        // Chunk longer than the envelope.
        let mut rx = GrpcRx::default();
        assert_eq!(
            rx.feed(&[0, 0, 0, 0, 5, 0x0A, 9, b'x'], &mut |_| {})
                .unwrap_err(),
            "grpc chunk length less than payload length"
        );
    }

    #[test]
    fn mux_dispatch_http3_and_tt3() {
        use crate::backend::MuxSessionKind;
        let s = Server {
            kind: "HTTP3".into(),
            ..Server::default()
        };
        assert_eq!(s.mux_session_kind(), MuxSessionKind::Http3);
        let tt = Server {
            kind: "TrustTunnel".into(),
            alpn: "h3".into(),
            ..Server::default()
        };
        assert_eq!(tt.mux_session_kind(), MuxSessionKind::TrustTunnel3);
        let tt2 = Server {
            kind: "TrustTunnel".into(),
            alpn: "h2".into(),
            ..Server::default()
        };
        assert_eq!(tt2.mux_session_kind(), MuxSessionKind::TrustTunnel);
    }

    #[test]
    fn registry_routes_http3_to_h3() {
        let r = crate::backend::Registry::builtin();
        let b = r.build(&srv(443)).expect("http3 backend");
        assert_eq!(b.name(), "DLWHTTP2Backend");
        // TrustTunnel + h3 ALPN → the same h3 engine.
        let tt = Server {
            kind: "TrustTunnel".into(),
            alpn: "h3".into(),
            host: "h".into(),
            port: 443,
            ..Server::default()
        };
        let b = r.build(&tt).expect("tt backend");
        assert_eq!(b.name(), "DLWHTTP2Backend");
    }

    // ---- live QUIC + H3 CONNECT loopback ---------------------------------

    /// Server-observed stream events.
    enum SrvMsg {
        Headers(StreamId, Vec<(String, String)>),
        Data(StreamId, Vec<u8>),
        Uni(StreamId, u64),
        Settings(Vec<u8>),
    }

    struct SrvReqSt {
        buf: Vec<u8>,
        cur: Option<(u64, u64)>,
        data_rem: u64,
        responded: bool,
        uot2_seen: bool,
    }

    #[derive(Clone, Copy, PartialEq)]
    enum SrvMode {
        /// Echo DATA payloads verbatim — correct for plain and padding
        /// modes (the first-eight wrap is symmetric on the wire).
        Plain,
        /// Wrap each echoed payload in the `[00][len:4BE][0x0A][uvarint]`
        /// envelope — the binary's server→client gRPC shape (client→server
        /// carries the bare `0x0A+uvarint` form).
        Grpc,
        /// TrustTunnel `_udp2`: each DATA payload is one
        /// `[BE32(37+payload)][37B hdr][payload]` datagram; the reply is
        /// `[BE32(36+payload)][36B hdr][payload]` — one header byte shorter.
        Tt,
        /// UoT v2: the first datagram is `[0x01][addr][len][payload]` —
        /// strip `0x01+addr`, echo `[len][payload]` chunks only.
        Uot2,
    }

    /// A minimal HTTP/3 CONNECT peer: answers `:status 200` on every
    /// request stream, then echoes DATA back.
    fn h3_server(sock: UdpSocket, tx: mpsc::Sender<SrvMsg>, mode: SrvMode) {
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
        let mut echo_q: HashMap<StreamId, Vec<u8>> = HashMap::new();
        let mut dec = h3::qpack::Decoder::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(90 as u64);
        while Instant::now() < deadline {
            let now = Instant::now();
            match sock.recv_from(&mut rx) {
                Ok((n, src)) => {
                    let data = bytes::BytesMut::from(&rx[..n]);
                    out.clear();
                    match ep.handle(now, src, Some(local), None, data, &mut out) {
                        Some(DatagramEvent::NewConnection(incoming)) => {
                            out.clear();
                            if let Ok(new) = ep.accept(incoming, now, &mut out, None) {
                                conn = Some(new);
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
                Err(_) => break,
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
                        uot2_seen: false,
                    },
                );
            }
            for sid in uni_sids.clone() {
                let mut stream = c.recv_stream(sid);
                let mut chunks = match stream.read(true) {
                    Ok(ch) => ch,
                    Err(_) => continue,
                };
                let mut data = Vec::new();
                loop {
                    match chunks.next(usize::MAX) {
                        Ok(Some(chk)) => data.extend_from_slice(&chk.bytes),
                        _ => break,
                    }
                }
                let _ = chunks.finalize();
                if data.is_empty() {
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
            for sid in reqs.keys().copied().collect::<Vec<_>>() {
                let mut data = Vec::new();
                {
                    let mut stream = c.recv_stream(sid);
                    let mut chunks = match stream.read(true) {
                        Ok(ch) => ch,
                        Err(_) => continue,
                    };
                    loop {
                        match chunks.next(usize::MAX) {
                            Ok(Some(chk)) => data.extend_from_slice(&chk.bytes),
                            _ => break,
                        }
                    }
                    let _ = chunks.finalize();
                }
                let r = reqs.get_mut(&sid).unwrap();
                r.buf.extend_from_slice(&data);
                loop {
                    if r.data_rem > 0 {
                        let n = (r.data_rem as usize).min(r.buf.len());
                        if n == 0 {
                            break;
                        }
                        let d: Vec<u8> = r.buf.drain(..n).collect();
                        r.data_rem -= n as u64;
                        let _ = tx.send(SrvMsg::Data(sid, d.clone()));
                        let body = match mode {
                            SrvMode::Plain => d,
                            // `d` already is the client's `0x0A+uvarint`
                            // protobuf — the envelope frames it directly.
                            SrvMode::Grpc => {
                                let mut env = Vec::with_capacity(5 + d.len());
                                env.push(0u8);
                                env.extend_from_slice(&(d.len() as u32).to_be_bytes());
                                env.extend_from_slice(&d);
                                env
                            }
                            SrvMode::Tt => {
                                let l = u32::from_be_bytes(d[..4].try_into().unwrap()) as usize;
                                assert_eq!(d.len(), 4 + l, "tt datagram split");
                                let mut env = Vec::with_capacity(d.len());
                                env.extend_from_slice(&((l - 1) as u32).to_be_bytes());
                                env.extend_from_slice(&d[5..41]);
                                env.extend_from_slice(&d[41..]);
                                env
                            }
                            SrvMode::Uot2 => {
                                if !r.uot2_seen {
                                    r.uot2_seen = true;
                                    assert_eq!(d[0], 0x01, "uot2 first datagram");
                                    // `sub_1000C1C14` std atyp: 1=v4, 3=dom,
                                    // 4=v6 — v2 requests are NOT the mapped
                                    // 0/1/2 alphabet the v1 frames use.
                                    let alen = match d[1] {
                                        1 => 7,
                                        4 => 19,
                                        3 => 4 + d[2] as usize,
                                        t => panic!("uot2 atyp {t}"),
                                    };
                                    d[1 + alen..].to_vec()
                                } else {
                                    d
                                }
                            }
                        };
                        let resp = h3::frame(h3::FRAME_DATA, &body);
                        echo_q.entry(sid).or_default().extend_from_slice(&resp);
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
                        let _ = tx.send(SrvMsg::Headers(sid, fields));
                        if !r.responded {
                            r.responded = true;
                            let block = h3::qpack::encode_block(&[(":status", "200")]);
                            let resp = h3::frame(h3::FRAME_HEADERS, &block);
                            let _ = c.send_stream(sid).write(&resp);
                        }
                    }
                }
            }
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
            while let Some(t) = c.poll_transmit(now, 1, &mut out) {
                let _ = sock.send_to(&out[..t.size], t.destination);
                out.clear();
            }
        }
    }

    fn spawn_server_mode(mode: SrvMode) -> (u16, mpsc::Receiver<SrvMsg>) {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = sock.local_addr().unwrap().port();
        let (tx, rx) = mpsc::channel();
        std::thread::spawn(move || h3_server(sock, tx, mode));
        (port, rx)
    }

    fn spawn_server() -> (u16, mpsc::Receiver<SrvMsg>) {
        spawn_server_mode(SrvMode::Plain)
    }

    fn wait_msg(rx: &mpsc::Receiver<SrvMsg>, dur: Duration) -> SrvMsg {
        let deadline = Instant::now() + dur;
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

    fn field<'a>(fields: &'a [(String, String)], name: &str) -> Option<&'a str> {
        fields
            .iter()
            .find(|(n, _)| n == name)
            .map(|(_, v)| v.as_str())
    }

    #[test]
    fn live_h3_uni_streams_and_settings() {
        let (port, rx) = spawn_server();
        let backend = new(&srv(port)).unwrap();
        let s = backend.dial("1.2.3.4:80").unwrap();
        let mut unis = Vec::new();
        let mut settings = None;
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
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
        let kv = h3::parse_settings(&settings.expect("settings"));
        assert!(kv.contains(&(h3::SETTINGS_QPACK_MAX_TABLE_CAPACITY, 4096)));
        assert!(kv.contains(&(h3::SETTINGS_QPACK_BLOCKED_STREAMS, 100)));
        drop(s);
    }

    #[test]
    fn live_connect_headers_and_echo() {
        let (port, rx) = spawn_server();
        let backend = new(&srv(port)).unwrap();
        let mut s = backend.dial("203.0.113.9:8443").unwrap();
        // CONNECT HEADERS on the request stream.
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut got = false;
        while Instant::now() < deadline && !got {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(4)) {
                assert_eq!(field(&f, ":method"), Some("CONNECT"));
                assert_eq!(field(&f, ":authority"), Some("203.0.113.9:8443"));
                assert_eq!(field(&f, "accept-encoding"), Some("identity"));
                assert_eq!(field(&f, "user-agent"), Some(USER_AGENT));
                assert!(field(&f, "proxy-authorization").is_none());
                got = true;
            }
        }
        assert!(got, "CONNECT HEADERS not observed");
        // Echo: member write → server DATA → echo → member read.
        s.write_all(b"ping").unwrap();
        s.write_all(b"pong").unwrap();
        let mut buf = [0u8; 8];
        let mut n = 0;
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        while n < 8 && Instant::now() < deadline {
            match s.read(&mut buf[n..]) {
                Ok(0) => break,
                Ok(k) => n += k,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => panic!("read: {e}"),
            }
        }
        assert_eq!(&buf[..n], b"pingpong");
        // The server observed the same payloads.
        let mut datas = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        while Instant::now() < deadline && datas.len() < 2 {
            if let SrvMsg::Data(_, d) = wait_msg(&rx, Duration::from_secs(4)) {
                datas.push(d);
            }
        }
        assert!(datas.contains(&b"ping".to_vec()) && datas.contains(&b"pong".to_vec()));
    }

    #[test]
    fn live_multiplex_two_members() {
        let (port, rx) = spawn_server();
        let backend = new(&srv(port)).unwrap();
        let mut a = backend.dial("10.0.0.1:1").unwrap();
        let mut b = backend.dial("10.0.0.2:2").unwrap();
        a.write_all(b"AAA").unwrap();
        b.write_all(b"bbb").unwrap();
        // Both members' CONNECTs and DATA arrive on distinct request
        // streams — the session multiplexes on one QUIC conn.
        let mut headers = Vec::new();
        let mut datas: HashMap<StreamId, Vec<Vec<u8>>> = HashMap::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        while Instant::now() < deadline && (headers.len() < 2 || datas.len() < 2) {
            match wait_msg(&rx, Duration::from_secs(4)) {
                SrvMsg::Headers(sid, f) => headers.push((sid, f)),
                SrvMsg::Data(sid, d) => datas.entry(sid).or_default().push(d),
                _ => {}
            }
        }
        assert_eq!(headers.len(), 2);
        assert_ne!(headers[0].0, headers[1].0, "members share a stream");
        let (ra, rb) = (&mut [0u8; 3], &mut [0u8; 3]);
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let (mut na, mut nb) = (0usize, 0usize);
        while (na < 3 || nb < 3) && Instant::now() < deadline {
            if na < 3 {
                if let Ok(k) = a.read(&mut ra[na..]) {
                    na += k;
                }
            }
            if nb < 3 {
                if let Ok(k) = b.read(&mut rb[nb..]) {
                    nb += k;
                }
            }
        }
        assert_eq!(&ra[..na.min(3)], b"AAA");
        assert_eq!(&rb[..nb.min(3)], b"bbb");
    }

    /// `parsePadding:` live leg — `padding = server.padding` wraps the
    /// first eight payloads each direction; the verbatim echo returns the
    /// wrap, `PadRx` unwraps the first eight and passes the ninth+ raw.
    /// The CONNECT also carries the `padding` header (16 hex + `~`).
    #[test]
    fn live_padding_roundtrip() {
        let (port, rx) = spawn_server();
        let mut cfg = srv(port);
        cfg.padding = true;
        let backend = new(&cfg).unwrap();
        let mut s = backend.dial("1.2.3.4:80").unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut pad_hdr = false;
        while Instant::now() < deadline && !pad_hdr {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(4)) {
                let v = field(&f, "padding").expect("padding header");
                assert!(v.len() >= 16 && v[..16].chars().all(|c| c.is_ascii_hexdigit()));
                assert!(v[16..].chars().all(|c| c == '~'));
                pad_hdr = true;
            }
        }
        assert!(pad_hdr, "CONNECT HEADERS not observed");
        // Ten 2-byte messages: first eight wrapped, nine+ raw.
        let mut want = Vec::new();
        for i in 0..10u8 {
            let m = [b'm', b'0' + i];
            want.extend_from_slice(&m);
            s.write_all(&m).unwrap();
        }
        let mut got = Vec::new();
        let mut buf = [0u8; 64];
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        while got.len() < want.len() && Instant::now() < deadline {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => panic!("read: {e}"),
            }
        }
        assert_eq!(got, want, "padding round-trip mismatch");
    }

    /// `parseGrpc:` live leg — `grpc` mode sends `0x0A+uvarint` upstream;
    /// the peer answers with full `[00][len:4BE]` envelopes, which
    /// `GrpcRx` unwraps (tag + LEB128 length + payload).
    #[test]
    fn live_grpc_roundtrip() {
        let (port, _rx) = spawn_server_mode(SrvMode::Grpc);
        let mut cfg = srv(port);
        cfg.obfs = "grpc".into();
        let backend = new(&cfg).unwrap();
        let mut s = backend.dial("1.2.3.4:80").unwrap();
        s.write_all(b"hello").unwrap();
        s.write_all(b"world").unwrap();
        let mut got = Vec::new();
        let mut buf = [0u8; 32];
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        while got.len() < 10 && Instant::now() < deadline {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => panic!("read: {e}"),
            }
        }
        assert_eq!(got, b"helloworld");
    }

    /// `DLWUoTBackend` v1 leg — `dial_udp` CONNECTs to
    /// `sp.udp-over-tcp.arpa:0`; sends `[addr][len:2BE][payload]` and the
    /// verbatim echo exercises the 0..5 recv state machine.
    #[test]
    fn live_uot_v1_datagram() {
        let (port, rx) = spawn_server();
        let backend = new(&srv(port)).unwrap();
        let mut u = backend.dial_udp("8.8.8.8", 53, 0, false).unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut got_auth = false;
        while Instant::now() < deadline && !got_auth {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(4)) {
                assert_eq!(field(&f, ":authority"), Some("sp.udp-over-tcp.arpa:0"));
                got_auth = true;
            }
        }
        assert!(got_auth, "UoT CONNECT not observed");
        u.send(b"dnsquery").unwrap();
        u.send(b"second!!").unwrap();
        // Wire shape: [0][8.8.8.8][port:2BE][len:2BE][payload] — v1 prepends
        // the mapped `sub_1000C1CF4` address on EVERY datagram.
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut wires = Vec::new();
        while Instant::now() < deadline && wires.len() < 2 {
            if let SrvMsg::Data(_, d) = wait_msg(&rx, Duration::from_secs(4)) {
                wires.push(d);
            }
        }
        let want = [&[0u8, 8, 8, 8, 8, 0, 53, 0, 8][..], b"dnsquery"].concat();
        assert_eq!(
            wires.first().map(|w| &w[..]),
            Some(&want[..]),
            "uot wire datagram"
        );
        let want2 = [&[0u8, 8, 8, 8, 8, 0, 53, 0, 8][..], b"second!!"].concat();
        assert_eq!(
            wires.get(1).map(|w| &w[..]),
            Some(&want2[..]),
            "v1 repeats the addr every datagram"
        );
        let mut buf = [0u8; 64];
        let n = u.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"dnsquery");
        let n = u.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"second!!");
    }

    /// `DLWTrustTunnel3Session` `_udp2` leg — CONNECT authority `_udp2`,
    /// `[BE32(37+payload)][37B hdr][payload]` out, the peer answers with
    /// the 36-byte-header reply form.
    #[test]
    fn live_tt3_udp_datagram() {
        let (port, rx) = spawn_server_mode(SrvMode::Tt);
        let tt = Server {
            kind: "TrustTunnel".into(),
            host: "127.0.0.1".into(),
            port,
            peer: "quic.test".into(),
            hpkp: ca_pin(),
            alpn: "h3".into(),
            ..Server::default()
        };
        let backend = new(&tt).unwrap();
        let mut u = backend.dial_udp("1.2.3.4", 9999, 0, false).unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut got_auth = false;
        while Instant::now() < deadline && !got_auth {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(4)) {
                assert_eq!(field(&f, ":authority"), Some("_udp2"));
                got_auth = true;
            }
        }
        assert!(got_auth, "_udp2 CONNECT not observed");
        u.send(b"pingdata").unwrap();
        // Wire: [BE32(8+37)][37B hdr: ip@30..34, port@34..36][payload].
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut wire = None;
        while Instant::now() < deadline && wire.is_none() {
            if let SrvMsg::Data(_, d) = wait_msg(&rx, Duration::from_secs(4)) {
                wire = Some(d);
            }
        }
        let d = wire.expect("tt datagram on the wire");
        assert_eq!(d.len(), 4 + 37 + 8);
        assert_eq!(&d[..4], &(45u32).to_be_bytes());
        assert_eq!(&d[4 + 30..4 + 34], &[1, 2, 3, 4]);
        assert_eq!(&d[4 + 34..4 + 36], &9999u16.to_be_bytes());
        assert_eq!(&d[41..], b"pingdata");
        let mut buf = [0u8; 64];
        let n = u.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"pingdata");
    }

    /// UoT v2 leg — `sp.v2.udp-over-tcp.arpa:0`; first datagram carries
    /// `[0x01][addr]` once, later datagrams are bare `[len][payload]`.
    #[test]
    fn live_uot_v2_datagram() {
        let (port, rx) = spawn_server_mode(SrvMode::Uot2);
        let mut cfg = srv(port);
        cfg.uot = 2;
        let backend = new(&cfg).unwrap();
        let mut u = backend.dial_udp("8.8.4.4", 53, 0, false).unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut got_auth = false;
        while Instant::now() < deadline && !got_auth {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(4)) {
                assert_eq!(field(&f, ":authority"), Some("sp.v2.udp-over-tcp.arpa:0"));
                got_auth = true;
            }
        }
        assert!(got_auth, "UoT v2 CONNECT not observed");
        u.send(b"first").unwrap();
        u.send(b"second").unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut wires = Vec::new();
        while Instant::now() < deadline && wires.len() < 2 {
            if let SrvMsg::Data(_, d) = wait_msg(&rx, Duration::from_secs(4)) {
                wires.push(d);
            }
        }
        // First: [0x01][1 = std v4 atyp][8.8.4.4][port:2BE][len:2BE][payload]
        // (`sub_1000C1C14`, not the mapped 0/1/2 alphabet v1 frames use).
        let w0 = [&[0x01u8, 1, 8, 8, 4, 4, 0, 53, 0, 5][..], b"first"].concat();
        assert_eq!(wires[0], w0, "uot2 request datagram");
        // Second: bare [len:2BE][payload].
        let w1 = [&[0u8, 6][..], b"second"].concat();
        assert_eq!(wires[1], w1, "uot2 subsequent datagram");
        let mut buf = [0u8; 64];
        let n = u.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"first");
        let n = u.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"second");
    }

    /// Perf leg — CONNECT member echo, 8 MiB up + 8 MiB down through the
    /// writeQueue/ackQueue engine (the ack gate paces the upload).
    #[test]
    #[ignore]
    fn perf_connect_throughput() {
        let (port, _rx) = spawn_server();
        let backend = new(&srv(port)).unwrap();
        let mut s = backend.dial("1.2.3.4:80").unwrap();
        const TOTAL: usize = 8 << 20;
        let t0 = Instant::now();
        let mut w = s.dup().unwrap();
        let writer = std::thread::spawn(move || {
            let chunk = vec![0x5Au8; 16384];
            let mut left = TOTAL;
            while left > 0 {
                let n = left.min(chunk.len());
                w.write_all(&chunk[..n]).unwrap();
                left -= n;
            }
            // Returning `w` keeps the dup alive past join — its Drop closes
            // the member stream (`closeStreamWithId:`) both directions.
            w
        });
        let mut got = 0usize;
        let mut buf = vec![0u8; 16384];
        while got < TOTAL {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    assert!(buf[..n].iter().all(|&b| b == 0x5A), "echo corrupted");
                    got += n;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => panic!("read: {e}"),
            }
        }
        let _w = writer.join().unwrap();
        let secs = t0.elapsed().as_secs_f64();
        println!(
            "[perf http3 connect] {:.2} MB/s ({:.0} MiB in {:.2}s)",
            TOTAL as f64 * 2.0 / (1 << 20) as f64 / secs,
            TOTAL as f64 * 2.0 / (1 << 20) as f64,
            secs
        );
        assert!(got >= TOTAL, "got {got} of {TOTAL}");
    }

    #[test]
    fn live_trusttunnel3_ua() {
        let (port, rx) = spawn_server();
        let tt = Server {
            kind: "TrustTunnel".into(),
            host: "127.0.0.1".into(),
            port,
            peer: "quic.test".into(),
            hpkp: ca_pin(),
            alpn: "h3".into(),
            ..Server::default()
        };
        let backend = new(&tt).unwrap();
        let _s = backend.dial("1.2.3.4:80").unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
        let mut got = false;
        while Instant::now() < deadline && !got {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(4)) {
                assert_eq!(field(&f, "user-agent"), Some("TrustTunnel/1.0"));
                got = true;
            }
        }
        assert!(got);
    }
}
