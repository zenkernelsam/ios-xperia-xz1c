//! One quinn-proto `Connection` over a nonblocking `UdpSocket`, driven
//! synchronously — the Windows counterpart of `DLWTUICSession`'s ngtcp2 pump.
//!
//! PacketTunnel wires ngtcp2's callbacks into a GCD dispatch socket; the clone
//! collapses that into `pump`: drain the socket into the endpoint, drain the
//! endpoint into the connection, fire expired timers, and flush whatever the
//! connection wants on the wire. Every public call pumps first so callers see
//! the freshest state without a separate driver thread.
//!
//! Evidence: `-[DLWTUICSession doReceiveDataWithSocket:]` (read loop ->
//! `ngtcp2_conn_read_pkt`), `sendBytes:length:streamId:flags:timestamp:`
//! (`writev_stream`/`writev_datagram`), `setupQuicConnection` (transport
//! parameters: 128KiB stream windows, 100 concurrent streams each way, idle
//! timeout 2x keepalive, datagram support on).

use std::collections::{HashSet, VecDeque};
use std::io;
use std::net::{IpAddr, SocketAddr, UdpSocket};
use std::sync::Arc;
use std::time::{Duration, Instant};

use bytes::{Bytes, BytesMut};
use qp::{
    ClientConfig, Connection, ConnectionHandle, DatagramEvent, Dir, Endpoint, EndpointConfig,
    Event, StreamEvent, StreamId, TransportConfig, VarInt,
};
use quinn_proto as qp;

/// How long `connect` waits for the handshake before giving up. ngtcp2's
/// settings carry a 10s handshake timeout (`0x2710` ms in `setupQuicConnection`).
pub const HANDSHAKE_TIMEOUT: Duration = Duration::from_secs(10);

/// Socket read scratch size — a full-size UDP datagram plus headroom.
const RX_CAP: usize = 65536;

/// `TransportConfig` matching `ngtcp2_transport_params_default` + the overrides
/// `setupQuicConnection` applies: stream windows 0x20000, 100 bidi + 100 uni
/// concurrent streams, idle timeout `2 * keepalive`, keepalive pings at
/// `keepalive` seconds, max UDP payload 1200 both directions, DATAGRAM frames
/// enabled (TUIC `native` UDP relay needs them; Hysteria needs them too).
pub fn transport_config(keepalive_secs: u64, congestion: &str) -> Arc<TransportConfig> {
    let mut tp = TransportConfig::default();
    tp.stream_receive_window(VarInt::from_u32(0x20000));
    tp.receive_window(VarInt::from_u32(0x0400_0000));
    tp.send_window(0x0400_0000);
    tp.max_concurrent_bidi_streams(VarInt::from_u32(100));
    tp.max_concurrent_uni_streams(VarInt::from_u32(100));
    let ka = keepalive_secs.max(5);
    tp.keep_alive_interval(Some(Duration::from_secs(ka)));
    if let Ok(t) = qp::IdleTimeout::try_from(Duration::from_secs(2 * ka)) {
        tp.max_idle_timeout(Some(t));
    }
    tp.initial_mtu(1200);
    tp.min_mtu(1200);
    // DATAGRAM support: advertise a receive buffer so the peer may send frames,
    // and size the outbound queue so `send_datagram` accepts packets.
    tp.datagram_receive_buffer_size(Some(65536));
    tp.datagram_send_buffer_size(1024 * 1024);
    tp.congestion_controller_factory(congestion_factory(congestion));
    tp.enable_segmentation_offload(false);
    Arc::new(tp)
}

/// `server.proto`: "reno" -> 0, "cubic" -> 1, anything else -> 2 (BBR) in
/// ngtcp2's congestion enum — the same three quinn-proto ships.
fn congestion_factory(name: &str) -> Arc<dyn qp::congestion::ControllerFactory + Send + Sync> {
    if name.eq_ignore_ascii_case("reno") {
        Arc::new(qp::congestion::NewRenoConfig::default())
    } else if name.eq_ignore_ascii_case("cubic") {
        Arc::new(qp::congestion::CubicConfig::default())
    } else {
        Arc::new(qp::congestion::BbrConfig::default())
    }
}

/// UDP-level packet obfuscation — Hysteria's `obfsBytes:length:encoded:`
/// (salamander/xplus salt+XOR) and the wechat-video prefix wrap every QUIC
/// packet on the wire. Applied inside `pump`/`flush_tx` so the QUIC engine
/// only ever sees plain datagrams.
pub trait DatagramObfs: Send {
    /// Transform a packet before it goes on the wire.
    fn wrap(&mut self, pkt: &mut Vec<u8>);
    /// Undo `wrap` on an inbound packet; `false` = not ours — drop it.
    fn unwrap(&mut self, pkt: &mut Vec<u8>) -> bool;
}

/// A live QUIC connection driven off one UDP socket. The socket is already
/// `connect()`ed to the peer, so `recv`/`send` need no address handling and the
/// kernel drops cross-traffic before it reaches us.
pub struct Quic {
    sock: UdpSocket,
    ep: Endpoint,
    ch: ConnectionHandle,
    conn: Connection,
    remote: SocketAddr,
    local_ip: Option<IpAddr>,
    /// Hysteria UDP-level obfuscation (salamander/xplus/wechat-video).
    obfs: Option<Box<dyn DatagramObfs>>,
    /// Set when `Event::Connected` fires; gates the auth send.
    connected: bool,
    /// `Event::ConnectionLost` payload — terminal.
    lost: Option<String>,
    /// Send side fully ACKed or stopped — the auth-ordering gate.
    send_done: HashSet<StreamId>,
    /// Peer FIN/reset fully consumed — reads report clean EOF forever.
    closed_recv: HashSet<StreamId>,
    /// Remote-opened uni streams accepted but not yet claimed.
    uni: VecDeque<StreamId>,
    /// QUIC DATAGRAM payloads received, in order.
    dgrams: VecDeque<Bytes>,
    /// True while `conn.poll_transmit` has more queued — POLLOUT hint.
    pending_tx: bool,
    tx_scratch: Vec<u8>,
    rx_scratch: Vec<u8>,
    ep_scratch: Vec<u8>,
}

impl Quic {
    /// `Endpoint::connect` + socket setup; the handshake has NOT completed —
    /// call `wait_connected`.
    pub fn new(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
    ) -> io::Result<Quic> {
        Self::build(remote, sni, tls, transport, None)
    }

    /// `new` plus a UDP-level obfuscator installed before the first transmit —
    /// salamander wraps even the QUIC Initial.
    pub fn new_obfs(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
        obfs: Box<dyn DatagramObfs>,
    ) -> io::Result<Quic> {
        Self::build(remote, sni, tls, transport, Some(obfs))
    }

    fn build(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
        obfs: Option<Box<dyn DatagramObfs>>,
    ) -> io::Result<Quic> {
        let qtls = qp::crypto::rustls::QuicClientConfig::try_from(tls.as_ref().clone())
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, format!("quic tls: {e}")))?;
        let mut cfg = ClientConfig::new(Arc::new(qtls));
        cfg.transport_config(transport);
        let sock = UdpSocket::bind(match remote {
            SocketAddr::V4(_) => "0.0.0.0:0",
            SocketAddr::V6(_) => "[::]:0",
        })?;
        sock.connect(remote)?;
        sock.set_nonblocking(true)?;
        let local_ip = sock.local_addr().ok().map(|a| a.ip());
        let mut ep = Endpoint::new(Arc::new(EndpointConfig::default()), None, false, None);
        let (ch, conn) = ep
            .connect(Instant::now(), cfg, remote, sni)
            .map_err(|e| io::Error::new(io::ErrorKind::Other, format!("quic connect: {e}")))?;
        let mut q = Quic {
            sock,
            ep,
            ch,
            conn,
            remote,
            local_ip,
            obfs,
            connected: false,
            lost: None,
            send_done: HashSet::new(),
            closed_recv: HashSet::new(),
            uni: VecDeque::new(),
            dgrams: VecDeque::new(),
            pending_tx: false,
            tx_scratch: Vec::with_capacity(16384),
            rx_scratch: vec![0u8; RX_CAP],
            ep_scratch: Vec::with_capacity(16384),
        };
        // Emit the Initial packet.
        q.flush_tx();
        Ok(q)
    }

    /// The descriptor a poll loop watches.
    pub fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.sock))
    }

    /// True while outbound data waits for flow control or ACK — the caller
    /// should keep the socket writable-interest armed.
    pub fn wants_write(&self) -> bool {
        self.pending_tx
    }

    pub fn is_connected(&self) -> bool {
        self.connected
    }

    /// The terminal error, if the connection has died.
    pub fn lost(&self) -> Option<&str> {
        self.lost.as_deref()
    }

    /// Install the UDP-level obfuscator (`-[DLWHysteriaSession setup]`'s
    /// `obfs`/`proto` wiring). Must run before the first packet leaves —
    /// salamander wraps the handshake too.
    pub fn set_obfs(&mut self, obfs: Box<dyn DatagramObfs>) {
        self.obfs = Some(obfs);
    }

    /// One pump cycle: socket -> endpoint -> connection -> events -> timers ->
    /// transmits. Called under the session lock by every read/write/send/recv.
    pub fn pump(&mut self) -> io::Result<()> {
        if self.lost.is_some() {
            // Keep draining transmits so a queued CONNECTION_CLOSE still leaves.
            self.flush_tx();
            return Ok(());
        }
        let now = Instant::now();
        // Inbound datagrams.
        loop {
            match self.sock.recv(&mut self.rx_scratch) {
                Ok(0) => {}
                Ok(n) => {
                    let mut raw = self.rx_scratch[..n].to_vec();
                    if let Some(obfs) = &mut self.obfs {
                        if !obfs.unwrap(&mut raw) {
                            continue;
                        }
                    }
                    let data = BytesMut::from(&raw[..]);
                    self.ep_scratch.clear();
                    match self.ep.handle(
                        now,
                        self.remote,
                        self.local_ip,
                        None,
                        data,
                        &mut self.ep_scratch,
                    ) {
                        Some(DatagramEvent::ConnectionEvent(ch, ev)) => {
                            if ch == self.ch {
                                self.conn.handle_event(ev);
                            }
                        }
                        Some(DatagramEvent::Response(t)) => {
                            let pkt = self.ep_scratch[..t.size].to_vec();
                            self.send_wire(&pkt, t.destination);
                        }
                        Some(DatagramEvent::NewConnection(_)) | None => {}
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => return Err(e),
            }
        }
        // Endpoint-facing events (CID rotation, stateless resets).
        while let Some(ev) = self.conn.poll_endpoint_events() {
            if let Some(ce) = self.ep.handle_event(self.ch, ev) {
                self.conn.handle_event(ce);
            }
        }
        // Expired timers (retransmit, keepalive, idle).
        if self.conn.poll_timeout().is_some_and(|t| t <= now) {
            self.conn.handle_timeout(now);
        }
        // Application events.
        while let Some(ev) = self.conn.poll() {
            match ev {
                Event::HandshakeDataReady => {}
                Event::Connected => self.connected = true,
                Event::ConnectionLost { reason } => {
                    self.lost = Some(reason.to_string());
                }
                Event::Stream(se) => match se {
                    StreamEvent::Finished { id } | StreamEvent::Stopped { id, .. } => {
                        self.send_done.insert(id);
                    }
                    // `Opened` = the peer opened a stream — accept() drains it.
                    // `Available` is our own open credit, not an inbound stream.
                    StreamEvent::Opened { dir } => {
                        while let Some(id) = self.conn.streams().accept(dir) {
                            self.uni.push_back(id);
                        }
                    }
                    StreamEvent::Available { .. }
                    | StreamEvent::Readable { .. }
                    | StreamEvent::Writable { .. } => {}
                },
                Event::DatagramReceived => {
                    while let Some(d) = self.conn.datagrams().recv() {
                        self.dgrams.push_back(d);
                    }
                }
                Event::DatagramsUnblocked => {}
            }
        }
        self.flush_tx();
        Ok(())
    }

    /// One outbound datagram through the obfs layer (when configured).
    fn send_wire(&mut self, payload: &[u8], dest: SocketAddr) {
        if let Some(obfs) = &mut self.obfs {
            let mut pkt = payload.to_vec();
            obfs.wrap(&mut pkt);
            let _ = self.sock.send_to(&pkt, dest);
        } else {
            let _ = self.sock.send_to(payload, dest);
        }
    }

    /// Flush pending transmits onto the socket.
    fn flush_tx(&mut self) {
        let now = Instant::now();
        self.tx_scratch.clear();
        self.pending_tx = false;
        while let Some(t) = self.conn.poll_transmit(now, 1, &mut self.tx_scratch) {
            let pkt = self.tx_scratch[..t.size].to_vec();
            self.tx_scratch.clear();
            self.send_wire(&pkt, t.destination);
            self.pending_tx = true; // may still have more queued
        }
    }

    /// Wait on the socket up to `wait`, then pump. The poll loop's wakeup —
    /// also how a caller blocks on a timer it can't observe directly.
    pub fn poll_wait(&mut self, wait: Duration) -> io::Result<()> {
        let mut fds = [crate::poller::PollFd {
            fd: crate::poller::socket(&self.sock),
            events: crate::poller::POLLIN,
            revents: 0,
        }];
        let _ = crate::poller::poll(&mut fds, wait.as_millis() as i32);
        self.pump()
    }

    /// Pump + poll the socket until `Event::Connected` or the deadline.
    /// This is the binary's handshake_completed -> notifyDidHandshake gate.
    pub fn wait_connected(&mut self, timeout: Duration) -> io::Result<()> {
        let deadline = Instant::now() + timeout;
        while !self.connected {
            if let Some(reason) = self.lost.take() {
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionRefused,
                    format!("quic handshake lost: {reason}"),
                ));
            }
            let now = Instant::now();
            if now >= deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "quic handshake timed out",
                ));
            }
            // Wait on the socket for the next inbound packet or the next
            // connection timer, whichever comes first.
            let next = self.conn.poll_timeout().unwrap_or(deadline).min(deadline);
            self.poll_wait(
                next.saturating_duration_since(now)
                    .min(Duration::from_millis(250)),
            )?;
        }
        Ok(())
    }

    /// True once the send side of `id` is fully ACKed (or stopped) — used to
    /// keep the authenticate stream ahead of the first data packet.
    pub fn stream_acked(&self, id: StreamId) -> bool {
        self.send_done.contains(&id)
    }

    /// `closed_recv` — the peer's FIN on `id` was fully consumed.
    pub fn stream_closed(&self, id: StreamId) -> bool {
        self.closed_recv.contains(&id)
    }

    /// TLS 1.3 exported keying material — `SSL_export_keying_material`, used by
    /// TUIC/Juicity authenticate (`label` = raw uuid, `context` = password).
    pub fn export_keying_material(
        &self,
        out: &mut [u8],
        label: &[u8],
        context: &[u8],
    ) -> io::Result<()> {
        self.conn
            .crypto_session()
            .export_keying_material(out, label, context)
            .map_err(|e| io::Error::new(io::ErrorKind::Other, format!("ekm: {e:?}")))
    }

    /// `ngtcp2_conn_open_uni_stream`.
    pub fn open_uni(&mut self) -> Option<StreamId> {
        self.conn.streams().open(Dir::Uni)
    }

    /// `ngtcp2_conn_open_bidi_stream`.
    pub fn open_bidi(&mut self) -> Option<StreamId> {
        self.conn.streams().open(Dir::Bi)
    }

    /// Next remote-opened uni stream (TUIC Packet commands in `quic` mode).
    pub fn accept_uni(&mut self) -> Option<StreamId> {
        self.uni.pop_front()
    }

    /// Write to a locally opened stream; returns how many bytes QUIC accepted.
    /// `WouldBlock` maps to flow-control exhaustion — retry when the socket
    /// next wakes.
    pub fn stream_write(&mut self, id: StreamId, data: &[u8]) -> io::Result<usize> {
        match self.conn.send_stream(id).write(data) {
            Ok(n) => {
                self.flush_tx();
                Ok(n)
            }
            Err(qp::WriteError::Blocked) => Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "quic stream blocked",
            )),
            Err(e) => Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                format!("quic stream write: {e}"),
            )),
        }
    }

    /// FIN the send side (`sendFinWithData` / flags=FIN on the last write).
    pub fn stream_finish(&mut self, id: StreamId) -> io::Result<()> {
        match self.conn.send_stream(id).finish() {
            Ok(()) | Err(qp::FinishError::ClosedStream) => {}
            Err(e) => {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    format!("quic stream finish: {e}"),
                ))
            }
        }
        self.flush_tx();
        Ok(())
    }

    /// Ordered read of whatever a stream has buffered. `Ok(0)` = clean FIN
    /// (all buffered bytes consumed); `WouldBlock` = data may still come.
    pub fn stream_read(&mut self, id: StreamId, out: &mut [u8]) -> io::Result<usize> {
        if self.closed_recv.contains(&id) {
            return Ok(0);
        }
        let mut stream = self.conn.recv_stream(id);
        let mut chunks = match stream.read(true) {
            Ok(c) => c,
            Err(qp::ReadableError::ClosedStream) if self.closed_recv.contains(&id) => {
                return Ok(0);
            }
            Err(e) => {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    format!("quic stream read: {e}"),
                ))
            }
        };
        let mut got = 0usize;
        let mut blocked = false;
        loop {
            match chunks.next(usize::MAX) {
                Ok(Some(chunk)) => {
                    let take = (out.len() - got).min(chunk.bytes.len());
                    out[got..got + take].copy_from_slice(&chunk.bytes[..take]);
                    got += take;
                    if got == out.len() {
                        break;
                    }
                }
                Ok(None) => break,
                Err(qp::ReadError::Blocked) => {
                    blocked = true;
                    break;
                }
                Err(qp::ReadError::Reset(code)) => {
                    let _ = chunks.finalize();
                    self.closed_recv.insert(id);
                    return Err(io::Error::new(
                        io::ErrorKind::ConnectionReset,
                        format!("quic stream reset: {code}"),
                    ));
                }
            }
        }
        let _fin = chunks.finalize();
        if got > 0 {
            Ok(got)
        } else if !blocked {
            // `Ok(None)` = peer FIN fully consumed — the terminal read.
            self.closed_recv.insert(id);
            Ok(0)
        } else {
            Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "quic stream blocked",
            ))
        }
    }

    /// `ngtcp2_conn_writev_datagram` — send one QUIC DATAGRAM frame payload.
    /// `drop` mirrors the binary's unreliable-datagram semantics (queued
    /// datagrams may be discarded under pressure rather than stall the conn).
    pub fn send_datagram(&mut self, data: &[u8]) -> io::Result<()> {
        self.conn
            .datagrams()
            .send(Bytes::copy_from_slice(data), true)
            .map_err(|e| io::Error::new(io::ErrorKind::Other, format!("quic datagram: {e}")))?;
        self.flush_tx();
        Ok(())
    }

    /// Inbound QUIC DATAGRAM payloads (`recv_datagram` -> `notifyDidReceiveDatagram:native:1`).
    pub fn recv_datagram(&mut self) -> Option<Bytes> {
        self.dgrams.pop_front()
    }
}
