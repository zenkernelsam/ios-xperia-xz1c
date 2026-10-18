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

use std::collections::{HashMap, HashSet, VecDeque};
use std::io::{self, Read, Write};
use std::net::{IpAddr, SocketAddr, UdpSocket};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use bytes::{Bytes, BytesMut};
use qp::{
    ClientConfig, Connection, ConnectionHandle, DatagramEvent, Dir, Endpoint, EndpointConfig,
    Event, StreamEvent, StreamId, TransportConfig, VarInt,
};
use quinn_proto as qp;

/// A socket lease for a park outside the session mutex. Retargeting cannot
/// close/reuse this handle while a sibling is waiting on its readiness.
pub struct QuicWait {
    socket: Arc<QuicSocket>,
}

struct QuicSocket {
    io: UdpSocket,
}

impl QuicSocket {
    fn new(io: UdpSocket) -> Self {
        Self { io }
    }
}

impl QuicWait {
    pub fn wait(&self, duration: Duration) -> io::Result<()> {
        if duration.is_zero() {
            return Ok(());
        }
        crate::poller::poll_one(
            crate::poller::socket(&self.socket.io),
            crate::poller::POLLIN,
            poll_millis(duration),
        )
        .map(|_| ())
    }
}

/// How long `connect` waits for the handshake before giving up. ngtcp2's
/// settings carry a 10s handshake timeout (`0x2710` ms in `setupQuicConnection`).
pub const HANDSHAKE_TIMEOUT: Duration = Duration::from_secs(10);

/// Socket read scratch size — a full-size UDP datagram plus headroom.
const RX_CAP: usize = 65536;
const RX_ARENA: usize = 2 * RX_CAP;

fn prepare_receive_buffer(buffer: &mut BytesMut) {
    // A shared BytesMut cannot reclaim its prefix. Resizing a drained 64 KiB
    // buffer otherwise allocates another 64 KiB and copies the unused tail
    // for every retained small datagram. Leave a full receive window behind
    // at least 64 KiB of packed datagrams before rotating to a new arena.
    if buffer.capacity() < RX_CAP {
        *buffer = BytesMut::with_capacity(RX_ARENA);
    }
    if buffer.len() < RX_CAP {
        buffer.resize(RX_CAP, 0);
    }
}

/// `poll` accepts whole milliseconds. Rounding a future deadline down to
/// zero busy-spins until it expires; very long waits must not wrap negative.
pub(crate) fn poll_millis(wait: Duration) -> i32 {
    wait.as_nanos().div_ceil(1_000_000).min(i32::MAX as u128) as i32
}

/// `TransportConfig` matching `ngtcp2_transport_params` for the TUIC
/// session — `-[DLWTUICSession setupQuicConnection]` (0x1000958bc) writes
/// `xmmword_10055F140`/`xmmword_10055F150`: stream_data **128 KiB x3**,
/// initial_max_data **1 MiB**, streams **100 bidi / 100 uni**, settings
/// ceilings `max_window` 64 MiB / `max_stream_window` 15 MiB, mtu 1200,
/// idle `2 x keepalive` s, ack_delay_exponent 3 and max_ack_delay 25 ms
/// (both equal quinn's built-in defaults). (The other session classes
/// carry different constants — `transport_config_h3`,
/// `transport_config_quicsocket`, `transport_config_hysteria`.)
///
/// ngtcp2 additionally autotunes receive windows up to its `settings`
/// ceilings — TUIC's are `max_window` 64 MiB / `max_stream_window` 15 MiB —
/// which quinn cannot emulate (its windows are fixed). We advertise the
/// binary's stream initial (128 KiB) but the conn ceiling (64 MiB): the
/// stream flow-control cadence stays wire-identical while conn capacity
/// matches the binary's steady state rather than its 1 MiB initial.
/// `send_window` is a local buffering cap (not wire-visible) — 64 MiB
/// keeps outbound headroom bounded like the binary's app queue.
pub fn transport_config(keepalive_secs: u64, congestion: &str) -> Arc<TransportConfig> {
    transport_config_mtu(keepalive_secs, congestion, 1200)
}

/// `transport_config` with a non-default `mtu` — the TUIC-class session
/// parameters above applied to a custom path MTU. (Hysteria sessions use
/// `transport_config_hysteria`, whose transport params differ.)
pub fn transport_config_mtu(
    keepalive_secs: u64,
    congestion: &str,
    mtu: u16,
) -> Arc<TransportConfig> {
    config_with(
        keepalive_secs,
        congestion,
        mtu,
        0x20000,
        0x0400_0000,
        100,
        100,
        65536,
    )
}

/// Hysteria session params — `-[DLWHysteriaSession setupQuicConnection]`
/// (0x10019c038) writes at transport_params offsets +0xC0..+0x118:
/// `initial_max_stream_data_*` **0x800000 (8 MiB)**, `initial_max_data`
/// **0x1400000 (20 MiB)**, `initial_max_streams` **0x400/0x64 (1024/100)**,
/// `max_udp_payload_size` = mtu, `active_connection_id_limit` 4,
/// ack_delay_exponent 3, max_ack_delay 25 ms, max_datagram_frame_size 1200.
/// The settings ceilings equal the initials (no autotune headroom), so
/// these quinn values are exact rather than approximations.
/// `datagram_receive_buffer_size` doubles as the advertised
/// `max_datagram_frame_size` in quinn — 1232 sends ~1200 on the wire and
/// still accepts a full 1200-byte payload (quinn charges 32 B per frame).
///
/// Residual quinn-hardwired TP divergences (not configurable): quinn
/// advertises `active_connection_id_limit` 5 (`CidQueue::LEN`) where the
/// binary writes 4, always sends the `min_ack_delay` extension TP
/// (TIMER_GRANULARITY) which ngtcp2 omits, and adds `write_order`/grease
/// slots the binary does not.
pub fn transport_config_hysteria(
    keepalive_secs: u64,
    congestion: &str,
    mtu: u16,
) -> Arc<TransportConfig> {
    config_with(
        keepalive_secs,
        congestion,
        mtu,
        0x0080_0000,
        0x0140_0000,
        1024,
        100,
        1232,
    )
}

/// `-[DLWHTTP3Session setupQuic]` / `-[DLWXHTTP3Socket setupQuic]` /
/// `-[DLWDoqSocket setupQuic]` (0x100055468 / 0x1001c4d20 / 0x1001cacf4):
/// all four windows written 4x `0x20000` (128 KiB each) via
/// `DUP V0.2D; STP Q0,Q0`, then `initial_max_streams` `{0x400, 0x14}` =
/// **1024 bidi / 20 uni** (`xmmword_10055F0E0`). MTU 1200.
pub fn transport_config_h3(keepalive_secs: u64, congestion: &str) -> Arc<TransportConfig> {
    config_with(
        keepalive_secs,
        congestion,
        1200,
        0x20000,
        0x20000,
        1024,
        20,
        65536,
    )
}

/// `-[DLWQuicSocket setupQuicConnection]` (0x10003cfe8): `DUP V0.2D` of
/// `0x20000` covers all four windows (128 KiB each), then
/// `initial_max_streams` `{0x80, 0}` = **128 bidi / 0 uni** — the socket
/// is single-stream, so no unidirectional streams and no DATAGRAM
/// extension are advertised. MTU 1200.
pub fn transport_config_quicsocket(keepalive_secs: u64, congestion: &str) -> Arc<TransportConfig> {
    config_with(
        keepalive_secs,
        congestion,
        1200,
        0x20000,
        0x20000,
        128,
        0,
        0,
    )
}

fn config_with(
    keepalive_secs: u64,
    congestion: &str,
    mtu: u16,
    stream_rwnd: u32,
    conn_rwnd: u64,
    bidi_streams: u32,
    uni_streams: u32,
    dgram_rwnd: usize,
) -> Arc<TransportConfig> {
    let mut tp = TransportConfig::default();
    tp.stream_receive_window(VarInt::from_u32(stream_rwnd));
    tp.receive_window(VarInt::from_u64(conn_rwnd).unwrap_or(VarInt::MAX));
    // Conn-level outbound buffering cap — local knob, bounded like the
    // binary's window. (Not the advertised receive window; that is
    // `receive_window` above.)
    tp.send_window(conn_rwnd.min(u64::from(u32::MAX)));
    tp.max_concurrent_bidi_streams(VarInt::from_u32(bidi_streams));
    tp.max_concurrent_uni_streams(VarInt::from_u32(uni_streams));
    // `setupQuic`/`setupQuicConnection` — `server.keepalive` under 5
    // clamps to 30, not 5: `v < 5 ? 30 : v` in all three sessions.
    let ka = if keepalive_secs < 5 {
        30
    } else {
        keepalive_secs
    };
    tp.keep_alive_interval(Some(Duration::from_secs(ka)));
    if let Ok(t) = qp::IdleTimeout::try_from(Duration::from_secs(2 * ka)) {
        tp.max_idle_timeout(Some(t));
    }
    tp.initial_mtu(mtu);
    tp.min_mtu(mtu);
    // DATAGRAM support: advertise a receive buffer so the peer may send frames,
    // and size the outbound queue so `send_datagram` accepts packets.
    // `dgram_rwnd == 0` advertises no DATAGRAM extension (QuicSocket class).
    tp.datagram_receive_buffer_size((dgram_rwnd > 0).then_some(dgram_rwnd));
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
    sock: Arc<QuicSocket>,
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
    /// `Event::ConnectionLost` carried a crypto-range transport code
    /// (`0x100..0x200`) — the binary's `sslError` arm that names the kill
    /// `cert verify error => %s` instead of `ngtcp2_conn_read_pkt => %s`.
    lost_crypto: bool,
    /// Receive termination already reported. True denotes a consumed clean
    /// FIN; false denotes RESET. Both remain terminal for subsequent reads.
    closed_recv: HashMap<StreamId, bool>,
    /// Remote-opened uni streams accepted but not yet claimed.
    uni: VecDeque<StreamId>,
    /// `StreamEvent::Readable` backlog — consumers drain with `take_readable`.
    /// A HashSet, not a VecDeque: quinn re-fires Readable per inbound packet
    /// until the app consumes the stream, so a queue variant grows ~1 entry
    /// per packet on paths that never call `take_*` (hysteria/tuic) — an
    /// unbounded per-packet leak. Dedup bounds it by live stream count.
    readable: HashSet<StreamId>,
    /// `StreamEvent::Writable` backlog — flow-control/`Stopped` resume hints.
    writable: HashSet<StreamId>,
    /// `Finished` — send side fully ACKed, in arrival order.
    finished: VecDeque<StreamId>,
    /// `Stopped` — peer sent STOP_SENDING on our send side.
    stopped: VecDeque<StreamId>,
    /// True while `conn.poll_transmit` has more queued — POLLOUT hint.
    pending_tx: bool,
    /// Datagrams the socket has handed to the endpoint — the
    /// `lastIngressActive` watermark for h3 keepalive health checks.
    rx_count: u64,
    /// First non-transient `send_to` failure — `handleSocketError`'s
    /// fatal arm (`sendmsg returned error`). EAGAIN/ENOBUFS are
    /// backpressure and drop silently (QUIC retransmits); anything else
    /// is recorded once for the consumer to turn into its named kill.
    send_err: Option<io::Error>,
    /// Transient local UDP send failures. Count only the existing error arm;
    /// optional end-of-connection diagnostics distinguish these from path loss.
    send_blocked: u64,
    tx_scratch: Vec<u8>,
    /// Receive window carved from shared arenas. Packet views retain packed
    /// storage instead of pinning a fresh 64 KiB allocation per small packet.
    rx_scratch: BytesMut,
    ep_scratch: Vec<u8>,
    /// Reusable obfs buffer — `unwrap`/`wrap` need a `Vec`, so one per-packet
    /// allocation is avoided by keeping the buffer between datagrams.
    obfs_scratch: Vec<u8>,
    /// Hotspot accounting for the W4 upload-burn investigation: pumps run,
    /// wire datagrams in/out, writes that hit flow control.
    #[cfg(test)]
    pub probe_pumps: u64,
    #[cfg(test)]
    pub probe_rx: u64,
    #[cfg(test)]
    pub probe_tx: u64,
    #[cfg(test)]
    pub probe_blocked: u64,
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
        Self::build(remote, sni, tls, transport, None, 1200)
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
        Self::build(remote, sni, tls, transport, Some(obfs), 1200)
    }

    /// `new` whose endpoint advertises `max_udp_payload_size = mtu` — the
    /// binary writes the session mtu into `settings.max_udp_payload_size`,
    /// which ngtcp2 echoes as the transport parameter.
    pub(crate) fn new_mtu(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
        mtu: u16,
    ) -> io::Result<Quic> {
        Self::build(remote, sni, tls, transport, None, mtu)
    }

    /// `new_obfs` with the hysteria session mtu (see `new_mtu`).
    pub(crate) fn new_obfs_mtu(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
        obfs: Box<dyn DatagramObfs>,
        mtu: u16,
    ) -> io::Result<Quic> {
        Self::build(remote, sni, tls, transport, Some(obfs), mtu)
    }

    fn build(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
        obfs: Option<Box<dyn DatagramObfs>>,
        mtu: u16,
    ) -> io::Result<Quic> {
        // `setupQuicConnection` — TLS-profile context creation fails as
        // `newQUICContextWithTLSProfile failed` (the rustls `try_from`
        // covers both it and `configure_client_context`).
        let qtls =
            qp::crypto::rustls::QuicClientConfig::try_from(tls.as_ref().clone()).map_err(|e| {
                io::Error::new(
                    io::ErrorKind::InvalidInput,
                    format!("newQUICContextWithTLSProfile failed: {e}"),
                )
            })?;
        let mut cfg = ClientConfig::new(Arc::new(qtls));
        cfg.transport_config(transport);
        let sock = UdpSocket::bind(match remote {
            SocketAddr::V4(_) => "0.0.0.0:0",
            SocketAddr::V6(_) => "[::]:0",
        })?;
        sock.connect(remote)?;
        sock.set_nonblocking(true)?;
        // A transient ICMP unreachable must not surface as a fatal
        // WSAECONNRESET on recv — the reference stack has no such state.
        crate::poller::udp_no_connreset(&sock);
        let local_ip = sock.local_addr().ok().map(|a| a.ip());
        // The endpoint default advertises `max_udp_payload_size` 1472; the
        // binary writes the session mtu (1200-family) into
        // `settings.max_udp_payload_size` — the transport parameter the
        // peer reads.
        let mut ep_cfg = EndpointConfig::default();
        ep_cfg
            .max_udp_payload_size(mtu)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut ep = Endpoint::new(Arc::new(ep_cfg), None, false, None);
        // `setupQuicConnection` — `ngtcp2_conn_client_new: %s`.
        let (ch, conn) = ep.connect(Instant::now(), cfg, remote, sni).map_err(|e| {
            io::Error::new(io::ErrorKind::Other, format!("ngtcp2_conn_client_new: {e}"))
        })?;
        let mut q = Quic {
            sock: Arc::new(QuicSocket::new(sock)),
            ep,
            ch,
            conn,
            remote,
            local_ip,
            obfs,
            connected: false,
            lost: None,
            lost_crypto: false,
            closed_recv: HashMap::new(),
            uni: VecDeque::new(),
            readable: HashSet::new(),
            writable: HashSet::new(),
            finished: VecDeque::new(),
            stopped: VecDeque::new(),
            pending_tx: false,
            rx_count: 0,
            send_err: None,
            send_blocked: 0,
            tx_scratch: Vec::with_capacity(16384),
            rx_scratch: BytesMut::with_capacity(RX_ARENA),
            ep_scratch: Vec::with_capacity(16384),
            obfs_scratch: Vec::with_capacity(2048),
            #[cfg(test)]
            probe_pumps: 0,
            #[cfg(test)]
            probe_rx: 0,
            #[cfg(test)]
            probe_tx: 0,
            #[cfg(test)]
            probe_blocked: 0,
        };
        // Emit the Initial packet.
        q.flush_tx();
        Ok(q)
    }

    /// The descriptor a poll loop watches.
    pub fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.sock.io))
    }

    pub fn wait_handle(&self) -> QuicWait {
        QuicWait {
            socket: self.sock.clone(),
        }
    }

    /// A remote uni stream is waiting for `accept_uni` — lets housekeeping
    /// run only when classification work exists.
    pub fn uni_pending(&self) -> bool {
        !self.uni.is_empty()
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

    /// The binary's `sslError` arm — the conn died on a TLS/crypto alert,
    /// so kill reasons name it `cert verify error => %s`.
    pub fn lost_crypto(&self) -> bool {
        self.lost_crypto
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
        #[cfg(test)]
        {
            self.probe_pumps += 1;
        }
        if self.lost.is_some() {
            // Keep draining transmits so a queued CONNECTION_CLOSE still leaves.
            self.flush_tx();
            return Ok(());
        }
        let now = Instant::now();
        // Inbound datagrams.
        loop {
            // Keep a complete UDP receive window; rotate only after the
            // arena has amortized its allocation over a batch of packets.
            prepare_receive_buffer(&mut self.rx_scratch);
            match self.sock.io.recv(&mut self.rx_scratch[..]) {
                Ok(0) => {}
                Ok(n) => {
                    self.rx_count += 1;
                    #[cfg(test)]
                    {
                        self.probe_rx += 1;
                    }
                    // `recvmsg` -> `read_pkt`: the scratch datagram is handed
                    // to the endpoint as a `split_to` view — a refcount bump,
                    // no memcpy. The obfs path needs a mutable `Vec`, served
                    // by the reusable scratch (opt-in path keeps its copy).
                    let data = match self.obfs.as_mut() {
                        Some(obfs) => {
                            self.obfs_scratch.clear();
                            self.obfs_scratch.extend_from_slice(&self.rx_scratch[..n]);
                            if !obfs.unwrap(&mut self.obfs_scratch) {
                                continue;
                            }
                            BytesMut::from(&self.obfs_scratch[..])
                        }
                        None => self.rx_scratch.split_to(n),
                    };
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
                            // `self.remote`, not `t.destination` — the binary's
                            // dispatch socket is connect()ed, so every wire
                            // packet goes to the *current* remote (which a hop
                            // may have just moved). The scratch is moved out,
                            // sent as a slice, and put back — zero copy.
                            let buf = std::mem::take(&mut self.ep_scratch);
                            self.send_wire(&buf[..t.size], self.remote);
                            self.ep_scratch = buf;
                            self.ep_scratch.clear();
                        }
                        Some(DatagramEvent::NewConnection(_)) | None => {}
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                // Belt-and-braces: WSAECONNRESET is transient on Windows
                // even though `udp_no_connreset` should already filter it.
                Err(ref e) if e.kind() == io::ErrorKind::ConnectionReset => continue,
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
                    self.lost_crypto = matches!(
                        reason,
                        qp::ConnectionError::TransportError(ref t)
                            if (0x100..0x200).contains(&u64::from(t.code))
                    );
                    self.lost = Some(reason.to_string());
                }
                Event::Stream(se) => match se {
                    StreamEvent::Finished { id } => {
                        self.finished.push_back(id);
                    }
                    StreamEvent::Stopped { id, .. } => {
                        self.stopped.push_back(id);
                    }
                    // `Opened` = the peer opened a stream — accept() drains it.
                    // `Available` is our own open credit, not an inbound stream.
                    StreamEvent::Opened { dir } => {
                        while let Some(id) = self.conn.streams().accept(dir) {
                            self.uni.push_back(id);
                        }
                    }
                    StreamEvent::Readable { id } => {
                        self.readable.insert(id);
                    }
                    StreamEvent::Writable { id } => {
                        self.writable.insert(id);
                    }
                    StreamEvent::Available { .. } => {}
                },
                // Keep unread datagrams in quinn's receive queue. Draining
                // into an application queue here defeats its memory cap when
                // the owner pumps streams but does not consume datagrams.
                Event::DatagramReceived => {}
                Event::DatagramsUnblocked => {}
            }
        }
        self.flush_tx();
        Ok(())
    }

    /// One outbound datagram through the obfs layer (when configured).
    /// `handleSocketError` (0x1001c67f4): EAGAIN(35)/ENOBUFS(55) are the
    /// transient arm — suspend writes and retry; the datagram may drop,
    /// QUIC retransmits. Every other errno is fatal and recorded once.
    fn send_wire(&mut self, payload: &[u8], dest: SocketAddr) {
        let r = if self.obfs.is_some() {
            self.obfs_scratch.clear();
            self.obfs_scratch.extend_from_slice(payload);
            self.obfs.as_mut().unwrap().wrap(&mut self.obfs_scratch);
            self.sock.io.send_to(&self.obfs_scratch, dest)
        } else {
            self.sock.io.send_to(payload, dest)
        };
        if let Err(e) = r {
            let transient = e.kind() == io::ErrorKind::WouldBlock
                || matches!(e.raw_os_error(), Some(55) | Some(105) | Some(10055));
            if transient {
                self.send_blocked += 1;
            }
            if !transient && self.send_err.is_none() {
                self.send_err = Some(e);
            }
        }
    }

    /// The recorded fatal `sendmsg` error, if any.
    pub fn send_err(&self) -> Option<&io::Error> {
        self.send_err.as_ref()
    }

    /// Flush pending transmits onto the socket.
    fn flush_tx(&mut self) {
        let now = Instant::now();
        self.tx_scratch.clear();
        self.pending_tx = false;
        while let Some(t) = self.conn.poll_transmit(now, 1, &mut self.tx_scratch) {
            #[cfg(test)]
            {
                self.probe_tx += 1;
            }
            // Move the scratch out, send it as a slice, put it back — a
            // transmit reaches `sendmsg` without a per-packet `Vec` copy.
            let buf = std::mem::take(&mut self.tx_scratch);
            self.send_wire(&buf[..t.size], self.remote);
            self.tx_scratch = buf;
            self.tx_scratch.clear();
            self.pending_tx = true; // may still have more queued
        }
    }

    /// `-[DLWHysteriaSession hopSocket]`/`-[DLWTUICSession hopSocket]` —
    /// swap the UDP socket for a freshly bound one connected to the given
    /// remote (a re-picked `finalPort`). The new bind means a new local port
    /// exactly like the binary's socket replacement; the QUIC connection
    /// itself keeps running — ngtcp2 does not re-validate the peer address
    /// mid-connection, and the server's mport range accepts it.
    pub fn retarget(&mut self, remote: SocketAddr) -> io::Result<()> {
        let sock = UdpSocket::bind(match remote {
            SocketAddr::V4(_) => "0.0.0.0:0",
            SocketAddr::V6(_) => "[::]:0",
        })?;
        sock.connect(remote)?;
        sock.set_nonblocking(true)?;
        crate::poller::udp_no_connreset(&sock);
        self.local_ip = sock.local_addr().ok().map(|a| a.ip());
        self.sock = Arc::new(QuicSocket::new(sock));
        self.remote = remote;
        Ok(())
    }

    /// A conn timer (retransmit, ACK delay, keepalive, idle) has come due —
    /// the pump is owed even when no socket wake has fired, so ops that
    /// never block still service deadlines.
    pub fn timer_due(&mut self) -> bool {
        self.conn
            .poll_timeout()
            .is_some_and(|t| t <= Instant::now())
    }

    /// Inbound datagrams already sit in the socket — the read source would
    /// fire right now. A nonblocking check (`poll` with timeout 0): `true`
    /// means the pump has work queued in the kernel, `false` that parking
    /// would actually wait.
    pub fn socket_ready(&self) -> bool {
        let Some(fd) = self.poll_socket() else {
            return false;
        };
        crate::poller::poll_one(fd, crate::poller::POLLIN, 0).unwrap_or(0) > 0
    }

    /// Bound a park by the next connection deadline as well as the caller's
    /// cancellation/operation ceiling. `updateFlushTimer` in Hysteria/TUIC
    /// arms the actual ngtcp2 expiry, including pacing and retransmission.
    pub fn wait_duration(&mut self, ceiling: Duration) -> Duration {
        self.conn
            .poll_timeout()
            .map(|at| at.saturating_duration_since(Instant::now()).min(ceiling))
            .unwrap_or(ceiling)
    }

    /// Wait for socket input or the next QUIC deadline, then pump. A quiet
    /// peer must not postpone a pacing/PTO timer to the caller's full wait.
    pub fn poll_wait(&mut self, wait: Duration) -> io::Result<()> {
        let wait = self.wait_duration(wait);
        let _ = self.wait_handle().wait(wait);
        self.pump()
    }

    /// Pump + poll the socket until `Event::Connected` or the deadline.
    /// This is the binary's handshake_completed -> notifyDidHandshake gate.
    pub fn wait_connected(&mut self, timeout: Duration) -> io::Result<()> {
        let deadline = Instant::now() + timeout;
        while !self.connected {
            if let Some(reason) = self.lost.as_deref() {
                // `doReadData` during the handshake — `sslError` names the
                // kill `cert verify error => %s`, anything else
                // `ngtcp2_conn_read_pkt => %s`. `lost` stays set so a
                // caller that inspects it sees the same state.
                let named = if self.lost_crypto {
                    format!("cert verify error => {reason}")
                } else {
                    format!("ngtcp2_conn_read_pkt => {reason}")
                };
                return Err(io::Error::new(io::ErrorKind::ConnectionRefused, named));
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

    /// True after the send side of `id` is fully ACKed (or stopped), until
    /// its completion event is consumed. TUIC uses this before handing the
    /// connection to its session, so authentication precedes data. Reuse the
    /// event queues instead of retaining every historical ID in a second set.
    pub fn stream_acked(&self, id: StreamId) -> bool {
        self.finished.contains(&id) || self.stopped.contains(&id)
    }

    /// `closed_recv` — the peer's FIN on `id` was fully consumed.
    pub fn stream_closed(&self, id: StreamId) -> bool {
        self.closed_recv.contains_key(&id)
    }

    /// The application has retired this receive-side owner. Keep EOF while
    /// a reader still owns the stream, then release its completion/readiness
    /// records instead of retaining every historical ID for the connection.
    /// This does not reset the independent send side or discard live data.
    pub fn retire_receive(&mut self, id: StreamId) {
        self.closed_recv.remove(&id);
        self.readable.remove(&id);
    }

    #[cfg(test)]
    pub(crate) fn retained_receive_records(&self) -> usize {
        self.closed_recv.len()
    }

    /// `SSL_get0_alpn_selected` — the negotiated ALPN, once the handshake
    /// has completed (`notifyDidHandshake` reads it to pick the DoQ mode).
    pub fn alpn(&self) -> Option<Vec<u8>> {
        let hd = self.conn.crypto_session().handshake_data()?;
        hd.downcast::<qp::crypto::rustls::HandshakeData>()
            .ok()?
            .protocol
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

    /// Streams the engine flagged readable since the last drain.
    pub fn take_readable(&mut self) -> Option<StreamId> {
        let id = self.readable.iter().next().copied()?;
        self.readable.remove(&id);
        Some(id)
    }

    /// Streams whose write side may have unblocked (window bump / stop).
    pub fn take_writable(&mut self) -> Option<StreamId> {
        let id = self.writable.iter().next().copied()?;
        self.writable.remove(&id);
        Some(id)
    }

    /// Send sides fully ACKed (`StreamEvent::Finished`), in order.
    pub fn take_finished(&mut self) -> Option<StreamId> {
        self.finished.pop_front()
    }

    /// Send sides the peer STOP_SENDING'd (`StreamEvent::Stopped`), in order.
    pub fn take_stopped(&mut self) -> Option<StreamId> {
        self.stopped.pop_front()
    }

    /// `ngtcp2_conn_get_expiry` — the next QUIC timer deadline, if any.
    pub fn poll_timeout(&mut self) -> Option<Instant> {
        self.conn.poll_timeout()
    }

    /// `lastIngressActive` — datagrams received since creation.
    pub fn rx_count(&self) -> u64 {
        self.rx_count
    }

    /// STOP_SENDING on the receive side — `ngtcp2_conn_shutdown_stream_read` /
    /// `nghttp3_conn_close_stream`'s inbound half. `code` is the app error.
    pub fn stream_stop(&mut self, id: StreamId, code: u64) -> io::Result<()> {
        let code = VarInt::from_u64(code).unwrap_or(VarInt::MAX);
        match self.conn.recv_stream(id).stop(code) {
            Ok(()) | Err(qp::ClosedStream { .. }) => {
                self.flush_tx();
                Ok(())
            }
        }
    }

    /// RESET_STREAM on the send side — `ngtcp2_conn_shutdown_stream_write` /
    /// `nghttp3_conn_close_stream`'s outbound half.
    pub fn stream_reset(&mut self, id: StreamId, code: u64) -> io::Result<()> {
        let code = VarInt::from_u64(code).unwrap_or(VarInt::MAX);
        match self.conn.send_stream(id).reset(code) {
            Ok(()) | Err(qp::ClosedStream { .. }) => {
                self.flush_tx();
                Ok(())
            }
        }
    }

    /// Emit a QUIC application CONNECTION_CLOSE before the owner tears down
    /// the transport. HTTP/3 uses this for connection-scoped framing errors.
    pub(crate) fn close_application(&mut self, code: u64, reason: &str) {
        self.conn.close(
            Instant::now(),
            VarInt::from_u64(code).unwrap_or(VarInt::MAX),
            Bytes::copy_from_slice(reason.as_bytes()),
        );
        self.flush_tx();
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
            Err(qp::WriteError::Blocked) => {
                #[cfg(test)]
                {
                    self.probe_blocked += 1;
                }
                Err(io::Error::new(
                    io::ErrorKind::WouldBlock,
                    "quic stream blocked",
                ))
            }
            Err(e) => Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                format!("quic stream write: {e}"),
            )),
        }
    }

    /// Transfer shared buffers to QUIC without copying their payloads. Quinn
    /// advances partially accepted chunks and retains each accepted slice
    /// until ACK/reset. The caller may keep a Bytes handle to track that
    /// allocation's lifetime; acceptance alone does not release ownership.
    pub(crate) fn stream_write_chunks(
        &mut self,
        id: StreamId,
        data: &mut [Bytes],
    ) -> io::Result<usize> {
        match self.conn.send_stream(id).write_chunks(data) {
            Ok(written) => {
                self.flush_tx();
                Ok(written.bytes)
            }
            Err(qp::WriteError::Blocked) => Err(io::ErrorKind::WouldBlock.into()),
            Err(e) => Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                format!("quic stream write: {e}"),
            )),
        }
    }

    /// FIN the send side (`sendFinWithData` / flags=FIN on the last write).
    pub fn stream_finish(&mut self, id: StreamId) -> io::Result<()> {
        if self.closed_recv.get(&id) == Some(&false) {
            return Err(io::Error::new(
                io::ErrorKind::ConnectionReset,
                "quic receive side was reset",
            ));
        }
        match self.conn.send_stream(id).finish() {
            Ok(()) | Err(qp::FinishError::ClosedStream) => {}
            Err(qp::FinishError::Stopped(code))
                if code.into_inner() == 0 && self.closed_recv.get(&id) == Some(&true) =>
            {
                // The peer completed its response and no longer needs request
                // bytes. Acknowledge its stop and release send buffers; this
                // is an idempotent close, not a successful in-flight write.
                let _ = self.conn.send_stream(id).reset(code);
            }
            Err(qp::FinishError::Stopped(code)) if code.into_inner() == 0 => {
                // Send-side completion does not imply receive completion.
                // Surface a typed stop so a relay can finish writing while
                // continuing to consume the response or a later RESET.
                let _ = self.conn.send_stream(id).reset(code);
                self.flush_tx();
                return Err(crate::io_util::peer_closed_write(
                    "quic peer finished reading (code 0)".into(),
                ));
            }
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

    /// Observe RESET without consuming queued payload or granting DATA credit.
    /// Protocol readers paused on application quota or QPACK must still be
    /// able to abandon a reset stream and release their retained state.
    pub fn stream_received_reset(&mut self, id: StreamId) -> Option<u64> {
        if self.closed_recv.contains_key(&id) {
            return None;
        }
        let code = self.conn.recv_stream(id).received_reset().ok().flatten()?;
        self.closed_recv.insert(id, false);
        self.flush_tx();
        Some(code.into_inner())
    }

    /// Ordered read of whatever a stream has buffered. `Ok(0)` = clean FIN
    /// (all buffered bytes consumed); `WouldBlock` = data may still come.
    pub fn stream_read(&mut self, id: StreamId, out: &mut [u8]) -> io::Result<usize> {
        // An empty caller buffer consumes neither bytes nor FIN. In
        // particular it must not create a permanent EOF marker.
        if out.is_empty() {
            return Ok(0);
        }
        if self.closed_recv.contains_key(&id) {
            return Ok(0);
        }
        let mut stream = self.conn.recv_stream(id);
        let mut chunks = match stream.read(true) {
            Ok(c) => c,
            Err(qp::ReadableError::ClosedStream) if self.closed_recv.contains_key(&id) => {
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
        let mut finished = false;
        loop {
            // `next` pops whatever it returns — an oversized chunk's uncopied
            // tail would be dropped by `finalize`, so cap each pull at the
            // space left in `out` (the assembler splits chunks at max_length).
            let room = out.len() - got;
            if room == 0 {
                break;
            }
            match chunks.next(room) {
                Ok(Some(chunk)) => {
                    let take = chunk.bytes.len();
                    out[got..got + take].copy_from_slice(&chunk.bytes);
                    got += take;
                }
                Ok(None) => {
                    finished = true;
                    break;
                }
                Err(qp::ReadError::Blocked) => break,
                Err(qp::ReadError::Reset(code)) => {
                    let _ = chunks.finalize();
                    self.closed_recv.insert(id, false);
                    return Err(io::Error::new(
                        io::ErrorKind::ConnectionReset,
                        format!("quic stream reset: {code}"),
                    ));
                }
            }
        }
        let credit = chunks.finalize();
        // Consuming bytes queues MAX_STREAM_DATA/MAX_DATA credit on the conn;
        // without a transmit now it would wait for the next inbound packet or
        // a timer — starving a peer that is flow-control blocked on us.
        if credit.should_transmit() {
            self.flush_tx();
        }
        // quinn releases a stream as soon as next() consumes its FIN, even
        // if this same read also returned payload. Remember that terminal
        // state before returning the bytes, so the next read remains EOF.
        if finished {
            self.closed_recv.insert(id, true);
        }
        if got > 0 {
            Ok(got)
        } else if finished {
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
    /// The configured transport budget includes entry overhead; quinn drops
    /// stale unreliable datagrams under pressure. Ownership moves directly
    /// to the consumer without another queue, payload copy, or lock.
    pub fn recv_datagram(&mut self) -> Option<Bytes> {
        self.conn.datagrams().recv()
    }
}

impl Drop for Quic {
    fn drop(&mut self) {
        // No hot-path logging or additional driver. Explicit diagnostic runs
        // inspect the counters quinn already maintains, once after a flow ends.
        if std::env::var_os("SC_QUIC_STATS").is_none() {
            return;
        }
        let stats = self.conn.stats();
        let record = serde_json::json!({
            "local_port": self.sock.io.local_addr().ok().map(|a| a.port()),
            "remote_port": self.remote.port(),
            "rtt_us": stats.path.rtt.as_micros().min(u64::MAX as u128) as u64,
            "min_rtt_us": stats.path.min_rtt.as_micros().min(u64::MAX as u128) as u64,
            "cwnd": stats.path.cwnd,
            "mtu": stats.path.current_mtu,
            "sent_packets": stats.path.sent_packets,
            "lost_packets": stats.path.lost_packets,
            "lost_bytes": stats.path.lost_bytes,
            "congestion_events": stats.path.congestion_events,
            "udp_tx_bytes": stats.udp_tx.bytes,
            "udp_rx_bytes": stats.udp_rx.bytes,
            "udp_tx_datagrams": stats.udp_tx.datagrams,
            "udp_rx_datagrams": stats.udp_rx.datagrams,
            "local_send_blocked": self.send_blocked,
            "local_send_error": self.send_err.as_ref().and_then(|e| e.raw_os_error()),
            "tx_data_blocked": stats.frame_tx.data_blocked,
            "tx_stream_data_blocked": stats.frame_tx.stream_data_blocked,
            "rx_max_data": stats.frame_rx.max_data,
            "rx_max_stream_data": stats.frame_rx.max_stream_data,
            "tx_max_data": stats.frame_tx.max_data,
            "tx_max_stream_data": stats.frame_tx.max_stream_data,
            "rx_stream_frames": stats.frame_rx.stream,
            "closed_receive_records": self.closed_recv.len(),
            "connection_lost": self.lost.is_some(),
        });
        // Serialize before taking stderr so a complete line uses one write,
        // including when libtest writes progress to the same destination.
        let line = format!("SC_QUIC_STATS {record}\n");
        let _ = std::io::stderr().lock().write_all(line.as_bytes());
    }
}

// ---------------------------------------------------------------------------
// `DLWQuicSocket` — a single bidirectional stream exposed as a `Stream`.
// ---------------------------------------------------------------------------

/// `-[DLWQuicSocket sendBytes:length:]` / `readStream`: the chain socket
/// `isSingleQuic` selects (`type = 4`). One bidirectional stream carries the
/// backend's bytes unchanged — lazily opened by `ngtcp2_conn_open_bidi_stream`
/// in the original, opened eagerly here after the handshake since a `Stream`
/// has no separate connect phase.
///
/// `poll_socket` is the connection's UDP descriptor: packet arrival is the
/// only wakeup the stream needs. In blocking mode reads/writes poll that
/// socket until the stream moves; nonblocking mode reports `WouldBlock` so a
/// poll relay can drive it.
pub struct QuicStream {
    inner: Arc<Shared>,
}

/// Connection+stream state and the lock-free abort flag side by side. A
/// blocking `read`/`write` holds the mutex for its entire pump-and-poll
/// round, so `kill()` can never reach the connection through it — it must
/// not try: `Mutex::lock` on a sibling-parked read is a deadlock, not a
/// wakeup. The parked op watches `killed` between poll rounds instead.
struct Shared {
    killed: std::sync::atomic::AtomicBool,
    m: Mutex<StreamInner>,
}

struct StreamInner {
    q: Quic,
    id: StreamId,
    fin: bool,
    /// `set_nonblocking` state — `Quic`'s socket is always nonblocking, so the
    /// flag only changes how `Read`/`Write` treat `WouldBlock`. Shared across
    /// `dup`'d halves: a relay flips it once and both directions must agree.
    nb: bool,
}

impl QuicStream {
    /// `setupQuicConnection` + handshake + `open_bidi_stream`. `sni` is the
    /// TLS peer name (`GCDAsyncSocketSSLSNI`); `transport` carries the
    /// `ngtcp2_transport_params` clone.
    pub fn new(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
    ) -> io::Result<QuicStream> {
        let mut q = Quic::new(remote, sni, tls, transport)?;
        q.wait_connected(HANDSHAKE_TIMEOUT)?;
        let id = q
            .open_bidi()
            .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "quic: no bidi stream"))?;
        Ok(QuicStream {
            inner: Arc::new(Shared {
                killed: std::sync::atomic::AtomicBool::new(false),
                m: Mutex::new(StreamInner {
                    q,
                    id,
                    fin: false,
                    nb: false,
                }),
            }),
        })
    }

    /// `new` with `DLWQuicScoketObfsHeader` armed — the mkcp-obfs head is
    /// stamped before the first transmit, covering even the Initial.
    pub fn new_obfs(
        remote: SocketAddr,
        sni: &str,
        tls: Arc<rustls::ClientConfig>,
        transport: Arc<TransportConfig>,
        obfs: Box<dyn DatagramObfs>,
    ) -> io::Result<QuicStream> {
        let mut q = Quic::new_obfs(remote, sni, tls, transport, obfs)?;
        q.wait_connected(HANDSHAKE_TIMEOUT)?;
        let id = q
            .open_bidi()
            .ok_or_else(|| io::Error::new(io::ErrorKind::Other, "quic: no bidi stream"))?;
        Ok(QuicStream {
            inner: Arc::new(Shared {
                killed: std::sync::atomic::AtomicBool::new(false),
                m: Mutex::new(StreamInner {
                    q,
                    id,
                    fin: false,
                    nb: false,
                }),
            }),
        })
    }
}

impl QuicStream {
    /// One op attempt per round, mirroring the binary's event-driven shape:
    /// the dispatch-source read callback (`doReceiveDataWithSocket:`) runs
    /// the pump only when the socket wakes — an op that can proceed does
    /// not drag a full socket drain / event walk / H3 feed along. `nb ==
    /// false` parks on the UDP socket and retries until the stream moves
    /// or the connection dies. `killed` is checked every round so
    /// `Stream::kill` wakes a parked op within one poll interval. The
    /// session mutex is **released while parked**: a blocked reader must
    /// not starve the sibling writer (the dup'd halves share this lock),
    /// and both must still see `killed` the next round.
    ///
    /// A blocking op first uses buffered state; reads/writes already flush
    /// their generated transmits. Pump on a due timer or a blocked op's
    /// socket wake. Nonblocking one-shot calls still pump fresh input.
    fn io<R>(&self, mut op: impl FnMut(&mut StreamInner) -> io::Result<R>) -> io::Result<R> {
        let mut woke = false;
        loop {
            let mut s = self.inner.m.lock().expect("quic stream");
            if self.inner.killed.load(std::sync::atomic::Ordering::Acquire) {
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    "quic: stream killed",
                ));
            }
            if let Some(reason) = s.q.lost() {
                // `doReadData` — `sslError` → the cert error, any other
                // read_pkt failure → `ngtcp2_conn_read_pkt => %s`.
                let named = if s.q.lost_crypto() {
                    format!("cert verify error => {reason}")
                } else {
                    format!("ngtcp2_conn_read_pkt => {reason}")
                };
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, named));
            }
            let nb = s.nb;
            if std::mem::replace(&mut woke, false) || nb || s.q.timer_due() {
                s.q.pump()?;
            }
            match op(&mut s) {
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock && !nb => {
                    // Datagrams already queued (e.g. ACKs that reopen the
                    // send window) — pump inline like the read source
                    // firing, and retry without paying an unlock/park/
                    // relock round. Park only when the socket is truly
                    // empty.
                    if s.q.socket_ready() {
                        s.q.pump()?;
                        continue;
                    }
                    // Keep the socket alive while parked outside the lock;
                    // pump runs next round after re-acquiring.
                    let readiness = s.q.wait_handle();
                    let wait = s.q.wait_duration(Duration::from_millis(50));
                    drop(s);
                    let _ = readiness.wait(wait);
                    woke = true;
                }
                r => return r,
            }
        }
    }
}

impl Read for QuicStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.io(|s| s.q.stream_read(s.id, buf))
    }
}

impl Write for QuicStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        self.io(|s| {
            if s.fin {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    "quic: stream finished",
                ));
            }
            let id = s.id;
            match s.q.stream_write(id, buf) {
                // `doWriteData` — a `sendBytes` failure is
                // `closeWithReason:@"quic socket write error => %s"`: the
                // errno arm via `lastError`, the ngtcp2 arm via the write
                // error itself.
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => Err(e),
                Err(e) => {
                    let detail = match s.q.send_err() {
                        Some(se) => se.to_string(),
                        None => e.to_string(),
                    };
                    Err(io::Error::new(
                        e.kind(),
                        format!("quic socket write error => {detail}"),
                    ))
                }
                ok => ok,
            }
        })
    }

    fn flush(&mut self) -> io::Result<()> {
        self.inner.m.lock().expect("quic stream").q.pump()
    }
}

impl crate::io_util::Stream for QuicStream {
    /// `dup` shares the stream like the binary's socket does — the relay's two
    /// halves read and write the same stream id on the shared connection.
    fn dup(&self) -> io::Result<Box<dyn crate::io_util::Stream>> {
        Ok(Box::new(QuicStream {
            inner: Arc::clone(&self.inner),
        }))
    }

    /// `sendFinWithData`'s FIN-only form — `ngtcp2_conn_shutdown_stream`.
    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.inner.m.lock().expect("quic stream");
        s.fin = true;
        let id = s.id;
        s.q.stream_finish(id)
    }

    /// `-[DLWQuicSocket closeSocket:]` at flow scope. The flag wakes any op
    /// parked in `QuicStream::io` within one poll interval. The wire-side
    /// RESET_STREAM + STOP_SENDING needs the lock a parked op now *drops*
    /// during its socket wait, so a bounded retry almost always wins it —
    /// and the bound means `kill()` itself can never deadlock.
    fn kill(&self) -> io::Result<()> {
        self.inner
            .killed
            .store(true, std::sync::atomic::Ordering::Release);
        for _ in 0..40 {
            if let Ok(mut s) = self.inner.m.try_lock() {
                s.fin = true;
                let id = s.id;
                // The wire abort must actually queue — a reset failure
                // surfaces instead of pretending the peer was told.
                // STOP_SENDING is best-effort (the recv side may already
                // be finished) but the send-side reset is not.
                s.q.stream_reset(id, 0)?;
                let _ = s.q.stream_stop(id, 0);
                return Ok(());
            }
            std::thread::sleep(Duration::from_millis(5));
        }
        Err(io::Error::new(
            io::ErrorKind::TimedOut,
            "quic: kill could not queue the reset (session lock held)",
        ))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.m.lock().expect("quic stream").nb = on;
        Ok(())
    }

    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.m.lock().expect("quic stream").q.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.inner.m.lock().expect("quic stream").q.wants_write()
    }
}

// ---------------------------------------------------------------------------
// `QuicStream` loopback legs — a throwaway quinn-proto server echoes one bidi
// stream; the client asserts the Stream contract end to end.
// ---------------------------------------------------------------------------
#[cfg(test)]
mod tests {
    #[test]
    fn quic_receive_arena_retained_datagrams_amortize_allocations() {
        let mut scratch = bytes::BytesMut::zeroed(super::RX_CAP);
        let mut retained = Vec::with_capacity(512);
        let before = crate::alloc_count::count();
        for index in 0..512 {
            super::prepare_receive_buffer(&mut scratch);
            scratch[..1200].fill((index % 251) as u8);
            retained.push(scratch.split_to(1200));
        }
        let allocations = crate::alloc_count::count() - before;
        eprintln!("512 retained UDP packets: {allocations} allocations");
        for (index, packet) in retained.iter().enumerate() {
            assert!(packet.iter().all(|byte| *byte == (index % 251) as u8));
        }
        assert!(
            allocations <= 64,
            "512 retained packets required {allocations} allocations"
        );
    }

    #[test]
    fn quic_receive_arena_keeps_full_datagram_capacity_and_retained_contents() {
        let mut scratch = bytes::BytesMut::zeroed(super::RX_CAP);
        scratch[..1200].fill(0x11);
        let small = scratch.split_to(1200);
        super::prepare_receive_buffer(&mut scratch);
        assert_eq!(scratch.len(), super::RX_CAP);
        scratch[..65507].fill(0x22);
        let large = scratch.split_to(65507);
        super::prepare_receive_buffer(&mut scratch);
        assert_eq!(scratch.len(), super::RX_CAP);
        scratch[..1200].fill(0x33);
        let later = scratch.split_to(1200);
        assert!(small.iter().all(|byte| *byte == 0x11));
        assert_eq!(large.len(), 65507);
        assert!(large.iter().all(|byte| *byte == 0x22));
        assert!(later.iter().all(|byte| *byte == 0x33));
    }

    use super::*;
    use crate::io_util::Stream;
    use rustls::pki_types::{CertificateDer, PrivateKeyDer};

    /// A P-256 CA + `quic.test` leaf + its EC private key, minted once by the
    /// same helper the Go interop peer uses — static so the suite stays
    /// deterministic. Leaf SAN is `quic.test`; pinning the CA DER exercises
    /// the same `pinned_roots` path the backends take.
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

    #[test]
    fn poll_wait_rounds_future_deadlines_up_without_overflow() {
        assert_eq!(poll_millis(Duration::ZERO), 0);
        assert_eq!(poll_millis(Duration::from_nanos(1)), 1);
        assert_eq!(poll_millis(Duration::from_millis(1)), 1);
        assert_eq!(poll_millis(Duration::from_micros(1001)), 2);
        assert_eq!(poll_millis(Duration::from_millis(50)), 50);
        assert_eq!(poll_millis(Duration::MAX), i32::MAX);
    }

    /// A passive peer never wakes the client's receive socket. Its missing
    /// ACK must still trigger a wire PTO before a long caller park expires.
    #[test]
    fn poll_wait_services_pto_before_the_caller_deadline() {
        let peer = UdpSocket::bind("127.0.0.1:0").unwrap();
        peer.set_read_timeout(Some(crate::testscale::dur_ms(500)))
            .unwrap();
        let cfg = rustls::ClientConfig::builder()
            .with_root_certificates(rustls::RootCertStore::empty())
            .with_no_client_auth();
        let mut tp = transport_config(30, "");
        Arc::get_mut(&mut tp)
            .unwrap()
            .initial_rtt(Duration::from_millis(2));
        let mut q = Quic::new(peer.local_addr().unwrap(), "quic.test", Arc::new(cfg), tp).unwrap();
        let mut packet = [0u8; 1500];
        let (initial_len, client) = peer.recv_from(&mut packet).unwrap();
        assert!(initial_len >= 1200);
        let before = q.probe_tx;
        let ceiling = crate::testscale::dur_ms(500);
        let start = Instant::now();
        q.poll_wait(ceiling).unwrap();
        assert!(
            start.elapsed() < ceiling / 2,
            "a quiet socket postponed the QUIC deadline: {:?}",
            start.elapsed()
        );
        assert!(q.probe_tx > before, "PTO did not send a probe");
        let (probe_len, source) = peer.recv_from(&mut packet).unwrap();
        assert_eq!(source, client);
        assert!(probe_len >= 1200, "probe must carry a padded Initial");
    }

    /// The server half of the loopback: accept connections, echo every
    /// bidirectional stream byte back, and finish the stream on peer FIN.
    /// `early` advertises `max_early_data_size` so a resuming peer's 0-RTT
    /// streams are accepted; `expected_conns` bounds how many connections
    /// the loop serves before the deadline guard ends it; `retry` answers
    /// each unvalidated Initial with a Retry packet instead of accepting.
    /// Exits when the socket stops or the 30s guard fires.
    fn echo_server(sock: UdpSocket) {
        echo_server_opts(sock, false, 1, false);
    }

    fn echo_server_opts(sock: UdpSocket, early: bool, expected_conns: usize, retry: bool) {
        echo_server_policy(sock, early, expected_conns, retry, None);
    }

    fn echo_server_policy(
        sock: UdpSocket,
        early: bool,
        expected_conns: usize,
        retry: bool,
        stop_after_reply: Option<(u32, bool)>,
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
        tls.alpn_protocols = vec![b"hq-29".to_vec(), b"h2".to_vec()];
        if early {
            tls.max_early_data_size = u32::MAX;
        }
        let qtls = qp::crypto::rustls::QuicServerConfig::try_from(tls).expect("quic tls");
        let mut scfg = qp::ServerConfig::with_crypto(Arc::new(qtls));
        // keepalive 15s -> advertised idle 30s: the Go peer's "no recent
        // network activity" timeout honours the negotiated minimum, and a
        // starved pump thread under the 70% gate can sit out 10s before it
        // answers the first Initial.
        scfg.transport_config(transport_config(15, ""));
        let mut ep = Endpoint::new(
            Arc::new(EndpointConfig::default()),
            Some(Arc::new(scfg)),
            true,
            None,
        );
        sock.set_nonblocking(true).unwrap();
        let local = sock.local_addr().unwrap().ip();
        // Connections in flight, keyed by handle — a single Option slot
        // loses packets: a second peer's Initial either overwrote the live
        // connection (its handshake then starved → dial timeout) or its
        // ConnectionEvents were fed to the wrong connection. quic-go's
        // 0-RTT test dials conn-2 while conn-1 is still draining.
        let mut conns: std::collections::HashMap<ConnectionHandle, (Connection, Vec<StreamId>)> =
            std::collections::HashMap::new();
        let mut served = 0usize;
        let mut rx = vec![0u8; RX_CAP];
        let mut out = Vec::with_capacity(16384);
        let mut tx = Vec::with_capacity(16384);
        let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
        let moved = std::cell::Cell::new(false);
        while Instant::now() < deadline {
            moved.set(false);
            let now = Instant::now();
            match sock.recv_from(&mut rx) {
                Ok((n, src)) => {
                    moved.set(true);
                    let data = BytesMut::from(&rx[..n]);
                    out.clear();
                    let ev = ep.handle(now, src, Some(local), None, data, &mut out);
                    match ev {
                        Some(DatagramEvent::NewConnection(incoming)) => {
                            out.clear();
                            if retry && !incoming.remote_address_validated() {
                                if let Ok(t) = ep.retry(incoming, &mut out) {
                                    let _ = sock.send_to(&out[..t.size], t.destination);
                                }
                                continue;
                            }
                            match ep.accept(incoming, now, &mut out, None) {
                                Ok(new) => {
                                    served += 1;
                                    eprintln!("srv: accepted conn #{served}");
                                    conns.insert(new.0, (new.1, Vec::new()));
                                }
                                Err(e) => {
                                    eprintln!("srv: accept err {e:?}");
                                    if let Some(t) = e.response {
                                        let _ = sock.send_to(&out[..t.size], t.destination);
                                    }
                                }
                            }
                        }
                        Some(DatagramEvent::ConnectionEvent(h, ev)) => {
                            // Routed by handle: late packets from a drained
                            // connection are ignored, never cross-fed.
                            if let Some((c, _)) = conns.get_mut(&h) {
                                c.handle_event(ev);
                            }
                        }
                        Some(DatagramEvent::Response(t)) => {
                            let _ = sock.send_to(&out[..t.size], t.destination);
                        }
                        None => {}
                    }
                }
                // Windows reports ICMP port-unreachable from a prior send_to
                // as WSAECONNRESET on the next recv — a peer closing its
                // socket mid-drain must not kill the accept loop.
                Err(ref e)
                    if e.kind() == io::ErrorKind::WouldBlock
                        || e.kind() == io::ErrorKind::ConnectionReset => {}
                Err(_) => break,
            }
            let mut scratch = Vec::new();
            let mut still_open = Vec::new();
            conns.retain(|h, (c, live_streams)| {
                while let Some(ev) = c.poll_endpoint_events() {
                    if let Some(ce) = ep.handle_event(*h, ev) {
                        c.handle_event(ce);
                    }
                }
                if c.poll_timeout().is_some_and(|t| t <= now) {
                    c.handle_timeout(now);
                }
                while let Some(id) = c.streams().accept(Dir::Bi) {
                    live_streams.push(id);
                }
                scratch.clear();
                still_open.clear();
                for &id in live_streams.iter() {
                    let mut st = c.recv_stream(id);
                    let mut chunks = match st.read(true) {
                        Ok(c) => c,
                        Err(_) => continue,
                    };
                    let mut fin = false;
                    loop {
                        match chunks.next(usize::MAX) {
                            Ok(Some(chunk)) => scratch.extend_from_slice(&chunk.bytes),
                            // `Ok(None)` = peer FIN fully consumed.
                            Ok(None) => {
                                fin = true;
                                break;
                            }
                            Err(qp::ReadError::Blocked) => break,
                            Err(_) => {
                                fin = true;
                                break;
                            }
                        }
                    }
                    let _ = chunks.finalize();
                    if !scratch.is_empty() {
                        let _ = c.send_stream(id).write(&scratch);
                        scratch.clear();
                        if let Some((code, reset_reply)) = stop_after_reply {
                            if reset_reply {
                                let _ = c.send_stream(id).reset(VarInt::from_u32(0));
                            } else {
                                let _ = c.send_stream(id).finish();
                            }
                            let _ = c.recv_stream(id).stop(VarInt::from_u32(code));
                            continue;
                        }
                    }
                    if fin {
                        let _ = c.send_stream(id).finish();
                    } else {
                        // Keep draining every loop — a stream is read on
                        // each packet round, not only at accept time,
                        // or the peer's stream window never advances.
                        still_open.push(id);
                    }
                }
                *live_streams = std::mem::take(&mut still_open);
                // RFC 9221 datagrams echo back as datagrams.
                while let Some(d) = c.datagrams().recv() {
                    let _ = c.datagrams().send(d, false);
                }
                while c.poll().is_some() {}
                tx.clear();
                while let Some(t) = c.poll_transmit(now, 1, &mut tx) {
                    let _ = sock.send_to(&tx[..t.size], t.destination);
                    tx.clear();
                }
                // The peer's CONNECTION_CLOSE drains -> drop the entry; the
                // server exits once every expected connection is served.
                !c.is_drained()
            });
            if served >= expected_conns && conns.is_empty() {
                return;
            }
            if moved.get() {
                crate::testscale::idle_progress();
            }
            crate::testscale::idle_pause();
        }
    }

    /// `DLWQuicSocket`'s contract: connect, one stream, bytes unchanged both
    /// ways, FIN propagates as a clean EOF.
    #[test]
    fn quic_stream_echoes_and_fins() {
        let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
        let remote = srv.local_addr().unwrap();
        let t = std::thread::spawn(move || echo_server(srv));

        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut cfg = rustls::ClientConfig::builder()
            .with_root_certificates(Arc::new(roots))
            .with_no_client_auth();
        cfg.alpn_protocols = vec![b"hq-29".to_vec()];
        let mut s = QuicStream::new(remote, "quic.test", Arc::new(cfg), transport_config(5, ""))
            .expect("connect");

        s.write_all(b"quic-ping").expect("write");
        let mut got = [0u8; 9];
        s.read_exact(&mut got).expect("echo");
        assert_eq!(&got, b"quic-ping", "stream bytes differ");

        s.shutdown_write().expect("fin");
        let mut tail = Vec::new();
        s.read_to_end(&mut tail).expect("clean EOF");
        assert!(tail.is_empty());
        t.join().expect("server");
    }

    /// Coalesce the request data and FIN into one wire packet. The echo
    /// peer consumes both, then coalesces its own data+FIN before transmitting.
    /// A read buffer larger than the reply must return the bytes, followed by
    /// repeatable clean EOF after quinn has disposed of the receive stream.
    #[test]
    fn quic_stream_preserves_eof_with_the_last_payload() {
        let peer = UdpSocket::bind("127.0.0.1:0").unwrap();
        let remote = peer.local_addr().unwrap();
        let worker = std::thread::spawn(move || echo_server(peer));
        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut cfg = rustls::ClientConfig::builder()
            .with_root_certificates(roots)
            .with_no_client_auth();
        cfg.alpn_protocols = vec![b"hq-29".to_vec()];
        let mut stream =
            QuicStream::new(remote, "quic.test", Arc::new(cfg), transport_config(5, "")).unwrap();
        {
            let mut state = stream.inner.m.lock().unwrap();
            let id = state.id;
            state.q.conn.send_stream(id).write(b"last-payload").unwrap();
            state.q.conn.send_stream(id).finish().unwrap();
            state.fin = true;
            state.q.flush_tx();
        }
        let mut received = [0u8; 64];
        let read = stream.read(&mut received);
        let eof = stream.read(&mut [0u8; 1]);
        let repeated = stream.read(&mut [0u8; 1]);
        {
            let mut state = stream.inner.m.lock().unwrap();
            state
                .q
                .conn
                .close(Instant::now(), VarInt::from_u32(0), Bytes::new());
            state.q.flush_tx();
        }
        worker.join().unwrap();
        assert_eq!(read.unwrap(), 12);
        assert_eq!(&received[..12], b"last-payload");
        assert_eq!(eof.unwrap(), 0);
        assert_eq!(repeated.unwrap(), 0);
    }

    #[test]
    fn quic_finish_distinguishes_clean_peer_stop_from_early_or_error_stop() {
        for (code, reset_reply) in [(7, false), (0, true), (0, false)] {
            let peer = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = peer.local_addr().unwrap();
            let worker = std::thread::spawn(move || {
                echo_server_policy(peer, false, 1, false, Some((code, reset_reply)))
            });
            let mut roots = rustls::RootCertStore::empty();
            roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
            let mut tls = rustls::ClientConfig::builder()
                .with_root_certificates(roots)
                .with_no_client_auth();
            tls.alpn_protocols = vec![b"hq-29".to_vec()];
            let mut q =
                Quic::new(remote, "quic.test", Arc::new(tls), transport_config(5, "")).unwrap();
            let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                q.wait_connected(crate::testscale::dur_secs(5)).unwrap();
                let id = q.open_bidi().unwrap();
                assert_eq!(q.stream_write(id, b"reply").unwrap(), 5);
                let deadline = Instant::now() + crate::testscale::dur_secs(5);
                while !q.stopped.contains(&id) {
                    assert!(
                        Instant::now() < deadline,
                        "peer STOP_SENDING did not arrive"
                    );
                    q.poll_wait(Duration::from_millis(10)).unwrap();
                }
                // No receive completion has been consumed yet: even code0
                // must not turn this early stop into a successful finish.
                assert!(q.stream_finish(id).is_err());
                let mut got = Vec::new();
                loop {
                    let mut bytes = [0; 64];
                    match q.stream_read(id, &mut bytes) {
                        Ok(0) => {
                            assert!(!reset_reply);
                            break;
                        }
                        Ok(n) => got.extend_from_slice(&bytes[..n]),
                        Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                            assert!(Instant::now() < deadline);
                            q.poll_wait(Duration::from_millis(10)).unwrap();
                        }
                        Err(e) => {
                            assert!(reset_reply);
                            assert_eq!(e.kind(), io::ErrorKind::ConnectionReset);
                            break;
                        }
                    }
                }
                if !reset_reply {
                    assert_eq!(got, b"reply");
                }
                let finish = q.stream_finish(id);
                if code == 0 && !reset_reply {
                    finish.expect("clean peer completion must be idempotent");
                } else {
                    assert!(finish.is_err(), "reset or nonzero stop was hidden");
                }
            }));
            q.close_application(0, "finish classification test complete");
            worker.join().unwrap();
            if let Err(error) = result {
                std::panic::resume_unwind(error);
            }
        }
    }

    fn datagram_receive_budget_case(payload_size: usize, rounds: usize) {
        const BUDGET: usize = 2048;
        let peer = UdpSocket::bind("127.0.0.1:0").unwrap();
        let remote = peer.local_addr().unwrap();
        let worker = std::thread::spawn(move || echo_server(peer));
        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut tls = rustls::ClientConfig::builder()
            .with_root_certificates(roots)
            .with_no_client_auth();
        tls.alpn_protocols = vec![b"hq-29".to_vec()];
        let mut transport = transport_config(5, "");
        Arc::get_mut(&mut transport)
            .unwrap()
            .datagram_receive_buffer_size(Some(BUDGET));
        let mut q = Quic::new(remote, "quic.test", Arc::new(tls), transport).unwrap();
        // Always close/join our peer, including a failed regression assertion.
        let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
            q.wait_connected(crate::testscale::dur_secs(5)).unwrap();
            let echo = |q: &mut Quic, bytes: &[u8]| {
                let before = q.conn.stats().frame_rx.datagram;
                q.send_datagram(bytes).unwrap();
                let deadline = Instant::now() + crate::testscale::dur_secs(5);
                // The transport counter confirms arrival without consuming the
                // application queue. Multiple pump calls must preserve its cap.
                while q.conn.stats().frame_rx.datagram == before {
                    assert!(Instant::now() < deadline, "datagram echo did not arrive");
                    q.poll_wait(Duration::from_millis(10)).unwrap();
                }
            };
            for sequence in 0..rounds {
                echo(&mut q, &vec![sequence as u8; payload_size]);
            }
            let mut retained = Vec::new();
            while let Some(bytes) = q.recv_datagram() {
                retained.push(bytes);
            }
            assert!(!retained.is_empty());
            // Charge each Bytes owner even for an empty payload: a byte-only
            // budget would still permit an unbounded number of empty frames.
            let charged = retained.len() * (payload_size + std::mem::size_of::<Bytes>());
            assert!(
                charged <= BUDGET,
                "retained {charged} bytes with budget {BUDGET}"
            );
            assert!(
                retained.len() < rounds,
                "the slow consumer never applied its bound"
            );
            for (offset, bytes) in retained.iter().enumerate() {
                let sequence = rounds - retained.len() + offset;
                assert_eq!(bytes.as_ref(), vec![sequence as u8; payload_size]);
            }
            // A fully drained queue must resume on subsequent events, and
            // consumption before pressure must preserve every payload.
            for sequence in 0..8u8 {
                let payload = vec![sequence; 512];
                echo(&mut q, &payload);
                assert_eq!(q.recv_datagram().unwrap().as_ref(), payload);
                assert!(q.recv_datagram().is_none());
            }
        }));
        q.close_application(0, "datagram receive regression complete");
        worker.join().unwrap();
        if let Err(error) = result {
            std::panic::resume_unwind(error);
        }
    }

    #[test]
    fn quic_datagram_receive_budget_slow_consumer_and_recovery() {
        datagram_receive_budget_case(512, 32);
    }

    #[test]
    fn quic_datagram_receive_budget_empty_payloads_charge_entries() {
        datagram_receive_budget_case(0, 128);
    }

    /// W4-001 hotspot probe: the bench flagged `hy2-quic/up/c8` at ~52 MB/s
    /// burning 600-800 CPU-s/GiB with ~100 MB RSS while every other cell
    /// sits at 1-60. This isolates the loopback QUIC *write* path — echo
    /// server, one bidirectional stream, 256 MiB up, sibling drain — and
    /// reports throughput plus process CPU per GiB. `#[ignore]`d: run with
    /// `cargo test --release quic_upload_probe -- --ignored --nocapture`.
    #[test]
    #[ignore]
    fn quic_upload_probe() {
        let gib: f64 = 4.0 / 1024.0;
        // Toggle between peers by env: default = our echo_server (re-reads
        // live streams now), `PROBE_PEER=go` = the quic-go echo server.
        let go_peer = std::env::var("PROBE_PEER").is_ok_and(|v| v == "go");
        let mut _go_child = None;
        let remote: SocketAddr = if go_peer {
            use std::io::{BufRead, BufReader};
            use std::path::PathBuf;
            use std::process::{Command, Stdio};
            let peer = PathBuf::from(env!("CARGO_MANIFEST_DIR"))
                .join("target")
                .join(if cfg!(windows) {
                    "quicgo-peer.exe"
                } else {
                    "quicgo-peer"
                });
            let mut server = Command::new(&peer)
                .args(["-mode", "server", "-addr", "127.0.0.1:0"])
                .stdout(Stdio::piped())
                .stderr(Stdio::null())
                .spawn()
                .expect("go server spawn");
            let mut line = String::new();
            BufReader::new(server.stdout.take().unwrap())
                .read_line(&mut line)
                .expect("READY");
            let remote = line
                .trim()
                .strip_prefix("READY ")
                .expect("READY line")
                .parse()
                .expect("addr");
            _go_child = Some(server);
            remote
        } else {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            _go_child = None;
            std::thread::spawn(move || echo_server(srv));
            remote
        };

        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut cfg = rustls::ClientConfig::builder()
            .with_root_certificates(Arc::new(roots))
            .with_no_client_auth();
        cfg.alpn_protocols = vec![b"hq-29".to_vec()];

        // Raw `Quic` drive — no `QuicStream::io` wrapper: write until the
        // stream window fills, then `poll_wait` (socket wait + pump) and
        // opportunistically drain the echo so the server's own send window
        // never backs up.
        let mut q = Quic::new(remote, "quic.test", Arc::new(cfg), transport_config(5, ""))
            .expect("connect raw");
        q.wait_connected(Duration::from_secs(10))
            .expect("handshake");
        let id = q.open_bidi().expect("bidi");

        let cpu0 = cpu_ms();
        let t0 = Instant::now();
        let chunk = vec![0xABu8; 32 * 1024];
        let mut sent = 0u64;
        let mut echoed = 0u64;
        let target = (gib * 1024.0 * 1024.0 * 1024.0) as u64;
        let mut buf = vec![0u8; 64 * 1024];
        let mut stalls = 0u64;
        let deadline = Instant::now() + crate::testscale::dur_secs(45 as u64);
        while sent < target && Instant::now() < deadline {
            match q.stream_write(id, &chunk) {
                Ok(n) => sent += n as u64,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    stalls += 1;
                    if stalls <= 20 || stalls % 1000 == 0 {
                        eprintln!("STALL#{stalls} sent={sent} echoed={echoed}");
                    }
                    if let Err(e) = q.poll_wait(Duration::from_millis(50)) {
                        panic!("poll_wait: {e}");
                    }
                }
                Err(e) => panic!("write: {e}"),
            }
            // Drain whatever echo has arrived — bounded, nonblocking read.
            loop {
                match q.stream_read(id, &mut buf) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => echoed += n as u64,
                }
                if echoed >= sent {
                    break;
                }
            }
        }
        let wall = t0.elapsed().as_secs_f64();
        let cpu = (cpu_ms() - cpu0) / 1000.0;
        eprintln!(
            "PROBE up={sent}B echoed={echoed}B stalls={stalls} wall={wall:.2}s mbps={:.1} cpu={cpu:.2}s cpu_per_gib={:.1}",
            sent as f64 * 8.0 / wall / 1e6,
            cpu / gib,
        );
        eprintln!(
            "PROBE-COUNTERS pumps={} rx={} tx={} blocked={}",
            q.probe_pumps, q.probe_rx, q.probe_tx, q.probe_blocked
        );
        drop(q);
        assert!(sent >= target, "upload stalled at {sent}B");
    }

    /// Process CPU seconds so far (kernel + user), Windows.
    #[cfg(windows)]
    fn cpu_ms() -> f64 {
        use windows_sys::Win32::System::Threading::{GetCurrentProcess, GetProcessTimes};
        unsafe {
            let h = GetCurrentProcess();
            let (mut c, mut e, mut k, mut u) = (
                std::mem::zeroed(),
                std::mem::zeroed(),
                std::mem::zeroed(),
                std::mem::zeroed(),
            );
            GetProcessTimes(h, &mut c, &mut e, &mut k, &mut u);
            let t = |f: windows_sys::Win32::Foundation::FILETIME| {
                (f.dwHighDateTime as u64) << 32 | f.dwLowDateTime as u64
            };
            (t(k) + t(u)) as f64 / 10_000.0
        }
    }
    #[cfg(not(windows))]
    fn cpu_ms() -> f64 {
        0.0
    }

    /// Cross-implementation QUIC interop: a quic-go peer subprocess —
    /// an entirely independent QUIC + Go TLS stack — against production
    /// paths both ways: its client against `echo_server`, our `QuicStream`
    /// client against its echo server, a two-connection 0-RTT arm that
    /// must report `Used0RTT` on the resumed connection, its rejection
    /// counterpart (early data unadvertised → `Used0RTT=false`, echo still
    /// lands), a Retry arm (`Endpoint::retry` round-trip), and an ALPN
    /// mismatch arm that must be refused. Skips with a note when the `go`
    /// toolchain or peer source is absent: interop is environment-
    /// dependent by nature.
    #[test]
    fn quicgo_interop() {
        use std::io::{BufRead, BufReader};
        use std::path::PathBuf;
        use std::process::{Command, Stdio};

        let peer_dir = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tests/quicgo");
        let peer_bin = PathBuf::from(env!("CARGO_MANIFEST_DIR"))
            .join("target")
            .join(if cfg!(windows) {
                "quicgo-peer.exe"
            } else {
                "quicgo-peer"
            });
        if !peer_dir.join("main.go").exists() {
            eprintln!("quicgo interop: peer source missing, skipping");
            return;
        }
        if !Command::new("go")
            .arg("version")
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status()
            .map(|s| s.success())
            .unwrap_or(false)
        {
            eprintln!("quicgo interop: `go` toolchain absent, skipping");
            return;
        }
        let st = Command::new("go")
            .arg("build")
            .arg("-o")
            .arg(&peer_bin)
            .arg(".")
            .current_dir(&peer_dir)
            .status()
            .expect("go build");
        assert!(st.success(), "quic-go peer build failed");
        let peer = |args: &[&str]| -> std::process::Output {
            Command::new(&peer_bin)
                .args(args)
                .output()
                .expect("peer spawn")
        };

        // Arm A — quic-go client → production rustls/quinn echo server.
        {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            let t = std::thread::spawn(move || echo_server(srv));
            let addr = remote.to_string();
            let out = peer(&["-mode", "client", "-addr", &addr, "-msg", "quicgo-ping"]);
            let so = String::from_utf8_lossy(&out.stdout);
            let se = String::from_utf8_lossy(&out.stderr);
            assert!(
                out.status.success() && so.contains("CLIENT_OK"),
                "arm A peer failed: {so} {se}"
            );
            t.join().expect("echo server");
        }

        // Arm B — production `QuicStream` client → quic-go echo server.
        {
            let mut server = Command::new(&peer_bin)
                .args(["-mode", "server", "-addr", "127.0.0.1:0"])
                .stdout(Stdio::piped())
                .stderr(Stdio::null())
                .spawn()
                .expect("go server spawn");
            let mut line = String::new();
            BufReader::new(server.stdout.take().unwrap())
                .read_line(&mut line)
                .expect("server READY");
            let remote: SocketAddr = line
                .trim()
                .strip_prefix("READY ")
                .expect("server READY line")
                .parse()
                .expect("server addr");
            let mut roots = rustls::RootCertStore::empty();
            roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
            let mut cfg = rustls::ClientConfig::builder()
                .with_root_certificates(Arc::new(roots))
                .with_no_client_auth();
            cfg.alpn_protocols = vec![b"hq-29".to_vec()];
            let mut s =
                QuicStream::new(remote, "quic.test", Arc::new(cfg), transport_config(5, ""))
                    .expect("connect");
            s.write_all(b"rust-to-go").expect("write");
            let mut got = [0u8; 10];
            s.read_exact(&mut got).expect("echo");
            assert_eq!(&got, b"rust-to-go", "arm B echo differs");
            s.shutdown_write().expect("fin");
            let mut tail = Vec::new();
            let _ = s.read_to_end(&mut tail);
            let _ = server.kill();
            let _ = server.wait();
        }

        // Arm C — quic-go client 0-RTT → rustls/quinn server advertising
        // max_early_data_size: conn-1 warms the Go session cache, conn-2's
        // marker rides the resumed connection's first flight; the peer
        // itself reports `Used0RTT` from its own TLS state.
        {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            let t = std::thread::spawn(move || echo_server_opts(srv, true, 2, false));
            let addr = remote.to_string();
            let out = peer(&["-mode", "client0rtt", "-addr", &addr, "-msg", "0rtt-marker"]);
            let so = String::from_utf8_lossy(&out.stdout);
            let se = String::from_utf8_lossy(&out.stderr);
            assert!(
                out.status.success() && so.contains("USED0RTT=true") && so.contains("ECHO_OK=true"),
                "arm C peer failed: {so} {se}"
            );
            t.join().expect("0rtt echo server");
        }

        // Arm D — 0-RTT rejection interop: the same two-connection flow
        // against a server that never advertises early data. The resumed
        // handshake must still complete; the early stream bytes ride the
        // post-handshake flight instead. Used0RTT must report false.
        {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            let t = std::thread::spawn(move || echo_server_opts(srv, false, 2, false));
            let addr = remote.to_string();
            let out = peer(&[
                "-mode",
                "client0rtt",
                "-addr",
                &addr,
                "-msg",
                "0rtt-denied",
                "-require0rtt=false",
            ]);
            let so = String::from_utf8_lossy(&out.stdout);
            let se = String::from_utf8_lossy(&out.stderr);
            assert!(
                out.status.success()
                    && so.contains("USED0RTT=false")
                    && so.contains("ECHO_OK=true"),
                "arm D peer failed: {so} {se}"
            );
            t.join().expect("rejecting echo server");
        }

        // Arm E — cross-implementation Retry: the endpoint answers the
        // tokenless Initial with a Retry packet; quic-go must verify the
        // integrity tag, resend its Initial with the token (and the
        // server's chosen SCID), then complete the handshake and echo.
        {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            let t = std::thread::spawn(move || echo_server_opts(srv, false, 1, true));
            let addr = remote.to_string();
            let out = peer(&["-mode", "client", "-addr", &addr, "-msg", "retry-ping"]);
            let so = String::from_utf8_lossy(&out.stdout);
            let se = String::from_utf8_lossy(&out.stderr);
            assert!(
                out.status.success() && so.contains("CLIENT_OK"),
                "arm E peer failed: {so} {se}"
            );
            t.join().expect("retry echo server");
        }

        // Arm F — ALPN mismatch: a quic-go client offering only a protocol
        // the server does not list must be rejected during the handshake
        // (no_application_protocol), never negotiated silently.
        {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            let t = std::thread::spawn(move || echo_server_opts(srv, false, 1, false));
            let addr = remote.to_string();
            let out = peer(&["-mode", "clientbadalpn", "-addr", &addr]);
            let so = String::from_utf8_lossy(&out.stdout);
            let se = String::from_utf8_lossy(&out.stderr);
            assert!(
                out.status.success() && so.contains("REJECTED"),
                "arm F peer failed: {so} {se}"
            );
            let _ = t.join();
        }

        // Arm G — RFC 9221 DATAGRAM interop: the peer enables datagrams
        // and sends one frame; the server must route it through
        // `conn.datagrams()` and echo it back inside the same transport
        // parameter contract both sides advertised.
        {
            let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
            let remote = srv.local_addr().unwrap();
            let t = std::thread::spawn(move || echo_server_opts(srv, false, 1, false));
            let addr = remote.to_string();
            let out = peer(&["-mode", "clientdgram", "-addr", &addr, "-msg", "dgram-ping"]);
            let so = String::from_utf8_lossy(&out.stdout);
            let se = String::from_utf8_lossy(&out.stderr);
            assert!(
                out.status.success() && so.contains("DGRAM_OK=true"),
                "arm G peer failed: {so} {se}"
            );
            t.join().expect("dgram echo server");
        }

        // Arm H — true HTTP/3 *layer* interop: the production DoH3 path
        // (`doq::Socket`, QPACK + uni control streams + DATA frames) runs
        // a real `?dns=` GET against quic-go's http3.Server.
        {
            let mut server = Command::new(&peer_bin)
                .args(["-mode", "h3server", "-addr", "127.0.0.1:0"])
                .stdout(Stdio::piped())
                .stderr(Stdio::null())
                .spawn()
                .expect("h3 server spawn");
            let mut line = String::new();
            BufReader::new(server.stdout.take().unwrap())
                .read_line(&mut line)
                .expect("h3 READY");
            let remote: SocketAddr = line
                .trim()
                .strip_prefix("READY ")
                .expect("h3 READY line")
                .parse()
                .expect("h3 addr");
            let mut roots = rustls::RootCertStore::empty();
            roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
            let desc = crate::dns_server::DnsServer::parse("h3://quic.test/dns-query")
                .expect("h3 server desc");
            let mut s = crate::doq::Socket::connect(
                &desc,
                remote,
                Some(Arc::new(roots)),
                Duration::from_secs(15),
            )
            .expect("doh3 connect");
            let q = crate::dns::query(crate::dns::random_id(), "interop.test", 1).expect("query");
            let resp = s.query(&q, Duration::from_secs(15)).expect("doh3 query");
            let parsed = crate::dns::parse(&resp).expect("parse");
            assert_eq!(
                parsed.addresses(),
                vec![std::net::Ipv4Addr::new(93, 184, 216, 34)],
                "arm H answer differs"
            );
            let _ = server.kill();
            let _ = server.wait();
        }
    }

    /// `retarget` is `hopSocket`: the UDP socket is replaced (a new local
    /// port) and handshake retransmits land on the *new* remote.
    #[test]
    fn retarget_swaps_socket_and_remote() {
        let before = UdpSocket::bind("127.0.0.1:0").unwrap();
        let after = UdpSocket::bind("127.0.0.1:0").unwrap();
        for s in [&before, &after] {
            // Nonblocking, not a read timeout: a blocking recv parks the
            // loop for seconds, during which `poll_wait` cannot run and
            // quinn's PTO retransmit is never driven — the packet then
            // arrives after the deadline check and is never observed.
            s.set_nonblocking(true).unwrap();
        }
        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let cfg = rustls::ClientConfig::builder()
            .with_root_certificates(Arc::new(roots))
            .with_no_client_auth();
        let mut q = Quic::new(
            before.local_addr().unwrap(),
            "quic.test",
            Arc::new(cfg),
            transport_config(5, ""),
        )
        .expect("quic");
        let mut buf = [0u8; 2048];
        // The Initial lands on `before` from the first socket's local port.
        // `poll_wait` stays the 200ms pump cadence — only the total budget
        // scales, since a starved scheduler delays quinn's PTO retransmit.
        let mut src_before = None;
        let mut initial = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(4);
        while src_before.is_none() && Instant::now() < deadline {
            q.poll_wait(Duration::from_millis(200)).ok();
            if let Ok((n, src)) = before.recv_from(&mut buf) {
                initial.extend_from_slice(&buf[..n]);
                src_before = Some(src);
            }
        }
        let src_before = src_before.expect("initial never arrived");
        let retired_socket = Arc::downgrade(&q.sock);
        let parked = q.wait_handle();
        q.retarget(after.local_addr().unwrap()).expect("retarget");
        // A park outside the session mutex retains the old socket across
        // a port hop. Its handle cannot be closed/reused under pending I/O.
        assert!(retired_socket.upgrade().is_some());
        assert_eq!(parked.socket.io.local_addr().unwrap(), src_before);
        // Use QUIC-shaped bytes for the raw socket lifetime check. The
        // independent native host control accepts a replayed Initial but
        // drops synthetic text replies after seeing QUIC traffic. These
        // bytes are never fed to the protocol engine.
        before.send_to(&initial, src_before).unwrap();
        let receive_deadline = Instant::now() + crate::testscale::dur_secs(2);
        let n = loop {
            match parked.socket.io.recv(&mut buf) {
                Ok(n) => break n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        Instant::now() < receive_deadline,
                        "retired socket lost its datagram: local={:?} peer={:?} sender={:?}",
                        parked.socket.io.local_addr(),
                        parked.socket.io.peer_addr(),
                        before.local_addr(),
                    );
                    // A timer wake does not promise that the packet arrived.
                    parked.wait(Duration::from_millis(10)).unwrap();
                }
                Err(e) => panic!("retired socket receive: {e}"),
            }
        };
        assert_eq!(&buf[..n], initial);
        drop(parked);
        assert!(retired_socket.upgrade().is_none());
        // A retransmit lands on `after` — and the fresh socket means a new
        // local port (the old socket is still bound during the swap).
        let mut src_after = None;
        let deadline = Instant::now() + crate::testscale::dur_secs(8);
        while src_after.is_none() && Instant::now() < deadline {
            q.poll_wait(Duration::from_millis(200)).ok();
            if let Ok((_, src)) = after.recv_from(&mut buf) {
                src_after = Some(src);
            }
        }
        let src_after = src_after.expect("retransmit never arrived");
        assert_ne!(src_before.port(), src_after.port(), "same socket reused");
        // Nothing more lands on the old remote.
        assert!(before.recv_from(&mut buf).is_err());
    }

    /// `Stream::kill` is a real abort, not a FIN: a sibling parked in a
    /// blocking `read` on the `dup`'d half wakes with ConnectionAborted
    /// inside a bounded window. This is the `d0fc3f51` audit arm —
    /// `closeSocket:` must terminate the whole flow, not ask the peer.
    #[test]
    fn kill_wakes_a_parked_sibling_read() {
        let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
        let remote = srv.local_addr().unwrap();
        let t = std::thread::spawn(move || echo_server(srv));

        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut cfg = rustls::ClientConfig::builder()
            .with_root_certificates(Arc::new(roots))
            .with_no_client_auth();
        cfg.alpn_protocols = vec![b"hq-29".to_vec()];
        let s = QuicStream::new(remote, "quic.test", Arc::new(cfg), transport_config(5, ""))
            .expect("connect");
        let mut rd = s.dup().expect("dup");
        let parked = std::thread::spawn(move || {
            let mut buf = [0u8; 64];
            rd.read(&mut buf)
        });
        // Give the reader a moment to park inside the poll loop before the
        // teardown lands; the flag itself is what must wake it.
        std::thread::sleep(Duration::from_millis(200));
        s.kill().expect("kill");
        let done = parked.join().expect("reader thread");
        match done {
            Err(ref e) if e.kind() == io::ErrorKind::ConnectionAborted => {}
            other => panic!("parked read did not abort: {other:?}"),
        }
        let mut s = s;
        let mut buf = [0u8; 8];
        match s.read(&mut buf) {
            Err(ref e) if e.kind() == io::ErrorKind::ConnectionAborted => {}
            other => panic!("post-kill read did not abort: {other:?}"),
        }
        // No CONNECTION_CLOSE is owed after an abort; the echo server exits
        // on its own 30 s deadline, so joining would just tax the suite.
        drop(t);
    }

    /// `set_nonblocking(true)` reports `WouldBlock` instead of parking on the
    /// socket — the poll relay's precondition.
    #[test]
    fn quic_stream_nonblocking_would_block() {
        let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
        let remote = srv.local_addr().unwrap();
        let t = std::thread::spawn(move || echo_server(srv));

        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut cfg = rustls::ClientConfig::builder()
            .with_root_certificates(Arc::new(roots))
            .with_no_client_auth();
        cfg.alpn_protocols = vec![b"hq-29".to_vec()];
        let mut s = QuicStream::new(remote, "quic.test", Arc::new(cfg), transport_config(5, ""))
            .expect("connect");
        s.set_nonblocking(true).expect("nb");
        assert_eq!(s.read(&mut []).expect("empty read"), 0);
        let mut buf = [0u8; 64];
        // Nothing sent yet — a nonblocking read must not hang.
        match s.read(&mut buf) {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
            other => panic!("expected WouldBlock, got {other:?}"),
        }
        s.write_all(b"after-nb").expect("write");
        let deadline = Instant::now() + crate::testscale::dur_secs(5 as u64);
        loop {
            match s.read(&mut buf) {
                Ok(8) => {
                    assert_eq!(&buf[..8], b"after-nb");
                    break;
                }
                Ok(n) => panic!("echo {n} bytes"),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(Instant::now() < deadline, "echo never arrived");
                    crate::testscale::idle_pause();
                }
                Err(e) => panic!("read: {e}"),
            }
        }
        t.join().expect("server");
    }

    /// Like `echo_server` but reports what the peer did to the accepted
    /// stream: `Some(code)` when `recv_stream` reports a peer reset,
    /// `None` if the stream closed without a reset (FIN/drain/deadline).
    fn reset_probe_server(sock: UdpSocket, report: std::sync::mpsc::Sender<Option<u64>>) {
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
        tls.alpn_protocols = vec![b"hq-29".to_vec(), b"h2".to_vec()];
        let qtls = qp::crypto::rustls::QuicServerConfig::try_from(tls).expect("quic tls");
        let mut scfg = qp::ServerConfig::with_crypto(Arc::new(qtls));
        // keepalive 15s -> advertised idle 30s: the Go peer's "no recent
        // network activity" timeout honours the negotiated minimum, and a
        // starved pump thread under the 70% gate can sit out 10s before it
        // answers the first Initial.
        scfg.transport_config(transport_config(15, ""));
        let mut ep = Endpoint::new(
            Arc::new(EndpointConfig::default()),
            Some(Arc::new(scfg)),
            true,
            None,
        );
        sock.set_nonblocking(true).unwrap();
        let local = sock.local_addr().unwrap().ip();
        let mut conn: Option<(ConnectionHandle, Connection)> = None;
        let mut accepted: Vec<StreamId> = Vec::new();
        let mut rx = vec![0u8; RX_CAP];
        let mut out = Vec::with_capacity(16384);
        let mut tx = Vec::with_capacity(16384);
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
        let moved = std::cell::Cell::new(false);
        while Instant::now() < deadline {
            moved.set(false);
            let now = Instant::now();
            match sock.recv_from(&mut rx) {
                Ok((n, src)) => {
                    moved.set(true);
                    let data = BytesMut::from(&rx[..n]);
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
                        || e.kind() == io::ErrorKind::ConnectionReset => {}
                Err(_) => break,
            }
            if let Some((h, c)) = conn.as_mut() {
                while let Some(ev) = c.poll_endpoint_events() {
                    if let Some(ce) = ep.handle_event(*h, ev) {
                        c.handle_event(ce);
                    }
                }
                if c.poll_timeout().is_some_and(|t| t <= now) {
                    c.handle_timeout(now);
                }
                while let Some(id) = c.streams().accept(Dir::Bi) {
                    accepted.push(id);
                }
                for &id in &accepted {
                    let mut st = c.recv_stream(id);
                    let rd = st.read(true);
                    if let Ok(mut chunks) = rd {
                        loop {
                            match chunks.next(usize::MAX) {
                                Ok(_) => {}
                                Err(qp::ReadError::Reset(code)) => {
                                    let _ = report.send(Some(code.into_inner()));
                                    return;
                                }
                                Err(_) => break,
                            }
                        }
                        let _ = chunks.finalize();
                    }
                }
                while c.poll().is_some() {}
                if c.is_drained() {
                    break;
                }
                tx.clear();
                while let Some(t) = c.poll_transmit(now, 1, &mut tx) {
                    let _ = sock.send_to(&tx[..t.size], t.destination);
                    tx.clear();
                }
            }
            if moved.get() {
                crate::testscale::idle_progress();
            }
            crate::testscale::idle_pause();
        }
        let _ = report.send(None);
    }

    /// `Stream::kill` is not just a local wakeup: the RESET_STREAM it
    /// issues must reach the peer. `d0fc3f51`'s `closeSocket:` aborts on
    /// the wire — this proves the peer observes `ReadError::Reset`.
    #[test]
    fn kill_reaches_the_peer_as_a_wire_reset() {
        let srv = UdpSocket::bind("127.0.0.1:0").unwrap();
        let remote = srv.local_addr().unwrap();
        let (tx_ev, rx_ev) = std::sync::mpsc::channel();
        let t = std::thread::spawn(move || reset_probe_server(srv, tx_ev));

        let mut roots = rustls::RootCertStore::empty();
        roots.add(CertificateDer::from(pem_der(CA_PEM))).unwrap();
        let mut cfg = rustls::ClientConfig::builder()
            .with_root_certificates(Arc::new(roots))
            .with_no_client_auth();
        cfg.alpn_protocols = vec![b"hq-29".to_vec()];
        let s = QuicStream::new(remote, "quic.test", Arc::new(cfg), transport_config(5, ""))
            .expect("connect");
        let mut wr = s.dup().expect("dup");
        wr.write_all(b"before-kill").expect("write");
        // Park a reader on the sibling so kill() has to win the lock away
        // from a live operation — the exact contention the bounded retry
        // loop exists for.
        let parked = std::thread::spawn(move || {
            let mut buf = [0u8; 64];
            let mut rd = s;
            let _ = rd.read(&mut buf);
        });
        std::thread::sleep(Duration::from_millis(200));
        wr.kill().expect("kill");
        match rx_ev.recv_timeout(crate::testscale::dur_secs(5 as u64)) {
            Ok(Some(_code)) => {}
            other => panic!("peer never saw the reset: {other:?}"),
        }
        let _ = parked.join();
        let _ = t.join();
    }

    // ---------------------------------------------------------------
    // Wire-level transport-parameter forensics — the client's first
    // Initial is captured off a loopback UDP socket and decrypted with
    // the RFC 9001 §5.2 initial-secret derivation, then its
    // `quic_transport_parameters` TLS extension is parsed by quinn's own
    // `TransportParameters::read`. This asserts the *bytes on the wire*,
    // closing the "no packet capture" gap the Debug-format asserts leave.
    // ---------------------------------------------------------------

    /// HKDF-Expand-Label (`tls13 ` prefix, empty context) under the
    /// negotiated PRF — SHA-256 for AES-128-GCM and ChaCha20, SHA-384 for
    /// AES-256-GCM (RFC 8446 §B.4 ties the hash to the cipher suite).
    fn expand_label(secret: &[u8], label: &[u8], out: &mut [u8], sha384: bool) {
        let mut info = Vec::with_capacity(4 + 6 + label.len());
        info.extend_from_slice(&(out.len() as u16).to_be_bytes());
        info.push((6 + label.len()) as u8);
        info.extend_from_slice(b"tls13 ");
        info.extend_from_slice(label);
        info.push(0);
        if sha384 {
            hkdf::Hkdf::<sha2::Sha384>::from_prk(secret)
                .unwrap()
                .expand(&info, out)
                .unwrap();
        } else {
            hkdf::Hkdf::<sha2::Sha256>::from_prk(secret)
                .unwrap()
                .expand(&info, out)
                .unwrap();
        }
    }

    fn varint(b: &[u8], i: &mut usize) -> Option<u64> {
        let l = 1usize.checked_shl(u32::from(*b.get(*i)? >> 6))?;
        let mut v = u64::from(b[*i] & 0x3f);
        *i += 1;
        for _ in 1..l {
            v = (v << 8) | u64::from(*b.get(*i)?);
            *i += 1;
        }
        Some(v)
    }

    /// The TLS 1.3 cipher suite a negotiated session picked — selects the
    /// packet-protection AEAD, its header-protection cipher, and the HKDF
    /// PRF (RFC 9001 §5.3–5.4; QUIC-TLS §5.4.4 for the ChaCha20 mask).
    /// Initial packets are ALWAYS `Aes128GcmSha256` regardless of what the
    /// handshake later negotiates.
    #[derive(Clone, Copy, Debug)]
    enum PacketSuite {
        Aes128GcmSha256,
        Aes256GcmSha384,
        Chacha20Sha256,
    }

    /// Packet-protection material for one direction of one key space.
    /// `key`/`hp` are 16 bytes for AES-128, 32 for AES-256/ChaCha20.
    struct PacketKeys {
        suite: PacketSuite,
        key: Vec<u8>,
        iv: [u8; 12],
        hp: Vec<u8>,
    }

    impl PacketKeys {
        /// RFC 9001 §5.4 header-protection mask for a 16-byte sample —
        /// AES-ECB encrypt for AES suites, a ChaCha20 keystream block for
        /// ChaCha20 (counter = sample[0..4] LE, nonce = sample[4..16]).
        fn hp_mask(&self, sample: &[u8; 16]) -> [u8; 5] {
            match self.suite {
                PacketSuite::Aes128GcmSha256 | PacketSuite::Aes256GcmSha384 => {
                    use cipher05::{BlockCipherEncrypt, KeyInit};
                    let mut block = cipher05::Block::<aes::Aes128>::default();
                    block.copy_from_slice(sample);
                    if self.hp.len() == 16 {
                        aes::Aes128::new((&self.hp[..]).try_into().unwrap())
                            .encrypt_block(&mut block);
                    } else {
                        aes::Aes256::new((&self.hp[..]).try_into().unwrap())
                            .encrypt_block(&mut block);
                    }
                    block[..5].try_into().unwrap()
                }
                PacketSuite::Chacha20Sha256 => {
                    use chacha20::cipher::{KeyIvInit, StreamCipher, StreamCipherSeek};
                    let counter = u32::from_le_bytes(sample[..4].try_into().unwrap());
                    let mut c = chacha20::ChaCha20::new(
                        (&self.hp[..]).try_into().unwrap(),
                        (&sample[4..16]).try_into().unwrap(),
                    );
                    c.seek(u64::from(counter) * 64);
                    let mut out = [0u8; 5];
                    c.apply_keystream(&mut out);
                    out
                }
            }
        }

        /// Keys for the generation after `self`: fresh `quic key`/`quic iv`
        /// from the `quic ku`-updated secret, but the SAME header-protection
        /// key — wire evidence from quinn-proto shows key update replaces
        /// only `crypto.packet` (`update_keys` swaps just that field), so
        /// HP stays at its first-generation value for the conn's life.
        fn rotated_next(&self, next_secret: &[u8]) -> PacketKeys {
            let mut n = packet_keys(next_secret, self.suite);
            n.hp = self.hp.clone();
            n
        }

        /// AEAD-Open `ct` under the suite's cipher with `nonce`.
        fn decrypt(&self, nonce: &[u8; 12], ct: &[u8], aad: &[u8]) -> Option<Vec<u8>> {
            use aes_gcm::aead::{Aead, KeyInit, Payload};
            let p = Payload { msg: ct, aad };
            match self.suite {
                PacketSuite::Aes128GcmSha256 => aes_gcm::Aes128Gcm::new_from_slice(&self.key)
                    .ok()?
                    .decrypt(aes_gcm::Nonce::from_slice(nonce), p)
                    .ok(),
                PacketSuite::Aes256GcmSha384 => aes_gcm::Aes256Gcm::new_from_slice(&self.key)
                    .ok()?
                    .decrypt(aes_gcm::Nonce::from_slice(nonce), p)
                    .ok(),
                PacketSuite::Chacha20Sha256 => {
                    chacha20poly1305::ChaCha20Poly1305::new_from_slice(&self.key)
                        .ok()?
                        .decrypt(chacha20poly1305::Nonce::from_slice(nonce), p)
                        .ok()
                }
            }
        }
    }

    /// RFC 9001 §6.1 next-generation traffic secret —
    /// `HKDF-Expand-Label(secret, "quic ku", "", Hash.length)` under the
    /// negotiated PRF, the key-update input.
    fn next_secret(secret: &[u8], suite: PacketSuite) -> Vec<u8> {
        let sha384 = matches!(suite, PacketSuite::Aes256GcmSha384);
        let mut next = vec![0u8; secret.len()];
        expand_label(secret, b"quic ku", &mut next, sha384);
        next
    }

    /// HKDF-Expand-Label `quic key`/`quic iv`/`quic hp` from a packet
    /// protection secret — shared by initial and handshake spaces, sized
    /// and PRF'd by `suite`.
    fn packet_keys(secret: &[u8], suite: PacketSuite) -> PacketKeys {
        let (klen, sha384) = match suite {
            PacketSuite::Aes128GcmSha256 => (16, false),
            PacketSuite::Aes256GcmSha384 => (32, true),
            PacketSuite::Chacha20Sha256 => (32, false),
        };
        let mut key = vec![0u8; klen];
        let mut iv = [0u8; 12];
        let mut hp = vec![0u8; klen];
        expand_label(secret, b"quic key", &mut key, sha384);
        expand_label(secret, b"quic iv", &mut iv, sha384);
        expand_label(secret, b"quic hp", &mut hp, sha384);
        PacketKeys { suite, key, iv, hp }
    }

    /// RFC 9001 §5.2 client initial secrets for `dcid`.
    fn initial_secrets(dcid: &[u8]) -> PacketKeys {
        const SALT: [u8; 20] = [
            0x38, 0x76, 0x2c, 0xf7, 0xf5, 0x59, 0x34, 0xb3, 0x4d, 0x17, 0x9a, 0xe6, 0xa4, 0xc8,
            0x0c, 0xad, 0xcc, 0xbb, 0x7f, 0x0a,
        ];
        let (prk, _) = hkdf::Hkdf::<sha2::Sha256>::extract(Some(&SALT), dcid);
        let mut secret = [0u8; 32];
        expand_label(&prk, b"client in", &mut secret, false);
        packet_keys(&secret, PacketSuite::Aes128GcmSha256)
    }

    /// RFC 9001 §5.2 server initial secrets — same salt/DCID-derived PRK,
    /// `server in` label. `odcid` is the client's original DCID, NOT the
    /// DCID field inside the server's Initial (that is the client's SCID).
    fn server_initial_secrets(odcid: &[u8]) -> PacketKeys {
        const SALT: [u8; 20] = [
            0x38, 0x76, 0x2c, 0xf7, 0xf5, 0x59, 0x34, 0xb3, 0x4d, 0x17, 0x9a, 0xe6, 0xa4, 0xc8,
            0x0c, 0xad, 0xcc, 0xbb, 0x7f, 0x0a,
        ];
        let (prk, _) = hkdf::Hkdf::<sha2::Sha256>::extract(Some(&SALT), odcid);
        let mut secret = [0u8; 32];
        expand_label(&prk, b"server in", &mut secret, false);
        packet_keys(&secret, PacketSuite::Aes128GcmSha256)
    }

    /// QUIC varint encoder — minimal-length form.
    fn vint(v: u64) -> Vec<u8> {
        if v < 0x40 {
            vec![v as u8]
        } else if v < 0x4000 {
            vec![0x40 | (v >> 8) as u8, v as u8]
        } else if v < 0x4000_0000 {
            vec![
                0x80 | (v >> 24) as u8,
                (v >> 16) as u8,
                (v >> 8) as u8,
                v as u8,
            ]
        } else {
            let b = v.to_be_bytes();
            let mut o = vec![0xc0 | b[0]];
            o.extend_from_slice(&b[1..]);
            o
        }
    }

    /// A CRYPTO frame carrying `data` at crypto-stream `off`.
    fn crypto_frame(off: u64, data: &[u8]) -> Vec<u8> {
        let mut f = vec![0x06];
        f.extend_from_slice(&vint(off));
        f.extend_from_slice(&vint(data.len() as u64));
        f.extend_from_slice(data);
        f
    }

    /// Build a real encrypted client Initial — the same RFC 9001 key
    /// schedule, AEAD and header protection the decoder strips — carrying
    /// `pt` (frame bytes) under `pn`. Lets tests prove multi-packet paths
    /// with genuinely separate encrypted packets, not re-sliced plaintext.
    fn encrypt_initial(dcid: &[u8], scid: &[u8], version: &[u8; 4], pn: u64, pt: &[u8]) -> Vec<u8> {
        use aes_gcm::aead::{Aead, KeyInit, Payload};
        use cipher05::BlockCipherEncrypt;

        let pk = initial_secrets(dcid);
        let mut iv = pk.iv;
        for k in 0..8 {
            iv[4 + k] ^= (pn >> (8 * (7 - k))) as u8;
        }
        // Unprotected long header: 0xc3 = Initial + 4-byte pn.
        let mut hdr = vec![0xc3u8];
        hdr.extend_from_slice(version);
        hdr.push(dcid.len() as u8);
        hdr.extend_from_slice(dcid);
        hdr.push(scid.len() as u8);
        hdr.extend_from_slice(scid);
        hdr.push(0); // token length
        let ct_len = 4 + pt.len() + 16; // pn + plaintext + tag
        hdr.extend_from_slice(&vint(ct_len as u64));
        let pn_bytes = (pn as u32).to_be_bytes().to_vec();
        let mut aad = hdr.clone();
        aad.extend_from_slice(&pn_bytes);
        let ct = aes_gcm::Aes128Gcm::new_from_slice(&pk.key)
            .unwrap()
            .encrypt(&aes_gcm::Nonce::from(iv), Payload { msg: pt, aad: &aad })
            .unwrap();
        // Header protection — 4-byte pn, so the sample is ct[0..16].
        let mut block = cipher05::Block::<aes::Aes128>::default();
        block.copy_from_slice(&ct[..16]);
        aes::Aes128::new((&pk.hp[..]).try_into().unwrap()).encrypt_block(&mut block);
        let mut dgram = hdr;
        dgram[0] ^= block[0] & 0x0f;
        let mut pnm = pn_bytes;
        for k in 0..4 {
            pnm[k] ^= block[1 + k];
        }
        dgram.extend_from_slice(&pnm);
        dgram.extend_from_slice(&ct);
        dgram
    }

    /// Which endpoint emitted a datagram — selects the initial-secret label
    /// and where the DCID for the PRK comes from. Client Initials key off
    /// the packet's own DCID (post-Retry reissues carry the new one);
    /// server Initials key off the client's ORIGINAL DCID (`odcid`), since
    /// the DCID inside a server Initial is the client's SCID.
    fn dgram_crypto(
        dgram: &[u8],
        odcid: &[u8],
        server_dir: bool,
        hs: Option<&PacketKeys>,
    ) -> Vec<(u8, u64, Vec<u8>)> {
        let mut out = Vec::new();
        let mut init: Option<PacketKeys> = None;
        let mut pos = 0usize;
        while pos + 40 <= dgram.len() {
            let b0 = dgram[pos];
            if b0 & 0x80 == 0 {
                break; // short header — nothing left to parse
            }
            let ptype = (b0 & 0x30) >> 4; // 0=Initial 1=0-RTT 2=Handshake 3=Retry
            let mut i = pos + 5; // type+version
            let Some(&dcil_b) = dgram.get(i) else { break };
            let dcil = dcil_b as usize;
            i += 1;
            let Some(dcid) = dgram.get(i..i + dcil) else {
                break;
            };
            let dcid = dcid.to_vec();
            i += dcil;
            let Some(&scil_b) = dgram.get(i) else { break };
            i += 1;
            let Some(_) = dgram.get(i..i + scil_b as usize) else {
                break;
            };
            i += scil_b as usize;
            match ptype {
                0 | 2 if ptype == 0 || hs.is_some() => {
                    // Initial: token len + token, then Length, then pn+payload.
                    // Handshake: no token — Length directly.
                    if ptype == 0 {
                        let Some(tok) = varint(dgram, &mut i) else {
                            break;
                        };
                        i += tok as usize;
                    }
                    let Some(plen) = varint(dgram, &mut i) else {
                        break;
                    };
                    let plen = plen as usize;
                    let pn_off = i;
                    let end = i + plen;

                    let pk = if ptype == 0 {
                        if init.is_none() {
                            init = Some(if server_dir {
                                server_initial_secrets(odcid)
                            } else {
                                initial_secrets(&dcid)
                            });
                        }
                        init.as_ref().unwrap()
                    } else {
                        hs.unwrap()
                    };

                    // Header protection — the suite's mask cipher over the
                    // 16-byte sample starting 4 bytes into the packet number.
                    let Some(sample) = dgram.get(pn_off + 4..pn_off + 20) else {
                        break;
                    };
                    let mask = pk.hp_mask(sample.try_into().unwrap());
                    let mut hdr = dgram[pos..pn_off].to_vec();
                    hdr[0] ^= mask[0] & 0x0f; // long header: low 4 bits only
                    let pn_len = (hdr[0] & 0x03) as usize + 1;
                    let mut pn = 0u64;
                    for k in 0..pn_len {
                        let Some(&v) = dgram.get(pn_off + k) else {
                            break;
                        };
                        let v = v ^ mask[1 + k];
                        pn = (pn << 8) | u64::from(v);
                        hdr.push(v);
                    }
                    let mut iv = pk.iv;
                    for k in 0..8 {
                        iv[4 + k] ^= (pn >> (8 * (7 - k))) as u8;
                    }
                    let Some(ct) = dgram.get(pn_off + pn_len..end) else {
                        break;
                    };
                    let Some(pt) = pk.decrypt(&iv, ct, &hdr) else {
                        pos = end;
                        continue;
                    };

                    // Collect every CRYPTO fragment — offset-keyed and tagged
                    // by packet type since initial and handshake streams are
                    // independent offset spaces. Frame types we cannot size
                    // end the walk; all RFC 9000 §19 types are skipped so an
                    // ACK leading a server Initial cannot hide its CRYPTO.
                    let mut f = pt.as_slice();
                    while let Some(&ty) = f.first() {
                        if ty == 0x06 {
                            let mut j = 1usize;
                            let Some(off) = varint(f, &mut j) else { break };
                            let Some(n) = varint(f, &mut j) else { break };
                            let n = n as usize;
                            let Some(data) = f.get(j..j + n) else { break };
                            out.push((ptype, off, data.to_vec()));
                            f = &f[j + n..];
                            continue;
                        }
                        let Some(n) = frame_end(f) else { break };
                        f = &f[n..];
                    }
                    pos = end;
                }
                1 | 2 => {
                    // 0-RTT and Handshake long-headers both carry a Length
                    // field — skip by it so a coalesced Initial after them
                    // still decodes. Only Retry/VN lack Length.
                    let Some(plen) = varint(dgram, &mut i) else {
                        break;
                    };
                    pos = i + plen as usize;
                }
                _ => break, // Retry has no Length
            }
        }
        out
    }

    /// Total byte length of the frame at `f[0]` — every RFC 9000 §19 frame
    /// type, so the CRYPTO walk is not derailed by an ACK or a CONNECTION_CLOSE
    /// sitting before the fragment it needs. `None` = unknown/truncated.
    fn frame_end(f: &[u8]) -> Option<usize> {
        let mut j = 0usize;
        let ty = varint(f, &mut j)?;
        match ty {
            0x00 | 0x01 | 0x1e => Some(j), // PADDING / PING / HANDSHAKE_DONE
            0x02 | 0x03 => {
                // ACK: largest, delay, range_count, first_range,
                // then range_count × (gap, range), then ECN counts for 0x03.
                varint(f, &mut j)?;
                varint(f, &mut j)?;
                let ranges = varint(f, &mut j)?;
                varint(f, &mut j)?;
                for _ in 0..ranges {
                    varint(f, &mut j)?;
                    varint(f, &mut j)?;
                }
                if ty == 0x03 {
                    for _ in 0..3 {
                        varint(f, &mut j)?;
                    }
                }
                Some(j)
            }
            0x04 => {
                // RESET_STREAM: id, error, final_size
                for _ in 0..3 {
                    varint(f, &mut j)?;
                }
                Some(j)
            }
            0x05 => {
                varint(f, &mut j)?; // STOP_SENDING: id, error
                varint(f, &mut j)?;
                Some(j)
            }
            0x06 => {
                // CRYPTO — caller needs offset+data, so this only advances.
                varint(f, &mut j)?;
                let n = varint(f, &mut j)? as usize;
                f.get(j..j + n)?;
                Some(j + n)
            }
            0x07 => {
                // NEW_TOKEN: len + token
                let n = varint(f, &mut j)? as usize;
                f.get(j..j + n)?;
                Some(j + n)
            }
            0x08..=0x0f => {
                // STREAM: bit2 OFF, bit1 LEN, bit0 FIN
                varint(f, &mut j)?; // stream id
                if ty & 0x04 != 0 {
                    varint(f, &mut j)?; // offset
                }
                let n = if ty & 0x02 != 0 {
                    varint(f, &mut j)? as usize
                } else {
                    f.len() - j
                };
                f.get(j..j + n)?;
                Some(j + n)
            }
            0x10 | 0x12 | 0x13 | 0x14 | 0x16 | 0x17 | 0x19 => {
                varint(f, &mut j)?;
                Some(j)
            }
            0x11 | 0x15 => {
                varint(f, &mut j)?;
                varint(f, &mut j)?;
                Some(j)
            }
            0x18 => {
                // NEW_CONNECTION_ID: seq, retire, cid_len(1), cid, token(16)
                varint(f, &mut j)?;
                varint(f, &mut j)?;
                let l = *f.get(j)? as usize;
                j += 1;
                f.get(j..j + l + 16)?;
                Some(j + l + 16)
            }
            0x1a | 0x1b => {
                f.get(j..j + 8)?;
                Some(j + 8)
            }
            0x1c => {
                // CONNECTION_CLOSE (transport): err, frame_type, reason_len, reason
                varint(f, &mut j)?;
                varint(f, &mut j)?;
                let n = varint(f, &mut j)? as usize;
                f.get(j..j + n)?;
                Some(j + n)
            }
            0x1d => {
                // CONNECTION_CLOSE (application): err, reason_len, reason
                varint(f, &mut j)?;
                let n = varint(f, &mut j)? as usize;
                f.get(j..j + n)?;
                Some(j + n)
            }
            0x30 => Some(f.len()), // DATAGRAM without LEN runs to the end
            0x31 => {
                let n = varint(f, &mut j)? as usize;
                f.get(j..j + n)?;
                Some(j + n)
            }
            _ => None,
        }
    }

    /// Decode the ACK frame whose type byte is `f[0]` into inclusive
    /// `(lo, hi)` acknowledged packet-number ranges (RFC 9000 §19.3).
    /// `None` = truncated/malformed.
    fn ack_ranges(f: &[u8]) -> Option<Vec<(u64, u64)>> {
        let mut j = 1usize;
        let largest = varint(f, &mut j)?;
        varint(f, &mut j)?; // ACK delay
        let range_count = varint(f, &mut j)?;
        let first_range = varint(f, &mut j)?;
        let mut lo = largest.checked_sub(first_range)?;
        let mut out = vec![(lo, largest)];
        for _ in 0..range_count {
            let gap = varint(f, &mut j)?;
            let len = varint(f, &mut j)?;
            let hi = lo.checked_sub(gap + 2)?;
            lo = hi.checked_sub(len)?;
            out.push((lo, hi));
        }
        Some(out)
    }

    /// Every CRYPTO fragment carried by every Initial packet inside `dgram`,
    /// keyed by crypto-stream offset. Coalesced long-header packets are
    /// walked via their Length fields; undecryptable packet types (Handshake
    /// from the peer's keys, 0-RTT early-data, Retry) are skipped by length —
    /// a client's first flight only ever carries Initials on the wire.
    fn initial_crypto(dgram: &[u8]) -> Vec<(u64, Vec<u8>)> {
        dgram_crypto(dgram, &[], false, None)
            .into_iter()
            .filter(|(t, _, _)| *t == 0)
            .map(|(_, off, data)| (off, data))
            .collect()
    }

    /// RFC 9000 A.3 packet-number reconstruction from `nbits` truncated
    /// bits against the expected (largest-seen + 1) packet number.
    fn reconstruct_pn(truncated: u64, nbits: u32, expected: u64) -> u64 {
        let pn_win = 1u64 << nbits;
        let pn_hwin = pn_win / 2;
        let pn_mask = pn_win - 1;
        let candidate = (expected & !pn_mask) | truncated;
        if candidate + pn_hwin <= expected && candidate < (1 << 62) - pn_win {
            candidate + pn_win
        } else if candidate > expected + pn_hwin && candidate >= pn_win {
            candidate - pn_win
        } else {
            candidate
        }
    }

    /// Decrypt the first 1-RTT (short-header) packet in `dgram`, walking
    /// past any leading coalesced long-header packets via their Length
    /// fields. `dcil` is the destination CID length in this direction —
    /// derivable from the peer's long headers; `expected` is the next
    /// packet number in the 1-RTT space for PN reconstruction. Returns
    /// (packet number, plaintext).
    fn decode_1rtt(
        dgram: &[u8],
        dcil: usize,
        keys: &PacketKeys,
        expected: u64,
    ) -> Option<(u64, Vec<u8>)> {
        let mut pos = 0usize;
        // Coalesced long-header packets precede any short packet — skip
        // them the same way `dgram_crypto` does.
        while pos < dgram.len() && dgram[pos] & 0x80 != 0 {
            let ptype = (dgram[pos] & 0x30) >> 4;
            let mut i = pos + 5;
            let dc = *dgram.get(i)? as usize;
            i += 1 + dc;
            let sc = *dgram.get(i)? as usize;
            i += 1 + sc;
            match ptype {
                0 => {
                    let tok = varint(dgram, &mut i)?;
                    i += tok as usize;
                }
                1 | 2 => {}
                _ => return None, // Retry never coalesces with a short packet
            }
            let plen = varint(dgram, &mut i)? as usize;
            pos = i + plen;
        }
        let b0 = *dgram.get(pos)?;
        if b0 & 0x80 != 0 {
            return None;
        }
        let pn_off = pos + 1 + dcil;
        let sample = dgram.get(pn_off + 4..pn_off + 20)?;
        let mask = keys.hp_mask(sample.try_into().unwrap());
        // Short header unprotects five low bits: 2 reserved + key_phase + pn_len.
        let mut hdr = dgram[pos..pn_off].to_vec();
        hdr[0] = b0 ^ (mask[0] & 0x1f);
        let pn_len = (hdr[0] & 0x03) as usize + 1;
        let mut truncated = 0u64;
        for k in 0..pn_len {
            let v = *dgram.get(pn_off + k)? ^ mask[1 + k];
            truncated = (truncated << 8) | u64::from(v);
            hdr.push(v);
        }
        // The wire carries only `pn_len` low bytes of the packet number.
        // `reconstruct_pn` recovers the full value nearest `expected`; an
        // `expected` of 0 ("any") only reconstructs correctly while the
        // true pn fits inside pn_len*8 bits — beyond that the candidate is
        // off by a multiple of the window, the nonce differs, and AEAD
        // fails. Try the reconstruction first, then nearby window
        // multiples; the AEAD tag itself arbitrates which is right.
        let win = 1u64 << (pn_len * 8);
        let primary = reconstruct_pn(truncated, (pn_len * 8) as u32, expected);
        let mut candidates = vec![primary];
        for k in 1u64..4 {
            if let Some(hi) = primary.checked_add(k * win).filter(|p| *p < (1 << 62)) {
                candidates.push(hi);
            }
            if let Some(lo) = primary.checked_sub(k * win) {
                candidates.push(lo);
            }
        }
        for pn in candidates {
            let mut iv = keys.iv;
            for k in 0..8 {
                iv[4 + k] ^= (pn >> (8 * (7 - k))) as u8;
            }
            if let Some(pt) = keys.decrypt(&iv, dgram.get(pn_off + pn_len..)?, &hdr) {
                return Some((pn, pt));
            }
        }
        None
    }

    /// Decrypt the first 0-RTT (long-header, ptype 1) packet inside
    /// `dgram` using the client early-traffic `keys`. Coalesced
    /// Initials are skipped via their Length fields; long-header packet
    /// numbers are carried in full so no reconstruction is needed.
    /// Returns (packet number, plaintext).
    fn decrypt_0rtt(dgram: &[u8], keys: &PacketKeys) -> Option<(u64, Vec<u8>)> {
        let mut pos = 0usize;
        while pos < dgram.len() && dgram[pos] & 0x80 != 0 {
            let ptype = (dgram[pos] & 0x30) >> 4;
            let mut i = pos + 5;
            let dcil = *dgram.get(i)? as usize;
            i += 1 + dcil;
            let scil = *dgram.get(i)? as usize;
            i += 1 + scil;
            match ptype {
                0 => {
                    let tok = varint(dgram, &mut i)?;
                    i += tok as usize;
                }
                1 | 2 => {}
                _ => return None, // Retry/VN carry no Length
            }
            let plen = varint(dgram, &mut i)? as usize;
            if ptype != 1 {
                pos = i + plen;
                continue;
            }
            let pn_off = i;
            let end = i + plen;
            let sample = dgram.get(pn_off + 4..pn_off + 20)?;
            let mask = keys.hp_mask(sample.try_into().unwrap());
            let mut hdr = dgram[pos..pn_off].to_vec();
            hdr[0] ^= mask[0] & 0x0f; // long header: low 4 bits only
            let pn_len = (hdr[0] & 0x03) as usize + 1;
            let mut pn = 0u64;
            for k in 0..pn_len {
                let v = *dgram.get(pn_off + k)? ^ mask[1 + k];
                pn = (pn << 8) | u64::from(v);
                hdr.push(v);
            }
            let mut iv = keys.iv;
            for k in 0..8 {
                iv[4 + k] ^= (pn >> (8 * (7 - k))) as u8;
            }
            let pt = keys.decrypt(&iv, dgram.get(pn_off + pn_len..end)?, &hdr)?;
            return Some((pn, pt));
        }
        None
    }

    /// SCID inside the LAST server Initial found in `dgrams` — needed
    /// when several connections' flights share one capture list (each
    /// connection's server Initial is also the DCID of its client→server
    /// 1-RTT packets).
    fn last_initial_scid(dgrams: &[Vec<u8>]) -> Option<Vec<u8>> {
        dgrams.iter().rev().find_map(|d| {
            if d[0] & 0x80 == 0 || (d[0] & 0x30) >> 4 != 0 {
                return None;
            }
            let mut i = 5usize;
            let dcil = d[i] as usize;
            i += 1 + dcil;
            let scil = *d.get(i)? as usize;
            i += 1;
            d.get(i..i + scil).map(|s| s.to_vec())
        })
    }

    /// Payload bytes of every STREAM frame inside decrypted packet
    /// plaintext `pt`; non-STREAM frames are walked by `frame_end`.
    fn stream_payloads(pt: &[u8]) -> Vec<Vec<u8>> {
        let mut out = Vec::new();
        let mut f = pt;
        while let Some(&ty) = f.first() {
            if (0x08..=0x0f).contains(&ty) {
                let mut j = 1usize;
                let Some(_) = varint(f, &mut j) else { break }; // stream id
                if ty & 0x04 != 0 {
                    let Some(_) = varint(f, &mut j) else { break }; // offset
                }
                let n = if ty & 0x02 != 0 {
                    let Some(v) = varint(f, &mut j) else { break };
                    v as usize
                } else {
                    f.len() - j
                };
                let Some(data) = f.get(j..j + n) else { break };
                out.push(data.to_vec());
                f = &f[j + n..];
                continue;
            }
            let Some(n) = frame_end(f) else { break };
            f = &f[n..];
        }
        out
    }

    /// Frame-type varint of every frame inside decrypted plaintext `pt`;
    /// `frame_end` supplies the per-type lengths. Unknown/truncated tails
    /// end the walk.
    fn frame_types(pt: &[u8]) -> Vec<u64> {
        let mut out = Vec::new();
        let mut f = pt;
        while !f.is_empty() {
            let mut j = 0usize;
            let Some(ty) = varint(f, &mut j) else { break };
            out.push(ty);
            let Some(n) = frame_end(f) else { break };
            f = &f[n..];
        }
        out
    }

    /// Reassemble offset-keyed CRYPTO fragments into the contiguous prefix of
    /// the crypto stream. Overlapping (retransmitted) fragments are trimmed;
    /// the stream stops at the first gap.
    fn reassemble(frags: &[(u64, Vec<u8>)]) -> Vec<u8> {
        let mut s: Vec<&(u64, Vec<u8>)> = frags.iter().collect();
        s.sort_by_key(|f| f.0);
        let mut buf = Vec::new();
        let mut covered = 0u64;
        for (off, data) in s {
            if *off > covered {
                break;
            }
            let skip = (covered - off) as usize;
            if skip < data.len() {
                buf.extend_from_slice(&data[skip..]);
                covered += (data.len() - skip) as u64;
            }
        }
        buf
    }

    /// Parse the transport parameters out of a ClientHello body.
    fn ch_transport_params(ch: &[u8]) -> Option<qp::transport_parameters::TransportParameters> {
        // Skip legacy_version(2) random(32) sid(<256) ciphers(2n) comps(n).
        let mut p = 34usize;
        p += 1 + *ch.get(p)? as usize;
        let csl = ((ch[p] as usize) << 8) | ch[p + 1] as usize;
        p += 2 + csl;
        p += 1 + *ch.get(p)? as usize;
        let ext_total = ((ch[p] as usize) << 8) | ch[p + 1] as usize;
        p += 2;
        let end = p + ext_total;
        while p + 4 <= end {
            let ty = ((ch[p] as usize) << 8) | ch[p + 1] as usize;
            let n = ((ch[p + 2] as usize) << 8) | ch[p + 3] as usize;
            p += 4;
            if ty == 0x39 {
                let mut blob = ch.get(p..p + n)?;
                return qp::transport_parameters::TransportParameters::read(
                    qp::Side::Server,
                    &mut blob,
                )
                .ok();
            }
            p += n;
        }
        None
    }

    /// Walk TLS handshake messages in the server's reassembled handshake
    /// crypto stream until EncryptedExtensions (0x08) yields the server's
    /// transport parameters — the peer-side answer to `tp_from_crypto`.
    fn ee_transport_params(stream: &[u8]) -> Option<qp::transport_parameters::TransportParameters> {
        let mut p = 0usize;
        while p + 4 <= stream.len() {
            let ty = stream[p];
            let l = ((stream[p + 1] as usize) << 16)
                | ((stream[p + 2] as usize) << 8)
                | stream[p + 3] as usize;
            let body = stream.get(p + 4..p + 4 + l)?;
            if ty == 0x08 {
                if body.len() < 2 {
                    return None;
                }
                let total = ((body[0] as usize) << 8) | body[1] as usize;
                let mut q = 2usize;
                let end = q + total;
                while q + 4 <= end {
                    let ety = ((body[q] as usize) << 8) | body[q + 1] as usize;
                    let n = ((body[q + 2] as usize) << 8) | body[q + 3] as usize;
                    q += 4;
                    if ety == 0x39 {
                        let mut blob = body.get(q..q + n)?;
                        return qp::transport_parameters::TransportParameters::read(
                            qp::Side::Client,
                            &mut blob,
                        )
                        .ok();
                    }
                    q += n;
                }
                return None;
            }
            p += 4 + l;
        }
        None
    }

    /// rustls `KeyLog` collecting labeled secrets — the same material
    /// SSLKEYLOGFILE captures, kept in memory for the wire tests.
    #[derive(Debug, Default)]
    struct Keylog(std::sync::Mutex<Vec<(String, Vec<u8>)>>);

    impl rustls::KeyLog for Keylog {
        fn log(&self, label: &str, _client_random: &[u8], secret: &[u8]) {
            self.0
                .lock()
                .unwrap()
                .push((label.to_string(), secret.to_vec()));
        }
    }

    impl Keylog {
        fn get(&self, label: &str) -> Option<Vec<u8>> {
            self.0
                .lock()
                .unwrap()
                .iter()
                .find(|(l, _)| l == label)
                .map(|(_, s)| s.clone())
        }

        /// Every secret logged under `label`, in log order — needed when
        /// two connections share one `ClientConfig.key_log`.
        fn get_all(&self, label: &str) -> Vec<Vec<u8>> {
            self.0
                .lock()
                .unwrap()
                .iter()
                .filter(|(l, _)| l == label)
                .map(|(_, s)| s.clone())
                .collect()
        }
    }

    /// Walk TLS handshake messages in the reassembled crypto stream until a
    /// ClientHello yields transport parameters.
    fn tp_from_crypto(crypto: &[u8]) -> Option<qp::transport_parameters::TransportParameters> {
        let mut p = 0usize;
        while p + 4 <= crypto.len() {
            let ty = crypto[p];
            let l = ((crypto[p + 1] as usize) << 16)
                | ((crypto[p + 2] as usize) << 8)
                | crypto[p + 3] as usize;
            let body = crypto.get(p + 4..p + 4 + l)?; // incomplete tail -> None
            if ty == 0x01 {
                return ch_transport_params(body);
            }
            p += 4 + l;
        }
        None
    }

    /// Decrypt every Initial in `dgram`, reassemble the crypto stream, and
    /// return the transport parameters the `quic_transport_parameters` TLS
    /// extension (0x39) carries.
    fn initial_transport_params(
        dgram: &[u8],
    ) -> Option<qp::transport_parameters::TransportParameters> {
        tp_from_crypto(&reassemble(&initial_crypto(dgram)))
    }

    /// The advertised TPs of all four session classes — captured off the
    /// wire, not from `TransportConfig` Debug. Asserts the IDA-decoded
    /// constants land in the Initial the peer actually sees.
    #[test]
    fn wire_transport_params_are_the_session_classs() {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        sock.set_read_timeout(Some(crate::testscale::dur_ms(250 as u64)))
            .unwrap();
        let remote = sock.local_addr().unwrap();
        // Accumulate CRYPTO fragments across every datagram the client emits
        // (first flight + any retransmissions) until the ClientHello parses —
        // reassembly is exercised by the stream, not by a single packet.
        let capture = |tp: Arc<TransportConfig>, mtu: u16| {
            let mut tls = crate::tls::insecure_config();
            tls.alpn_protocols = vec![b"h3".to_vec()];
            let _q = Quic::new_mtu(remote, "quic.test", Arc::new(tls), tp, mtu).unwrap();
            let mut frags: Vec<(u64, Vec<u8>)> = Vec::new();
            let mut buf = [0u8; 4096];
            let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
            loop {
                match sock.recv(&mut buf) {
                    Ok(n) => {
                        frags.extend(initial_crypto(&buf[..n]));
                        if let Some(t) = tp_from_crypto(&reassemble(&frags)) {
                            break t;
                        }
                    }
                    Err(e)
                        if matches!(
                            e.kind(),
                            std::io::ErrorKind::WouldBlock | std::io::ErrorKind::TimedOut
                        ) => {}
                    Err(e) => panic!("recv: {e}"),
                }
                assert!(
                    std::time::Instant::now() < deadline,
                    "no complete ClientHello"
                );
            }
        };
        let dbg = |t: qp::transport_parameters::TransportParameters| format!("{t:?}");

        let d = dbg(capture(transport_config_hysteria(30, "", 1252), 1252));
        for want in [
            "initial_max_stream_data_bidi_local: 8388608",
            "initial_max_data: 20971520",
            "initial_max_streams_bidi: 1024",
            "initial_max_streams_uni: 100",
            "max_udp_payload_size: 1252",
            "max_datagram_frame_size: Some(1232)",
            "ack_delay_exponent: 3",
            "max_ack_delay: 25",
            "active_connection_id_limit: 5",
        ] {
            assert!(d.contains(want), "{want} not in {d}");
        }

        let d = dbg(capture(transport_config_h3(30, ""), 1200));
        for want in [
            "initial_max_stream_data_bidi_local: 131072",
            "initial_max_data: 131072",
            "initial_max_streams_bidi: 1024",
            "initial_max_streams_uni: 20",
            "max_udp_payload_size: 1200",
            "max_datagram_frame_size: Some(65535)",
        ] {
            assert!(d.contains(want), "{want} not in {d}");
        }

        let d = dbg(capture(transport_config_quicsocket(30, ""), 1200));
        for want in [
            "initial_max_stream_data_bidi_local: 131072",
            "initial_max_streams_bidi: 128",
            "initial_max_streams_uni: 0",
            "max_datagram_frame_size: None",
        ] {
            assert!(d.contains(want), "{want} not in {d}");
        }

        let d = dbg(capture(transport_config(30, ""), 1200));
        for want in [
            "initial_max_stream_data_bidi_local: 131072",
            "initial_max_data: 67108864",
            "initial_max_streams_bidi: 100",
            "initial_max_streams_uni: 100",
            "max_udp_payload_size: 1200",
        ] {
            assert!(d.contains(want), "{want} not in {d}");
        }
    }

    /// The crypto-stream reassembler must produce the same ClientHello —
    /// and therefore the same transport parameters — regardless of how the
    /// wire bytes were chopped into CRYPTO frames. Real captured fragments
    /// are split mid-ClientHello, delivered out of order, and overlapped
    /// (as retransmissions produce); the decode must be identical.
    #[test]
    fn wire_tp_crypto_reassembly_from_split_fragments() {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        sock.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let remote = sock.local_addr().unwrap();
        let mut tls = crate::tls::insecure_config();
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let _q = Quic::new_mtu(
            remote,
            "quic.test",
            Arc::new(tls),
            transport_config_h3(30, ""),
            1200,
        )
        .unwrap();
        let mut buf = [0u8; 4096];
        let n = sock.recv(&mut buf).expect("initial datagram");

        let frags = initial_crypto(&buf[..n]);
        assert!(!frags.is_empty(), "no CRYPTO frames decoded");
        let full = reassemble(&frags);
        let baseline = format!("{:?}", tp_from_crypto(&full).expect("baseline decode"));

        // Split the real crypto stream at points inside the ClientHello and
        // feed the reassembler out of order — identical decode required.
        for k in [1usize, 7, full.len() / 2, full.len() - 1] {
            let two = [(k as u64, full[k..].to_vec()), (0, full[..k].to_vec())];
            assert_eq!(
                format!(
                    "{:?}",
                    tp_from_crypto(&reassemble(&two)).expect("split decode")
                ),
                baseline,
                "split at {k}"
            );
        }

        // Overlapping fragments (retransmission shape): the tail fragment
        // starts before the first fragment ends.
        let mid = full.len() / 2;
        let overlap = [
            (0, full[..mid + 10].to_vec()),
            ((mid) as u64, full[mid..].to_vec()),
        ];
        assert_eq!(
            format!(
                "{:?}",
                tp_from_crypto(&reassemble(&overlap)).expect("overlap decode")
            ),
            baseline,
        );

        // A gap must stop the stream — a fragment missing the ClientHello
        // head yields no decode, never a corrupt parse.
        let gapped = [(4u64, full[4..].to_vec())];
        assert!(tp_from_crypto(&reassemble(&gapped)).is_none());
    }

    /// A coalesced 0-RTT long-header must be skipped by its Length field so
    /// an Initial after it still decodes — and any truncation must return
    /// cleanly, never panic.
    #[test]
    fn wire_tp_decode_survives_coalesced_0rtt_and_truncation() {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        sock.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let remote = sock.local_addr().unwrap();
        let mut tls = crate::tls::insecure_config();
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let _q = Quic::new_mtu(
            remote,
            "quic.test",
            Arc::new(tls),
            transport_config_h3(30, ""),
            1200,
        )
        .unwrap();
        let mut buf = [0u8; 4096];
        let n = sock.recv(&mut buf).expect("initial datagram");
        let real = &buf[..n];
        let baseline = format!(
            "{:?}",
            initial_transport_params(real).expect("baseline decode")
        );

        // Reuse the real Initial's version + CIDs for a synthetic 0-RTT
        // packet: [0xd0][ver(4)][dcil][dcid][scil][scid][varint len][payload].
        let version = &real[1..5];
        let dcil = real[5] as usize;
        let dcid = &real[6..6 + dcil];
        let scil = real[6 + dcil] as usize;
        let scid = &real[7 + dcil..7 + dcil + scil];
        let mut zrtt = Vec::new();
        zrtt.push(0xd0); // long header, ptype 1 (0-RTT)
        zrtt.extend_from_slice(version);
        zrtt.push(dcil as u8);
        zrtt.extend_from_slice(dcid);
        zrtt.push(scil as u8);
        zrtt.extend_from_slice(scid);
        let plen = 4 + 100usize; // 4-byte pn + 100 payload bytes
        zrtt.push(0x40 | ((plen >> 8) & 0x3f) as u8); // 2-byte varint Length
        zrtt.push((plen & 0xff) as u8);
        zrtt.resize(zrtt.len() + plen, 0);

        // 0-RTT coalesced BEFORE the Initial — the Length skip must land on it.
        let mut first = zrtt.clone();
        first.extend_from_slice(real);
        assert_eq!(
            format!(
                "{:?}",
                initial_transport_params(&first).expect("0rtt-first decode")
            ),
            baseline,
        );

        // 0-RTT after the Initial — still terminates cleanly.
        let mut last = real.to_vec();
        last.extend_from_slice(&zrtt);
        assert_eq!(
            format!(
                "{:?}",
                initial_transport_params(&last).expect("0rtt-last decode")
            ),
            baseline,
        );

        // Every truncation of the coalesced datagram must return without
        // panic — inside a varint, inside header-protection sample range,
        // or mid-payload.
        for cut in [1usize, 6, 10, 30, first.len() / 2, first.len() - 1] {
            let _ = initial_crypto(&first[..cut.min(first.len())]);
        }

        // A declared Length that overruns the datagram must not panic.
        let mut overrun = zrtt.clone();
        let li = 1 + 4 + 1 + dcil + 1 + scil; // offset of the Length varint
        overrun[li] = 0x40 | 0x3f; // claim ~16 KiB
        overrun[li + 1] = 0xff;
        let _ = initial_crypto(&overrun);
    }

    /// Multi-packet CRYPTO reassembly proven on genuinely separate
    /// encrypted Initials — not re-sliced plaintext. The real captured
    /// crypto stream is split mid-ClientHello, each half sealed in its own
    /// Initial (its own pn, its own AEAD tag, its own header-protection
    /// mask), and the second datagram is fed first. A third arm re-keys
    /// the second Initial under a different DCID — the post-Retry shape,
    /// where the client reissues its Initial with the server's SCID —
    /// proving secrets re-derive per datagram.
    #[test]
    fn wire_tp_reassembles_across_separately_encrypted_initials() {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        sock.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let remote = sock.local_addr().unwrap();
        let mut tls = crate::tls::insecure_config();
        tls.alpn_protocols = vec![b"h3".to_vec()];
        let _q = Quic::new_mtu(
            remote,
            "quic.test",
            Arc::new(tls),
            transport_config_h3(30, ""),
            1200,
        )
        .unwrap();
        let mut buf = [0u8; 4096];
        let n = sock.recv(&mut buf).expect("initial datagram");
        let real = &buf[..n];
        let full = reassemble(&initial_crypto(real));
        let baseline = format!("{:?}", tp_from_crypto(&full).expect("baseline"));
        let version: [u8; 4] = real[1..5].try_into().unwrap();
        let dcil = real[5] as usize;
        let scil = real[6 + dcil] as usize;
        let scid = &real[7 + dcil..7 + dcil + scil];

        // Split mid-ClientHello into two CRYPTO fragments, each sealed in
        // its own encrypted Initial under a fresh DCID — the shape a
        // Retry-reissued flight produces.
        let mid = full.len() / 2;
        let new_dcid = [0x5au8; 8];
        let d1 = encrypt_initial(&new_dcid, scid, &version, 0, &crypto_frame(0, &full[..mid]));
        let d2 = encrypt_initial(
            &new_dcid,
            scid,
            &version,
            1,
            &crypto_frame(mid as u64, &full[mid..]),
        );

        // Second packet arrives first — out-of-order across datagrams.
        let mut frags = initial_crypto(&d2);
        frags.extend(initial_crypto(&d1));
        assert_eq!(
            format!(
                "{:?}",
                tp_from_crypto(&reassemble(&frags)).expect("two-packet")
            ),
            baseline,
        );

        // Each fragment alone is an incomplete stream — no partial decode.
        assert!(tp_from_crypto(&reassemble(&initial_crypto(&d2))).is_none());
        // First fragment alone does decode (its CH head is complete enough
        // that the TP extension may already be present) — no assertion on
        // completeness, only that parsing never corrupts.
        let _ = tp_from_crypto(&reassemble(&initial_crypto(&d1)));

        // Post-Retry: a second flight under yet another DCID still decodes
        // because secrets derive from each datagram's own DCID.
        let retry_dcid = [0x9cu8; 8];
        let d3 = encrypt_initial(&retry_dcid, scid, &version, 0, &crypto_frame(0, &full));
        assert_eq!(
            format!(
                "{:?}",
                tp_from_crypto(&reassemble(&initial_crypto(&d3))).expect("post-retry")
            ),
            baseline,
        );
    }

    /// The peer side of the wire: drive a real client↔server handshake fully
    /// in-process, capture every datagram both ways, then decrypt the
    /// server's Initial (`server in` secrets off the client's original DCID)
    /// and its Handshake packets (keylog-supplied traffic secrets). Asserts
    /// the server Initial carries a ServerHello and that the
    /// EncryptedExtensions `quic_transport_parameters` extension decodes to
    /// exactly the transport config handed to the server — under EACH of the
    /// three TLS 1.3 packet-protection suites QUIC permits. With `retry`,
    /// the first client Initial is bounced through a real server Retry so
    /// the post-Retry flight (new DCID, token, rederived initial secrets)
    /// is exercised on genuine wire bytes.
    fn server_flight_case(suite: rustls::CipherSuite, psuite: PacketSuite, retry: bool) {
        let client_addr: SocketAddr = "127.0.0.1:55555".parse().unwrap();
        let server_addr: SocketAddr = "127.0.0.1:4433".parse().unwrap();

        // Client endpoint with a collecting KeyLog. The target suite leads
        // the offer (server honors client order); AES-128 must also be
        // present — QUIC Initial protection always uses it.
        let kl = Arc::new(Keylog::default());
        let mut tls = crate::tls::insecure_config_suites(&[
            suite,
            rustls::CipherSuite::TLS13_AES_128_GCM_SHA256,
        ]);
        tls.key_log = kl.clone();
        tls.alpn_protocols = vec![b"hq-29".to_vec()];
        let qtls = qp::crypto::rustls::QuicClientConfig::try_from(tls).unwrap();
        let mut ccfg = ClientConfig::new(Arc::new(qtls));
        ccfg.transport_config(transport_config_h3(30, ""));
        let mut cep = Endpoint::new(Arc::new(EndpointConfig::default()), None, false, None);
        let (_ch, mut cconn) = cep
            .connect(Instant::now(), ccfg, server_addr, "quic.test")
            .unwrap();

        // Server endpoint — echo_server's config minus the socket. The
        // chain is inflated with repeated CA entries (~3.6KB of DER) so
        // the Certificate handshake message can no longer fit inside a
        // single packet: the server's Handshake-space CRYPTO stream must
        // fragment across multiple packets and datagrams on the wire —
        // the real multi-packet reassembly evidence. The insecure client
        // never validates the chain.
        let ca = CertificateDer::from(pem_der(CA_PEM));
        let mut chain = vec![CertificateDer::from(pem_der(LEAF_PEM))];
        for _ in 0..8 {
            chain.push(ca.clone());
        }
        let mut stls = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                chain,
                PrivateKeyDer::try_from(pem_der(KEY_PEM)).expect("key"),
            )
            .expect("server tls");
        stls.alpn_protocols = vec![b"hq-29".to_vec()];
        let qstls = qp::crypto::rustls::QuicServerConfig::try_from(stls).unwrap();
        let mut scfg = qp::ServerConfig::with_crypto(Arc::new(qstls));
        scfg.transport_config(transport_config(5, ""));
        let mut sep_cfg = EndpointConfig::default();
        sep_cfg.max_udp_payload_size(1200).unwrap();
        let mut sep = Endpoint::new(Arc::new(sep_cfg), Some(Arc::new(scfg)), true, None);

        let mut sconn: Option<(ConnectionHandle, Connection)> = None;
        let mut client_dgrams: Vec<Vec<u8>> = Vec::new();
        let mut server_dgrams: Vec<Vec<u8>> = Vec::new();
        let mut out = Vec::with_capacity(16384);
        let mut tx = Vec::with_capacity(16384);
        let mut retried = false;
        let mut now = Instant::now();
        let mut srv_kicked = false;
        let mut held: Option<Vec<u8>> = None;
        let mut held_armed = false;
        let mut held_pn = 0u64;
        let mut held_late = false;
        let mut dropped_pn: Option<u64> = None;
        let mut stale: Option<Vec<u8>> = None;
        let mut stale_pn = 0u64;
        let mut stale_delivered = false;
        let mut held_exp: Option<Vec<u8>> = None;
        let mut exp_pn = 0u64;
        let mut exp_after: Option<Instant> = None;
        let mut exp_delivered = false;
        // Exact key-discard-boundary arm: `bd` holds gen-1 probes that are
        // delivered one per real server-timer deadline once gen-2 is live,
        // bracketing the 3×PTO discard instant instead of sampling a
        // single coarse point. `bd_times` records each delivery instant;
        // `bd_armed` is the instant client gen-2 first hit the wire.
        let mut bd: Vec<(u64, Vec<u8>)> = Vec::new();
        let mut bd_times: Vec<Instant> = Vec::new();
        let mut bd_idx = 0usize;
        let mut bd_due: Option<Instant> = None;
        let mut bd_armed: Option<Instant> = None;
        for _ in 0..6000 {
            // Drain client transmits into the server endpoint.
            loop {
                tx.clear();
                let Some(t) = cconn.poll_transmit(now, 1, &mut tx) else {
                    break;
                };
                let dgram = tx[..t.size].to_vec();
                client_dgrams.push(dgram.clone());
                // Withhold the FIRST client packet that opens under the
                // gen-1 rotated keys (delivered only once gen-2 traffic is
                // live → server's `prev_crypto` reordered-decode path),
                // and DROP the second outright — a real loss whose pn gap
                // must persist in the server's wire ACK ranges forever.
                let gen1_pn = srv_kicked
                    .then(|| {
                        kl.get("CLIENT_TRAFFIC_SECRET_0").and_then(|s| {
                            let k = packet_keys(&s, psuite).rotated_next(&next_secret(&s, psuite));
                            decode_1rtt(
                                &dgram,
                                server_scid_of(&server_dgrams).len(),
                                &k,
                                client_dgrams.len() as u64,
                            )
                            .map(|(pn, _)| pn)
                        })
                    })
                    .flatten();
                if let Some(pn) = gen1_pn {
                    if !held_armed {
                        held_armed = true;
                        held_pn = pn;
                        held = Some(dgram);
                        continue;
                    }
                    if dropped_pn.is_none() {
                        dropped_pn = Some(pn);
                        continue;
                    }
                    // Withhold a THIRD gen-1 packet for the key-discard
                    // TIMER arm: it is delivered while gen-1 is still
                    // the server's `prev_crypto` generation — but only
                    // after 3×PTO has elapsed, so the timer (not the
                    // generation distance) is what kills it.
                    if held_exp.is_none() && !exp_delivered {
                        exp_pn = pn;
                        held_exp = Some(dgram);
                        continue;
                    }
                    // Fill the boundary-probe set: eight further gen-1
                    // packets, each delivered later at a real server-timer
                    // deadline so the first drop brackets the discard.
                    if bd.len() < 8 {
                        bd.push((pn, dgram));
                        continue;
                    }
                }
                // Withhold the first gen-2 client packet too: delivered
                // only once gen-4 traffic is live, when the server's
                // gen-2 keys are gone even from its `prev_crypto` slot —
                // an undecryptable stale packet that must be silently
                // dropped (never enters the pn space, never ACKed).
                let gen2_pn = srv_kicked
                    .then(|| {
                        kl.get("CLIENT_TRAFFIC_SECRET_0").and_then(|s| {
                            let n1 = next_secret(&s, psuite);
                            let k = packet_keys(&s, psuite).rotated_next(&next_secret(&n1, psuite));
                            decode_1rtt(
                                &dgram,
                                server_scid_of(&server_dgrams).len(),
                                &k,
                                client_dgrams.len() as u64,
                            )
                            .map(|(pn, _)| pn)
                        })
                    })
                    .flatten();
                if let Some(pn) = gen2_pn {
                    if stale.is_none() && !stale_delivered {
                        stale_pn = pn;
                        stale = Some(dgram);
                        continue;
                    }
                }
                out.clear();
                match sep.handle(
                    now,
                    client_addr,
                    Some(server_addr.ip()),
                    None,
                    BytesMut::from(&dgram[..]),
                    &mut out,
                ) {
                    Some(DatagramEvent::NewConnection(inc)) => {
                        out.clear();
                        if retry && !retried {
                            retried = true;
                            // Bounce the first Initial with a real Retry —
                            // the client must reissue under the Retry's SCID
                            // with the token attached.
                            let t = sep.retry(inc, &mut out).expect("retry the first Initial");
                            let rdg = out[..t.size].to_vec();
                            server_dgrams.push(rdg.clone());
                            let mut sink = Vec::new();
                            if let Some(DatagramEvent::ConnectionEvent(_, ev)) = cep.handle(
                                now,
                                server_addr,
                                Some(client_addr.ip()),
                                None,
                                BytesMut::from(&rdg[..]),
                                &mut sink,
                            ) {
                                cconn.handle_event(ev);
                            }
                            continue;
                        }
                        match sep.accept(inc, now, &mut out, None) {
                            Ok(c) => sconn = Some(c),
                            Err(e) => {
                                if let Some(t) = e.response {
                                    server_dgrams.push(out[..t.size].to_vec());
                                }
                            }
                        }
                    }
                    Some(DatagramEvent::ConnectionEvent(_, ev)) => {
                        if let Some((_, c)) = sconn.as_mut() {
                            c.handle_event(ev);
                        }
                    }
                    Some(DatagramEvent::Response(t)) => {
                        server_dgrams.push(out[..t.size].to_vec());
                    }
                    None => {}
                }
            }
            // Server endpoint events and transmits back into the client.
            if let Some((h, c)) = sconn.as_mut() {
                while let Some(ev) = c.poll_endpoint_events() {
                    if let Some(ce) = sep.handle_event(*h, ev) {
                        c.handle_event(ce);
                    }
                }
                loop {
                    tx.clear();
                    let Some(t) = c.poll_transmit(now, 1, &mut tx) else {
                        break;
                    };
                    let dgram = tx[..t.size].to_vec();
                    server_dgrams.push(dgram.clone());
                    out.clear();
                    if let Some(DatagramEvent::ConnectionEvent(_, ev)) = cep.handle(
                        now,
                        server_addr,
                        Some(client_addr.ip()),
                        None,
                        BytesMut::from(&dgram[..]),
                        &mut out,
                    ) {
                        cconn.handle_event(ev);
                    }
                }
            }
            while let Some(ev) = cconn.poll_endpoint_events() {
                if let Some(ce) = cep.handle_event(_ch, ev) {
                    cconn.handle_event(ce);
                }
            }
            if cconn.poll_timeout().is_some_and(|t| t <= now) {
                cconn.handle_timeout(now);
            }
            if let Some((_, c)) = sconn.as_mut() {
                if c.poll_timeout().is_some_and(|t| t <= now) {
                    c.handle_timeout(now);
                }
            }
            let hs_done = kl.get("SERVER_HANDSHAKE_TRAFFIC_SECRET").is_some()
                && server_dgrams.iter().any(|d| {
                    dgram_crypto(
                        d,
                        &odcid_of(&client_dgrams, &server_dgrams),
                        true,
                        hs_keys(&kl, psuite).as_ref(),
                    )
                    .iter()
                    .any(|(t, _, _)| *t == 2)
                });
            // HANDSHAKE_DONE is on the wire once a decoded server 1-RTT
            // packet's frame walk hits 0x1e. A bare short packet isn't
            // enough — early server ACKs precede it once post-update
            // client traffic joins the flow.
            let done_on_wire = hs_done
                && kl.get("SERVER_TRAFFIC_SECRET_0").is_some_and(|s| {
                    let k = packet_keys(&s, psuite);
                    let scil = client_dgrams
                        .first()
                        .map(|c| c[6 + c[5] as usize] as usize)
                        .unwrap_or(0);
                    server_dgrams.iter().any(|d| {
                        decode_1rtt(d, scil, &k, server_dgrams.len() as u64).is_some_and(
                            |(_, pt)| {
                                let mut f = pt.as_slice();
                                loop {
                                    match f.first() {
                                        Some(&0x1e) => return true,
                                        Some(_) => match frame_end(f) {
                                            Some(n) => f = &f[n..],
                                            None => return false,
                                        },
                                        None => return false,
                                    }
                                }
                            },
                        )
                    })
                });
            // Generation-N keys = `quic ku` applied N times to the gen-0
            // traffic secret; HP stays gen-0 — quinn rotates only
            // `crypto.packet` (`update_keys` swaps just that field).
            let gen_at = |sec: &Vec<u8>, n: u32| -> PacketKeys {
                let g0 = packet_keys(sec, psuite);
                let mut s = sec.clone();
                for _ in 0..n {
                    s = next_secret(&s, psuite);
                }
                g0.rotated_next(&s)
            };
            let cdcil = server_scid_of(&server_dgrams).len();
            let scil = client_dgrams
                .first()
                .map(|c| c[6 + c[5] as usize] as usize)
                .unwrap_or(0);
            let has_gen = |dgrams: &[Vec<u8>], secret: &Option<Vec<u8>>, n: u32, dcil: usize| {
                secret.as_ref().is_some_and(|s| {
                    let k = gen_at(s, n);
                    // `expected` = datagrams seen: a bound near the true
                    // packet number, needed once quinn shortens pn_len
                    // below the full pn.
                    let exp = dgrams.len() as u64;
                    dgrams
                        .iter()
                        .any(|d| decode_1rtt(d, dcil, &k, exp).is_some())
                })
            };
            let csec = kl.get("CLIENT_TRAFFIC_SECRET_0");
            let ssec = kl.get("SERVER_TRAFFIC_SECRET_0");
            let cli_g1 = has_gen(&client_dgrams, &csec, 1, cdcil);
            let cli_g2 = has_gen(&client_dgrams, &csec, 2, cdcil);
            let cli_g3 = has_gen(&client_dgrams, &csec, 3, cdcil);
            let cli_g4 = has_gen(&client_dgrams, &csec, 4, cdcil);
            let cli_g5 = has_gen(&client_dgrams, &csec, 5, cdcil);
            let cli_g6 = has_gen(&client_dgrams, &csec, 6, cdcil);
            let cli_g7 = has_gen(&client_dgrams, &csec, 7, cdcil);
            let srv_g1 = has_gen(&server_dgrams, &ssec, 1, scil);
            let srv_g2 = has_gen(&server_dgrams, &ssec, 2, scil);
            let srv_g3 = has_gen(&server_dgrams, &ssec, 3, scil);
            let srv_g4 = has_gen(&server_dgrams, &ssec, 4, scil);
            let srv_g5 = has_gen(&server_dgrams, &ssec, 5, scil);
            let srv_g6 = has_gen(&server_dgrams, &ssec, 6, scil);
            let srv_g7 = has_gen(&server_dgrams, &ssec, 7, scil);
            // Once the first gen-1 client packet is withheld, elicit
            // enough gen-1 packets to arm the strict-loss specimen AND
            // the key-discard-timer specimen — without them the client
            // might produce only a single gen-1 datagram before gen-2
            // supersedes the generation.
            if held_armed && (dropped_pn.is_none() || held_exp.is_none() || bd.len() < 8) && !cli_g2
            {
                cconn.ping();
            }
            // Deliver the held gen-1 packet only once client gen-2 traffic
            // is on the wire — the server must then open it through
            // `prev_crypto` (RFC 9001 §6.2 keeps the old generation for
            // 3×PTO). Its packet number later showing up inside a real
            // server ACK range is the wire-level proof the decode fed the
            // server's packet-number space.
            // Once client gen-2 is on the wire, the server has just
            // armed its key-discard timer: `prev_crypto` = gen-1 and the
            // expiry is `arrival + 3×PTO`. Hold the third specimen for
            // a virtual 500ms — far past that timer, far below the 10s
            // idle timeout — so the same-generation prev slot dies by
            // TIME rather than by generation distance (the `stale` arm
            // covers distance).
            if cli_g2 && held_exp.is_some() && exp_after.is_none() {
                exp_after = Some(now + Duration::from_millis(500));
            }
            // The timer-expired specimen also waits for the boundary
            // probe set to drain: a gen-3 flip would reclassify the
            // probes as generation-distance before their ACK/fate is
            // observed, blurring the measured bracket.
            if held_exp.is_some() && exp_after.is_some_and(|t| now >= t) && bd_idx >= bd.len() {
                let h = held_exp.take().expect("checked non-empty");
                exp_delivered = true;
                out.clear();
                match sep.handle(
                    now,
                    client_addr,
                    Some(server_addr.ip()),
                    None,
                    BytesMut::from(&h[..]),
                    &mut out,
                ) {
                    Some(DatagramEvent::ConnectionEvent(_, ev)) => {
                        if let Some((_, c)) = sconn.as_mut() {
                            c.handle_event(ev);
                        }
                    }
                    Some(DatagramEvent::Response(t)) => {
                        server_dgrams.push(out[..t.size].to_vec());
                    }
                    _ => {}
                }
            }
            if held.is_some() && cli_g2 {
                let h = held.take().expect("checked non-empty");
                held_late = true;
                out.clear();
                match sep.handle(
                    now,
                    client_addr,
                    Some(server_addr.ip()),
                    None,
                    BytesMut::from(&h[..]),
                    &mut out,
                ) {
                    Some(DatagramEvent::ConnectionEvent(_, ev)) => {
                        if let Some((_, c)) = sconn.as_mut() {
                            c.handle_event(ev);
                        }
                    }
                    Some(DatagramEvent::Response(t)) => {
                        server_dgrams.push(out[..t.size].to_vec());
                    }
                    _ => {}
                }
            }
            // Exact key-discard boundary: once client gen-2 is live the
            // server's KeyDiscard timer is set at arrival+3×PTO. Feed the
            // probe set one packet per REAL `poll_timeout` deadline — a
            // sentinel immediately (prev_crypto is certainly still armed,
            // so it must be ACKed), then one after each fired timer. The
            // first probe whose pn never lands in a server ACK range
            // brackets the discard instant between it and the previously
            // delivered probe. If no timer is pending (or the next one is
            // past the arm's budget), fall back to a 25ms ladder; past
            // t0+800ms deliver the rest immediately — the 10s idle timer
            // must never starve the arm.
            if bd_armed.is_none() && cli_g2 && !bd.is_empty() {
                bd_armed = Some(now);
                bd_due = Some(now);
            }
            if let Some(t0) = bd_armed {
                if bd_idx < bd.len() {
                    let due = if now > t0 + Duration::from_millis(800) {
                        now
                    } else {
                        bd_due
                            .or_else(|| sconn.as_mut().and_then(|(_, c)| c.poll_timeout()))
                            .filter(|d| *d <= t0 + Duration::from_millis(800))
                            .unwrap_or(now + Duration::from_millis(25))
                    };
                    if now >= due {
                        bd_times.push(now);
                        bd_due = None;
                        let h = bd[bd_idx].1.clone();
                        bd_idx += 1;
                        out.clear();
                        match sep.handle(
                            now,
                            client_addr,
                            Some(server_addr.ip()),
                            None,
                            BytesMut::from(&h[..]),
                            &mut out,
                        ) {
                            Some(DatagramEvent::ConnectionEvent(_, ev)) => {
                                if let Some((_, c)) = sconn.as_mut() {
                                    c.handle_event(ev);
                                }
                            }
                            Some(DatagramEvent::Response(t)) => {
                                server_dgrams.push(out[..t.size].to_vec());
                            }
                            _ => {}
                        }
                    }
                }
            }
            // Deliver the stale gen-2 packet only once client gen-4 is on
            // the wire — the server's gen-2 keys are gone even from
            // `prev_crypto` by then, so the packet must be dropped
            // silently: delivered to the endpoint, yet never ACKed.
            if stale.is_some() && cli_g4 {
                let h = stale.take().expect("checked non-empty");
                stale_delivered = true;
                out.clear();
                match sep.handle(
                    now,
                    client_addr,
                    Some(server_addr.ip()),
                    None,
                    BytesMut::from(&h[..]),
                    &mut out,
                ) {
                    Some(DatagramEvent::ConnectionEvent(_, ev)) => {
                        if let Some((_, c)) = sconn.as_mut() {
                            c.handle_event(ev);
                        }
                    }
                    Some(DatagramEvent::Response(t)) => {
                        server_dgrams.push(out[..t.size].to_vec());
                    }
                    _ => {}
                }
            }
            // Stage 1 — CONCURRENT initiation: once the handshake is
            // confirmed on the wire (HANDSHAKE_DONE decoded), the server
            // AND the client each call force_key_update() in the same
            // pump iteration — both directions' gen-1 packets cross in
            // flight before either side observes the other's flip. RFC
            // 9001 §6 permits simultaneous initiation (a single gen flip
            // results); §6.5's KEY_UPDATE_ERROR only fires on a second
            // initiation before confirmation of the first.
            if !srv_kicked && done_on_wire {
                if let Some((_, c)) = sconn.as_mut() {
                    srv_kicked = true;
                    c.force_key_update();
                    c.ping();
                    cconn.force_key_update();
                    cconn.ping();
                }
            }
            // Stage 2 — once gen-1 traffic is on the wire in BOTH
            // directions and BOTH withheld specimens exist (loss +
            // key-discard timer), the client initiates the second
            // update. `force_key_update` is ignored while `prev_crypto`
            // is held (RFC 9001 §6.5 allows one unconfirmed update at a
            // time), so re-kicking is safe; it fires only after the
            // 3×PTO key-discard timer clears the old generation.
            if srv_g1
                && cli_g1
                && dropped_pn.is_some()
                && held_exp.is_some()
                && bd.len() >= 8
                && !cli_g2
            {
                cconn.force_key_update();
                cconn.ping();
            }
            // Stage 3 — alternating initiator: the SERVER drives the
            // third update once its gen-2 receive is live AND the
            // timer-expired specimen has been fed (a gen-3 flip would
            // reclassify it as generation-distance, masking the timer
            // arm). Phase bit toggles back to 1 for gen-3.
            if srv_g2 && cli_g2 && exp_delivered && !cli_g3 {
                if let Some((_, c)) = sconn.as_mut() {
                    c.force_key_update();
                    c.ping();
                }
            }
            // Stage 4 — the client completes the s→c→s→c alternation
            // with a fourth update once gen-3 is live both ways.
            if srv_g3 && cli_g3 && !cli_g4 {
                cconn.force_key_update();
                cconn.ping();
            }
            // Stage 5 — the server drives a FIFTH update once gen-4 is
            // live both ways: alternation s→c→s→c→s, phase toggles to
            // 1 for the third time.
            if srv_g4 && cli_g4 && !cli_g5 {
                if let Some((_, c)) = sconn.as_mut() {
                    c.force_key_update();
                    c.ping();
                }
            }
            // Stage 6 — the client completes s→c→s→c→s→c with a sixth
            // update once gen-5 is live both ways; phase toggles to 0.
            if srv_g5 && cli_g5 && !cli_g6 {
                cconn.force_key_update();
                cconn.ping();
            }
            // Stage 7 — the server drives a SEVENTH update once gen-6 is
            // live both ways: alternation s→c→s→c→s→c→s, phase toggles to
            // 1 for the fourth time.
            if srv_g6 && cli_g6 && !cli_g7 {
                if let Some((_, c)) = sconn.as_mut() {
                    c.force_key_update();
                    c.ping();
                }
            }
            // Don't break until the server has wire-ACKed the late-held
            // packet — the prev_crypto decode is only proven once its pn
            // lands inside a real ACK range.
            let held_acked = held_late
                && ssec.as_ref().is_some_and(|s| {
                    (0u32..=7).any(|g| {
                        let k = gen_at(s, g);
                        server_dgrams.iter().any(|d| {
                            decode_1rtt(d, scil, &k, server_dgrams.len() as u64).is_some_and(
                                |(_, pt)| {
                                    let mut f = pt.as_slice();
                                    while let Some(&ty) = f.first() {
                                        if (ty == 0x02 || ty == 0x03)
                                            && ack_ranges(f).is_some_and(|rs| {
                                                rs.iter().any(|(lo, hi)| {
                                                    *lo <= held_pn && held_pn <= *hi
                                                })
                                            })
                                        {
                                            return true;
                                        }
                                        let Some(n) = frame_end(f) else { break };
                                        f = &f[n..];
                                    }
                                    false
                                },
                            )
                        })
                    })
                });
            if done_on_wire && srv_g7 && cli_g7 && held_acked && stale_delivered && exp_delivered {
                break;
            }
            now += Duration::from_millis(1);
        }

        /// Server-issued CID = the SCID of the server's first INITIAL
        /// specifically (a Retry's SCID is a different value — it is the
        /// reissued Initial's DCID, which callers must NOT conflate).
        /// Also the DCID length of client→server 1-RTT packets.
        fn server_scid_of(server_dgrams: &[Vec<u8>]) -> Vec<u8> {
            server_dgrams
                .iter()
                .find_map(|d| {
                    if d[0] & 0x80 == 0 || (d[0] & 0x30) >> 4 != 0 {
                        return None;
                    }
                    let mut i = 5usize;
                    let dcil = d[i] as usize;
                    i += 1 + dcil;
                    let scil = *d.get(i)? as usize;
                    i += 1;
                    Some(d[i..i + scil].to_vec())
                })
                .unwrap_or_default()
        }

        // The server's initial secrets key off the client Initial it
        // actually answered: once the client learns the server's SCID it
        // adopts it as the DCID of every later packet — including
        // retransmitted Initials. So the right input is the LAST client
        // Initial whose DCID is still client-chosen (≠ server SCID):
        // the original random DCID without a Retry, the reissued
        // Initial's DCID (the Retry SCID) after one.
        fn odcid_of(client_dgrams: &[Vec<u8>], server_dgrams: &[Vec<u8>]) -> Vec<u8> {
            let server_scid = server_scid_of(server_dgrams);
            let d0 = client_dgrams
                .iter()
                .rev()
                .find(|d| {
                    d[0] & 0x80 != 0
                        && (d[0] & 0x30) >> 4 == 0
                        && d[6..6 + d[5] as usize] != server_scid[..]
                })
                .unwrap_or(&client_dgrams[0]);
            let dcil = d0[5] as usize;
            d0[6..6 + dcil].to_vec()
        }
        fn hs_keys(kl: &Keylog, suite: PacketSuite) -> Option<PacketKeys> {
            kl.get("SERVER_HANDSHAKE_TRAFFIC_SECRET")
                .map(|s| packet_keys(&s, suite))
        }
        let odcid = odcid_of(&client_dgrams, &server_dgrams);
        assert!(
            kl.get("SERVER_HANDSHAKE_TRAFFIC_SECRET").is_some(),
            "no hs secret logged"
        );

        // Server Initial crypto → a ServerHello (msg type 0x02) leads.
        // Server Handshake crypto → EE → server transport parameters.
        let mut ifrags = Vec::new();
        let mut hfrags = Vec::new();
        let mut hs_dgrams = 0u32;
        let hsk = hs_keys(&kl, psuite);
        for d in &server_dgrams {
            let mut any_hs = false;
            for (t, off, data) in dgram_crypto(d, &odcid, true, hsk.as_ref()) {
                match t {
                    0 => ifrags.push((off, data)),
                    2 => {
                        any_hs = true;
                        hfrags.push((off, data));
                    }
                    _ => {}
                }
            }
            if any_hs {
                hs_dgrams += 1;
            }
        }
        let istream = reassemble(&ifrags);
        assert!(
            istream.len() > 4 && istream[0] == 0x02,
            "no ServerHello: {istream:?}"
        );

        // The inflated certificate chain forces the Handshake CRYPTO
        // stream across multiple wire packets/datagrams: the stream must
        // exceed a single packet's payload budget, fragments must come
        // from ≥2 datagrams, and at least one must continue at a nonzero
        // crypto-stream offset. `reassemble` then stitches the full EE +
        // Certificate + CV + Fin sequence the TP parse depends on.
        let hstream = reassemble(&hfrags);
        assert!(
            hstream.len() > 1100,
            "Handshake stream not fragmented on the wire: {}B",
            hstream.len()
        );
        assert!(
            hs_dgrams >= 2,
            "Handshake CRYPTO came from a single datagram"
        );
        assert!(
            hfrags.iter().any(|(o, _)| *o > 0),
            "no continuation fragment — stream never spanned packets"
        );
        let stp = ee_transport_params(&hstream).expect("server TP in EE");
        let d = format!("{stp:?}");
        // Server ran transport_config(5, "") — the TUIC class.
        for want in [
            "initial_max_stream_data_bidi_local: 131072",
            "initial_max_data: 67108864",
            "initial_max_streams_bidi: 100",
            "initial_max_streams_uni: 100",
            "max_udp_payload_size: 1200",
        ] {
            assert!(d.contains(want), "{want} not in {d}");
        }

        // 1-RTT key space: the server signals handshake completion with a
        // HANDSHAKE_DONE (0x1e) frame inside a short-header packet — real
        // wire evidence that the application-traffic keys, the short-header
        // header-protection mask, and PN reconstruction all work.
        let app = kl
            .get("SERVER_TRAFFIC_SECRET_0")
            .map(|s| packet_keys(&s, psuite))
            .expect("no 1-RTT secret logged");
        // Server→client 1-RTT DCID = the client's SCID from its Initial.
        let c0 = &client_dgrams[0];
        let scil = c0[6 + c0[5] as usize] as usize;
        let mut expected = 0u64;
        let mut saw_done = false;
        let mut decoded_1rtt = 0u32;
        // Server-side key update across SEVEN generations: its stage-1,
        // stage-3, stage-5 and stage-7 kicks interleave with the client's
        // stage-2/4/6 updates —
        // all under `quic ku`-chained AEAD keys with the HP key pinned at
        // gen-0 (quinn rotates only crypto.packet). A CONNECTION_CLOSE
        // frame (0x1c/0x1d) anywhere would mean the delayed gen-1 packet
        // or a timing edge killed the connection — assert none appears.
        let s0sec = kl.get("SERVER_TRAFFIC_SECRET_0").unwrap();
        let s1sec = next_secret(&s0sec, psuite);
        let s2sec = next_secret(&s1sec, psuite);
        let app1 = app.rotated_next(&s1sec);
        let app2 = app.rotated_next(&s2sec);
        let s3sec = next_secret(&s2sec, psuite);
        let s4sec = next_secret(&s3sec, psuite);
        let app3 = app.rotated_next(&s3sec);
        let app4 = app.rotated_next(&s4sec);
        let app5 = app.rotated_next(&next_secret(&s4sec, psuite));
        let app6 = app.rotated_next(&next_secret(&next_secret(&s4sec, psuite), psuite));
        let app7 = app.rotated_next(&next_secret(
            &next_secret(&next_secret(&s4sec, psuite), psuite),
            psuite,
        ));
        let mut decoded_sgen1 = 0u32;
        let mut decoded_sgen2 = 0u32;
        let mut decoded_sgen3 = 0u32;
        let mut decoded_sgen4 = 0u32;
        let mut decoded_sgen5 = 0u32;
        let mut decoded_sgen6 = 0u32;
        let mut decoded_sgen7 = 0u32;
        let mut saw_close = false;
        let mut srv_acks: Vec<Vec<(u64, u64)>> = Vec::new();
        for dg in &server_dgrams {
            let Some((pn, pt, gen)) = decode_1rtt(dg, scil, &app, expected)
                .map(|(pn, pt)| (pn, pt, 0u32))
                .or_else(|| decode_1rtt(dg, scil, &app1, expected).map(|(pn, pt)| (pn, pt, 1u32)))
                .or_else(|| decode_1rtt(dg, scil, &app2, expected).map(|(pn, pt)| (pn, pt, 2u32)))
                .or_else(|| decode_1rtt(dg, scil, &app3, expected).map(|(pn, pt)| (pn, pt, 3u32)))
                .or_else(|| decode_1rtt(dg, scil, &app4, expected).map(|(pn, pt)| (pn, pt, 4u32)))
                .or_else(|| decode_1rtt(dg, scil, &app5, expected).map(|(pn, pt)| (pn, pt, 5u32)))
                .or_else(|| decode_1rtt(dg, scil, &app6, expected).map(|(pn, pt)| (pn, pt, 6u32)))
                .or_else(|| decode_1rtt(dg, scil, &app7, expected).map(|(pn, pt)| (pn, pt, 7u32)))
            else {
                continue;
            };
            decoded_1rtt += 1;
            if gen == 1 {
                decoded_sgen1 += 1;
            } else if gen == 2 {
                decoded_sgen2 += 1;
            } else if gen == 3 {
                decoded_sgen3 += 1;
            } else if gen == 4 {
                decoded_sgen4 += 1;
            } else if gen == 5 {
                decoded_sgen5 += 1;
            } else if gen == 6 {
                decoded_sgen6 += 1;
            } else if gen == 7 {
                decoded_sgen7 += 1;
            }
            expected = pn + 1;
            let mut f = pt.as_slice();
            while let Some(&ty) = f.first() {
                if ty == 0x1e {
                    saw_done = true;
                    break;
                }
                if ty == 0x1c || ty == 0x1d {
                    saw_close = true;
                    break;
                }
                if ty == 0x02 || ty == 0x03 {
                    if let Some(rs) = ack_ranges(f) {
                        srv_acks.push(rs);
                    }
                }
                let Some(n) = frame_end(f) else { break };
                f = &f[n..];
            }
        }
        assert!(decoded_1rtt > 0, "no 1-RTT packet decrypted");
        assert!(saw_done, "no HANDSHAKE_DONE in decoded 1-RTT packets");
        assert!(decoded_sgen1 > 0, "no gen-1 server 1-RTT packet decrypted");
        assert!(decoded_sgen2 > 0, "no gen-2 server 1-RTT packet decrypted");
        assert!(decoded_sgen3 > 0, "no gen-3 server 1-RTT packet decrypted");
        assert!(decoded_sgen4 > 0, "no gen-4 server 1-RTT packet decrypted");
        assert!(decoded_sgen5 > 0, "no gen-5 server 1-RTT packet decrypted");
        assert!(decoded_sgen6 > 0, "no gen-6 server 1-RTT packet decrypted");
        assert!(decoded_sgen7 > 0, "no gen-7 server 1-RTT packet decrypted");
        assert!(!saw_close, "CONNECTION_CLOSE on the wire");
        assert!(held_late, "held gen-1 packet never delivered late");
        // The delayed packet's number must land inside a real server ACK
        // range — the wire-level proof its prev_crypto decode fed the
        // server's 1-RTT packet-number space.
        let held_acked = srv_acks
            .iter()
            .flatten()
            .any(|(lo, hi)| *lo <= held_pn && held_pn <= *hi);
        assert!(held_acked, "late-held gen-1 packet never ACKed");
        // Strict loss: the dropped packet's number must stay OUTSIDE every
        // server ACK range even though the server acknowledges higher
        // numbers — a permanent wire-visible loss gap, not lateness.
        let dx = dropped_pn.expect("loss arm never armed");
        let acked_past = srv_acks.iter().flatten().any(|(_, hi)| *hi > dx);
        let dropped_acked = srv_acks
            .iter()
            .flatten()
            .any(|(lo, hi)| *lo <= dx && dx <= *hi);
        assert!(acked_past, "server never ACKed past the dropped pn");
        assert!(!dropped_acked, "dropped packet was ACKed on the wire");
        // Key-discard silent rejection: the stale gen-2 packet WAS fed to
        // the server endpoint — but only after gen-4 was live, when
        // gen-2 keys are gone even from `prev_crypto`. Undecryptable ⇒
        // silently dropped ⇒ its pn never enters any server ACK range.
        assert!(stale_delivered, "stale gen-2 packet never delivered");
        let stale_acked = srv_acks
            .iter()
            .flatten()
            .any(|(lo, hi)| *lo <= stale_pn && stale_pn <= *hi);
        assert!(!stale_acked, "discarded-generation packet was ACKed");
        // Key-discard TIMER expiry: the third specimen was fed while
        // gen-1 was still the server's prev generation — but 500ms
        // after the update that armed the 3×PTO timer. Distinct from
        // `stale` (killed by generation distance): this one was killed
        // by `Timer::KeyDiscard` inside the same prev slot.
        assert!(exp_delivered, "timer-expired gen-1 packet never delivered");
        let exp_acked = srv_acks
            .iter()
            .flatten()
            .any(|(lo, hi)| *lo <= exp_pn && exp_pn <= *hi);
        assert!(!exp_acked, "key-discard-timer-expired packet was ACKed");
        // Exact key-discard boundary: probes were delivered one per real
        // server-timer deadline. The sentinel (index 0, fed at the arming
        // instant while `prev_crypto` certainly still held gen-1) must be
        // ACKed; the first un-ACKed probe then brackets the 3×PTO discard
        // instant between its own delivery time and the previously
        // delivered probe's. Everything after the first drop must stay
        // un-ACKed — the gen-1 keys are already gone.
        assert!(bd.len() >= 8, "boundary probe set never filled");
        assert_eq!(bd_idx, bd.len(), "boundary probes never fully delivered");
        let probe_acked: Vec<bool> = bd[..bd_times.len()]
            .iter()
            .map(|(pn, _)| {
                srv_acks
                    .iter()
                    .flatten()
                    .any(|(lo, hi)| *lo <= *pn && *pn <= *hi)
            })
            .collect();
        assert!(
            probe_acked[0],
            "boundary sentinel never ACKed through prev_crypto"
        );
        let drop_i = probe_acked
            .iter()
            .position(|a| !*a)
            .expect("no boundary probe was dropped — key-discard never fired");
        assert!(
            probe_acked[drop_i..].iter().all(|a| !*a),
            "a probe was ACKed after the first discard-boundary drop"
        );
        let t0 = bd_armed.expect("boundary arm never armed");
        assert!(bd_times[drop_i] > t0, "boundary drop not after arming");
        assert!(
            bd_times[drop_i] - t0 < Duration::from_secs(1),
            "boundary drop {:?} after arming — not PTO-scale",
            bd_times[drop_i] - t0
        );

        // Client→server 1-RTT packets across ALL SEVEN updates: remote
        // flips (gen-1/3/5/7, server-initiated) bracketing its own
        // updates (gen-2/4/6). The packet number keeps counting
        // past each flip (RFC 9001 §6.1), and the AEAD tag — not the
        // phase bit — arbitrates which generation each packet belongs to.
        let c0sec = kl
            .get("CLIENT_TRAFFIC_SECRET_0")
            .expect("no client 1-RTT traffic secret");
        let g0 = packet_keys(&c0sec, psuite);
        let c1sec = next_secret(&c0sec, psuite);
        let c2sec = next_secret(&c1sec, psuite);
        let c3sec = next_secret(&c2sec, psuite);
        let g1 = g0.rotated_next(&c1sec);
        let g2 = g0.rotated_next(&c2sec);
        let g3 = g0.rotated_next(&c3sec);
        let g4 = g0.rotated_next(&next_secret(&c3sec, psuite));
        let c4sec = next_secret(&c3sec, psuite);
        let g5 = g0.rotated_next(&next_secret(&c4sec, psuite));
        let g6 = g0.rotated_next(&next_secret(&next_secret(&c4sec, psuite), psuite));
        let g7 = g0.rotated_next(&next_secret(
            &next_secret(&next_secret(&c4sec, psuite), psuite),
            psuite,
        ));
        let cdcil = server_scid_of(&server_dgrams).len();
        let mut cexpected = 0u64;
        let (mut gen0, mut gen1, mut gen2, mut gen3, mut gen4, mut gen5, mut gen6, mut gen7) =
            (0u32, 0u32, 0u32, 0u32, 0u32, 0u32, 0u32, 0u32);
        for dg in &client_dgrams {
            let Some(((pn, _), gen)) = decode_1rtt(dg, cdcil, &g0, cexpected)
                .map(|r| (r, 0u32))
                .or_else(|| decode_1rtt(dg, cdcil, &g1, cexpected).map(|r| (r, 1u32)))
                .or_else(|| decode_1rtt(dg, cdcil, &g2, cexpected).map(|r| (r, 2u32)))
                .or_else(|| decode_1rtt(dg, cdcil, &g3, cexpected).map(|r| (r, 3u32)))
                .or_else(|| decode_1rtt(dg, cdcil, &g4, cexpected).map(|r| (r, 4u32)))
                .or_else(|| decode_1rtt(dg, cdcil, &g5, cexpected).map(|r| (r, 5u32)))
                .or_else(|| decode_1rtt(dg, cdcil, &g6, cexpected).map(|r| (r, 6u32)))
                .or_else(|| decode_1rtt(dg, cdcil, &g7, cexpected).map(|r| (r, 7u32)))
            else {
                continue;
            };
            cexpected = pn + 1;
            if gen == 0 {
                gen0 += 1;
            } else if gen == 1 {
                gen1 += 1;
            } else if gen == 2 {
                gen2 += 1;
            } else if gen == 3 {
                gen3 += 1;
            } else if gen == 4 {
                gen4 += 1;
            } else if gen == 5 {
                gen5 += 1;
            } else if gen == 6 {
                gen6 += 1;
            } else {
                gen7 += 1;
            }
        }
        assert!(gen0 > 0, "no gen-0 client 1-RTT packet decrypted");
        assert!(gen1 > 0, "no gen-1 client 1-RTT packet decrypted");
        assert!(gen2 > 0, "no gen-2 client 1-RTT packet decrypted");
        assert!(gen3 > 0, "no gen-3 client 1-RTT packet decrypted");
        assert!(gen4 > 0, "no gen-4 client 1-RTT packet decrypted");
        assert!(gen5 > 0, "no gen-5 client 1-RTT packet decrypted");
        assert!(gen6 > 0, "no gen-6 client 1-RTT packet decrypted");
        assert!(gen7 > 0, "no gen-7 client 1-RTT packet decrypted");

        if retry {
            // A real Retry crossed the wire: long header, ptype 3.
            let retry_pkts: Vec<&Vec<u8>> = server_dgrams
                .iter()
                .filter(|d| d[0] & 0x80 != 0 && (d[0] & 0x30) >> 4 == 3)
                .collect();
            assert!(!retry_pkts.is_empty(), "no Retry in server_dgrams");

            // Retry layout: type, version, dcil, dcid(=client SCID),
            // scil, scid, token, tag — its SCID is the reissue's DCID.
            let r = retry_pkts[0];
            let mut ri = 5usize;
            let dcil = r[ri] as usize;
            ri += 1 + dcil;
            let scil = r[ri] as usize;
            ri += 1;
            let retry_scid = &r[ri..ri + scil];

            // The client reissued its Initial under the Retry SCID —
            // the first client datagram whose DCID differs from the
            // ORIGINAL first datagram's (odcid is already the post-Retry
            // one under the new `odcid_of`). Its `initial_crypto` decode
            // is post-Retry key-schedule evidence on genuine wire bytes.
            let first_dcil = client_dgrams[0][5] as usize;
            let reissue = client_dgrams
                .iter()
                .find(|d| d[6..6 + d[5] as usize] != client_dgrams[0][6..6 + first_dcil])
                .expect("no post-Retry Initial from client");
            let re_dcil = reissue[5] as usize;
            assert_eq!(&reissue[6..6 + re_dcil], retry_scid);
            let re_tp = tp_from_crypto(&reassemble(&initial_crypto(reissue)))
                .expect("post-Retry Initial undecodable");
            assert_eq!(
                format!("{re_tp:?}"),
                format!(
                    "{:?}",
                    tp_from_crypto(&reassemble(&initial_crypto(&client_dgrams[0])))
                        .expect("baseline client TP")
                ),
            );
        }
    }

    /// RFC 9001 Appendix A sample-packet-protection vectors — spec-side
    /// bytes generated independently of quinn, validating every primitive
    /// the wire tests lean on: the HKDF-Expand-Label schedule ("client
    /// in"/"server in"/"quic key"/"quic iv"/"quic hp"/"quic ku"), AES-ECB
    /// and ChaCha20 header-protection masks, nonce construction, and AEAD
    /// open under both a long Initial header and a short header.
    #[test]
    fn rfc9001_appendix_a_packet_protection_vectors() {
        fn unhex(s: &str) -> Vec<u8> {
            (0..s.len())
                .step_by(2)
                .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
                .collect()
        }
        // Long-header unprotect+open with per-step evidence returned:
        // (packet number, plaintext, mask, unprotected header bytes).
        fn open_long(
            pkt: &[u8],
            keys: &PacketKeys,
            pn_off: usize,
        ) -> (u64, Vec<u8>, [u8; 5], Vec<u8>) {
            let sample: [u8; 16] = pkt[pn_off + 4..pn_off + 20].try_into().unwrap();
            let mask = keys.hp_mask(&sample);
            let mut hdr = pkt[..pn_off].to_vec();
            hdr[0] ^= mask[0] & 0x0f;
            let pn_len = (hdr[0] & 3) as usize + 1;
            let mut pn = 0u64;
            for k in 0..pn_len {
                let v = pkt[pn_off + k] ^ mask[1 + k];
                pn = (pn << 8) | u64::from(v);
                hdr.push(v);
            }
            let mut nonce = keys.iv;
            for k in 0..8 {
                nonce[4 + k] ^= (pn >> (8 * (7 - k))) as u8;
            }
            let pt = keys
                .decrypt(&nonce, &pkt[pn_off + pn_len..], &hdr)
                .expect("RFC 9001 sample packet failed AEAD open");
            (pn, pt, mask, hdr)
        }

        // ---- A.1: initial key schedule (AES-128-GCM) ----
        let dcid = unhex("8394c8f03e515708");
        const SALT: [u8; 20] = [
            0x38, 0x76, 0x2c, 0xf7, 0xf5, 0x59, 0x34, 0xb3, 0x4d, 0x17, 0x9a, 0xe6, 0xa4, 0xc8,
            0x0c, 0xad, 0xcc, 0xbb, 0x7f, 0x0a,
        ];
        let (prk, _) = hkdf::Hkdf::<sha2::Sha256>::extract(Some(&SALT), &dcid);
        assert_eq!(
            prk[..],
            unhex("7db5df06e7a69e432496adedb00851923595221596ae2ae9fb8115c1e9ed0a44")[..],
            "A.1 initial_secret"
        );
        let mut cin = [0u8; 32];
        expand_label(&prk, b"client in", &mut cin, false);
        assert_eq!(
            cin[..],
            unhex("c00cf151ca5be075ed0ebfb5c80323c42d6b7db67881289af4008f1f6c357aea")[..],
            "A.1 client_initial_secret"
        );
        let mut sin = [0u8; 32];
        expand_label(&prk, b"server in", &mut sin, false);
        assert_eq!(
            sin[..],
            unhex("3c199828fd139efd216c155ad844cc81fb82fa8d7446fa7d78be803acdda951b")[..],
            "A.1 server_initial_secret"
        );
        let ck = packet_keys(&cin, PacketSuite::Aes128GcmSha256);
        assert_eq!(
            ck.key,
            unhex("1f369613dd76d5467730efcbe3b1a22d"),
            "A.1 client key"
        );
        assert_eq!(
            &ck.iv[..],
            &unhex("fa044b2f42a3fd3b46fb255c")[..],
            "A.1 client iv"
        );
        assert_eq!(
            ck.hp,
            unhex("9f50449e04a0e810283a1e9933adedd2"),
            "A.1 client hp"
        );
        let sk = packet_keys(&sin, PacketSuite::Aes128GcmSha256);
        assert_eq!(
            sk.key,
            unhex("cf3a5331653c364c88f0f379b6067e37"),
            "A.1 server key"
        );
        assert_eq!(
            &sk.iv[..],
            &unhex("0ac1493ca1905853b0bba03e")[..],
            "A.1 server iv"
        );
        assert_eq!(
            sk.hp,
            unhex("c206b8d9b9f0f37644430b490eeaa314"),
            "A.1 server hp"
        );
        // The wire-path helpers must reach the same keys end to end.
        let ck2 = initial_secrets(&dcid);
        assert_eq!(
            (&ck2.key, &ck2.iv[..], &ck2.hp),
            (&ck.key, &ck.iv[..], &ck.hp)
        );
        let sk2 = server_initial_secrets(&dcid);
        assert_eq!(
            (&sk2.key, &sk2.iv[..], &sk2.hp),
            (&sk.key, &sk.iv[..], &sk.hp)
        );

        // ---- A.2: client Initial — AES HP mask + full packet open ----
        let pkt_a2 = unhex(concat!(
            "c000000001088394c8f03e5157080000449e7b9aec34d1b1c98dd7689fb8ec11",
            "d242b123dc9bd8bab936b47d92ec356c0bab7df5976d27cd449f63300099f399",
            "1c260ec4c60d17b31f8429157bb35a1282a643a8d2262cad67500cadb8e7378c",
            "8eb7539ec4d4905fed1bee1fc8aafba17c750e2c7ace01e6005f80fcb7df6212",
            "30c83711b39343fa028cea7f7fb5ff89eac2308249a02252155e2347b63d58c5",
            "457afd84d05dfffdb20392844ae812154682e9cf012f9021a6f0be17ddd0c208",
            "4dce25ff9b06cde535d0f920a2db1bf362c23e596d11a4f5a6cf3948838a3aec",
            "4e15daf8500a6ef69ec4e3feb6b1d98e610ac8b7ec3faf6ad760b7bad1db4ba3",
            "485e8a94dc250ae3fdb41ed15fb6a8e5eba0fc3dd60bc8e30c5c4287e53805db",
            "059ae0648db2f64264ed5e39be2e20d82df566da8dd5998ccabdae053060ae6c",
            "7b4378e846d29f37ed7b4ea9ec5d82e7961b7f25a9323851f681d582363aa5f8",
            "9937f5a67258bf63ad6f1a0b1d96dbd4faddfcefc5266ba6611722395c906556",
            "be52afe3f565636ad1b17d508b73d8743eeb524be22b3dcbc2c7468d54119c74",
            "68449a13d8e3b95811a198f3491de3e7fe942b330407abf82a4ed7c1b311663a",
            "c69890f4157015853d91e923037c227a33cdd5ec281ca3f79c44546b9d90ca00",
            "f064c99e3dd97911d39fe9c5d0b23a229a234cb36186c4819e8b9c5927726632",
            "291d6a418211cc2962e20fe47feb3edf330f2c603a9d48c0fcb5699dbfe58964",
            "25c5bac4aee82e57a85aaf4e2513e4f05796b07ba2ee47d80506f8d2c25e50fd",
            "14de71e6c418559302f939b0e1abd576f279c4b2e0feb85c1f28ff18f58891ff",
            "ef132eef2fa09346aee33c28eb130ff28f5b766953334113211996d20011a198",
            "e3fc433f9f2541010ae17c1bf202580f6047472fb36857fe843b19f5984009dd",
            "c324044e847a4f4a0ab34f719595de37252d6235365e9b84392b061085349d73",
            "203a4a13e96f5432ec0fd4a1ee65accdd5e3904df54c1da510b0ff20dcc0c77f",
            "cb2c0e0eb605cb0504db87632cf3d8b4dae6e705769d1de354270123cb11450e",
            "fc60ac47683d7b8d0f811365565fd98c4c8eb936bcab8d069fc33bd801b03ade",
            "a2e1fbc5aa463d08ca19896d2bf59a071b851e6c239052172f296bfb5e724047",
            "90a2181014f3b94a4e97d117b438130368cc39dbb2d198065ae3986547926cd2",
            "162f40a29f0c3c8745c0f50fba3852e566d44575c29d39a03f0cda721984b6f4",
            "40591f355e12d439ff150aab7613499dbd49adabc8676eef023b15b65bfc5ca0",
            "6948109f23f350db82123535eb8a7433bdabcb909271a6ecbcb58b936a88cd4e",
            "8f2e6ff5800175f113253d8fa9ca8885c2f552e657dc603f252e1a8e308f76f0",
            "be79e2fb8f5d5fbbe2e30ecadd220723c8c0aea8078cdfcb3868263ff8f09400",
            "54da48781893a7e49ad5aff4af300cd804a6b6279ab3ff3afb64491c85194aab",
            "760d58a606654f9f4400e8b38591356fbf6425aca26dc85244259ff2b19c41b9",
            "f96f3ca9ec1dde434da7d2d392b905ddf3d1f9af93d1af5950bd493f5aa731b4",
            "056df31bd267b6b90a079831aaf579be0a39013137aac6d404f518cfd4684064",
            "7e78bfe706ca4cf5e9c5453e9f7cfd2b8b4c8d169a44e55c88d4a9a7f9474241",
            "e221af44860018ab0856972e194cd934"
        ));
        // dcil=8/scil=0 + empty token field + 2-byte length → pn at 18.
        let (pn2, pt2, mask2, hdr2) = open_long(&pkt_a2, &ck, 18);
        assert_eq!(mask2[..], unhex("437b9aec36")[..], "A.2 AES HP mask");
        assert_eq!(pn2, 2, "A.2 packet number");
        assert_eq!(
            hdr2[..],
            unhex("c300000001088394c8f03e5157080000449e00000002")[..],
            "A.2 unprotected header"
        );
        // CRYPTO(off 0, len 0xf1) + PADDING to the 1162-byte payload.
        assert_eq!(pt2.len(), 1162, "A.2 plaintext length");
        assert_eq!(
            &pt2[..8],
            &unhex("060040f1010000ed")[..],
            "A.2 CRYPTO prefix"
        );
        assert!(
            pt2[245..].iter().all(|b| *b == 0),
            "A.2 PADDING tail nonzero"
        );

        // ---- A.3: server Initial ----
        let pkt_a3 = unhex(concat!(
            "cf000000010008f067a5502a4262b5004075c0d95a482cd0991cd25b0aac406a",
            "5816b6394100f37a1c69797554780bb38cc5a99f5ede4cf73c3ec2493a1839b3",
            "dbcba3f6ea46c5b7684df3548e7ddeb9c3bf9c73cc3f3bded74b562bfb19fb84",
            "022f8ef4cdd93795d77d06edbb7aaf2f58891850abbdca3d20398c276456cbc4",
            "2158407dd074ee"
        ));
        // dcil=0/scil=8 + empty token field + 2-byte length → pn at 18.
        let (pn3, pt3, mask3, hdr3) = open_long(&pkt_a3, &sk, 18);
        assert_eq!(mask3[..], unhex("2ec0d8356a")[..], "A.3 AES HP mask");
        assert_eq!(pn3, 1, "A.3 packet number");
        assert_eq!(
            hdr3[..],
            unhex("c1000000010008f067a5502a4262b50040750001")[..],
            "A.3 unprotected header"
        );
        // ACK frame then CRYPTO(off 0, len 0x5a) carrying ServerHello.
        assert_eq!(&pt3[..4], &unhex("02000000")[..], "A.3 ACK prefix");
        assert_eq!(&pt3[5..9], &unhex("0600405a")[..], "A.3 CRYPTO header");

        // ---- A.5: ChaCha20-Poly1305 short header ----
        let a5sec = unhex(concat!(
            "9ac312a7f877468ebe69422748ad00a15443f18203a07d6060f688f30f21632b"
        ));
        let a5 = packet_keys(&a5sec, PacketSuite::Chacha20Sha256);
        assert_eq!(
            a5.key,
            unhex("c6d98ff3441c3fe1b2182094f69caa2ed4b716b65488960a7a984979fb23e1c8"),
            "A.5 key"
        );
        assert_eq!(&a5.iv[..], &unhex("e0459b3474bdd0e44a41c144")[..], "A.5 iv");
        assert_eq!(
            a5.hp,
            unhex("25a282b9e82f06f21f488917a4fc8f1b73573685608597d0efcb076b0ab7a7a4"),
            "A.5 hp"
        );
        // `quic ku` — also the input to every key-update generation chain.
        assert_eq!(
            next_secret(&a5sec, PacketSuite::Chacha20Sha256),
            unhex("1223504755036d556342ee9361d253421a826c9ecdf3c7148684b36b714881f9"),
            "A.5 ku secret"
        );
        // The production short-header decoder must open the RFC packet:
        // empty DCID, pn_len 3, pn 654360564, payload = PING.
        let pkt_a5 = unhex("4cfe4189655e5cd55c41f69080575d7999c25a5bfb");
        let (pn5, pt5) = decode_1rtt(&pkt_a5, 0, &a5, 654360564)
            .expect("A.5 short-header sample failed decode_1rtt");
        assert_eq!(pn5, 654360564, "A.5 packet number");
        assert_eq!(pt5, vec![0x01], "A.5 PING payload");
        // And the HP bytes themselves: mask + protected header byte-exact.
        let a5sample = unhex("5e5cd55c41f69080575d7999c25a5bfb");
        let m5 = a5.hp_mask(&a5sample.clone().try_into().unwrap());
        assert_eq!(&m5[..], &unhex("aefefe7d03")[..], "A.5 ChaCha20 HP mask");
        let mut h = unhex("4200bff4");
        h[0] ^= m5[0] & 0x1f;
        for k in 0..3 {
            h[1 + k] ^= m5[1 + k];
        }
        assert_eq!(h, unhex("4cfe4189"), "A.5 protected header");
    }

    /// The full client↔server flight decode, replayed under each TLS 1.3
    /// packet-protection suite a QUIC handshake may negotiate — each both
    /// with and without a server Retry bounce.
    #[test]
    fn wire_server_flight_decodes_initial_and_handshake_tp() {
        for retry in [false, true] {
            for (suite, psuite) in [
                (
                    rustls::CipherSuite::TLS13_AES_128_GCM_SHA256,
                    PacketSuite::Aes128GcmSha256,
                ),
                (
                    rustls::CipherSuite::TLS13_AES_256_GCM_SHA384,
                    PacketSuite::Aes256GcmSha384,
                ),
                (
                    rustls::CipherSuite::TLS13_CHACHA20_POLY1305_SHA256,
                    PacketSuite::Chacha20Sha256,
                ),
            ] {
                server_flight_case(suite, psuite, retry);
            }
        }
    }

    /// One pump iteration for the multi-connection wire tests: drain
    /// every client connection's transmits into `sep`, accept new
    /// connections into `sconn`, feed server transmits back to `cep`,
    /// then handle endpoint events and timeouts both ways. `cep.handle`
    /// / `sep.handle` events carry the destination connection handle —
    /// routing by it keeps several live connections on one endpoint
    /// honest. Captured datagrams append to `cd`/`sd`.
    #[allow(clippy::too_many_arguments)]
    fn pump_once(
        now: Instant,
        clients: &mut [(ConnectionHandle, Connection)],
        cep: &mut Endpoint,
        sconn: &mut Vec<(ConnectionHandle, Connection)>,
        sep: &mut Endpoint,
        client_addr: SocketAddr,
        server_addr: SocketAddr,
        cd: &mut Vec<Vec<u8>>,
        sd: &mut Vec<Vec<u8>>,
        tx: &mut Vec<u8>,
        out: &mut Vec<u8>,
    ) {
        for (_, c) in clients.iter_mut() {
            loop {
                tx.clear();
                let Some(t) = c.poll_transmit(now, 1, tx) else {
                    break;
                };
                let dgram = tx[..t.size].to_vec();
                cd.push(dgram.clone());
                out.clear();
                match sep.handle(
                    now,
                    client_addr,
                    Some(server_addr.ip()),
                    None,
                    BytesMut::from(&dgram[..]),
                    out,
                ) {
                    Some(DatagramEvent::NewConnection(inc)) => {
                        out.clear();
                        match sep.accept(inc, now, out, None) {
                            Ok(nc) => sconn.push(nc),
                            Err(e) => {
                                if let Some(t) = e.response {
                                    sd.push(out[..t.size].to_vec());
                                }
                            }
                        }
                    }
                    Some(DatagramEvent::ConnectionEvent(sh, ev)) => {
                        if let Some((_, sc)) = sconn.iter_mut().find(|(x, _)| *x == sh) {
                            sc.handle_event(ev);
                        }
                    }
                    Some(DatagramEvent::Response(t)) => sd.push(out[..t.size].to_vec()),
                    None => {}
                }
            }
        }
        for (sh, sc) in sconn.iter_mut() {
            while let Some(ev) = sc.poll_endpoint_events() {
                if let Some(ce) = sep.handle_event(*sh, ev) {
                    sc.handle_event(ce);
                }
            }
            loop {
                tx.clear();
                let Some(t) = sc.poll_transmit(now, 1, tx) else {
                    break;
                };
                let dgram = tx[..t.size].to_vec();
                sd.push(dgram.clone());
                out.clear();
                if let Some(DatagramEvent::ConnectionEvent(chh, ev)) = cep.handle(
                    now,
                    server_addr,
                    Some(client_addr.ip()),
                    None,
                    BytesMut::from(&dgram[..]),
                    out,
                ) {
                    if let Some((_, cc)) = clients.iter_mut().find(|(x, _)| *x == chh) {
                        cc.handle_event(ev);
                    }
                }
            }
        }
        for (chh, cc) in clients.iter_mut() {
            while let Some(ev) = cc.poll_endpoint_events() {
                if let Some(ce) = cep.handle_event(*chh, ev) {
                    cc.handle_event(ce);
                }
            }
            if cc.poll_timeout().is_some_and(|t| t <= now) {
                cc.handle_timeout(now);
            }
        }
        for (_, sc) in sconn.iter_mut() {
            if sc.poll_timeout().is_some_and(|t| t <= now) {
                sc.handle_timeout(now);
            }
        }
    }

    /// Real 0-RTT on the wire: conn-1 completes the handshake so the
    /// server issues session tickets; conn-2 shares the same
    /// `Arc<rustls::ClientConfig>` (rustls' in-memory resumption store
    /// lives inside it) and offers early data. The emitted 0-RTT
    /// long-header packets must decrypt under the logged
    /// `CLIENT_EARLY_TRAFFIC_SECRET` and carry the queued STREAM bytes —
    /// and the offer must be ACCEPTED (`early_data_accepted`), with the
    /// same bytes readable from the server-side stream afterward.
    /// Then anti-replay is exercised both ways on the live capture:
    /// re-feeding the 0-RTT datagrams to the SAME endpoint must dedup
    /// silently (application sees the bytes exactly once), while feeding
    /// them to a FRESH endpoint sharing the ticket key must NOT
    /// re-deliver — rustls's default stateful session cache consumes the
    /// ticket on first use, so the replayed flight falls back to a full
    /// handshake with no early keys installed.
    #[test]
    fn wire_0rtt_early_data_decodes_on_wire() {
        let client_addr: SocketAddr = "127.0.0.1:55556".parse().unwrap();
        let server_addr: SocketAddr = "127.0.0.1:4434".parse().unwrap();
        const MARKER: &[u8] = b"0RTT-WIRE-EARLY";

        let kl = Arc::new(Keylog::default());
        let mut tls =
            crate::tls::insecure_config_suites(&[rustls::CipherSuite::TLS13_AES_128_GCM_SHA256]);
        tls.key_log = kl.clone();
        tls.alpn_protocols = vec![b"hq-29".to_vec()];
        tls.enable_early_data = true;
        let tls = Arc::new(tls);

        let mut stls = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                vec![
                    CertificateDer::from(pem_der(LEAF_PEM)),
                    CertificateDer::from(pem_der(CA_PEM)),
                ],
                PrivateKeyDer::try_from(pem_der(KEY_PEM)).expect("key"),
            )
            .expect("server tls");
        stls.alpn_protocols = vec![b"hq-29".to_vec()];
        // Without this the tickets never carry a max_early_data_size
        // and conn-2 cannot offer early data at all.
        stls.max_early_data_size = u32::MAX;
        // Both server endpoints share the SAME Arc<QuicServerConfig> —
        // the ticket encryption key lives inside it, so sep_replay can
        // unwrap conn-1's ticket exactly like sep (fresh pn space,
        // though: cross-endpoint replays are NOT deduplicated).
        let qstls = Arc::new(qp::crypto::rustls::QuicServerConfig::try_from(stls).unwrap());
        let make_sep = |qstls: &Arc<qp::crypto::rustls::QuicServerConfig>| {
            let mut scfg = qp::ServerConfig::with_crypto(qstls.clone());
            scfg.transport_config(transport_config(5, ""));
            let mut cfg = EndpointConfig::default();
            cfg.max_udp_payload_size(1200).unwrap();
            Endpoint::new(Arc::new(cfg), Some(Arc::new(scfg)), true, None)
        };
        let mut sep = make_sep(&qstls);
        let mut sep_replay = make_sep(&qstls);
        let mut cep = Endpoint::new(Arc::new(EndpointConfig::default()), None, false, None);

        // Both connections must share the SAME Arc<ClientConfig> —
        // rustls' default resumption store lives inside it. Cloning
        // the inner struct instead would give conn-2 an empty session
        // cache and no ticket to resume with.
        let make_ccfg = |tls: &Arc<rustls::ClientConfig>| {
            let qtls = qp::crypto::rustls::QuicClientConfig::try_from(tls.clone()).unwrap();
            let mut ccfg = ClientConfig::new(Arc::new(qtls));
            ccfg.transport_config(transport_config_h3(30, ""));
            ccfg
        };
        let mut now = Instant::now();
        let mut clients: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut sconn: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut tx = Vec::with_capacity(16384);
        let mut out = Vec::with_capacity(16384);

        // Phase A — conn-1 to completion plus a ticket-flight window.
        let (ch1, c1) = cep
            .connect(now, make_ccfg(&tls), server_addr, "quic.test")
            .unwrap();
        clients.push((ch1, c1));
        let mut cd: Vec<Vec<u8>> = Vec::new();
        let mut sd: Vec<Vec<u8>> = Vec::new();
        let mut settled = 0u32;
        for _ in 0..2000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn,
                &mut sep,
                client_addr,
                server_addr,
                &mut cd,
                &mut sd,
                &mut tx,
                &mut out,
            );
            if clients[0].1.is_handshaking() {
                settled = 0;
            } else {
                settled += 1;
                if settled > 80 {
                    break;
                }
            }
            now += Duration::from_millis(1);
        }
        assert!(!clients[0].1.is_handshaking(), "conn-1 never established");

        // Phase B — conn-2 resumes; `init_0rtt` runs inside
        // `Connection::new`, so `has_0rtt` is already decided here.
        let (ch2, c2) = cep
            .connect(now, make_ccfg(&tls), server_addr, "quic.test")
            .unwrap();
        clients.push((ch2, c2));
        assert!(
            clients[1].1.has_0rtt(),
            "resumed connection did not enable 0-RTT (no ticket / no early keys)"
        );
        let eid = clients[1]
            .1
            .streams()
            .open(Dir::Bi)
            .expect("cached peer params deny bidirectional streams");
        clients[1]
            .1
            .send_stream(eid)
            .write(MARKER)
            .expect("queue early stream data");

        let mut decoded = false;
        let mut extra = 0u32;
        for _ in 0..4000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn,
                &mut sep,
                client_addr,
                server_addr,
                &mut cd,
                &mut sd,
                &mut tx,
                &mut out,
            );
            if !decoded {
                decoded = kl.get("CLIENT_EARLY_TRAFFIC_SECRET").is_some_and(|s| {
                    let k = packet_keys(&s, PacketSuite::Aes128GcmSha256);
                    cd.iter().any(|d| {
                        decrypt_0rtt(d, &k)
                            .is_some_and(|(_, pt)| stream_payloads(&pt).iter().any(|p| p == MARKER))
                    })
                });
            }
            if decoded && !clients[1].1.is_handshaking() {
                extra += 1;
                if extra > 10 {
                    break;
                }
            }
            now += Duration::from_millis(1);
        }

        let early = kl
            .get("CLIENT_EARLY_TRAFFIC_SECRET")
            .expect("no CLIENT_EARLY_TRAFFIC_SECRET logged — resumption never happened");
        let ek = packet_keys(&early, PacketSuite::Aes128GcmSha256);
        let mut zrtt = 0u32;
        let mut marker_seen = false;
        for d in &cd {
            if let Some((_, pt)) = decrypt_0rtt(d, &ek) {
                zrtt += 1;
                if stream_payloads(&pt).iter().any(|p| p == MARKER) {
                    marker_seen = true;
                }
            }
        }
        assert!(
            zrtt > 0,
            "no 0-RTT packet decrypted — early data never hit the wire"
        );
        assert!(
            marker_seen,
            "decrypted 0-RTT STREAM payloads lack the early-data marker"
        );

        // The offer was ACCEPTED — rustls' QUIC server accepts early
        // data when `max_early_data_size` advertises it and the ticket's
        // transport parameters validate (`validate_resumption_from`).
        // The marker above proves what the flag reports: bytes queued
        // before the handshake arrived inside a real 0-RTT packet.
        assert_eq!(
            clients[1].1.crypto_session().early_data_accepted(),
            Some(true),
        );
        assert!(clients[1].1.accepted_0rtt());

        // End-to-end on the accepting side: conn-2's server connection
        // must expose the very bytes carried by that decrypted 0-RTT
        // packet on the stream they were written to — the early data
        // was not just emitted, it was delivered.
        let got = {
            let mut st = sconn[1].1.recv_stream(eid);
            let mut chunks = st.read(true).expect("server-side early stream unreadable");
            let mut got = Vec::new();
            while let Ok(Some(chunk)) = chunks.next(usize::MAX) {
                got.extend_from_slice(&chunk.bytes);
            }
            got
        };
        assert_eq!(got, MARKER, "server stream payload != early data");

        // Anti-replay arm 1 — same endpoint: re-inject every captured
        // datagram that carried decryptable 0-RTT. Those packet numbers
        // were already consumed in conn-2's application pn space, so the
        // endpoint must dedup them: no second stream delivery, and no
        // RESET/STOP/CONNECTION_CLOSE on the wire afterwards.
        let replays: Vec<Vec<u8>> = cd
            .iter()
            .filter(|d| decrypt_0rtt(d, &ek).is_some())
            .cloned()
            .collect();
        assert!(!replays.is_empty(), "no captured 0-RTT datagrams to replay");
        let sd_mark = sd.len();
        for d in &replays {
            out.clear();
            match sep.handle(
                now,
                client_addr,
                Some(server_addr.ip()),
                None,
                BytesMut::from(&d[..]),
                &mut out,
            ) {
                Some(DatagramEvent::ConnectionEvent(sh, ev)) => {
                    if let Some((_, sc)) = sconn.iter_mut().find(|(x, _)| *x == sh) {
                        sc.handle_event(ev);
                    }
                }
                Some(DatagramEvent::Response(t)) => sd.push(out[..t.size].to_vec()),
                _ => {}
            }
        }
        for _ in 0..200 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn,
                &mut sep,
                client_addr,
                server_addr,
                &mut cd,
                &mut sd,
                &mut tx,
                &mut out,
            );
            now += Duration::from_millis(1);
        }
        let again = {
            let mut st2 = sconn[1].1.recv_stream(eid);
            let mut chunks2 = st2.read(true).expect("stream lost after replay");
            let mut again = Vec::new();
            while let Ok(Some(chunk)) = chunks2.next(usize::MAX) {
                again.extend_from_slice(&chunk.bytes);
            }
            again
        };
        assert!(
            again.is_empty(),
            "replayed 0-RTT datagram re-delivered early bytes"
        );
        let ssecs = kl.get_all("SERVER_TRAFFIC_SECRET_0");
        assert!(ssecs.len() >= 2, "conn-2 server never reached 1-RTT");
        let sk2 = packet_keys(&ssecs[1], PacketSuite::Aes128GcmSha256);
        // conn-2's client-chosen CID is the SCID field of its own
        // Initial, i.e. the DCID of server→client short packets.
        let c2dcil = last_initial_scid(&cd)
            .expect("no client Initial for conn-2")
            .len();
        let mut post_frames = Vec::new();
        for d in &sd[sd_mark..] {
            if let Some((_, pt)) = decode_1rtt(d, c2dcil, &sk2, 0) {
                post_frames.extend(frame_types(&pt));
            }
        }
        assert!(
            !post_frames
                .iter()
                .any(|t| matches!(t, 0x04 | 0x05 | 0x1c | 0x1d) || (0x08..=0x0f).contains(t)),
            "replayed datagram provoked stream/close traffic: {post_frames:x?}"
        );

        // Anti-replay arm 2 — fresh endpoint, same ticket key: feed the
        // same captured datagrams to sep_replay. Even with an empty pn
        // space the replayed flight CANNOT re-deliver early bytes on
        // this stack: rustls's default ServerConfig carries
        // `ticketer: NeverProducesTickets` (disabled) so resumption is
        // stateful — `ServerSessionMemoryCache::take` CONSUMES the
        // stored session on first use. conn-2's genuine resumption on
        // sep already consumed it, so sep_replay sees the replayed
        // ClientHello, declines resumption, runs a full handshake, and
        // never installs early keys — the 0-RTT packets drop silently.
        // (A config with a real ticketer would replay differently —
        // that's a separate, config-dependent boundary.)
        let mut sconn3: Vec<(ConnectionHandle, Connection)> = Vec::new();
        for d in cd.iter().chain(replays.iter()) {
            out.clear();
            match sep_replay.handle(
                now,
                client_addr,
                Some(server_addr.ip()),
                None,
                BytesMut::from(&d[..]),
                &mut out,
            ) {
                Some(DatagramEvent::NewConnection(inc)) => {
                    out.clear();
                    if let Ok(nc) = sep_replay.accept(inc, now, &mut out, None) {
                        sconn3.push(nc);
                    }
                }
                // A standalone 0-RTT datagram only lands once the
                // replayed Initial already spawned its connection.
                Some(DatagramEvent::ConnectionEvent(sh, ev)) => {
                    if let Some((_, sc)) = sconn3.iter_mut().find(|(x, _)| *x == sh) {
                        sc.handle_event(ev);
                    }
                }
                _ => {}
            }
        }
        assert!(
            !sconn3.is_empty(),
            "fresh endpoint rejected the replayed flight"
        );
        // Drive the replayed server conns far enough to emit their
        // flight (poll_transmit → write_handshake → EE decision); a
        // resumed conn would install zero_rtt_crypto and swallow the
        // buffered/replayed 0-RTT packet, delivering the marker.
        let mut sd3: Vec<Vec<u8>> = Vec::new();
        for _ in 0..600 {
            for (sh, sc) in sconn3.iter_mut() {
                while let Some(ev) = sc.poll_endpoint_events() {
                    if let Some(ce) = sep_replay.handle_event(*sh, ev) {
                        sc.handle_event(ce);
                    }
                }
                loop {
                    tx.clear();
                    let Some(t) = sc.poll_transmit(now, 1, &mut tx) else {
                        break;
                    };
                    sd3.push(tx[..t.size].to_vec());
                }
                if sc.poll_timeout().is_some_and(|t| t <= now) {
                    sc.handle_timeout(now);
                }
            }
            now += Duration::from_millis(1);
        }
        assert!(
            !sd3.is_empty(),
            "replayed connection never emitted a server flight"
        );
        let mut redelivered = 0u32;
        for (_, sc) in sconn3.iter_mut() {
            // Resumption declined on the replay → no early keys, so
            // nothing could have decrypted the 0-RTT packets anyway.
            assert!(
                !sc.has_0rtt(),
                "replayed flight installed early keys — replay NOT deduplicated by TLS"
            );
            let mut got3 = Vec::new();
            {
                let mut st3 = sc.recv_stream(eid);
                let read3 = st3.read(true);
                if let Ok(mut chunks3) = read3 {
                    while let Ok(Some(chunk)) = chunks3.next(usize::MAX) {
                        got3.extend_from_slice(&chunk.bytes);
                    }
                }
            }
            if got3 == MARKER {
                redelivered += 1;
            }
        }
        assert_eq!(
            redelivered, 0,
            "replayed 0-RTT flight re-delivered early bytes on a fresh endpoint"
        );
    }

    /// The rejection arm of the 0-RTT contract: conn-2's early data is
    /// aimed at a SECOND server endpoint whose fresh rustls
    /// `ServerConfig` carries a different session-ticket key — conn-1's
    /// ticket is undecryptable there, resumption is declined, and the
    /// EncryptedExtensions cannot acknowledge early data. The client
    /// still emits real 0-RTT packets optimistically (it cannot know the
    /// verdict before EE); they decrypt under its
    /// `CLIENT_EARLY_TRAFFIC_SECRET`. Rejection DISCARDS the queued
    /// bytes (`zero_rtt_rejected` resets stream state — no silent
    /// retransmit), so the application must rewrite: the reopened
    /// stream's payload then crosses the wire inside a conn-2 1-RTT
    /// packet and reaches the server stream exactly once.
    #[test]
    fn wire_0rtt_rejection_discard_and_rewrite() {
        let client_addr: SocketAddr = "127.0.0.1:55557".parse().unwrap();
        let server_addr: SocketAddr = "127.0.0.1:4435".parse().unwrap();
        const MARKER: &[u8] = b"0RTT-REJ-RESEND";

        let kl = Arc::new(Keylog::default());
        let mut tls =
            crate::tls::insecure_config_suites(&[rustls::CipherSuite::TLS13_AES_128_GCM_SHA256]);
        tls.key_log = kl.clone();
        tls.alpn_protocols = vec![b"hq-29".to_vec()];
        tls.enable_early_data = true;
        let tls = Arc::new(tls);

        // Each Endpoint gets its OWN rustls::ServerConfig: the ticket
        // encryption key lives inside it, so a ticket minted under sep1's
        // config is opaque to sep2's — the clean in-process way to make
        // the server decline resumption (ticket-key rotation).
        let make_sep = || {
            let mut stls = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(pem_der(LEAF_PEM)),
                        CertificateDer::from(pem_der(CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(pem_der(KEY_PEM)).expect("key"),
                )
                .expect("server tls");
            stls.alpn_protocols = vec![b"hq-29".to_vec()];
            stls.max_early_data_size = u32::MAX;
            let qstls = qp::crypto::rustls::QuicServerConfig::try_from(stls).unwrap();
            let mut scfg = qp::ServerConfig::with_crypto(Arc::new(qstls));
            scfg.transport_config(transport_config(5, ""));
            let mut cfg = EndpointConfig::default();
            cfg.max_udp_payload_size(1200).unwrap();
            Endpoint::new(Arc::new(cfg), Some(Arc::new(scfg)), true, None)
        };
        let mut sep1 = make_sep();
        let mut sep2 = make_sep();
        let mut cep = Endpoint::new(Arc::new(EndpointConfig::default()), None, false, None);

        let make_ccfg = |tls: &Arc<rustls::ClientConfig>| {
            let qtls = qp::crypto::rustls::QuicClientConfig::try_from(tls.clone()).unwrap();
            let mut ccfg = ClientConfig::new(Arc::new(qtls));
            ccfg.transport_config(transport_config_h3(30, ""));
            ccfg
        };
        let mut now = Instant::now();
        let mut clients: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut tx = Vec::with_capacity(16384);
        let mut out = Vec::with_capacity(16384);

        // Phase A — conn-1 against sep1 earns a ticket.
        let (ch1, c1) = cep
            .connect(now, make_ccfg(&tls), server_addr, "quic.test")
            .unwrap();
        clients.push((ch1, c1));
        let mut sconn1: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut cd1: Vec<Vec<u8>> = Vec::new();
        let mut sd1: Vec<Vec<u8>> = Vec::new();
        let mut settled = 0u32;
        for _ in 0..2000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn1,
                &mut sep1,
                client_addr,
                server_addr,
                &mut cd1,
                &mut sd1,
                &mut tx,
                &mut out,
            );
            if clients[0].1.is_handshaking() {
                settled = 0;
            } else {
                settled += 1;
                if settled > 80 {
                    break;
                }
            }
            now += Duration::from_millis(1);
        }
        assert!(!clients[0].1.is_handshaking(), "conn-1 never established");

        // Phase B — conn-2 still enables 0-RTT client-side and emits
        // early data, but every one of its datagrams is fed to sep2.
        let (ch2, c2) = cep
            .connect(now, make_ccfg(&tls), server_addr, "quic.test")
            .unwrap();
        clients.push((ch2, c2));
        assert!(
            clients[1].1.has_0rtt(),
            "resumed connection did not enable 0-RTT client-side"
        );
        let eid = clients[1]
            .1
            .streams()
            .open(Dir::Bi)
            .expect("cached peer params deny bidirectional streams");
        clients[1]
            .1
            .send_stream(eid)
            .write(MARKER)
            .expect("queue early stream data");

        let mut sconn2: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut cd2: Vec<Vec<u8>> = Vec::new();
        let mut sd2: Vec<Vec<u8>> = Vec::new();
        let mut extra = 0u32;
        for _ in 0..4000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn2,
                &mut sep2,
                client_addr,
                server_addr,
                &mut cd2,
                &mut sd2,
                &mut tx,
                &mut out,
            );
            if !clients[1].1.is_handshaking() {
                extra += 1;
                if extra > 20 {
                    break;
                }
            }
            now += Duration::from_millis(1);
        }

        // The doomed 0-RTT packets still crossed the wire and still
        // decrypt under conn-2's client early-traffic secret.
        let early = kl
            .get("CLIENT_EARLY_TRAFFIC_SECRET")
            .expect("no CLIENT_EARLY_TRAFFIC_SECRET logged");
        let ek = packet_keys(&early, PacketSuite::Aes128GcmSha256);
        let mut zrtt = 0u32;
        let mut marker_seen = false;
        for d in &cd2 {
            if let Some((_, pt)) = decrypt_0rtt(d, &ek) {
                zrtt += 1;
                if stream_payloads(&pt).iter().any(|p| p == MARKER) {
                    marker_seen = true;
                }
            }
        }
        assert!(zrtt > 0, "no 0-RTT packet decrypted on the rejected flow");
        assert!(marker_seen, "rejected 0-RTT plaintext lacks the marker");

        // Rejection, observable client-side: EE carries no early_data.
        assert_eq!(
            clients[1].1.crypto_session().early_data_accepted(),
            Some(false),
        );
        assert!(!clients[1].1.accepted_0rtt());

        // Rejection semantics are DISCARD, not silent requeue:
        // `StreamsState::zero_rtt_rejected` removes every outgoing
        // stream's send state and clears pending — the application must
        // rewrite. Prove no conn-2 1-RTT packet captured so far carries
        // the marker (under the SECOND CLIENT_TRAFFIC_SECRET_0; conn-1's
        // is the first).
        let secs = kl.get_all("CLIENT_TRAFFIC_SECRET_0");
        assert!(secs.len() >= 2, "conn-2 never reached 1-RTT keys");
        let k2 = packet_keys(&secs[1], PacketSuite::Aes128GcmSha256);
        let cdcil = last_initial_scid(&sd2)
            .expect("no server Initial for conn-2")
            .len();
        let leaked = cd2.iter().any(|d| {
            decode_1rtt(d, cdcil, &k2, 0)
                .is_some_and(|(_, pt)| stream_payloads(&pt).iter().any(|p| p == MARKER))
        });
        assert!(
            !leaked,
            "rejected early data must not be silently retransmitted"
        );

        // Application-level recovery: `next` was reset to 0, so the
        // reopened stream reuses id 0; its rewritten bytes go out under
        // 1-RTT keys this time and must reach the server stream.
        let eid2 = clients[1]
            .1
            .streams()
            .open(Dir::Bi)
            .expect("post-rejection stream reopen denied");
        assert_eq!(eid2, eid, "rejected stream id was not reclaimed");
        clients[1]
            .1
            .send_stream(eid2)
            .write(MARKER)
            .expect("rewrite early stream data");
        let mut resent = false;
        for _ in 0..2000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn2,
                &mut sep2,
                client_addr,
                server_addr,
                &mut cd2,
                &mut sd2,
                &mut tx,
                &mut out,
            );
            resent = cd2.iter().any(|d| {
                decode_1rtt(d, cdcil, &k2, 0)
                    .is_some_and(|(_, pt)| stream_payloads(&pt).iter().any(|p| p == MARKER))
            });
            if resent {
                break;
            }
            now += Duration::from_millis(1);
        }
        assert!(resent, "rewritten data never reached the wire under 1-RTT");

        // Delivered exactly once on the accepting side — via the
        // rewritten 1-RTT copy, since sep2 never had the early keys.
        let mut st = sconn2[0].1.recv_stream(eid);
        let mut chunks = st
            .read(true)
            .expect("server-side stream unreadable after rewrite");
        let mut got = Vec::new();
        while let Ok(Some(chunk)) = chunks.next(usize::MAX) {
            got.extend_from_slice(&chunk.bytes);
        }
        assert_eq!(got, MARKER, "server stream payload != rewritten data");

        // Server-side stream-level response to the rejected early
        // bytes: NONE. sep2's fresh ticket key made conn-1's ticket
        // opaque, so it never possessed the early keys — the doomed
        // stream simply never existed server-side, and no RST/STOP is
        // owed for data that was never readable. Decode every conn-2
        // server→client 1-RTT packet (its SERVER_TRAFFIC_SECRET_0 is
        // keylog entry [1]; the DCID is conn-2's client-chosen CID =
        // SCID field of its own Initial) and walk frame types.
        let ssecs = kl.get_all("SERVER_TRAFFIC_SECRET_0");
        assert!(ssecs.len() >= 2, "conn-2 server never reached 1-RTT");
        let sk2 = packet_keys(&ssecs[1], PacketSuite::Aes128GcmSha256);
        let sdcil = last_initial_scid(&cd2)
            .expect("no client Initial for conn-2")
            .len();
        let mut srv_1rtt = 0u32;
        let mut response_frames = 0u32;
        for d in &sd2 {
            if let Some((_, pt)) = decode_1rtt(d, sdcil, &sk2, 0) {
                srv_1rtt += 1;
                response_frames += frame_types(&pt)
                    .iter()
                    .filter(|t| matches!(t, 0x04 | 0x05 | 0x1c | 0x1d))
                    .count() as u32;
            }
        }
        assert!(srv_1rtt > 0, "no conn-2 server 1-RTT packet decoded");
        assert_eq!(
            response_frames, 0,
            "rejecting server emitted a stream-level response for unreadable early bytes"
        );
    }

    /// Counter-arm to `wire_0rtt_early_data_decodes_on_wire`'s arm-2:
    /// install a REAL ticketer (`rustls::crypto::ring::Ticketer` — an
    /// AEAD TicketRotator) and observe that cross-instance 0-RTT replay
    /// is impossible BY CONSTRUCTION on this stack, not merely by
    /// single-use storage. rustls strips `max_early_data_size` from
    /// stateless tickets outright ("We implement RFC8446 section 8.1:
    /// by enforcing that 0-RTT is only possible if using stateful
    /// resumption" — tls13::emit_ticket) and additionally gates
    /// `early_data_configured` on `!ticketer.enabled()`. So conn-2's
    /// `has_0rtt` is false from the start — no early keys, no 0-RTT
    /// packets on the wire — while the ticket itself remains genuinely
    /// replayable: the same captured flight resumes on BOTH endpoints
    /// (small resumption flight, no Certificate), proving replay
    /// protection lives in ticket-issuance policy, not the transport.
    #[test]
    fn wire_0rtt_stateless_ticketer_blocks_early_data() {
        let client_addr: SocketAddr = "127.0.0.1:55558".parse().unwrap();
        let server_addr: SocketAddr = "127.0.0.1:4436".parse().unwrap();

        let kl = Arc::new(Keylog::default());
        let mut tls =
            crate::tls::insecure_config_suites(&[rustls::CipherSuite::TLS13_AES_128_GCM_SHA256]);
        tls.key_log = kl.clone();
        tls.alpn_protocols = vec![b"hq-29".to_vec()];
        tls.enable_early_data = true;
        let tls = Arc::new(tls);

        let mut stls = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                vec![
                    CertificateDer::from(pem_der(LEAF_PEM)),
                    CertificateDer::from(pem_der(CA_PEM)),
                ],
                PrivateKeyDer::try_from(pem_der(KEY_PEM)).expect("key"),
            )
            .expect("server tls");
        stls.alpn_protocols = vec![b"hq-29".to_vec()];
        stls.max_early_data_size = u32::MAX;
        // Server-side keylog so the replay endpoint's conns expose
        // their handshake secrets for wire decode too.
        stls.key_log = kl.clone();
        // Stateless AEAD tickets: the rotator's keys live inside this
        // one ServerConfig, so every endpoint sharing the Arc can
        // unwrap any ticket it ever minted — no storage, no take().
        stls.ticketer = rustls::crypto::ring::Ticketer::new().expect("ticketer");
        assert!(stls.ticketer.enabled(), "ticketer must be enabled");

        let qstls = Arc::new(qp::crypto::rustls::QuicServerConfig::try_from(stls).unwrap());
        let make_sep = |qstls: &Arc<qp::crypto::rustls::QuicServerConfig>| {
            let mut scfg = qp::ServerConfig::with_crypto(qstls.clone());
            scfg.transport_config(transport_config(5, ""));
            let mut cfg = EndpointConfig::default();
            cfg.max_udp_payload_size(1200).unwrap();
            Endpoint::new(Arc::new(cfg), Some(Arc::new(scfg)), true, None)
        };
        let mut sep = make_sep(&qstls);
        let mut sep_replay = make_sep(&qstls);
        let mut cep = Endpoint::new(Arc::new(EndpointConfig::default()), None, false, None);

        let make_ccfg = |tls: &Arc<rustls::ClientConfig>| {
            let qtls = qp::crypto::rustls::QuicClientConfig::try_from(tls.clone()).unwrap();
            let mut ccfg = ClientConfig::new(Arc::new(qtls));
            ccfg.transport_config(transport_config_h3(30, ""));
            ccfg
        };
        let mut now = Instant::now();
        let mut clients: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut sconn: Vec<(ConnectionHandle, Connection)> = Vec::new();
        let mut tx = Vec::with_capacity(16384);
        let mut out = Vec::with_capacity(16384);
        let mut cd: Vec<Vec<u8>> = Vec::new();
        let mut sd: Vec<Vec<u8>> = Vec::new();

        // Phase A — conn-1 to completion plus a ticket-flight window.
        let (ch1, c1) = cep
            .connect(now, make_ccfg(&tls), server_addr, "quic.test")
            .unwrap();
        clients.push((ch1, c1));
        let mut settled = 0u32;
        for _ in 0..2000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn,
                &mut sep,
                client_addr,
                server_addr,
                &mut cd,
                &mut sd,
                &mut tx,
                &mut out,
            );
            if clients[0].1.is_handshaking() {
                settled = 0;
            } else {
                settled += 1;
                if settled > 80 {
                    break;
                }
            }
            now += Duration::from_millis(1);
        }
        assert!(!clients[0].1.is_handshaking(), "conn-1 never established");

        // Phase B — conn-2 resumes via the AEAD ticket, but rustls
        // stripped `max_early_data_size` from it (see emit_ticket), so
        // the stored session carries no early-data permission and
        // `has_0rtt` is false at connect: there is nothing to queue,
        // no CLIENT_EARLY_TRAFFIC_SECRET, no 0-RTT packet class at all.
        let (ch2, c2) = cep
            .connect(now, make_ccfg(&tls), server_addr, "quic.test")
            .unwrap();
        clients.push((ch2, c2));
        assert!(
            !clients[1].1.has_0rtt(),
            "stateless ticket unexpectedly granted 0-RTT"
        );
        let sd1_end = sd.len();
        let cd1_end = cd.len();
        let mut settled2 = 0u32;
        for _ in 0..2000 {
            pump_once(
                now,
                &mut clients,
                &mut cep,
                &mut sconn,
                &mut sep,
                client_addr,
                server_addr,
                &mut cd,
                &mut sd,
                &mut tx,
                &mut out,
            );
            if clients[1].1.is_handshaking() {
                settled2 = 0;
            } else {
                settled2 += 1;
                if settled2 > 60 {
                    break;
                }
            }
            now += Duration::from_millis(1);
        }
        assert!(!clients[1].1.is_handshaking(), "conn-2 never established");
        // rustls derives (and keylogs) the early traffic secret as
        // part of the resumption key schedule even when the ticket
        // lacks early-data permission — derived ≠ used. If a secret
        // exists it must still not open a single datagram.
        if let Some(early) = kl.get("CLIENT_EARLY_TRAFFIC_SECRET") {
            let ek = packet_keys(&early, PacketSuite::Aes128GcmSha256);
            assert!(
                cd.iter().all(|d| decrypt_0rtt(d, &ek).is_none()),
                "an unused early secret nevertheless decrypted a packet"
            );
        }
        // Resumption really happened: decode conn-2's server Handshake
        // CRYPTO stream and walk the TLS messages — a resumed flight
        // carries EE + Finished (+ tickets) but NO Certificate(0x0b)
        // or CertificateVerify(0x0f); a full one must carry both.
        let init2 = cd
            .iter()
            .rev()
            .find(|d| d[0] & 0x80 != 0 && (d[0] & 0x30) >> 4 == 0)
            .expect("no conn-2 client Initial");
        let odcid2 = init2[6..6 + init2[5] as usize].to_vec();
        let cid2 = last_initial_scid(&cd).expect("no conn-2 client Initial SCID");
        assert!(
            kl.get_all("SERVER_HANDSHAKE_TRAFFIC_SECRET").len() >= 2,
            "conn-2 server never logged hs keys"
        );
        // Decode `dgrams` for the conn whose client SCID is `want` —
        // try every logged secret (re-fetched per call so replay conns'
        // server-side secrets count too) — and walk the TLS messages.
        let hs_msgs = |dgrams: &[Vec<u8>], want: &[u8], odcid: &[u8]| {
            let mut types = Vec::new();
            for s in kl.get_all("SERVER_HANDSHAKE_TRAFFIC_SECRET") {
                let hsk = packet_keys(&s, PacketSuite::Aes128GcmSha256);
                let mut frags = Vec::new();
                for d in dgrams {
                    if d.len() < 7 || d[0] & 0x80 == 0 {
                        continue;
                    }
                    let dcil = d[5] as usize;
                    if d.get(6..6 + dcil) != Some(want) {
                        continue;
                    }
                    for (t, off, data) in dgram_crypto(d, odcid, true, Some(&hsk)) {
                        if t == 2 {
                            frags.push((off, data));
                        }
                    }
                }
                let stream = reassemble(&frags);
                let mut p = 0usize;
                while p + 4 <= stream.len() {
                    types.push(stream[p]);
                    let l = ((stream[p + 1] as usize) << 16)
                        | ((stream[p + 2] as usize) << 8)
                        | stream[p + 3] as usize;
                    if stream.get(p + 4..p + 4 + l).is_none() {
                        break;
                    }
                    p += 4 + l;
                }
                if types.contains(&0x08) {
                    return types;
                }
                types.clear();
            }
            types
        };
        let types2 = hs_msgs(&sd[sd1_end..], &cid2, &odcid2);
        assert!(
            types2.contains(&0x08),
            "conn-2 flight has no EncryptedExtensions: {types2:x?}"
        );
        assert!(
            !types2.iter().any(|t| *t == 0x0b || *t == 0x0f),
            "conn-2 flight carries Certificate/CV — full handshake, not resumption: {types2:x?}"
        );
        // And nothing 0-RTT ever hit the wire: walk every datagram's
        // coalesced long-header packets by Length — none may carry
        // ptype 1. Early data was impossible before a byte left.
        let has_ptype1 = |d: &Vec<u8>| {
            let mut pos = 0usize;
            while pos < d.len() && d[pos] & 0x80 != 0 {
                let ptype = (d[pos] & 0x30) >> 4;
                if ptype == 1 {
                    return true;
                }
                if ptype == 3 {
                    return false; // Retry/VN carry no Length field
                }
                let mut i = pos + 5;
                let Some(&dcil) = d.get(i) else { return false };
                i += 1 + dcil as usize;
                let Some(&scil) = d.get(i) else { return false };
                i += 1 + scil as usize;
                if ptype == 0 {
                    let Some(tok) = varint(d, &mut i) else {
                        return false;
                    };
                    i += tok as usize;
                }
                let Some(plen) = varint(d, &mut i) else {
                    return false;
                };
                pos = i + plen as usize;
            }
            false
        };
        let zrtt_hdrs = cd.iter().filter(|d| has_ptype1(d)).count();
        assert_eq!(
            zrtt_hdrs, 0,
            "{zrtt_hdrs} datagrams carry 0-RTT packets despite has_0rtt == false"
        );

        // The replay arm — feed conn-2's ENTIRE captured flight to
        // sep_replay. The stateless ticket decrypts here too (nothing
        // was consumed by sep's resumption), so the replayed Initial
        // produces a genuine RESUMED connection — same small flight —
        // yet still no early keys exist anywhere: rustls's §8.1 policy
        // closed the window before the transport ever saw it.
        let mut sconn3: Vec<(ConnectionHandle, Connection)> = Vec::new();
        for d in cd[cd1_end..].iter() {
            out.clear();
            match sep_replay.handle(
                now,
                client_addr,
                Some(server_addr.ip()),
                None,
                BytesMut::from(&d[..]),
                &mut out,
            ) {
                Some(DatagramEvent::NewConnection(inc)) => {
                    out.clear();
                    if let Ok(nc) = sep_replay.accept(inc, now, &mut out, None) {
                        sconn3.push(nc);
                    }
                }
                Some(DatagramEvent::ConnectionEvent(sh, ev)) => {
                    if let Some((_, sc)) = sconn3.iter_mut().find(|(x, _)| *x == sh) {
                        sc.handle_event(ev);
                    }
                }
                _ => {}
            }
        }
        assert!(
            !sconn3.is_empty(),
            "fresh endpoint rejected the replayed flight"
        );
        let mut sd3: Vec<Vec<u8>> = Vec::new();
        for _ in 0..600 {
            for (sh, sc) in sconn3.iter_mut() {
                while let Some(ev) = sc.poll_endpoint_events() {
                    if let Some(ce) = sep_replay.handle_event(*sh, ev) {
                        sc.handle_event(ce);
                    }
                }
                loop {
                    tx.clear();
                    let Some(t) = sc.poll_transmit(now, 1, &mut tx) else {
                        break;
                    };
                    sd3.push(tx[..t.size].to_vec());
                }
                if sc.poll_timeout().is_some_and(|t| t <= now) {
                    sc.handle_timeout(now);
                }
            }
            now += Duration::from_millis(1);
        }
        assert!(!sd3.is_empty(), "replayed conn emitted no flight");
        // Same wire-level discriminator on the replayed flight: the
        // stateless ticket decrypted on sep_replay too, so its flight
        // is the resumption shape — EE present, no Certificate. Its
        // packets also carry conn-2's client SCID as their DCID.
        let types3 = hs_msgs(&sd3, &cid2, &odcid2);
        assert!(
            types3.contains(&0x08),
            "replay flight has no EncryptedExtensions: {types3:x?}"
        );
        assert!(
            !types3.iter().any(|t| *t == 0x0b || *t == 0x0f),
            "replay flight carries Certificate/CV — ticket did NOT resume on fresh endpoint: {types3:x?}"
        );
        for (_, sc) in sconn3.iter_mut() {
            assert!(
                !sc.has_0rtt(),
                "replay conn has early keys — §8.1 construction broken"
            );
        }
    }
}
