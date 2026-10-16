//! `DLWDoqSocket` — DNS over QUIC (RFC 9250 + drafts) and DNS over HTTP/3.
//!
//! One Objective-C socket carries both transports; flag `0x40` (set by
//! `connectWithServer:` when `!server.isDoQ`) picks the DoH3 path, and flag
//! `0x20` (set by `notifyDidHandshake` only when the negotiated ALPN is
//! exactly `doq`) picks RFC 9250 framing inside raw DoQ.
//!
//! Wire contract recovered from the binary:
//!
//!   - `setupQuic` (0x1001cacf4): TLS via the shared session cache, SNI =
//!     `server.peer`, `skipCertVerify` disables verification, ALPN is
//!     `"\x02h3"` under `0x40`, else `doq-i02, doq-i00, doq, dq`.
//!     Transport params: every stream/conn window `0x20000`, bidi streams
//!     `0x400`, uni `0x14`, max UDP payload 1200. Keepalive math:
//!     `idle < 5` substitutes 20 for the keepalive base; `keepAlive &&
//!     keepAliveTimeout < 5` forces 30; the ping interval is the result
//!     (`v23`) and `max_idle = max(idle, 2 * v23)`.
//!   - `notifyDidHandshake` (0x1001cd280): `SSL_get0_alpn_selected` —
//!     `== "doq"` sets `0x20`, anything else clears it; `pending` clears;
//!     `handshakes++`; `0x40` arms `setupHTTP3` (control + QPACK enc/dec
//!     unidirectional streams, SETTINGS `qpack_max_dtable=4096`,
//!     `qpack_blocked=100`).
//!   - `didReadWithCode:` -224 (NGTCP2_ERR_DRAINING) under keepAlive runs
//!     `maybeUpgrade` — cleanup + connected + flag 0x100 so pending queries
//!     retry in place instead of failing; the next `lookup:` clears 0x100
//!     and rebuilds QUIC. Our synchronous socket instead marks `dead`, and
//!     `dns_tunnel` evicts and redials once — the same retry-with-fresh-
//!     connection outcome at pool level.
//!   - `maybeDequeueWrite`/`doWriteData`: one `DLWDoqWritePacket` at a
//!     time. `prefix = (flags & 0x60) == 0x20`; the packet's `readv:` emits
//!     `[len:2BE][0x0000][dns[2..]]` — the wire DNS id is zeroed and the
//!     original id rides in `queryId` for the response rewrite.
//!   - `sendQuicQuery`/`sendHTTP3Query`: one bidi stream per query.
//!     `open_bidi_stream` failure kills the socket
//!     (`ngtcp2_conn_open_bidi_stream returned error: %s`); a `-230`
//!     mid-write retries on a fresh stream. DoH3 GET submits
//!     `:method GET :scheme https :authority :path=<path>?dns=<b64url>
//!     accept application/dns-message content-type application/dns-message`
//!     (6 nvas); POST adds `content-length` and the message as DATA.
//!   - Receive (`sub_1001CB424`): `0x40` feeds nghttp3; raw mode with a
//!     nonzero length goes to `notifyDidReceiveBuffer:length:ctx:` under
//!     `0x20` (the per-stream `[len:2BE]` parser, `doq_request_s`) or
//!     straight to `notifyDidReceiveData:` as a raw chunk.
//!   - Response rules: the RFC 9250 parser restores `queryId` into
//!     `resp[0..2]`; the DoH3 request ctx (`h3_request_t`) records
//!     `:status == "200"` and `content-length`, delivers early when the
//!     body reaches content-length, else at `stream_close` with the gate
//!     `resp != nil && ok && len >= 3 && (clen == 0 || len == clen)` —
//!     failures hit `notifyDidFailQueryId:` with the id.
//!   - `stream_close` (`sub_1001CB6F0`): replenishes the stream limit,
//!     frees the stream's `doq_request` in raw mode (partial state
//!     dropped), or routes `nghttp3_conn_close_stream` under `0x40`.

use crate::dns_server::DnsServer;
use crate::doh::base64url;
use crate::h3;
use crate::h3::message;
use crate::h3::request::{header_step, HeaderStep, Request as RequestState};
use crate::quic::{Quic, HANDSHAKE_TIMEOUT};
use quinn_proto::{IdleTimeout, StreamId, TransportConfig, VarInt};
#[cfg(test)]
use std::collections::HashSet;
use std::collections::{HashMap, VecDeque};
use std::io;
use std::net::SocketAddr;
use std::sync::Arc;
use std::time::{Duration, Instant};

/// `flags & 0x40` — `connectWithServer:` sets it when `!server.isDoQ`:
/// the socket speaks DNS-over-HTTP/3 instead of raw DoQ.
const FL_DOH3: u32 = 0x40;
/// `flags & 0x20` — `notifyDidHandshake` sets it only for negotiated ALPN
/// `doq` (RFC 9250); `doq-i02`/`doq-i00`/`dq` leave it clear and unframed.
const FL_RFC9250: u32 = 0x20;
/// `flags & 0x01` — handshake completed (`notifyDidHandshake` +
/// the read-event arm `sub_1001CD548`).
const FL_HANDSHAKED: u32 = 0x01;
/// `flags & 0x80` — `closeWithReason:` ran; the socket is dead.
const FL_CLOSING: u32 = 0x80;

/// The ALPN offer list for raw DoQ, in the binary's order.
const DOQ_ALPNS: [&[u8]; 4] = [b"doq-i02", b"doq-i00", b"doq", b"dq"];

/// `DLWDoqSocket` as a synchronous socket: `connect` performs the QUIC
/// handshake and (for `0x40`) the H3 setup, `write_data` queues a query,
/// `query` drives the socket until its answer lands.
pub struct Socket {
    q: Quic,
    flags: u32,
    /// `dnsServer` — scheme, peer, path, isPOST and fragment dictionary.
    server: DnsServer,
    /// `pendings` — `writeData:`'s queue ahead of `currentWrite`.
    pendings: VecDeque<Vec<u8>>,
    /// `currentWrite` — the packet mid-write.
    current: Option<WritePkt>,
    /// `flags&0x20`: `doq_request_s` per stream — the `[len:2BE]` parser.
    doq: HashMap<StreamId, DoqReq>,
    /// `flags&0x60 == 0`: query streams whose chunks deliver raw.
    draft: HashMap<StreamId, [u8; 2]>,
    /// `flags&0x40`: the nghttp3 side (peer uni streams + QPACK decoder).
    h3s: Option<H3>,
    /// `h3head` list: `h3_request_t` per request stream.
    h3req: HashMap<StreamId, H3Req>,
    /// HEADERS payloads blocked on QPACK encoder inserts (RFC 9204 §2.2.1).
    blocked: VecDeque<BlockedHeaders>,
    /// `notifyDidReceiveData:` — complete answers, ID restored.
    responses: VecDeque<Vec<u8>>,
    /// `notifyDidFailQueryId:` — wire-order query ids of failed queries.
    failed: VecDeque<[u8; 2]>,
    /// `closeWithReason:`'s argument — terminal once set.
    dead: Option<String>,
    tx_packets: u64,
    rx_packets: u64,
    handshakes: u64,
}

/// `DLWDoqWritePacket`: `buffer` + `bytesDone` + `streamId` + `prefix` +
/// `queryId`, with the iovec flattened into `wire`.
struct WritePkt {
    /// `queryId` — the first two DNS bytes, kept for the response rewrite.
    qid: [u8; 2],
    /// Raw mode: `[len:2BE][0x0000][dns[2..]]` when `rfc`, else the DNS
    /// message; DoH3: HEADERS(+DATA) frames.
    wire: Vec<u8>,
    /// `bytesDone` in wire terms.
    sent: usize,
    /// `streamId` — `-1` until `open_bidi` lands.
    sid: Option<StreamId>,
    /// `(flags & 0x60) == 0x20` — the RFC 9250 framer + response ctx.
    rfc: bool,
}

/// `doq_request_s` — the per-stream `[len:2BE]` response parser.
struct DoqReq {
    /// 0: first length byte; 1: second; 2: body bytes.
    state: u8,
    /// Declared message length.
    want: usize,
    /// Bytes collected for the current state.
    buf: Vec<u8>,
    /// `var5` — the query id restored into `resp[0..2]`.
    qid: [u8; 2],
}

impl DoqReq {
    fn new(qid: [u8; 2]) -> DoqReq {
        DoqReq {
            state: 0,
            want: 0,
            buf: Vec::new(),
            qid,
        }
    }

    /// `notifyDidReceiveBuffer:length:ctx:` — consume stream bytes; on a
    /// complete `[len][msg]` restore the id and queue the answer.
    fn feed(&mut self, mut data: &[u8], out: &mut VecDeque<Vec<u8>>) {
        while !data.is_empty() {
            match self.state {
                0 => {
                    self.buf.push(data[0]);
                    data = &data[1..];
                    self.state = 1;
                }
                1 => {
                    self.buf.push(data[0]);
                    data = &data[1..];
                    self.want = u16::from_be_bytes([self.buf[0], self.buf[1]]) as usize;
                    self.buf.clear();
                    self.state = 2;
                }
                _ => {
                    let n = (self.want - self.buf.len()).min(data.len());
                    self.buf.extend_from_slice(&data[..n]);
                    data = &data[n..];
                    if self.buf.len() == self.want {
                        let mut resp = std::mem::take(&mut self.buf);
                        if resp.len() >= 2 {
                            resp[..2].copy_from_slice(&self.qid);
                        }
                        out.push_back(resp);
                        self.state = 0;
                        self.want = 0;
                    }
                }
            }
        }
    }
}

/// `h3_request_t` — the per-request response state.
struct BlockedHeaders {
    sid: StreamId,
    prefix: h3::qpack::FieldPrefix,
}

struct H3Req {
    wire: RequestState,
    delivered: bool,
    fin: bool,
    /// `var5` (+22) — the query id for the rewrite.
    qid: [u8; 2],
    /// `var2` (+16) — `:status` was "200".
    ok: bool,
    /// `var4` (+20): the native callback accepts decimal values <=65535;
    /// the HTTP message validator separately tracks the full declared length.
    clen: u16,
    /// `var6` (+24) — the accumulating response body.
    resp: Vec<u8>,
}

impl std::ops::Deref for H3Req {
    type Target = RequestState;
    fn deref(&self) -> &RequestState {
        &self.wire
    }
}
impl std::ops::DerefMut for H3Req {
    fn deref_mut(&mut self) -> &mut RequestState {
        &mut self.wire
    }
}

/// RFC 8484 bounds a DNS message at 65535 octets. This is a Windows
/// admission policy, not a claim that the native callback caps its buffer.
const MAX_DNS_RESPONSE: usize = 65535;

/// The `0x40` machinery: peer uni-stream roles, control/QPACK buffers and
/// the dynamic-table decoder.
struct H3 {
    resume_reads: VecDeque<StreamId>,
    decoder_sid: Option<StreamId>,
    decoder_out: Vec<u8>,
    known_received: u64,
    qpdec: h3::qpack::Decoder,
    uni_role: HashMap<StreamId, u64>,
    uni_pending: HashMap<StreamId, Vec<u8>>,
    control: h3::control::Parser,
    control_sid: Option<StreamId>,
    encoder_sid: Option<StreamId>,
    peer_uni_seen: u8,
    decoder_input: Vec<u8>,
    encoder_work: usize,
    enc_buf: Vec<u8>,
}

impl Socket {
    /// `connectWithServer:` + `connect` + `setupQuic` +
    /// `notifyDidHandshake`, synchronously: resolve is the caller's job;
    /// this dials, handshakes, inspects ALPN, and (under `0x40`) opens the
    /// control + QPACK streams.
    pub fn connect(
        server: &DnsServer,
        remote: SocketAddr,
        roots: Option<Arc<rustls::RootCertStore>>,
        timeout: Duration,
    ) -> io::Result<Socket> {
        let mut flags = if server.is_doq() { 0 } else { FL_DOH3 };
        let mut tls = if server.skip_cert_verify() {
            crate::tls::insecure_config()
        } else if let Some(pin) = server.pin_sha256() {
            // `-[DLWDNSServer pinSHA256]` — QUIC stores it like the TCP
            // sockets (`setupQuicConnection` reads the same settings dict).
            rustls::ClientConfig::builder()
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(crate::tls::PinVerify::new(pin)))
                .with_no_client_auth()
        } else {
            let roots = roots.unwrap_or_else(|| {
                Arc::new(rustls::RootCertStore::from_iter(
                    webpki_roots::TLS_SERVER_ROOTS.iter().cloned(),
                ))
            });
            rustls::ClientConfig::builder()
                .with_root_certificates(roots)
                .with_no_client_auth()
        };
        tls.alpn_protocols = if flags & FL_DOH3 != 0 {
            vec![b"h3".to_vec()]
        } else {
            DOQ_ALPNS.iter().map(|a| a.to_vec()).collect()
        };
        let mut q = Quic::new(
            remote,
            server.peer(),
            Arc::new(tls),
            transport_config(server),
        )?;
        // `setupTimer` — the handshake timeout arm.
        q.wait_connected(timeout.min(HANDSHAKE_TIMEOUT))?;
        // `notifyDidHandshake` — SSL_get0_alpn_selected: exact `doq` only.
        if q.alpn().as_deref() == Some(b"doq") {
            flags |= FL_RFC9250;
        } else {
            flags &= !FL_RFC9250;
        }
        flags |= FL_HANDSHAKED;
        let mut s = Socket {
            q,
            flags,
            server: server.clone(),
            pendings: VecDeque::new(),
            current: None,
            doq: HashMap::new(),
            draft: HashMap::new(),
            h3s: None,
            h3req: HashMap::new(),
            blocked: VecDeque::new(),
            responses: VecDeque::new(),
            failed: VecDeque::new(),
            dead: None,
            tx_packets: 0,
            rx_packets: 0,
            handshakes: 1,
        };
        if flags & FL_DOH3 != 0 {
            s.setup_h3()?;
        }
        Ok(s)
    }

    /// `isReady` — connected with at least one handshake.
    pub fn is_ready(&self) -> bool {
        self.q.is_connected() && self.handshakes >= 1
    }

    /// `isHandshaked` — ready with `pending` clear.
    pub fn is_handshaked(&self) -> bool {
        self.is_ready() && self.dead.is_none()
    }

    /// `txPackets`/`rxPackets`/`handshakes` for the status surface.
    pub fn stats(&self) -> (u64, u64, u64) {
        (self.tx_packets, self.rx_packets, self.handshakes)
    }

    /// `closeWithReason:`'s reason once the socket died.
    pub fn dead(&self) -> Option<&str> {
        self.dead.as_deref()
    }

    /// `writeData:` — `txPackets++`, enqueue, `maybeDequeueWrite`.
    pub fn write_data(&mut self, data: &[u8]) {
        self.tx_packets += 1;
        self.pendings.push_back(data.to_vec());
        self.maybe_dequeue();
    }

    /// One query end to end: write, pump, and return the answer carrying
    /// this query's id (or the named failure).
    pub fn query(&mut self, data: &[u8], timeout: Duration) -> io::Result<Vec<u8>> {
        if !(2..=65535).contains(&data.len()) {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "DNS query size outside 2..=65535",
            ));
        }
        self.write_data(data);
        let qid: [u8; 2] = [data[0], *data.get(1).unwrap_or(&0)];
        let deadline = Instant::now() + timeout;
        loop {
            self.pump_events();
            if let Some(pos) = self
                .responses
                .iter()
                .position(|r| r.len() >= 2 && r[..2] == qid)
            {
                return Ok(self.responses.remove(pos).expect("indexed"));
            }
            if let Some(pos) = self.failed.iter().position(|f| *f == qid) {
                self.failed.remove(pos);
                return Err(io::Error::new(
                    io::ErrorKind::Other,
                    "dns over quic: the query failed",
                ));
            }
            if let Some(reason) = self.dead.clone() {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, reason));
            }
            let now = Instant::now();
            if now >= deadline {
                self.cancel_query(qid);
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "doq: query timed out",
                ));
            }
            let next = self.q.poll_timeout().unwrap_or(deadline).min(deadline);
            if let Err(error) = self.q.poll_wait(
                next.saturating_duration_since(now)
                    .min(Duration::from_millis(250)),
            ) {
                self.cancel_query(qid);
                return Err(error);
            }
        }
    }

    /// The synchronous caller has abandoned this query. Preserve the pooled
    /// connection, but release every per-query owner and discard late answers.
    /// This is a Windows lifecycle policy; the native base finish callback is
    /// a no-op. Wire cancellation uses H3_REQUEST_CANCELLED / DOQ_REQUEST_CANCELLED.
    fn cancel_query(&mut self, qid: [u8; 2]) {
        let mut streams: Vec<_> = self
            .h3req
            .iter()
            .filter(|(_, req)| req.qid == qid)
            .map(|(sid, _)| *sid)
            .chain(
                self.doq
                    .iter()
                    .filter(|(_, req)| req.qid == qid)
                    .map(|(sid, _)| *sid),
            )
            .chain(
                self.draft
                    .iter()
                    .filter(|(_, id)| **id == qid)
                    .map(|(sid, _)| *sid),
            )
            .collect();
        if self
            .current
            .as_ref()
            .is_some_and(|packet| packet.qid == qid)
        {
            if let Some(sid) = self.current.take().unwrap().sid {
                streams.push(sid);
            }
        }
        streams.sort_unstable();
        streams.dedup();
        self.pendings
            .retain(|packet| packet.get(..2) != Some(qid.as_slice()));
        for sid in streams {
            if self.flags & FL_DOH3 != 0 {
                self.h3_fail(sid);
            } else {
                self.doq.remove(&sid);
                self.draft.remove(&sid);
                let _ = self.q.stream_stop(sid, 3);
                let _ = self.q.stream_reset(sid, 3);
                self.q.retire_receive(sid);
            }
        }
        self.responses
            .retain(|response| response.get(..2) != Some(qid.as_slice()));
        self.failed.retain(|id| *id != qid);
        self.flush_decoder();
    }

    /// `maybeDequeueWrite` — pop one pending query into `currentWrite`
    /// when none is in flight, then `doWriteData`.
    fn maybe_dequeue(&mut self) {
        if self.current.is_none() {
            if let Some(d) = self.pendings.pop_front() {
                let rfc = self.flags & 0x60 == FL_RFC9250;
                let qid = [d[0], *d.get(1).unwrap_or(&0)];
                let wire = if self.flags & FL_DOH3 != 0 {
                    h3_request_wire(&self.server, &d)
                } else if rfc {
                    // `readv:` flattened: [len:2BE][0x0000][dns[2..]] —
                    // the wire id is the zero pair inside the head.
                    let mut w = Vec::with_capacity(d.len() + 2);
                    w.extend_from_slice(&(d.len() as u16).to_be_bytes());
                    w.extend_from_slice(&[0, 0]);
                    w.extend_from_slice(d.get(2..).unwrap_or(&[]));
                    w
                } else {
                    d
                };
                self.current = Some(WritePkt {
                    qid,
                    wire,
                    sent: 0,
                    sid: None,
                    rfc,
                });
            }
        }
        self.do_write();
    }

    /// `doWriteData` — send `currentWrite` on its stream, retiring it when
    /// every byte is accepted.
    fn do_write(&mut self) {
        let Some(cur) = self.current.as_mut() else {
            return;
        };
        if cur.sid.is_none() {
            if self
                .h3s
                .as_ref()
                .is_some_and(|state| state.control.goaway.is_some())
            {
                self.dead =
                    Some("DNS HTTP/3 session received GOAWAY; reconnect for a new query".into());
                return;
            }
            let Some(sid) = self.q.open_bidi() else {
                // `sendQuicQuery`'s open arm — the binary kills the socket
                // rather than wait for stream credit.
                self.dead = Some(
                    "ngtcp2_conn_open_bidi_stream returned error: NGTCP2_ERR_STREAM_ID_BLOCKED"
                        .into(),
                );
                return;
            };
            cur.sid = Some(sid);
            if self.flags & FL_DOH3 != 0 {
                self.h3req.insert(
                    sid,
                    H3Req {
                        wire: RequestState {
                            buf: Vec::new(),
                            ..RequestState::new()
                        },
                        delivered: false,
                        fin: false,
                        qid: cur.qid,
                        ok: false,
                        clen: 0,
                        resp: Vec::new(),
                    },
                );
            } else if cur.rfc {
                self.doq.insert(sid, DoqReq::new(cur.qid));
            } else {
                self.draft.insert(sid, cur.qid);
            }
        }
        let sid = cur.sid.expect("just opened");
        match self.q.stream_write(sid, &cur.wire[cur.sent..]) {
            Ok(n) => cur.sent += n,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
            Err(e) => {
                self.dead = Some(format!("ngtcp2_conn_writev_stream returned error: {e}"));
                return;
            }
        }
        let done = self
            .current
            .as_ref()
            .is_some_and(|c| c.sent >= c.wire.len());
        if done {
            let _ = self.q.stream_finish(sid);
            self.current = None; // `completeCurrentWrite:` — retire the packet
            self.maybe_dequeue();
        }
    }

    /// `setupHTTP3` — our three unidirectional streams: control carrying
    /// SETTINGS, then the QPACK encoder and decoder streams.
    fn setup_h3(&mut self) -> io::Result<()> {
        let open = |q: &mut Quic| -> io::Result<StreamId> {
            q.open_uni()
                .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "doq h3 uni streams exhausted"))
        };
        let ctrl = open(&mut self.q)?;
        self.q
            .stream_write(ctrl, &[0x00])
            .map_err(|e| io::Error::new(e.kind(), format!("doq h3 control stream: {e}")))?;
        // `setupHTTP3`'s settings: qpack table 4096, blocked streams 100 —
        // and no H3_DATAGRAM, which a DNS socket never negotiates.
        let mut sp = Vec::new();
        h3::put_varint(&mut sp, h3::SETTINGS_QPACK_MAX_TABLE_CAPACITY);
        h3::put_varint(&mut sp, 4096);
        h3::put_varint(&mut sp, h3::SETTINGS_QPACK_BLOCKED_STREAMS);
        h3::put_varint(&mut sp, 100);
        self.q
            .stream_write(ctrl, &h3::frame(h3::FRAME_SETTINGS, &sp))
            .map_err(|e| io::Error::new(e.kind(), format!("doq h3 settings: {e}")))?;
        let enc = open(&mut self.q)?;
        self.q
            .stream_write(enc, &[0x02])
            .map_err(|e| io::Error::new(e.kind(), format!("doq h3 encoder stream: {e}")))?;
        let dec = open(&mut self.q)?;
        self.q
            .stream_write(dec, &[0x03])
            .map_err(|e| io::Error::new(e.kind(), format!("doq h3 decoder stream: {e}")))?;
        self.h3s = Some(H3 {
            resume_reads: VecDeque::new(),
            decoder_sid: Some(dec),
            decoder_out: Vec::new(),
            known_received: 0,
            qpdec: h3::qpack::Decoder::new(),
            uni_role: HashMap::new(),
            uni_pending: HashMap::new(),
            control: h3::control::Parser::default(),
            control_sid: Some(ctrl),
            encoder_sid: Some(enc),
            peer_uni_seen: 0,
            decoder_input: Vec::new(),
            encoder_work: 0,
            enc_buf: Vec::new(),
        });
        Ok(())
    }

    /// The pump: socket events → stream events → the write arms — one pass
    /// of `doReadData`/`doWriteData`/`flushEgress` as a unit.
    fn pump_events(&mut self) {
        if self.q.pump().is_err() && self.dead.is_none() {
            self.dead = Some("dns over quic: socket error".into());
        }
        if let Some(r) = self.q.lost() {
            let named = if self.q.lost_crypto() {
                format!("cert verify error => {r}")
            } else {
                format!("ngtcp2_conn_read_pkt => {r}")
            };
            self.dead.get_or_insert(named);
        }
        if let Some(e) = self.q.send_err() {
            self.dead
                .get_or_insert(format!("sendmsg returned error: {e}"));
        }
        while let Some(sid) = self.q.accept_uni() {
            self.rx_packets += 1;
            if self.flags & FL_DOH3 != 0 && sid.dir() == quinn_proto::Dir::Bi {
                self.h3_error(0x103, "peer bidirectional stream");
                return;
            }
            if self.flags & FL_DOH3 != 0 {
                // Quinn's Opened event need not be followed by Readable for
                // the first bytes. Process them immediately, including a
                // one-byte critical stream type followed by no more data.
                self.h3_uni_feed(sid);
                if self.dead.is_some() {
                    return;
                }
            }
        }
        while let Some(sid) = self.q.take_readable() {
            self.on_readable(sid);
        }
        while let Some(sid) = self.h3s.as_mut().and_then(|h| h.resume_reads.pop_front()) {
            self.h3_feed(sid);
        }
        while let Some(sid) = self.q.take_writable() {
            if self.current.as_ref().is_some_and(|c| c.sid == Some(sid)) {
                self.do_write();
            }
        }
        while self.q.take_finished().is_some() {
            // `acked_stream_data` — the POST body retires with the bytes;
            // the GC already does that here.
        }
        while let Some(sid) = self.q.take_stopped() {
            self.on_stream_close(sid);
        }
        let blocked = self.blocked.len();
        for _ in 0..blocked {
            let Some(section) = self.blocked.pop_front() else {
                break;
            };
            let sid = section.sid;
            self.blocked.push_back(section);
            if self.q.stream_received_reset(sid).is_some() {
                self.h3_fail(sid);
            }
        }
        self.flush_decoder();
        // `-230` retry + flow-control progress each cycle.
        self.maybe_dequeue();
        self.do_write();
    }

    /// `recv_stream_data` — route by mode exactly like `sub_1001CB424`.
    fn on_readable(&mut self, sid: StreamId) {
        self.rx_packets += 1;
        if self.flags & FL_DOH3 != 0 {
            if self.h3req.contains_key(&sid) {
                self.h3_feed(sid);
            } else if sid.dir() == quinn_proto::Dir::Uni {
                self.h3_uni_feed(sid);
            } else {
                self.h3_drain_complete(sid);
            }
            return;
        }
        if self.doq.contains_key(&sid) {
            let (data, fin) = self.read_stream(sid);
            if let Some(req) = self.doq.get_mut(&sid) {
                req.feed(&data, &mut self.responses);
            }
            if fin {
                // `stream_close` frees the request — partial state drops.
                self.doq.remove(&sid);
                self.q.retire_receive(sid);
            }
            return;
        }
        if self.draft.contains_key(&sid) {
            let mut fin = false;
            let mut buf = [0u8; 8192];
            loop {
                match self.q.stream_read(sid, &mut buf) {
                    Ok(0) => {
                        fin = true;
                        break;
                    }
                    Ok(n) => self.responses.push_back(buf[..n].to_vec()),
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => {
                        fin = true;
                        break;
                    }
                }
            }
            if fin {
                self.draft.remove(&sid);
                self.q.retire_receive(sid);
            }
            return;
        }
        // A stream that is not ours — drain it so flow control stays honest.
        let mut scratch = [0u8; 4096];
        while matches!(self.q.stream_read(sid, &mut scratch), Ok(n) if n > 0) {}
        if self.q.stream_closed(sid) {
            self.q.retire_receive(sid);
        }
    }

    /// Read a stream dry; `(bytes, peer_finished)`.
    fn read_stream(&mut self, sid: StreamId) -> (Vec<u8>, bool) {
        let mut data = Vec::new();
        let mut scratch = [0u8; 8192];
        loop {
            match self.q.stream_read(sid, &mut scratch) {
                Ok(0) => return (data, true),
                Ok(n) => data.extend_from_slice(&scratch[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return (data, false),
                Err(_) => return (data, true),
            }
        }
    }

    /// `stream_close` (`sub_1001CB6F0`) — raw mode frees the ctx; DoH3
    /// runs the `h3_request_t` close gate.
    fn on_stream_close(&mut self, sid: StreamId) {
        if self.flags & FL_DOH3 != 0 {
            let critical = self.h3s.as_ref().is_some_and(|state| {
                state.control_sid == Some(sid)
                    || state.encoder_sid == Some(sid)
                    || state.decoder_sid == Some(sid)
                    || state
                        .uni_role
                        .get(&sid)
                        .is_some_and(|role| matches!(role, 0 | 2 | 3))
            });
            if critical {
                self.h3_error(0x104, "critical stream stopped");
            } else {
                self.h3_fail(sid);
            }
        } else {
            self.doq.remove(&sid);
            self.draft.remove(&sid);
            self.q.retire_receive(sid);
        }
    }

    /// Parse each bounded read before granting more stream credit. A blocked
    /// field section pauses DATA and FIN, but RESET remains observable.
    fn h3_feed(&mut self, sid: StreamId) {
        if self.q.stream_received_reset(sid).is_some() {
            self.h3_fail(sid);
            return;
        }
        let mut scratch = [0u8; 8192];
        loop {
            self.h3_frames(sid);
            if self.dead.is_some() {
                return;
            }
            let Some(req) = self.h3req.get(&sid) else {
                self.h3_drain_complete(sid);
                return;
            };
            if req.headers_blocked {
                return;
            }
            if req.fin {
                self.h3_close(sid);
                return;
            }
            match self.q.stream_read(sid, &mut scratch) {
                Ok(0) => {
                    self.h3_close(sid);
                    return;
                }
                Ok(n) => self
                    .h3req
                    .get_mut(&sid)
                    .unwrap()
                    .buf
                    .extend_from_slice(&scratch[..n]),
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => return,
                Err(_) => {
                    self.h3_fail(sid);
                    return;
                }
            }
        }
    }

    fn h3_drain_complete(&mut self, sid: StreamId) {
        let mut scratch = [0u8; 8192];
        while matches!(self.q.stream_read(sid, &mut scratch), Ok(n) if n > 0) {}
        if self.q.stream_closed(sid) {
            self.q.retire_receive(sid);
        }
    }

    /// Incremental frame and borrowed-field parsing. Only incomplete bounded
    /// literals are retained; ordinary fields never collect in a Vec<String>.
    fn h3_frames(&mut self, sid: StreamId) {
        enum Event {
            Again,
            Wait,
            Deliver,
            Header(HeaderStep),
            Message(message::Error),
            Error(u64, &'static str),
        }
        loop {
            if self.dead.is_some() {
                return;
            }
            let Some(h3s) = self.h3s.as_ref() else {
                return;
            };
            let Some(req) = self.h3req.get_mut(&sid) else {
                return;
            };
            if req.headers_blocked {
                return;
            }
            let event = if req.data_rem != 0 {
                let n = req.data_rem.min(req.buf.len() as u64) as usize;
                if n == 0 {
                    Event::Wait
                } else {
                    if req.ok && !req.delivered {
                        let new_len = req.resp.len() + n;
                        if new_len > MAX_DNS_RESPONSE {
                            self.h3_message_error(
                                sid,
                                message::Error::Malformed("DNS response exceeds 65535 octets"),
                            );
                            return;
                        }
                        if new_len > req.resp.capacity() {
                            req.resp.reserve_exact(n);
                        }
                        req.resp.extend_from_slice(&req.wire.buf[..n]);
                    }
                    req.data_rem -= n as u64;
                    req.buf.drain(..n);
                    if req.ok
                        && !req.delivered
                        && req.clen != 0
                        && req.resp.len() == req.clen as usize
                    {
                        Event::Deliver
                    } else {
                        Event::Again
                    }
                }
            } else if let Some((typ, remaining)) = req.cur {
                if typ == h3::FRAME_HEADERS {
                    match header_step(&h3s.qpdec, &mut req.wire) {
                        Ok(step) => Event::Header(step),
                        Err(error) => Event::Error(
                            if h3::qpack::is_size_error(&error) {
                                0x107
                            } else {
                                0x200
                            },
                            "invalid QPACK response field",
                        ),
                    }
                } else {
                    let n = remaining.min(req.buf.len() as u64) as usize;
                    if n == 0 {
                        Event::Wait
                    } else {
                        req.buf.drain(..n);
                        req.cur = (remaining != n as u64).then_some((typ, remaining - n as u64));
                        Event::Again
                    }
                }
            } else if let Some((typ, remaining, used)) = response_frame_header(&req.buf) {
                req.buf.drain(..used);
                if matches!(typ, 2 | 3 | 4 | 6 | 7 | 8 | 9 | 13) {
                    Event::Error(0x105, "invalid response frame type")
                } else if typ == 5 {
                    Event::Error(0x108, "PUSH_PROMISE without push credit")
                } else if typ == h3::FRAME_DATA {
                    match req.message.data(remaining) {
                        Err(error) => Event::Message(error),
                        Ok(())
                            if !req.delivered
                                && remaining > (MAX_DNS_RESPONSE - req.resp.len()) as u64 =>
                        {
                            Event::Message(message::Error::Malformed(
                                "DNS response exceeds 65535 octets",
                            ))
                        }
                        Ok(()) => {
                            req.data_rem = remaining;
                            Event::Again
                        }
                    }
                } else if typ == h3::FRAME_HEADERS {
                    match req.message.begin_headers() {
                        Ok(()) => {
                            req.cur = Some((typ, remaining));
                            Event::Again
                        }
                        Err(error) => Event::Message(error),
                    }
                } else {
                    req.cur = (remaining != 0).then_some((typ, remaining));
                    Event::Again
                }
            } else {
                Event::Wait
            };
            match event {
                Event::Again | Event::Header(HeaderStep::Again | HeaderStep::RejectStatus) => {}
                Event::Wait | Event::Header(HeaderStep::Wait) => return,
                Event::Deliver => self.h3_deliver(sid),
                Event::Error(code, reason) => {
                    self.h3_error(code, reason);
                    return;
                }
                Event::Message(error) | Event::Header(HeaderStep::MessageError(error)) => {
                    self.h3_message_error(sid, error);
                    return;
                }
                Event::Header(HeaderStep::Done(required, outcome)) => {
                    self.h3s.as_mut().unwrap().encoder_work = 0;
                    if required != 0 {
                        self.decoder_instruction(u64::from(sid), 7, 0x80);
                        self.h3s.as_mut().unwrap().known_received =
                            self.h3s.as_ref().unwrap().known_received.max(required);
                    }
                    match outcome {
                        Ok(()) => {
                            let req = self.h3req.get_mut(&sid).unwrap();
                            req.ok = req.message.status() == Some(200);
                            req.clen = req
                                .message
                                .content_length()
                                .and_then(|length| u16::try_from(length).ok())
                                .unwrap_or(0);
                        }
                        Err(error) => {
                            self.h3_message_error(sid, error);
                            return;
                        }
                    }
                }
                Event::Header(HeaderStep::Blocked(prefix)) => {
                    if self.blocked.len() >= 100 {
                        self.h3_error(0x200, "too many QPACK blocked streams");
                        return;
                    }
                    self.blocked.push_back(BlockedHeaders { sid, prefix });
                    return;
                }
            }
        }
    }

    fn h3_message_error(&mut self, sid: StreamId, error: message::Error) {
        match error {
            message::Error::Sequence => self.h3_error(0x105, "invalid HTTP response frame order"),
            message::Error::Malformed(_) => self.h3_fail_code(sid, 0x10e),
        }
    }

    /// The early `Length == var4` delivery inside `recv_data`, and the
    /// `stream_close` fallback — both run the same gate.
    fn h3_deliver(&mut self, sid: StreamId) {
        let Some(req) = self.h3req.get_mut(&sid) else {
            return;
        };
        if req.delivered {
            return;
        }
        req.delivered = true;
        let mut response = std::mem::take(&mut req.resp);
        if response.len() >= 3 {
            response[..2].copy_from_slice(&req.qid);
            self.responses.push_back(response);
        } else {
            self.failed.push_back(req.qid);
        }
    }

    /// Native answer callbacks can complete before FIN, while nghttp3 retains
    /// its HTTP state. Keep only that state until FIN to validate trailing input.
    fn h3_close(&mut self, sid: StreamId) {
        let Some(req) = self.h3req.get_mut(&sid) else {
            self.q.retire_receive(sid);
            return;
        };
        req.fin = true;
        if req.headers_blocked {
            return;
        }
        if req.cur.is_some() || req.data_rem != 0 || !req.buf.is_empty() {
            self.h3_error(0x106, "truncated HTTP/3 frame");
            return;
        }
        if let Err(error) = req.message.finish() {
            self.h3_message_error(sid, error);
            return;
        }
        let deliver = req.ok && !req.delivered;
        if deliver {
            self.h3_deliver(sid);
        }
        if let Some(req) = self.h3req.remove(&sid) {
            if !req.delivered {
                self.failed.push_back(req.qid);
            }
        }
        self.blocked.retain(|section| section.sid != sid);
        if let Some(h) = self.h3s.as_mut() {
            h.resume_reads.retain(|pending| *pending != sid);
        }
        self.q.retire_receive(sid);
    }

    /// Process bounded uni-stream reads before granting more transport credit.
    fn h3_uni_feed(&mut self, sid: StreamId) {
        let mut scratch = [0u8; 8192];
        loop {
            match self.q.stream_read(sid, &mut scratch) {
                Ok(0) => {
                    self.h3_end_uni(sid);
                    self.q.retire_receive(sid);
                    return;
                }
                Ok(n) => {
                    let unknown = self.h3_uni_data(sid, &scratch[..n]);
                    if self.dead.is_some() {
                        return;
                    }
                    if unknown {
                        let _ = self.q.stream_stop(sid, 0x103);
                        self.q.retire_receive(sid);
                        return;
                    }
                }
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => return,
                Err(_) => {
                    self.h3_end_uni(sid);
                    self.q.retire_receive(sid);
                    return;
                }
            }
        }
    }

    fn h3_uni_data(&mut self, sid: StreamId, mut data: &[u8]) -> bool {
        if self.dead.is_some() {
            return false;
        }
        let Some(state) = self.h3s.as_mut() else {
            return false;
        };
        let role = if let Some(role) = state.uni_role.get(&sid).copied() {
            role
        } else {
            let pending = state.uni_pending.entry(sid).or_default();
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
            state.uni_pending.remove(&sid);
            let bit = match role {
                0 => 1,
                2 => 2,
                3 => 4,
                1 => {
                    self.h3_error(0x103, "unsupported push stream");
                    return false;
                }
                _ => return true,
            };
            if state.peer_uni_seen & bit != 0 {
                self.h3_error(0x103, "duplicate critical stream");
                return false;
            }
            state.peer_uni_seen |= bit;
            state.uni_role.insert(sid, role);
            role
        };
        match role {
            h3::STREAM_CONTROL => {
                if let Err(error) = state.control.feed(data) {
                    self.h3_error(error.code, error.reason);
                }
            }
            h3::STREAM_QPACK_ENC => {
                state.encoder_work = state.encoder_work.saturating_add(data.len());
                if state.encoder_work > 128 * 1024 {
                    self.h3_error(0x201, "QPACK encoder work limit exceeded");
                    return false;
                }
                state.enc_buf.extend_from_slice(data);
                self.h3_encoder_progress();
            }
            h3::STREAM_QPACK_DEC => {
                state.decoder_input.extend_from_slice(data);
                match h3::qpack::feed_static_decoder(&state.decoder_input) {
                    Ok(used) => {
                        state.decoder_input.drain(..used);
                    }
                    Err(_) => self.h3_error(0x202, "invalid QPACK decoder instruction"),
                }
            }
            _ => unreachable!(),
        }
        false
    }

    fn h3_end_uni(&mut self, sid: StreamId) {
        let Some(state) = self.h3s.as_mut() else {
            return;
        };
        let role = state.uni_role.remove(&sid);
        let partial = state
            .uni_pending
            .remove(&sid)
            .is_some_and(|buf| !buf.is_empty());
        if matches!(role, Some(0 | 2 | 3)) {
            self.h3_error(0x104, "critical unidirectional stream ended");
        } else if partial {
            self.h3_error(0x101, "truncated unidirectional stream type");
        }
    }

    fn h3_encoder_progress(&mut self) {
        let Some(state) = self.h3s.as_mut() else {
            return;
        };
        let mut buffer = std::mem::take(&mut state.enc_buf);
        let fed = match state.qpdec.feed_encoder(&buffer) {
            Ok(consumed) => {
                buffer.drain(..consumed);
                state.enc_buf = buffer;
                consumed != 0
            }
            Err(_) => {
                self.h3_error(0x201, "invalid QPACK encoder instruction");
                return;
            }
        };
        if fed {
            self.retry_blocked();
            let state = self.h3s.as_ref().unwrap();
            let received = state.qpdec.insert_count();
            let increment = received - state.known_received;
            if increment != 0 {
                self.decoder_instruction(increment, 6, 0);
                self.h3s.as_mut().unwrap().known_received = received;
            }
        }
    }

    fn h3_error(&mut self, code: u64, reason: &str) {
        if self.dead.is_none() {
            self.dead = Some(format!("HTTP/3 {reason} (0x{code:x})"));
            self.q.close_application(code, reason);
            self.blocked.clear();
        }
    }

    fn decoder_instruction(&mut self, mut value: u64, bits: u8, flags: u8) {
        if self.dead.is_some() {
            return;
        }
        let Some(state) = self.h3s.as_mut() else {
            return;
        };
        if state.decoder_out.len() > 2000 {
            self.h3_error(0x107, "QPACK feedback not draining");
            return;
        }
        let mask = (1u64 << bits) - 1;
        if value < mask {
            state.decoder_out.push(flags | value as u8);
            return;
        }
        state.decoder_out.push(flags | mask as u8);
        value -= mask;
        while value >= 128 {
            state.decoder_out.push((value as u8 & 127) | 128);
            value >>= 7;
        }
        state.decoder_out.push(value as u8);
    }

    fn flush_decoder(&mut self) {
        if self.dead.is_some() {
            return;
        }
        let Some(state) = self.h3s.as_mut() else {
            return;
        };
        let Some(sid) = state.decoder_sid else {
            return;
        };
        if state.decoder_out.is_empty() {
            return;
        }
        match self.q.stream_write(sid, &state.decoder_out) {
            Ok(n) => {
                state.decoder_out.drain(..n);
            }
            Err(error) if error.kind() == io::ErrorKind::WouldBlock => {}
            Err(_) => self.h3_error(0x104, "QPACK decoder stream stopped"),
        }
    }

    fn h3_fail(&mut self, sid: StreamId) {
        self.h3_fail_code(sid, 0x10c);
    }

    fn h3_fail_code(&mut self, sid: StreamId, code: u64) {
        if let Some(req) = self.h3req.remove(&sid) {
            if !req.delivered {
                self.failed.push_back(req.qid);
            }
            self.decoder_instruction(u64::from(sid), 6, 0x40);
        }
        self.blocked.retain(|section| section.sid != sid);
        if let Some(h) = self.h3s.as_mut() {
            h.resume_reads.retain(|pending| *pending != sid);
        }
        let _ = self.q.stream_stop(sid, code);
        let _ = self.q.stream_reset(sid, code);
        self.q.retire_receive(sid);
    }

    /// Retry every ready section using its original reconstructed prefix.
    fn retry_blocked(&mut self) {
        let count = self.blocked.len();
        for _ in 0..count {
            let Some(section) = self.blocked.pop_front() else {
                break;
            };
            let sid = section.sid;
            if !self.h3req.contains_key(&sid) {
                continue;
            }
            if section.prefix.required_insert_count
                > self.h3s.as_ref().unwrap().qpdec.insert_count()
            {
                self.blocked.push_back(section);
                continue;
            }
            self.h3req.get_mut(&sid).unwrap().headers_blocked = false;
            self.h3_frames(sid);
            if self
                .h3req
                .get(&sid)
                .is_some_and(|r| r.fin && !r.headers_blocked)
            {
                self.h3_close(sid);
            } else if self.h3req.contains_key(&sid) {
                self.h3s.as_mut().unwrap().resume_reads.push_back(sid);
            }
        }
    }
}

fn response_frame_header(bytes: &[u8]) -> Option<(u64, u64, usize)> {
    let (typ, n) = h3::get_varint(bytes)?;
    let (len, m) = h3::get_varint(&bytes[n..])?;
    Some((typ, len, n + m))
}

/// `sendHTTP3GetQuery:`/`sendHTTP3PostQuery:` flattened — the HEADERS
/// frame (6 nvas for GET; `content-length` + DATA body for POST).
fn h3_request_wire(server: &DnsServer, query: &[u8]) -> Vec<u8> {
    let post = server.is_post();
    let authority = server.authority();
    let path = if post {
        server.path().to_string()
    } else {
        format!("{}?dns={}", server.path(), base64url(query))
    };
    let clen = query.len().to_string();
    let mut fields: Vec<(&str, &str)> = vec![
        (":method", if post { "POST" } else { "GET" }),
        (":scheme", "https"),
        (":authority", &authority),
        (":path", &path),
        ("accept", "application/dns-message"),
        ("content-type", "application/dns-message"),
    ];
    if post {
        fields.push(("content-length", &clen));
    }
    let block = h3::qpack::encode_block(&fields);
    let mut wire = h3::frame(h3::FRAME_HEADERS, &block);
    if post {
        wire.extend_from_slice(&h3::frame(h3::FRAME_DATA, query));
    }
    wire
}

/// `setupQuic`'s transport params — every window `0x20000`, `0x400` bidi
/// + `0x14` uni streams, MTU 1200, and the keepalive/idle formula with
/// `keepAlive = false` (the `createSocketWithServer:` one-shot arm).
pub(crate) fn transport_config(server: &DnsServer) -> Arc<TransportConfig> {
    transport_config_ka(server, false)
}

/// `setupQuic`'s `xmmword_10055F0D0`/`xmmword_10055F0E0` transport
/// parameters — stream limits and the shared window/MTU values.
const MAX_BIDI_STREAMS: u32 = 0x400;
const MAX_UNI_STREAMS: u32 = 0x14;
const STREAM_WINDOW: u32 = 0x20000;

/// The `setupQuic` keepalive formula in seconds:
/// `v22 = idle >= 5 ? keepAliveTimeout : 20`,
/// `v23 = (keepAlive && keepAliveTimeout < 5) ? 30 : v22`,
/// `v24 = max(idle, 2 * v23)`. Returns `(ping_interval, max_idle)`.
fn keepalive_params(server: &DnsServer, keep_alive: bool) -> (Option<u64>, u64) {
    let idle = server.idle_timeout();
    let ka = server.keep_alive_timeout();
    let v23 = if keep_alive && ka < 5 {
        30
    } else if idle >= 5 {
        ka
    } else {
        20
    };
    ((v23 > 0).then_some(v23), idle.max(2 * v23))
}

fn transport_config_ka(server: &DnsServer, keep_alive: bool) -> Arc<TransportConfig> {
    let mut tp = TransportConfig::default();
    tp.stream_receive_window(VarInt::from_u32(STREAM_WINDOW));
    tp.receive_window(VarInt::from_u32(STREAM_WINDOW));
    tp.send_window(STREAM_WINDOW as u64);
    tp.max_concurrent_bidi_streams(VarInt::from_u32(MAX_BIDI_STREAMS));
    tp.max_concurrent_uni_streams(VarInt::from_u32(MAX_UNI_STREAMS));
    let (v23, v24) = keepalive_params(server, keep_alive);
    if let Some(v) = v23 {
        tp.keep_alive_interval(Some(Duration::from_secs(v)));
    }
    if let Ok(t) = IdleTimeout::try_from(Duration::from_secs(v24)) {
        tp.max_idle_timeout(Some(t));
    }
    tp.initial_mtu(1200);
    tp.min_mtu(1200);
    Arc::new(tp)
}

#[cfg(test)]
pub(crate) mod tests {
    use super::*;
    use bytes::{Bytes, BytesMut};
    use quinn_proto::crypto::rustls::QuicServerConfig;
    use quinn_proto::{Connection, DatagramEvent, Dir, Endpoint, EndpointConfig, ServerConfig};
    use rustls::pki_types::{CertificateDer, PrivateKeyDer};
    use std::net::UdpSocket;
    use std::sync::mpsc;
    use std::thread;

    // ------------------------------------------------------------------
    // Unit legs — write packet wire, response parsers, request builders.
    // ------------------------------------------------------------------

    /// `[len:2BE][0x0000][dns[2..]]` — the WritePacket's flattened readv.
    #[test]
    fn prefix_wire_zeroes_the_id_and_prepends_length() {
        let d = vec![0xAB, 0xCD, 1, 2, 3, 4];
        let mut w = Vec::with_capacity(d.len() + 2);
        w.extend_from_slice(&(d.len() as u16).to_be_bytes());
        w.extend_from_slice(&[0, 0]);
        w.extend_from_slice(&d[2..]);
        assert_eq!(w, [0, 6, 0, 0, 1, 2, 3, 4]);
    }

    /// `notifyDidReceiveBuffer:` — split feeds, id restore, and a second
    /// message on the same stream re-arms the parser.
    #[test]
    fn doq_parser_restores_id_across_fragments() {
        let mut req = DoqReq::new([0xBE, 0xEF]);
        let mut out = VecDeque::new();
        req.feed(&[0x00], &mut out);
        req.feed(&[0x04, 0x00, 0x00], &mut out);
        assert!(out.is_empty());
        req.feed(&[0xAA, 0xBB], &mut out);
        assert_eq!(out.len(), 1);
        let resp = out.pop_front().unwrap();
        assert_eq!(resp, [0xBE, 0xEF, 0xAA, 0xBB], "id restored, body kept");
        // A second message parses from state 0 again.
        req.feed(&[0x00, 0x02, 0x55, 0x66], &mut out);
        assert_eq!(out.pop_front().unwrap(), [0xBE, 0xEF]);
    }

    /// DoH3 GET — six nvas and the `?dns=` path on the wire.
    #[test]
    fn h3_get_wire_carries_the_six_headers_and_dns_param() {
        let server = DnsServer::parse("h3://dns.example/q").unwrap();
        let wire = h3_request_wire(&server, b"\x12\x34QUERY");
        let head = frame_len(&wire);
        assert_eq!(head, wire.len(), "GET emits no DATA after HEADERS");
        let mut headbuf = wire.clone();
        let (typ, payload) = h3::pop_frame(&mut headbuf).unwrap();
        assert_eq!(typ, h3::FRAME_HEADERS);
        let fields = h3::qpack::Decoder::new().decode_block(&payload).unwrap();
        let get = |n: &str| fields.iter().find(|(k, _)| k == n).map(|(_, v)| v.as_str());
        assert_eq!(get(":method"), Some("GET"));
        assert_eq!(get(":scheme"), Some("https"));
        assert_eq!(get(":authority"), Some("dns.example"));
        assert_eq!(get("accept"), Some("application/dns-message"));
        assert_eq!(get("content-type"), Some("application/dns-message"));
        let path = get(":path").unwrap();
        // base64url of b"\x12\x34QUERY" — URL-safe, unpadded.
        assert_eq!(path, "/q?dns=EjRRVUVSWQ");
    }

    fn frame_len(wire: &[u8]) -> usize {
        let (_, n1) = h3::get_varint(wire).unwrap();
        let (l, n2) = h3::get_varint(&wire[n1..]).unwrap();
        n1 + n2 + l as usize
    }

    /// DoH3 POST — the seventh header and the body DATA frame.
    #[test]
    fn h3_post_wire_adds_content_length_and_body() {
        let server = DnsServer::parse("h3://dns.example:443/q#post=true").unwrap();
        let wire = h3_request_wire(&server, b"\x12\x34QUERY");
        let head = frame_len(&wire);
        let mut headbuf = wire[..head].to_vec();
        let (typ, payload) = h3::pop_frame(&mut headbuf).unwrap();
        assert_eq!(typ, h3::FRAME_HEADERS);
        let fields = h3::qpack::Decoder::new().decode_block(&payload).unwrap();
        let get = |n: &str| fields.iter().find(|(k, _)| k == n).map(|(_, v)| v.as_str());
        assert_eq!(get(":method"), Some("POST"));
        assert_eq!(get(":path"), Some("/q"));
        assert_eq!(get("content-length"), Some("7"));
        let mut rest = wire[head..].to_vec();
        let (typ2, body) = h3::pop_frame(&mut rest).unwrap();
        assert_eq!(typ2, h3::FRAME_DATA);
        assert_eq!(body, b"\x12\x34QUERY");
    }

    /// `recv_data` early delivery: ok + body reaches content-length → the
    /// answer leaves `h3req` with the id rewritten.
    #[test]
    fn h3_response_delivers_at_content_length_with_id_rewrite() {
        let mut s = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        s.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: Vec::new(),
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [0xBE, 0xEF],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        let hdr = h3::qpack::encode_block(&[(":status", "200"), ("content-length", "4")]);
        s.h3req.get_mut(&sid).unwrap().buf = {
            let mut b = h3::frame(h3::FRAME_HEADERS, &hdr);
            b.extend_from_slice(&h3::frame(h3::FRAME_DATA, &[0, 0, 9, 9]));
            b
        };
        s.h3_frames(sid);
        assert_eq!(s.responses.len(), 1);
        assert_eq!(&s.responses[0][..2], &[0xBE, 0xEF]);
        assert_eq!(&s.responses[0][2..], &[9, 9]);
        assert!(s.h3req[&sid].delivered);
        assert!(s.h3req[&sid].resp.is_empty());
        s.h3_close(sid);
        assert!(s.h3req.is_empty());
    }

    /// `:status != 200` — `var2` stays 0; recv_data drops the body and
    /// stream_close fails the query.
    #[test]
    fn h3_response_non200_fails_the_query() {
        let mut s = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        s.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: Vec::new(),
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [0x11, 0x22],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        let hdr = h3::qpack::encode_block(&[(":status", "404"), ("content-length", "4")]);
        s.h3req.get_mut(&sid).unwrap().buf = {
            let mut b = h3::frame(h3::FRAME_HEADERS, &hdr);
            b.extend_from_slice(&h3::frame(h3::FRAME_DATA, &[0, 0, 9, 9]));
            b
        };
        s.h3_frames(sid);
        s.h3_close(sid);
        assert!(s.responses.is_empty());
        assert_eq!(s.failed, VecDeque::from([[0x11u8, 0x22]]));
    }

    /// The `stream_close` gate: `ok && len >= 3 && (clen == 0 || len ==
    /// clen)` — a body without content-length still delivers at FIN.
    #[test]
    fn h3_close_gate_accepts_unclen_bodies() {
        let mut s = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        s.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: Vec::new(),
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [0x33, 0x44],
                ok: true,
                clen: 0,
                resp: vec![0, 0, 7],
            },
        );
        {
            let req = s.h3req.get_mut(&sid).unwrap();
            req.message.begin_headers().unwrap();
            req.message.field(":status", "200").unwrap();
            req.message.end_headers().unwrap();
            req.message.data(3).unwrap();
        }
        s.h3_close(sid);
        assert_eq!(s.responses.len(), 1);
        assert_eq!(s.responses[0], [0x33, 0x44, 7]);
        // And len < 3 fails instead.
        s.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: Vec::new(),
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [0x55, 0x66],
                ok: true,
                clen: 0,
                resp: vec![0, 0],
            },
        );
        s.h3_close(sid);
        assert_eq!(s.failed, VecDeque::from([[0x55u8, 0x66]]));
    }

    /// The `setupQuic` keepalive formula over the fragment values.
    #[test]
    fn keepalive_formula_matches_setupquic() {
        // idle 60, keepalive 0, keepAlive=false → v23 = 0 (no pings), idle 60.
        let s = DnsServer::parse("doq://1.1.1.1").unwrap();
        assert_eq!(keepalive_params(&s, false), (None, 60));
        // keepAlive + ka<5 → v23 = 30 → idle = max(60, 60) = 60.
        assert_eq!(keepalive_params(&s, true), (Some(30), 60));
        // idle<5 && keepAlive=false → v23 = 20 → idle = max(4, 40) = 40.
        let s = DnsServer::parse("doq://1.1.1.1#idle=4&keepalive=7").unwrap();
        assert_eq!(keepalive_params(&s, false), (Some(20), 40));
        // ka timeout honored when idle >= 5: v23 = 7 → idle = max(60,14)=60.
        let s = DnsServer::parse("doq://1.1.1.1#keepalive=7").unwrap();
        assert_eq!(keepalive_params(&s, false), (Some(7), 60));
        // stream limits are the binary's 0x400/0x14.
        assert_eq!(MAX_BIDI_STREAMS, 0x400);
        assert_eq!(MAX_UNI_STREAMS, 0x14);
    }

    /// RFC 9204 §2.2.1 — a HEADERS section naming a dynamic entry that
    /// has not arrived parks in `blocked`; encoder-stream progress
    /// retries it through `retry_blocked`.
    #[test]
    fn h3_blocked_headers_retry_after_encoder_progress() {
        let mut s = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        s.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: Vec::new(),
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [0x77, 0x88],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        // enc_ic = ReqIC % FullRange + 1 = 2 ⇒ required insert count 1;
        // the single field line is dynamic-table rel index 0 (`1 T=0 0`).
        let section = vec![0x02u8, 0x00, 0x80];
        s.h3req.get_mut(&sid).unwrap().buf = h3::frame(h3::FRAME_HEADERS, &section);
        s.h3_frames(sid);
        assert_eq!(s.blocked.len(), 1, "section parked on inserts");
        assert!(!s.h3req[&sid].ok, "no status until the retry");
        // Encoder stream: capacity 64 (`001 31 + 33`), then a literal
        // insert of ":status: 200" (name ref would work too).
        let mut enc = vec![0x3f, 0x21, 0x47];
        enc.extend_from_slice(b":status");
        enc.extend_from_slice(&[0x03]);
        enc.extend_from_slice(b"200");
        let consumed = s.h3s.as_mut().unwrap().qpdec.feed_encoder(&enc).unwrap();
        assert_eq!(consumed, enc.len(), "whole instruction consumed");
        s.retry_blocked();
        assert!(s.blocked.is_empty(), "retried");
        assert!(s.h3req[&sid].ok, ":status 200 decoded");
        // The now-open request closes normally, id restored.
        s.h3req.get_mut(&sid).unwrap().resp = vec![0, 0, 9];
        s.h3_close(sid);
        assert_eq!(s.responses.len(), 1);
        assert_eq!(s.responses[0], [0x77, 0x88, 9]);
    }

    fn blocked_dns_fixture() -> (Socket, StreamId) {
        let mut socket = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let mut buf = h3::frame(h3::FRAME_HEADERS, &[2, 0, 0x80]);
        buf.extend_from_slice(&h3::frame(h3::FRAME_DATA, &[0, 0, 9, 9]));
        socket.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: buf,
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [0xab, 0xcd],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        socket.h3_frames(sid);
        (socket, sid)
    }

    #[test]
    fn doh3_qpack_blocked_headers_hold_data_until_encoder_progress() {
        let (mut socket, sid) = blocked_dns_fixture();
        assert!(
            !socket.h3req[&sid].buf.is_empty(),
            "DATA was consumed before its HEADERS"
        );
        let mut encoder = vec![0x3f, 0x21, 0x47];
        encoder.extend_from_slice(b":status\x03200");
        socket
            .h3s
            .as_mut()
            .unwrap()
            .qpdec
            .feed_encoder(&encoder)
            .unwrap();
        socket.retry_blocked();
        socket.h3_close(sid);
        assert_eq!(socket.responses, VecDeque::from([vec![0xab, 0xcd, 9, 9]]));
    }

    #[test]
    fn doh3_qpack_fin_waits_for_blocked_headers() {
        let (mut socket, sid) = blocked_dns_fixture();
        socket.h3_close(sid);
        assert!(
            socket.h3req.contains_key(&sid),
            "FIN overtook blocked HEADERS"
        );
        assert!(socket.failed.is_empty());
        let mut encoder = vec![0x3f, 0x21, 0x47];
        encoder.extend_from_slice(b":status\x03200");
        socket
            .h3s
            .as_mut()
            .unwrap()
            .qpdec
            .feed_encoder(&encoder)
            .unwrap();
        socket.retry_blocked();
        assert_eq!(socket.responses, VecDeque::from([vec![0xab, 0xcd, 9, 9]]));
    }

    #[test]
    fn doh3_qpack_stream_failure_releases_blocked_metadata() {
        let (mut socket, sid) = blocked_dns_fixture();
        socket.on_stream_close(sid);
        assert!(
            socket.blocked.is_empty(),
            "failed query retained blocked HEADERS"
        );
        assert!(!socket.h3req.contains_key(&sid));
        assert_eq!(socket.failed, VecDeque::from([[0xab, 0xcd]]));
        assert_eq!(socket.h3s.as_ref().unwrap().decoder_out, [0x40]);
    }

    #[test]
    fn doh3_qpack_only_dynamic_sections_send_an_ack() {
        let (mut socket, sid) = blocked_dns_fixture();
        let mut encoder = vec![0x3f, 0x21, 0x47];
        encoder.extend_from_slice(b":status\x03200");
        socket
            .h3s
            .as_mut()
            .unwrap()
            .qpdec
            .feed_encoder(&encoder)
            .unwrap();
        socket.retry_blocked();
        assert_eq!(socket.h3s.as_ref().unwrap().decoder_out, [0x80]);
        socket.h3s.as_mut().unwrap().decoder_out.clear();
        socket.h3req.get_mut(&sid).unwrap().buf = h3::frame(1, &[0, 0, 0x21, b'x', 1, b'y']);
        socket.h3_frames(sid);
        assert!(socket.h3s.as_ref().unwrap().decoder_out.is_empty());
    }

    #[test]
    fn doh3_qpack_ready_query_does_not_wait_behind_an_unready_query() {
        let (mut socket, sid) = blocked_dns_fixture();
        socket.blocked.front_mut().unwrap().prefix = socket
            .h3s
            .as_ref()
            .unwrap()
            .qpdec
            .field_prefix(&[3, 0, 0x80])
            .unwrap();
        socket.h3req.get_mut(&sid).unwrap().header_prefix =
            Some(socket.blocked.front().unwrap().prefix);
        let other = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 1);
        socket.h3req.insert(
            other,
            H3Req {
                wire: RequestState {
                    buf: h3::frame(1, &[2, 0, 0x80]),
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [1, 2],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        socket.h3_frames(other);
        let mut encoder = vec![0x3f, 0x21, 0x47];
        encoder.extend_from_slice(b":status\x03200");
        socket
            .h3s
            .as_mut()
            .unwrap()
            .qpdec
            .feed_encoder(&encoder)
            .unwrap();
        socket.retry_blocked();
        assert!(socket.h3req[&sid].headers_blocked);
        assert!(socket.h3req[&other].ok);
        assert_eq!(socket.blocked.len(), 1);
        assert_eq!(socket.h3s.as_ref().unwrap().decoder_out, [0x84]);
    }

    #[test]
    fn doh3_qpack_blocked_streams_and_feedback_are_bounded() {
        let mut socket = sock_stub(FL_DOH3);
        for index in 0..101 {
            let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, index);
            socket.h3req.insert(
                sid,
                H3Req {
                    wire: RequestState {
                        buf: h3::frame(1, &[2, 0, 0x80]),
                        ..RequestState::new()
                    },
                    delivered: false,
                    fin: false,
                    qid: [0, index as u8],
                    ok: false,
                    clen: 0,
                    resp: Vec::new(),
                },
            );
            socket.h3_frames(sid);
            if index < 100 {
                assert!(socket.dead.is_none());
            }
        }
        assert!(socket.dead.as_ref().unwrap().contains("0x200"));
        let mut socket = sock_stub(FL_DOH3);
        for _ in 0..2002 {
            socket.decoder_instruction(0, 7, 0x80);
        }
        assert!(socket.dead.as_ref().unwrap().contains("0x107"));
        assert!(socket.h3s.as_ref().unwrap().decoder_out.len() <= 2010);
    }

    #[test]
    fn doh3_headers_incremental_plain_fields_keep_storage_bounded() {
        let mut socket = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let size = 1024 * 1024;
        let mut buf = Vec::new();
        h3::put_varint(&mut buf, 1);
        h3::put_varint(&mut buf, size + 3);
        buf.extend_from_slice(&[0, 0, 0xd9]);
        socket.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: buf,
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [1, 2],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        socket.h3_frames(sid);
        let chunk = [0x21, b'x', 1, b'y'].repeat(2048);
        for _ in 0..size as usize / chunk.len() {
            socket
                .h3req
                .get_mut(&sid)
                .unwrap()
                .buf
                .extend_from_slice(&chunk);
            socket.h3_frames(sid);
            assert!(socket.dead.is_none());
            assert!(
                socket.h3req[&sid].buf.capacity() <= 128 * 1024,
                "aggregate HEADERS retained"
            );
        }
        socket.h3req.get_mut(&sid).unwrap().buf = h3::frame(0, &[0, 0, 9]);
        socket.h3_frames(sid);
        socket.h3_close(sid);
        assert_eq!(socket.responses, VecDeque::from([vec![1, 2, 9]]));
    }

    #[test]
    fn doh3_headers_content_length_does_not_wrap_to_a_small_answer() {
        let mut socket = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let mut buf = h3::frame(
            1,
            &h3::qpack::encode_block(&[(":status", "200"), ("content-length", "65539")]),
        );
        buf.extend_from_slice(&h3::frame(0, &[0, 0, 9]));
        socket.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: buf,
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [1, 2],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        socket.h3_frames(sid);
        assert!(
            socket.responses.is_empty(),
            "65539 wrapped to a three-byte early answer"
        );
        if let Some(req) = socket.h3req.get(&sid) {
            assert_eq!(req.clen, 0);
        }
    }

    #[test]
    fn doh3_headers_reject_uppercase_response_fields() {
        let mut socket = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let mut buf = h3::frame(
            1,
            &h3::qpack::encode_block(&[(":status", "200"), ("X-Test", "y")]),
        );
        buf.extend_from_slice(&h3::frame(0, &[0, 0, 9]));
        socket.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf: buf,
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [1, 2],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        socket.h3_frames(sid);
        socket.h3_close(sid);
        assert!(socket.responses.is_empty());
        assert_eq!(socket.failed, VecDeque::from([[1, 2]]));
    }

    fn dns_message_fixture(fields: &[(&str, &str)], body: &[u8]) -> (Socket, StreamId) {
        let mut socket = sock_stub(FL_DOH3);
        let sid = StreamId::new(quinn_proto::Side::Client, Dir::Bi, 0);
        let mut buf = h3::frame(1, &h3::qpack::encode_block(fields));
        buf.extend_from_slice(&h3::frame(0, body));
        socket.h3req.insert(
            sid,
            H3Req {
                wire: RequestState {
                    buf,
                    ..RequestState::new()
                },
                delivered: false,
                fin: false,
                qid: [1, 2],
                ok: false,
                clen: 0,
                resp: Vec::new(),
            },
        );
        (socket, sid)
    }

    #[test]
    fn doh3_headers_early_answer_keeps_http_validation_until_fin() {
        let (mut socket, sid) =
            dns_message_fixture(&[(":status", "200"), ("content-length", "3")], &[0, 0, 9]);
        socket.h3_frames(sid);
        assert_eq!(socket.responses.len(), 1);
        assert!(socket.h3req[&sid].delivered);
        assert!(socket.h3req[&sid].resp.is_empty());
        socket.h3req.get_mut(&sid).unwrap().buf = h3::frame(0, &[0xee]);
        socket.h3_frames(sid);
        assert!(
            !socket.h3req.contains_key(&sid),
            "trailing overrun ignored after early delivery"
        );
        assert_eq!(socket.responses, VecDeque::from([vec![1, 2, 9]]));
        assert!(
            socket.failed.is_empty(),
            "completed query must not fail again"
        );
        assert!(
            socket.dead.is_none(),
            "malformed response must remain stream-scoped"
        );
    }

    #[test]
    fn doh3_headers_short_fin_and_declared_body_overflow_fail_without_answer() {
        for (length, bytes) in [("4", vec![0, 0, 9]), ("2", vec![0, 0, 9])] {
            let (mut socket, sid) =
                dns_message_fixture(&[(":status", "200"), ("content-length", length)], &bytes);
            socket.h3_frames(sid);
            socket.h3_close(sid);
            assert!(socket.responses.is_empty());
            assert_eq!(socket.failed, VecDeque::from([[1, 2]]));
            assert!(socket.dead.is_none());
        }
    }

    #[test]
    fn doh3_headers_dns_body_limit_is_checked_before_payload_allocation() {
        let (mut socket, sid) = dns_message_fixture(&[(":status", "200")], &[]);
        let req = socket.h3req.get_mut(&sid).unwrap();
        h3::put_varint(&mut req.buf, 0);
        h3::put_varint(&mut req.buf, 65536);
        socket.h3_frames(sid);
        assert!(!socket.h3req.contains_key(&sid));
        assert_eq!(socket.failed, VecDeque::from([[1, 2]]));
        assert!(socket.responses.is_empty());
    }

    #[test]
    fn doh3_headers_informational_response_waits_for_the_final_status() {
        let (mut socket, sid) = dns_message_fixture(&[(":status", "103")], &[]);
        socket.h3req.get_mut(&sid).unwrap().buf =
            h3::frame(1, &h3::qpack::encode_block(&[(":status", "103")]));
        socket.h3_frames(sid);
        assert!(!socket.h3req[&sid].ok);
        let mut buf = h3::frame(1, &h3::qpack::encode_block(&[(":status", "200")]));
        buf.extend_from_slice(&h3::frame(0, &[0, 0, 9]));
        socket.h3req.get_mut(&sid).unwrap().buf = buf;
        socket.h3_frames(sid);
        socket.h3_close(sid);
        assert_eq!(socket.responses, VecDeque::from([vec![1, 2, 9]]));
    }

    #[test]
    fn doh3_headers_native_literal_bound_fails_before_the_literal_arrives() {
        let (mut socket, sid) = dns_message_fixture(&[(":status", "200")], &[]);
        let mut buf = vec![1];
        h3::put_varint(&mut buf, 128 * 1024);
        buf.extend_from_slice(&[0, 0, 0x27, 0xfa, 1]);
        socket.h3req.get_mut(&sid).unwrap().buf = buf;
        socket.h3_frames(sid);
        assert!(socket.dead.as_ref().unwrap().contains("0x107"));
    }

    fn peer_uni(index: u64) -> StreamId {
        StreamId::new(quinn_proto::Side::Server, Dir::Uni, index)
    }

    #[test]
    fn doh3_control_duplicate_and_closed_critical_streams_fail() {
        for role in [0, 2, 3] {
            let mut socket = sock_stub(FL_DOH3);
            socket.h3_uni_data(peer_uni(0), &[role]);
            socket.h3_uni_data(peer_uni(1), &[role]);
            assert!(socket.dead.as_ref().unwrap().contains("0x103"));
            let mut socket = sock_stub(FL_DOH3);
            socket.h3_uni_data(peer_uni(0), &[role]);
            socket.h3_end_uni(peer_uni(0));
            assert!(socket.dead.as_ref().unwrap().contains("0x104"));
        }
    }

    #[test]
    fn doh3_control_local_critical_stop_cannot_silently_disable_feedback() {
        for role in 0..3 {
            let mut socket = sock_stub(FL_DOH3);
            let sid = StreamId::new(quinn_proto::Side::Client, Dir::Uni, role);
            let state = socket.h3s.as_mut().unwrap();
            match role {
                0 => state.control_sid = Some(sid),
                1 => state.encoder_sid = Some(sid),
                _ => state.decoder_sid = Some(sid),
            }
            socket.on_stream_close(sid);
            assert!(socket.dead.as_ref().unwrap().contains("0x104"));
        }
    }

    #[test]
    fn doh3_control_static_encoder_accepts_cancellation_but_not_ack_or_increment() {
        for instruction in [0x80, 1] {
            let mut socket = sock_stub(FL_DOH3);
            socket.h3_uni_data(peer_uni(0), &[3, instruction]);
            assert!(socket.dead.as_ref().unwrap().contains("0x202"));
        }
        let mut socket = sock_stub(FL_DOH3);
        socket.h3_uni_data(peer_uni(0), &[3, 0x7f]);
        socket.h3_uni_data(peer_uni(0), &[1]);
        assert!(socket.dead.is_none());
        assert!(socket.h3s.as_ref().unwrap().decoder_input.is_empty());
    }

    #[test]
    fn doh3_control_partial_and_unknown_stream_types_have_distinct_outcomes() {
        let mut socket = sock_stub(FL_DOH3);
        socket.h3_end_uni(peer_uni(0));
        assert!(socket.dead.is_none());
        assert!(socket.h3_uni_data(peer_uni(1), &[0x21, 1, 2, 3]));
        assert!(socket.h3s.as_ref().unwrap().uni_pending.is_empty());
        socket.h3_uni_data(peer_uni(2), &[0x40]);
        socket.h3_end_uni(peer_uni(2));
        assert!(socket.dead.as_ref().unwrap().contains("0x101"));
    }

    #[test]
    fn doh3_control_unknown_payload_streams_before_following_goaway() {
        let mut socket = sock_stub(FL_DOH3);
        let sid = peer_uni(0);
        socket.h3_uni_data(sid, &[0, 4, 0]);
        let mut header = Vec::new();
        h3::put_varint(&mut header, 0x21);
        h3::put_varint(&mut header, 8 * 1024 * 1024);
        socket.h3_uni_data(sid, &header);
        for _ in 0..1024 {
            socket.h3_uni_data(sid, &[0x5a; 8192]);
        }
        socket.h3_uni_data(sid, &h3::frame(7, &[0]));
        assert!(socket.dead.is_none());
        let state = socket.h3s.as_ref().unwrap();
        assert!(state.control.settings_complete);
        assert_eq!(state.control.goaway, Some(0));
    }

    #[test]
    fn doh3_control_encoder_work_is_bounded_and_completed_headers_reset_it() {
        let mut socket = sock_stub(FL_DOH3);
        socket.h3_uni_data(peer_uni(0), &[2]);
        for _ in 0..16 {
            socket.h3_uni_data(peer_uni(0), &[0x20; 8192]);
        }
        assert!(socket.dead.is_none());
        socket.h3_uni_data(peer_uni(0), &[0x20]);
        assert!(socket.dead.as_ref().unwrap().contains("0x201"));
        let (mut socket, sid) = dns_message_fixture(&[(":status", "200")], &[]);
        socket.h3_uni_data(peer_uni(0), &[2]);
        for _ in 0..16 {
            socket.h3_uni_data(peer_uni(0), &[0x20; 8192]);
        }
        socket.h3_frames(sid);
        assert_eq!(socket.h3s.as_ref().unwrap().encoder_work, 0);
        socket.h3_uni_data(peer_uni(0), &[0x20]);
        assert!(socket.dead.is_none());
    }

    // -- helpers for the state-machine tests -----------------------------

    /// A Socket-shaped shell without a handshaked conn — only the pieces
    /// the response machines touch. The parked QUIC client never reaches
    /// the wire.
    fn sock_stub(flags: u32) -> Socket {
        let remote: SocketAddr = "127.0.0.1:9".parse().unwrap();
        let mut tls = crate::tls::insecure_config();
        tls.alpn_protocols = vec![b"doq".to_vec()];
        let server = DnsServer::parse("doq://127.0.0.1:9#skip-cert-verify=true").unwrap();
        let q = Quic::new(
            remote,
            "127.0.0.1",
            Arc::new(tls),
            transport_config(&server),
        )
        .expect("parked client");
        Socket {
            q,
            flags,
            server,
            pendings: VecDeque::new(),
            current: None,
            doq: HashMap::new(),
            draft: HashMap::new(),
            h3s: Some(H3 {
                resume_reads: VecDeque::new(),
                decoder_sid: None,
                decoder_out: Vec::new(),
                known_received: 0,
                qpdec: h3::qpack::Decoder::new(),
                uni_role: HashMap::new(),
                uni_pending: HashMap::new(),
                control: h3::control::Parser::default(),
                control_sid: None,
                encoder_sid: None,
                peer_uni_seen: 0,
                decoder_input: Vec::new(),
                encoder_work: 0,
                enc_buf: Vec::new(),
            }),
            h3req: HashMap::new(),
            blocked: VecDeque::new(),
            responses: VecDeque::new(),
            failed: VecDeque::new(),
            dead: None,
            tx_packets: 0,
            rx_packets: 0,
            handshakes: 1,
        }
    }

    // ------------------------------------------------------------------
    // Live legs — a real QUIC peer on loopback.
    // ------------------------------------------------------------------

    /// The minted CA + `quic.test` leaf shared with the quic/http3 tests.
    pub(crate) const LEAF_PEM: &str = "\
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
    pub(crate) const CA_PEM: &str = "\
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
    pub(crate) const KEY_PEM: &str = "\
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEICKxf3mlPVeZYBbxwe/CKAOITxtXtp7jXxZrmwM1vsr4oAoGCCqGSM49
AwEHoUQDQgAE7bjVwyPR3JRHr14elrJ4WShzzqG5foTXC9xubbiNbMW2SSWuehej
tjgedgdFgn1xDZ9GOG2xBNw2ClpVQm7bSA==
-----END EC PRIVATE KEY-----";

    pub(crate) fn pem_der(pem: &str) -> Vec<u8> {
        let body: String = pem.lines().filter(|l| !l.starts_with("---")).collect();
        crate::ssr::base64_decode(&body).expect("pem body")
    }

    pub(crate) enum SrvMsg {
        Stopped(StreamId, u64),
        Uni(StreamId, u64),
        Headers(StreamId, Vec<(String, String)>),
        Data(StreamId, Vec<u8>),
        Query(StreamId, Vec<u8>),
    }

    /// A minimal QUIC peer: ALPN per mode; RFC 9250 answers
    /// `[len][resp]` with the wire id zeroed; draft echoes raw streams;
    /// h3 answers a DATA body after the request HEADERS.
    pub(crate) fn doq_peer(
        sock: UdpSocket,
        alpns: Vec<Vec<u8>>,
        mode: u8,
        tx: mpsc::Sender<SrvMsg>,
        stop: Arc<std::sync::atomic::AtomicBool>,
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
        tls.alpn_protocols = alpns;
        let qtls = QuicServerConfig::try_from(tls).expect("quic tls");
        let mut scfg = ServerConfig::with_crypto(Arc::new(qtls));
        // The peer advertises the same 0x400-stream grant the binary does,
        // so long-lived query workloads never hit STREAM_ID_BLOCKED.
        let srv_params = DnsServer::parse("doq://127.0.0.1").unwrap();
        scfg.transport_config(transport_config(&srv_params));
        let mut ep = Endpoint::new(
            Arc::new(EndpointConfig::default()),
            Some(Arc::new(scfg)),
            true,
            None,
        );
        sock.set_nonblocking(true).unwrap();
        let local = sock.local_addr().unwrap().ip();
        let mut conn: Option<(quinn_proto::ConnectionHandle, Connection)> = None;
        let mut rx = vec![0u8; 65536];
        let mut out = Vec::with_capacity(65536);
        let mut uni_sids: Vec<StreamId> = Vec::new();
        let mut reqs: HashMap<StreamId, Vec<u8>> = HashMap::new();
        let mut req_fin: HashSet<StreamId> = HashSet::new();
        let mut post_wait: HashSet<StreamId> = HashSet::new();
        let mut dec = h3::qpack::Decoder::new();
        let mut h3_ctrl_written = false;
        let deadline = Instant::now() + crate::testscale::dur_secs(90 as u64);
        while !stop.load(std::sync::atomic::Ordering::Acquire) && Instant::now() < deadline {
            let now = Instant::now();
            match sock.recv_from(&mut rx) {
                Ok((n, src)) => {
                    let data = BytesMut::from(&rx[..n]);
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
                // SO_RCVTIMEO cannot park a nonblocking UDP socket. An
                // idle peer used to spin until the 90-second safety limit,
                // including after its test had already returned.
                let _ = crate::poller::poll_one(
                    crate::poller::socket(&sock),
                    crate::poller::POLLIN,
                    100,
                );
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
            if matches!(mode, 2 | 10)
                && !h3_ctrl_written
                && c.crypto_session().handshake_data().is_some()
            {
                h3_ctrl_written = true;
                // Control + QPACK uni streams — the client's got_settings
                // gate wants SETTINGS first on control.
                if let Some(sid) = c.streams().open(Dir::Uni) {
                    let mut bytes = vec![0x00u8];
                    bytes.extend_from_slice(&h3::frame(h3::FRAME_SETTINGS, &[]));
                    let _ = c.send_stream(sid).write(&bytes);
                }
                for t in [0x02u8, 0x03] {
                    if let Some(sid) = c.streams().open(Dir::Uni) {
                        let _ = c.send_stream(sid).write(&[t]);
                    }
                }
            }
            if mode >= 10 {
                while let Some(event) = c.poll() {
                    if let quinn_proto::Event::Stream(quinn_proto::StreamEvent::Stopped {
                        id,
                        error_code,
                    }) = event
                    {
                        let _ = tx.send(SrvMsg::Stopped(id, u64::from(error_code)));
                    }
                }
            }
            while let Some(id) = c.streams().accept(Dir::Uni) {
                uni_sids.push(id);
            }
            while let Some(id) = c.streams().accept(Dir::Bi) {
                reqs.insert(id, Vec::new());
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
                if let Some((role, _)) = h3::get_varint(&data) {
                    let _ = tx.send(SrvMsg::Uni(sid, role));
                }
            }
            for sid in reqs.keys().copied().collect::<Vec<_>>() {
                if req_fin.contains(&sid) {
                    continue;
                }
                let mut fin = false;
                {
                    let mut stream = c.recv_stream(sid);
                    let mut chunks = match stream.read(true) {
                        Ok(ch) => ch,
                        Err(_) => continue,
                    };
                    loop {
                        match chunks.next(usize::MAX) {
                            Ok(Some(chk)) => {
                                reqs.get_mut(&sid).unwrap().extend_from_slice(&chk.bytes)
                            }
                            Ok(None) => {
                                fin = true;
                                break;
                            }
                            _ => break,
                        }
                    }
                    let _ = chunks.finalize();
                }
                let buf = reqs.get(&sid).unwrap().clone();
                // Timeout fixtures alternate a silent/blocked response with
                // a healthy response on the same connection and DNS ID.
                if mode >= 10 && sid.index() % 2 == 0 && !buf.is_empty() {
                    if mode == 10 {
                        let mut wire = h3::frame(1, &[2, 0, 0x80]);
                        wire.extend_from_slice(&h3::frame(0, &[0, 0, 9]));
                        let _ = c.send_stream(sid).write(&wire);
                    }
                    req_fin.insert(sid);
                    continue;
                }
                match mode {
                    // RFC 9250 — [len:2BE][msg id=0]; answer with id 0 too.
                    // RFC 9250 — [len:2BE][msg id=0]; mode 3 answers with a
                    // real A record (`dns::fake_answer`), mode 0 echoes flags.
                    0 | 3 | 11 => {
                        if buf.len() < 4 {
                            continue;
                        }
                        let want = u16::from_be_bytes([buf[0], buf[1]]) as usize;
                        if buf.len() < 2 + want {
                            continue;
                        }
                        let msg = &buf[2..2 + want];
                        assert_eq!(&msg[..2], &[0, 0], "wire id zeroed");
                        let _ = tx.send(SrvMsg::Query(sid, msg.to_vec()));
                        let resp = if mode == 3 {
                            crate::dns::fake_answer(
                                msg,
                                std::net::Ipv4Addr::new(198, 18, 0, 99),
                                60,
                            )
                            .expect("answer")
                        } else {
                            let mut resp = msg.to_vec();
                            resp[2] = 0x81;
                            resp[3] = 0x80;
                            resp
                        };
                        let mut out = Vec::new();
                        out.extend_from_slice(&(resp.len() as u16).to_be_bytes());
                        out.extend_from_slice(&resp);
                        let _ = c.send_stream(sid).write(&out);
                        let _ = c.send_stream(sid).finish();
                        req_fin.insert(sid);
                    }
                    // Draft — raw message; answer raw, keep its id.
                    1 | 12 => {
                        if !fin || buf.is_empty() {
                            continue;
                        }
                        let _ = tx.send(SrvMsg::Query(sid, buf.clone()));
                        let mut resp = buf.clone();
                        resp[2] = 0x81;
                        resp[3] = 0x80;
                        let _ = c.send_stream(sid).write(&resp);
                        let _ = c.send_stream(sid).finish();
                        req_fin.insert(sid);
                    }
                    // DoH3 — HEADERS then optional DATA; answer like a DoH peer.
                    _ => {
                        if mode == 9 && !buf.is_empty() {
                            // The query's first bytes kill the connection —
                            // a hard loss that leaves the client's in-flight
                            // h3 request dead on the socket.
                            c.close(now, VarInt::from_u32(0), Bytes::from_static(b"gone"));
                            req_fin.insert(sid);
                            continue;
                        }
                        let mut b = buf.as_slice();
                        while !b.is_empty() {
                            let Some((ft, flen, hdr)) = frame_hdr(b) else {
                                break;
                            };
                            if b.len() < hdr + flen {
                                break;
                            }
                            let payload = &b[hdr..hdr + flen];
                            if ft == h3::FRAME_HEADERS {
                                let fields = dec.decode_block(payload).unwrap_or_default();
                                let _ = tx.send(SrvMsg::Headers(sid, fields.clone()));
                                if mode == 5 {
                                    // Resolver leg: GET carries the query in
                                    // `?dns=` (b64url), POST in a later DATA.
                                    let path = fields
                                        .iter()
                                        .find(|(k, _)| k == ":path")
                                        .map(|(_, v)| v.clone())
                                        .unwrap_or_default();
                                    if let Some((_, enc)) = path.split_once("?dns=") {
                                        let mut b64 = enc.replace('-', "+").replace('_', "/");
                                        while b64.len() % 4 != 0 {
                                            b64.push('=');
                                        }
                                        let q = crate::ssr::base64_decode(&b64).expect("dns param");
                                        let body = crate::dns::fake_answer(
                                            &q,
                                            std::net::Ipv4Addr::new(198, 18, 0, 99),
                                            60,
                                        )
                                        .expect("answer");
                                        h3_answer(c, sid, &body);
                                        req_fin.insert(sid);
                                    } else {
                                        post_wait.insert(sid);
                                    }
                                } else {
                                    // 9-byte dns-shaped body; the client
                                    // rewrites [0..2] to the query id.
                                    let body = [0xAA, 0xBB, 0x81, 0x80, 0, 1, 0, 0, 0];
                                    let block = h3::qpack::encode_block(&[
                                        (":status", "200"),
                                        ("content-length", "9"),
                                    ]);
                                    let mut out = h3::frame(h3::FRAME_HEADERS, &block);
                                    out.extend_from_slice(&h3::frame(h3::FRAME_DATA, &body));
                                    let _ = c.send_stream(sid).write(&out);
                                    let _ = c.send_stream(sid).finish();
                                    req_fin.insert(sid);
                                }
                            } else if ft == h3::FRAME_DATA {
                                let _ = tx.send(SrvMsg::Data(sid, payload.to_vec()));
                                if mode == 5 && post_wait.remove(&sid) {
                                    let body = crate::dns::fake_answer(
                                        payload,
                                        std::net::Ipv4Addr::new(198, 18, 0, 99),
                                        60,
                                    )
                                    .expect("answer");
                                    h3_answer(c, sid, &body);
                                    req_fin.insert(sid);
                                }
                            }
                            b = &b[hdr + flen..];
                        }
                    }
                }
            }
            while let Some(t) = c.poll_transmit(now, 1, &mut out) {
                let _ = sock.send_to(&out[..t.size], t.destination);
                out.clear();
            }
            if c.is_drained() {
                break;
            }
            let wait = c.poll_timeout().map_or(100, |at| {
                at.saturating_duration_since(Instant::now())
                    .as_millis()
                    .clamp(1, 100) as i32
            });
            let _ =
                crate::poller::poll_one(crate::poller::socket(&sock), crate::poller::POLLIN, wait);
        }
    }

    /// HEADERS(200, content-length) + DATA + FIN — the DoH peer's answer.
    fn h3_answer(c: &mut Connection, sid: StreamId, body: &[u8]) {
        let block = h3::qpack::encode_block(&[
            (":status", "200"),
            ("content-length", &body.len().to_string()),
        ]);
        let mut out = h3::frame(h3::FRAME_HEADERS, &block);
        out.extend_from_slice(&h3::frame(h3::FRAME_DATA, body));
        let _ = c.send_stream(sid).write(&out);
        let _ = c.send_stream(sid).finish();
    }

    /// `[type][len]` varint pair → `(typ, payload_len, header_len)`.
    pub(crate) fn frame_hdr(buf: &[u8]) -> Option<(u64, usize, usize)> {
        let (typ, n1) = h3::get_varint(buf)?;
        let (len, n2) = h3::get_varint(&buf[n1..])?;
        Some((typ, len as usize, n1 + n2))
    }

    /// Own the fixture for exactly the receiver's lifetime, including
    /// unwinding after a failed assertion. A serial test run must not retain
    /// CPU-consuming peers from all the tests that came before it.
    pub(crate) struct Peer {
        rx: mpsc::Receiver<SrvMsg>,
        stop: Arc<std::sync::atomic::AtomicBool>,
        worker: Option<thread::JoinHandle<()>>,
    }

    impl std::ops::Deref for Peer {
        type Target = mpsc::Receiver<SrvMsg>;

        fn deref(&self) -> &Self::Target {
            &self.rx
        }
    }

    impl Drop for Peer {
        fn drop(&mut self) {
            self.stop.store(true, std::sync::atomic::Ordering::Release);
            if let Some(worker) = self.worker.take() {
                let done = worker.join();
                if !thread::panicking() {
                    done.expect("DoQ test peer panicked");
                }
            }
        }
    }

    pub(crate) fn spawn_peer(alpns: Vec<Vec<u8>>, mode: u8) -> (u16, Peer) {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = sock.local_addr().unwrap().port();
        let (tx, rx) = mpsc::channel();
        let stop = Arc::new(std::sync::atomic::AtomicBool::new(false));
        let worker_stop = Arc::clone(&stop);
        let worker = thread::spawn(move || doq_peer(sock, alpns, mode, tx, worker_stop));
        (
            port,
            Peer {
                rx,
                stop,
                worker: Some(worker),
            },
        )
    }

    pub(crate) fn wait_msg(rx: &mpsc::Receiver<SrvMsg>, dur: Duration) -> SrvMsg {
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

    pub(crate) fn query_msg(id: u16) -> Vec<u8> {
        // Minimal DNS-shaped query: id, flags, one question count.
        let mut q = Vec::new();
        q.extend_from_slice(&id.to_be_bytes());
        q.extend_from_slice(&[0x01, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0]);
        q
    }

    /// RFC 9250 end to end: `doq` ALPN, length prefix, wire id zeroed,
    /// response id restored.
    #[test]
    fn live_doq_rfc9250_round_trip() {
        let (port, rx) = spawn_peer(vec![b"doq".to_vec()], 0);
        let server =
            DnsServer::parse(&format!("doq://127.0.0.1:{port}#skip-cert-verify=true")).unwrap();
        let remote: SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, Duration::from_secs(10)).unwrap();
        assert!(s.flags & FL_RFC9250 != 0, "negotiated doq → 0x20");
        assert!(s.flags & FL_DOH3 == 0);
        let resp = s.query(&query_msg(0xBEEF), Duration::from_secs(8)).unwrap();
        assert_eq!(&resp[..2], &[0xBE, 0xEF], "response id restored");
        assert_eq!(&resp[2..4], &[0x81, 0x80]);
        // The peer saw the framed query.
        match wait_msg(&rx, Duration::from_secs(4)) {
            SrvMsg::Query(_, msg) => {
                assert_eq!(&msg[..2], &[0, 0], "wire id was zero");
                assert_eq!(&msg[2..4], &[0x01, 0x00]);
            }
            _ => panic!("no query observed"),
        }
    }

    #[test]
    fn doq_invalid_query_size_fails_before_queueing() {
        let mut socket = sock_stub(FL_DOH3);
        for input in [Vec::new(), vec![0], vec![0; 65536]] {
            assert_eq!(
                socket.query(&input, Duration::ZERO).unwrap_err().kind(),
                io::ErrorKind::InvalidInput
            );
        }
        assert!(socket.current.is_none() && socket.pendings.is_empty());
        assert_eq!(socket.tx_packets, 0);
    }

    #[test]
    fn live_doh3_timeout_releases_blocked_query_and_reuses_connection() {
        check_timeout_retirement(10);
    }

    #[test]
    fn live_doq_timeout_releases_query_and_reuses_connection() {
        check_timeout_retirement(11);
    }

    #[test]
    fn live_draft_timeout_releases_query_and_reuses_connection() {
        check_timeout_retirement(12);
    }

    fn check_timeout_retirement(mode: u8) {
        let alpn = match mode {
            10 => b"h3".to_vec(),
            11 => b"doq".to_vec(),
            _ => b"doq-i02".to_vec(),
        };
        let (port, peer) = spawn_peer(vec![alpn], mode);
        let scheme = if mode == 10 { "h3" } else { "doq" };
        let server = DnsServer::parse(&format!(
            "{scheme}://127.0.0.1:{port}#skip-cert-verify=true"
        ))
        .unwrap();
        let mut socket = Socket::connect(
            &server,
            format!("127.0.0.1:{port}").parse().unwrap(),
            None,
            crate::testscale::dur_secs(3),
        )
        .unwrap();
        for iteration in 0..8u16 {
            let id = 0xB000 + iteration;
            let query = query_msg(id);
            let error = socket
                .query(&query, crate::testscale::dur_ms(80))
                .unwrap_err();
            assert_eq!(error.kind(), io::ErrorKind::TimedOut);
            assert!(
                socket.h3req.is_empty() && socket.doq.is_empty() && socket.draft.is_empty(),
                "timed-out request retained its transport context"
            );
            assert!(socket.blocked.is_empty() && socket.failed.is_empty());
            assert!(socket.dead.is_none() && socket.is_ready());
            let response = socket.query(&query, crate::testscale::dur_secs(2)).unwrap();
            assert_eq!(&response[..2], &id.to_be_bytes());
            assert_eq!(&response[2..4], &[0x81, 0x80]);
            let expected = if mode == 10 { 0x10c } else { 3 };
            let deadline = Instant::now() + crate::testscale::dur_secs(2);
            loop {
                let left = deadline.saturating_duration_since(Instant::now());
                match peer
                    .recv_timeout(left)
                    .expect("peer did not receive request cancellation")
                {
                    SrvMsg::Stopped(sid, code) if sid.index() == iteration as u64 * 2 => {
                        assert_eq!(code, expected);
                        break;
                    }
                    _ => {}
                }
            }
        }
    }

    #[test]
    fn live_rfc9250_requests_retire_receive_records() {
        check_completed_request_retirement(0);
    }

    #[test]
    fn live_draft_requests_retire_receive_records() {
        check_completed_request_retirement(1);
    }

    #[test]
    fn live_doh3_requests_retire_receive_records() {
        check_completed_request_retirement(2);
    }

    fn check_completed_request_retirement(mode: u8) {
        let alpn = match mode {
            0 => b"doq".to_vec(),
            1 => b"doq-i02".to_vec(),
            _ => b"h3".to_vec(),
        };
        let (port, _rx) = spawn_peer(vec![alpn], mode);
        let url = if mode == 2 {
            format!("h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true")
        } else {
            format!("doq://127.0.0.1:{port}#skip-cert-verify=true")
        };
        let server = DnsServer::parse(&url).unwrap();
        let remote = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, crate::testscale::dur_secs(3)).unwrap();
        for i in 0..64 {
            let id = 0xA000 + i;
            let query = query_msg(id);
            let response = s.query(&query, crate::testscale::dur_secs(2)).unwrap();
            let mut expected = if mode == 2 {
                vec![0, 0, 0x81, 0x80, 0, 1, 0, 0, 0]
            } else {
                let mut reply = query;
                reply[2..4].copy_from_slice(&[0x81, 0x80]);
                reply
            };
            expected[..2].copy_from_slice(&id.to_be_bytes());
            assert_eq!(response, expected, "mode {mode}, query {i}");
        }
        let deadline = Instant::now() + crate::testscale::dur_secs(2);
        loop {
            s.pump_events();
            if s.doq.is_empty() && s.draft.is_empty() && s.h3req.is_empty() {
                break;
            }
            assert!(
                Instant::now() < deadline,
                "finished request context did not retire"
            );
            s.q.poll_wait(Duration::from_millis(10)).unwrap();
        }
        // HTTP/3 may retain its few control-stream records. Completed
        // request history must not grow with successful query count.
        let allowed = if mode == 2 { 3 } else { 0 };
        assert!(
            s.q.retained_receive_records() <= allowed,
            "mode {mode} kept {} closed receive records after64 completed queries",
            s.q.retained_receive_records(),
        );
    }

    /// Draft ALPN — unframed raw message both ways.
    #[test]
    fn live_doq_draft_round_trip() {
        let (port, rx) = spawn_peer(vec![b"doq-i02".to_vec()], 1);
        let server =
            DnsServer::parse(&format!("doq://127.0.0.1:{port}#skip-cert-verify=true")).unwrap();
        let remote: SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, Duration::from_secs(10)).unwrap();
        assert!(s.flags & FL_RFC9250 == 0, "draft ALPN → unframed");
        let resp = s.query(&query_msg(0x1234), Duration::from_secs(8)).unwrap();
        assert_eq!(&resp[..2], &[0x12, 0x34], "draft keeps the id");
        assert_eq!(&resp[2..4], &[0x81, 0x80]);
        match wait_msg(&rx, Duration::from_secs(4)) {
            SrvMsg::Query(_, msg) => assert_eq!(&msg[..2], &[0x12, 0x34]),
            _ => panic!("no query observed"),
        }
    }

    /// Mode 9 — the peer accepts, then kills the connection on the first
    /// request bytes. The client's in-flight query must report a hard
    /// socket death, not a timeout — `notifyHTTP3QueryFailed:`'s arm.
    #[test]
    fn live_doh3_peer_close_marks_the_query_dead() {
        let (port, _rx) = spawn_peer(vec![b"h3".to_vec()], 9);
        let server = DnsServer::parse(&format!(
            "h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true"
        ))
        .unwrap();
        let remote: SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, Duration::from_secs(10)).unwrap();
        let e = s
            .query(&query_msg(0xCAFE), Duration::from_secs(8))
            .expect_err("a killed connection cannot answer");
        assert_ne!(
            e.kind(),
            io::ErrorKind::TimedOut,
            "a peer CONNECTION_CLOSE is a socket death, not a timeout: {e}"
        );
    }

    /// DoH3 GET — `h3` ALPN, the `?dns=` request, body answered.
    #[test]
    fn live_doh3_get_round_trip() {
        let (port, rx) = spawn_peer(vec![b"h3".to_vec()], 2);
        let server = DnsServer::parse(&format!(
            "h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true"
        ))
        .unwrap();
        let remote: SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, Duration::from_secs(10)).unwrap();
        assert!(s.flags & FL_DOH3 != 0);
        let resp = s.query(&query_msg(0xCAFE), Duration::from_secs(8)).unwrap();
        assert_eq!(&resp[..2], &[0xCA, 0xFE]);
        assert_eq!(&resp[2..4], &[0x81, 0x80]);
        // The peer decoded our GET headers.
        let deadline = Instant::now() + crate::testscale::dur_secs(6 as u64);
        let mut got = false;
        while Instant::now() < deadline && !got {
            if let SrvMsg::Headers(_, f) = wait_msg(&rx, Duration::from_secs(3)) {
                let get = |n: &str| f.iter().find(|(k, _)| k == n).map(|(_, v)| v.as_str());
                assert_eq!(get(":method"), Some("GET"));
                assert_eq!(get(":scheme"), Some("https"));
                assert_eq!(get("accept"), Some("application/dns-message"));
                let p = get(":path").unwrap();
                assert!(p.starts_with("/dns-query?dns="), "{p}");
                got = true;
            }
        }
        assert!(got, "no HEADERS observed");
    }

    /// Query-rate benchmark — sequential RFC 9250 round-trips over one
    /// connection (each query opens a fresh bidi stream, like the binary).
    #[test]
    #[ignore = "benchmark; run explicitly"]
    fn perf_doq_query_rate() {
        let (port, _rx) = spawn_peer(vec![b"doq".to_vec()], 0);
        let server =
            DnsServer::parse(&format!("doq://127.0.0.1:{port}#skip-cert-verify=true")).unwrap();
        let remote: SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, Duration::from_secs(10)).unwrap();
        const N: usize = 500;
        let t0 = Instant::now();
        for i in 0..N {
            let id = 0x8000u16 + i as u16;
            let resp = s.query(&query_msg(id), Duration::from_secs(8)).unwrap();
            assert_eq!(&resp[..2], &id.to_be_bytes());
        }
        let secs = t0.elapsed().as_secs_f64();
        println!(
            "[perf doq rfc9250] {:.0} q/s ({} queries in {:.2}s, {:.2}ms avg RTT)",
            N as f64 / secs,
            N,
            secs,
            secs * 1000.0 / N as f64
        );
    }

    /// DoH3 POST — body delivered as DATA.
    #[test]
    fn live_doh3_post_round_trip() {
        let (port, rx) = spawn_peer(vec![b"h3".to_vec()], 2);
        let server = DnsServer::parse(&format!(
            "h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true&post=true"
        ))
        .unwrap();
        let remote: SocketAddr = format!("127.0.0.1:{port}").parse().unwrap();
        let mut s = Socket::connect(&server, remote, None, Duration::from_secs(10)).unwrap();
        let resp = s.query(&query_msg(0xF00D), Duration::from_secs(8)).unwrap();
        assert_eq!(&resp[..2], &[0xF0, 0x0D]);
        let deadline = Instant::now() + crate::testscale::dur_secs(6 as u64);
        let (mut got_h, mut got_d) = (false, false);
        while Instant::now() < deadline && !(got_h && got_d) {
            match wait_msg(&rx, Duration::from_secs(3)) {
                SrvMsg::Headers(_, f) => {
                    let get = |n: &str| f.iter().find(|(k, _)| k == n).map(|(_, v)| v.as_str());
                    assert_eq!(get(":method"), Some("POST"));
                    assert_eq!(get(":path"), Some("/dns-query"));
                    assert_eq!(get("content-length"), Some("12"));
                    assert_eq!(get("content-type"), Some("application/dns-message"));
                    got_h = true;
                }
                SrvMsg::Data(_, d) => {
                    assert_eq!(&d[..2], &[0xF0, 0x0D]);
                    got_d = true;
                }
                _ => {}
            }
        }
        assert!(got_h && got_d, "POST headers/body not observed");
    }
}
