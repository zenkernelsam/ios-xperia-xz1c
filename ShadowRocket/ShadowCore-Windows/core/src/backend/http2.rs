//! `DLWHTTP2Backend` — the `HTTP2`/`HTTP3` server kinds (both map to this
//! class): a CONNECT tunnel over a real HTTP/2 session.
//!
//! Evidence (PacketTunnel):
//!   `-[DLWHTTP2Backend backendHandshake]` emits `[authority][auth]` as two
//!   length-prefixed strings to `writeProxyWithData:`, which
//!   `-[DLWHTTP2Session submitProxyPayload:withStreamId:]` decodes into
//!   CONNECT pseudo-headers: `:method CONNECT`, `:authority <blob0>`,
//!   `accept-encoding: identity`, `user-agent <UA>`, and — when the auth
//!   blob is non-empty — `proxy-authorization: <blob1>` (`Basic <b64>`,
//!   `settings->var0` = `base64(user:password)`). A `padding` server flag
//!   adds a `padding:` header of 16 hex nibbles + `~` fill (16..31 chars).
//!   `muxSessionDidHandshake` submits SETTINGS{push=0, streams=inf,
//!   init_window=4MiB, max_frame=0xffffff} + conn WINDOW_UPDATE +4MiB and
//!   arms a 30s PING timer — all reproduced in `crate::h2::Session`.
//!   `backendReadData:`/`backendWriteData:` pass stream bytes through;
//!   datagrams go through the inherited `DLWUoTBackend` machinery — the
//!   authority becomes `sp.v2.udp-over-tcp.arpa:0` (or `sp.udp…` on v1;
//!   bare `_udp2` is the TrustTunnel subclass, not this backend) and every
//!   payload is a UoT frame inside DATA.
//!   TLS rides `server.backendTlsSettings` with ALPN `h2`.

use super::{Backend, Server};
use crate::h2;
use crate::io_util::Stream;
use crate::socks::encode_addr_parts;
use crate::tls;
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

/// `+[NSURLSession browserUserAgent]` — the iOS Safari string the session
/// caches. Host-derived fields (device, OS build) pin to a current iPhone.
const USER_AGENT: &str = "Mozilla/5.0 (iPhone; CPU iPhone OS 18_7 like Mac OS X) \
     AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.7 Mobile/15E148 Safari/604.1";
/// `submitProxyPayload:`'s UA when `isTrustTunnel` — the TrustTunnel
/// subclass's identity string instead of the browser UA.
const TT_USER_AGENT: &str = "TrustTunnel/1.0";

/// `backendHandshake`'s authority string: `host:port`, IPv6 bracketed; for
/// datagrams the magic UoT host at port 0 (`TrustTunnel`'s bare `_udp2`
/// belongs to that subclass).
fn authority(host: &str, port: u16) -> String {
    if host.contains(':') {
        format!("[{host}]:{port}")
    } else {
        format!("{host}:{port}")
    }
}

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}

/// `settings->var0`: `base64(user:password)` when both are non-empty, then
/// the CONNECT carries `proxy-authorization: Basic <b64>`.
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

/// The `padding` server flag's header value: `arc4random` hex nibbles[16]
/// then `~` fill to `16 + arc4random_uniform(16)` total.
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

fn rand_u32() -> u32 {
    use std::time::{SystemTime, UNIX_EPOCH};
    static SEED: std::sync::atomic::AtomicU64 = std::sync::atomic::AtomicU64::new(0);
    let mut s = SEED.load(std::sync::atomic::Ordering::Relaxed);
    if s == 0 {
        s = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map(|d| d.as_nanos() as u64)
            .unwrap_or(0x9e3779b97f4a7c15)
            | 1;
        SEED.store(s, std::sync::atomic::Ordering::Relaxed);
    }
    // xorshift64*
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    SEED.store(s, std::sync::atomic::Ordering::Relaxed);
    ((s.wrapping_mul(0x2545F4914F6CDD1D)) >> 32) as u32
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err("http2: server needs host and port".into());
    }
    let tls = if srv.tls {
        let sni = if srv.sni.is_empty() {
            srv.host.clone()
        } else {
            srv.sni.clone()
        };
        Some(sni)
    } else {
        None
    };
    Ok(Box::new(Http2 {
        srv: srv.clone(),
        tls,
        trust_tunnel: srv.kind == "TrustTunnel",
    }))
}

struct Http2 {
    srv: Server,
    /// TLS peer name resolved at build — `None` for h2c.
    tls: Option<String>,
    /// `DLWTrustTunnelBackend` — the HTTP2 subclass with `isTrustTunnel=1`:
    /// UA `TrustTunnel/1.0`, datagram authority `_udp2`, and the
    /// `[len:4BE][37B hdr][payload]` datagram dialect instead of UoT.
    trust_tunnel: bool,
}

impl Http2 {
    /// TCP to the node, TLS-wrapped with ALPN `h2` when the server asks —
    /// `tlsSettingsForTcpSocket:` → `backendTlsSettings`.
    fn transport(&self) -> io::Result<Box<dyn Stream>> {
        let tcp = crate::chain_proxy::connect_server(&self.srv)?;
        self.transport_over(self.srv.shadow_tls_over(tcp)?, false)
    }

    /// `transport` over an already-open pipe — a chained exit arrives with
    /// the wrap's TLS spoken, so `self.tls` must not run twice; the caller
    /// passes `tls_ready` to drop the stage entirely.
    fn transport_over(
        &self,
        over: Box<dyn Stream>,
        tls_ready: bool,
    ) -> io::Result<Box<dyn Stream>> {
        match &self.tls {
            Some(sni) if !tls_ready => {
                let roots = Arc::new(tls::public_roots());
                let s = tls::connect_over_resolved(
                    over,
                    sni,
                    &self.srv.host,
                    roots,
                    &self.srv.h2_session_alpn(false),
                    self.srv.allow_insecure,
                    &self.srv.fragment_cfg(),
                    self.srv.pin_sha256(),
                    self.srv.client_auth(),
                )?;
                Ok(Box::new(s))
            }
            _ => Ok(over),
        }
    }

    fn session(&self, authority: &str) -> io::Result<h2::Session> {
        let io = self.transport()?;
        self.session_over(io, authority)
    }

    fn session_over(&self, io: Box<dyn Stream>, authority: &str) -> io::Result<h2::Session> {
        let padding = self.srv.padding.then(|| padding_value());
        let ua = if self.trust_tunnel {
            TT_USER_AGENT
        } else {
            USER_AGENT
        };
        h2::Session::open(
            io,
            authority,
            proxy_auth(&self.srv.user, &self.srv.password).as_deref(),
            ua,
            padding.as_deref(),
        )
    }
}

impl Backend for Http2 {
    fn name(&self) -> &str {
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
        let session = self.session(&authority(host, port))?;
        session.set_nonblocking(true)?;
        Ok(Box::new(H2Stream {
            s: Arc::new(Mutex::new(session)),
        }))
    }

    /// The chain leg — the forward hop's pipe carries the wrap's TLS, so
    /// the h2 CONNECT session opens over it directly.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, "target must be host:port")
        })?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;
        let session = self.session_over(transport, &authority(host, port))?;
        session.set_nonblocking(true)?;
        Ok(Box::new(H2Stream {
            s: Arc::new(Mutex::new(session)),
        }))
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn super::Datagrams>> {
        if self.trust_tunnel {
            let session = self.session("_udp2")?;
            session.set_nonblocking(true)?;
            return Ok(Box::new(TtUdp {
                s: Arc::new(Mutex::new(session)),
                addr: tt_target(host, port)?,
                buf: Vec::new(),
                packets: VecDeque::new(),
            }));
        }
        let v2 = self.srv.uot == 2;
        let magic = if v2 {
            "sp.v2.udp-over-tcp.arpa"
        } else {
            "sp.udp-over-tcp.arpa"
        };
        let session = self.session(&format!("{magic}:0"))?;
        session.set_nonblocking(true)?;
        Ok(Box::new(H2Udp {
            s: Arc::new(Mutex::new(session)),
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

    /// `socketWithServer:`'s `supportsRelay` arm — `uot` or TrustTunnel is
    /// `DLWTcpRelaySocket`: the CONNECT association rides the forward hop's
    /// pipe instead of the node's own transport.
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn super::Datagrams>> {
        if self.trust_tunnel {
            let session = self.session_over(transport, "_udp2")?;
            session.set_nonblocking(true)?;
            return Ok(Box::new(TtUdp {
                s: Arc::new(Mutex::new(session)),
                addr: tt_target(host, port)?,
                buf: Vec::new(),
                packets: VecDeque::new(),
            }));
        }
        let v2 = self.srv.uot == 2;
        let magic = if v2 {
            "sp.v2.udp-over-tcp.arpa"
        } else {
            "sp.udp-over-tcp.arpa"
        };
        let session = self.session_over(transport, &format!("{magic}:0"))?;
        session.set_nonblocking(true)?;
        Ok(Box::new(H2Udp {
            s: Arc::new(Mutex::new(session)),
            v2,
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

    /// `supportsRelay` for an HTTP2 head is `uot != 0`; TrustTunnel qualifies
    /// through `udp && supportsUdp` — both build their association over the
    /// chained transport.
    fn udp_over_transport(&self) -> bool {
        self.trust_tunnel || self.srv.uot != 0
    }
}

/// The CONNECT stream as a `Stream`: all state lives in the shared
/// session so `dup` halves behave like the original's two-sided socket.
struct H2Stream {
    s: Arc<Mutex<h2::Session>>,
}

impl Read for H2Stream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.s.lock().expect("h2").read(buf)
    }
}

impl Write for H2Stream {
    fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        self.s.lock().expect("h2").write(data)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.s.lock().expect("h2").flush()
    }
}

impl Stream for H2Stream {
    // This facade shares one I/O lock across both directions.
    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(H2Stream { s: self.s.clone() }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.s.lock().expect("h2").shutdown_write()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.s.lock().expect("h2").set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.s.lock().expect("h2").poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.s
            .lock()
            .expect("h2")
            .poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.s.lock().expect("h2").poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.s.lock().expect("h2").wants_write()
    }
}

/// The UoT datagram channel inside DATA frames — `DLWUoTBackend`'s
/// `forwardBuffer:`/`parseWithBytes:`/`backendReadNextDatagram`, the same
/// dialect `SsUoT` speaks: v2 emits `[01][addr][len][p]` once then
/// `[len][p]`, v1 tags `[addr][len][p]` per packet and strips the reply's
/// tagged address via the resync scan (states 3/4/5).
struct H2Udp {
    s: Arc<Mutex<h2::Session>>,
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

impl H2Udp {
    /// `parseWithBytes:length:` — feed stream bytes through the packet
    /// machine; completed payloads queue for `recv`.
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
                _ => return Err(invalid("h2 uot: parser state")),
            }
        }
        Ok(())
    }
}

impl super::Datagrams for H2Udp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        // `forwardBuffer:payload:` — the address rides the first v2 frame
        // (behind the 0x01 tag) and every v1 frame.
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
        let mut s = self.s.lock().expect("h2");
        s.queue_data(&out, false);
        s.flush()
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        loop {
            if let Some(pkt) = self.packets.pop_front() {
                if pkt.len() > buf.len() {
                    return Err(invalid("h2 uot reply larger than the caller's buffer"));
                }
                buf[..pkt.len()].copy_from_slice(&pkt);
                return Ok(pkt.len());
            }
            let mut tmp = [0u8; 16384];
            let n = self.s.lock().expect("h2").read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "h2 uot channel closed",
                ));
            }
            self.feed(&tmp[..n])?;
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.s.lock().expect("h2").poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.s.lock().expect("h2").wants_write()
    }
}

/// The TrustTunnel datagram channel — `DLWUoTPacketParser`'s
/// `isTrustTunnel` branch of `forwardBuffer:` and the session's
/// `parseUdp:bytes:length:`:
///
///   send: `[BE32(payload+37)][37-byte header][payload]` where the header
///         holds the raw destination — v4 at absolute offset 34, v6 at 22,
///         port at 38 (domains unsupported, same as the binary which
///         falls through without writing an address).
///   recv: `[BE32(hdr+payload)][36-byte header][payload]` — the frame
///         length covers everything after itself; the stream id sits at
///         offset 0x24 and the payload begins at 0x28.
struct TtUdp {
    s: Arc<Mutex<h2::Session>>,
    /// The 37-byte destination header the send frame carries.
    addr: [u8; 37],
    buf: Vec<u8>,
    packets: VecDeque<Vec<u8>>,
}

/// `forwardBuffer:`'s TrustTunnel header — 37 zeroed bytes with the raw
/// IP packed at 34 (v4) / 22 (v6) and the port at 38, all absolute
/// offsets from the frame start (header bytes 30/18/34 relative).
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

/// `connectToHost:port:`'s `supportsIPOnly` arm — TrustTunnel is the only
/// `supportsIPOnly` type, so a non-IP UDP destination is resolved through
/// `DLWDNSTunnel.lookup` before the relay connects: the `_udp2` datagram
/// always carries a literal IP, never a name.
fn tt_target(host: &str, port: u16) -> io::Result<[u8; 37]> {
    match host.parse::<std::net::IpAddr>() {
        Ok(_) => tt_addr(host, port),
        Err(_) => {
            let ip = crate::dns_tunnel::resolve_dial(host, 0)?
                .into_iter()
                .next()
                .ok_or_else(|| invalid("trusttunnel resolve produced nothing"))?;
            tt_addr(&ip.ip().to_string(), port)
        }
    }
    .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))
}

impl super::Datagrams for TtUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut out = Vec::with_capacity(data.len() + 41);
        out.extend_from_slice(&((data.len() + 37) as u32).to_be_bytes());
        out.extend_from_slice(&self.addr);
        out.extend_from_slice(data);
        let mut s = self.s.lock().expect("h2");
        s.queue_data(&out, false);
        s.flush()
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
            let n = self.s.lock().expect("h2").read(&mut tmp)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "trusttunnel udp channel closed",
                ));
            }
            // `parseUdp:bytes:length:` — accumulate, then while a full
            // `[len:4BE][body]` frame sits in the buffer, strip the
            // 36-byte header and queue the payload. The binary's parser
            // bails (`v4=0`, dead state 6) when the length's top two bytes
            // are set or the frame is shorter than its 36-byte header —
            // either way the channel is dead, so we error rather than
            // stall on bytes that can never complete.
            self.buf.extend_from_slice(&tmp[..n]);
            while self.buf.len() >= 4 {
                let len = u32::from_be_bytes(self.buf[..4].try_into().unwrap()) as usize;
                if len < 36 || len >= 0x10000 {
                    return Err(invalid("trusttunnel reply length out of range"));
                }
                if self.buf.len() < len + 4 {
                    break;
                }
                self.packets.push_back(self.buf[40..len + 4].to_vec());
                self.buf.drain(..len + 4);
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.s.lock().expect("h2").poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.s.lock().expect("h2").wants_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::h2::PREFACE;
    use std::net::TcpListener;
    use std::sync::mpsc;
    use std::time::Duration;

    fn srv() -> Server {
        Server {
            kind: "HTTP2".into(),
            host: "127.0.0.1".into(),
            port: 1,
            ..Default::default()
        }
    }

    /// Grab `v` at `mutex` before `dur` expires — the nonblocking pump has
    /// no blocking read in tests.
    fn take<T>(rx: &mpsc::Receiver<T>, dur: Duration) -> T {
        rx.recv_timeout(dur).expect("timed out")
    }

    #[test]
    fn authority_formats_like_the_blob() {
        assert_eq!(authority("example.com", 443), "example.com:443");
        assert_eq!(authority("::1", 443), "[::1]:443");
        assert_eq!(authority("127.0.0.1", 8080), "127.0.0.1:8080");
    }

    #[test]
    fn proxy_auth_is_basic_b64() {
        assert_eq!(proxy_auth("u", "p"), Some("Basic dTpw".to_string()));
        assert_eq!(proxy_auth("", "p"), None);
        assert_eq!(proxy_auth("u", ""), None);
    }

    /// `supportsIPOnly` arm — a TrustTunnel UDP flow resolves a domain
    /// destination to a literal IP before the `_udp2` datagram is built.
    #[test]
    fn tt_target_resolves_names_to_ips() {
        // Literal IPs pass through untouched at their offsets.
        let v4 = tt_target("8.8.8.8", 53).unwrap();
        assert_eq!(&v4[30..34], &[8, 8, 8, 8]);
        assert_eq!(&v4[34..36], &53u16.to_be_bytes());
        let v6 = tt_target("::1", 53).unwrap();
        assert_eq!(
            &v6[18..34],
            &[0; 15]
                .iter()
                .chain([1].iter())
                .copied()
                .collect::<Vec<u8>>()[..]
        );
        // A name resolves and lands in an IP slot — never the raw name.
        let named = tt_target("localhost", 53).unwrap();
        let v4 = &named[30..34] != &[0; 4];
        let v6 = &named[18..34] != &[0; 16];
        assert!(v4 || v6, "localhost must resolve to a literal IP");
        assert_eq!(&named[34..36], &53u16.to_be_bytes());
        // An unresolvable name surfaces as an error, not a zero address.
        assert!(tt_target("nonexistent.invalid.", 53).is_err());
    }

    /// The CONNECT HEADERS block decodes to exactly the binary's field set
    /// — order and values, `proxy-authorization` only with credentials.
    #[test]
    fn connect_headers_match_submit_proxy_payload() {
        let b = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut s = srv();
        s.port = b.local_addr().unwrap().port();
        s.user = "u".into();
        s.password = "p".into();
        let (tx, rx) = mpsc::channel();
        std::thread::spawn(move || {
            let mut conn = b.accept().unwrap().0;
            let mut got = Vec::new();
            conn.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
                .unwrap();
            let mut buf = [0u8; 4096];
            loop {
                match conn.read(&mut buf) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => {
                        got.extend_from_slice(&buf[..n]);
                        // preface(24)+SETTINGS(9+24)+WINDOW_UPDATE(9+4)=70,
                        // then HEADERS: 9-byte head + payload — stop once
                        // the whole block has landed.
                        if got.len() >= 79 {
                            let hlen = u32::from_be_bytes([0, got[70], got[71], got[72]]) as usize;
                            if got.len() >= 79 + hlen {
                                break;
                            }
                        }
                    }
                }
            }
            tx.send(got).unwrap();
        });
        let st = Http2 {
            srv: s.clone(),
            tls: None,
            trust_tunnel: false,
        }
        .session("example.com:443")
        .expect("session");
        let wire = take(&rx, Duration::from_secs(6));
        assert!(wire.starts_with(h2::PREFACE), "preface first");
        // SETTINGS frame right after the preface, our 4 entries.
        let after = &wire[PREFACE.len()..];
        assert_eq!(after[3], h2::SETTINGS, "SETTINGS follows the preface");
        let mut iv = Vec::new();
        for (id, val) in [(2u32, 0u32), (3, 0x7fffffff), (4, 0x400000), (5, 0xffffff)] {
            iv.extend_from_slice(&(id as u16).to_be_bytes());
            iv.extend_from_slice(&val.to_be_bytes());
        }
        assert_eq!(&after[9..9 + 24], iv.as_slice());
        // conn WINDOW_UPDATE +4MiB
        let wu = &after[9 + 24..];
        assert_eq!(wu[3], h2::WINDOW_UPDATE);
        assert_eq!(&wu[9..13], &0x400000u32.to_be_bytes());
        // HEADERS on stream 1 → decode the block → the binary's field set.
        let h = &wu[13..];
        assert_eq!(h[3], h2::HEADERS);
        assert_eq!(h[4] & h2::FLAG_END_HEADERS, h2::FLAG_END_HEADERS);
        assert_eq!(
            u32::from_be_bytes([h[5], h[6], h[7], h[8]]) & 0x7fff_ffff,
            1
        );
        let hlen = u32::from_be_bytes([0, h[0], h[1], h[2]]) as usize;
        let mut dec = h2::hpack::Decoder::new();
        let fields = dec.decode(&h[9..9 + hlen]).unwrap();
        let fields: Vec<(&str, &str)> = fields
            .iter()
            .map(|(a, b)| (a.as_str(), b.as_str()))
            .collect();
        assert_eq!(
            fields,
            vec![
                (":method", "CONNECT"),
                (":authority", "example.com:443"),
                ("accept-encoding", "identity"),
                ("user-agent", USER_AGENT),
                ("proxy-authorization", "Basic dTpw"),
            ]
        );
        let _ = st;
    }

    /// A scripted peer: reads the client's preface+CONNECT, answers 200,
    /// then pipes DATA both ways — the full tunnel relay.
    #[test]
    fn dial_tunnels_data_over_the_connect_stream() {
        let ln = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = ln.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let mut conn = ln.accept().unwrap().0;
            let mut preface = vec![0u8; 24 + 9 + 24 + 9 + 4];
            conn.read_exact(&mut preface).unwrap();
            // HEADERS frame (END_HEADERS, no END_STREAM) — consume it.
            let mut head = [0u8; 9];
            conn.read_exact(&mut head).unwrap();
            let hlen = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
            let mut hb = vec![0u8; hlen];
            conn.read_exact(&mut hb).unwrap();
            // Our SETTINGS (empty) + response :status 200 on stream 1.
            let mut resp = Vec::new();
            resp.extend_from_slice(&h2::frame(h2::SETTINGS, 0, 0, &[]));
            let block = h2::hpack::encode(&[(":status", "200")]);
            resp.extend_from_slice(&h2::frame(h2::HEADERS, h2::FLAG_END_HEADERS, 1, &block));
            conn.write_all(&resp).unwrap();
            // Echo loop at frame level: DATA → same DATA back.
            loop {
                let mut h = [0u8; 9];
                if conn.read_exact(&mut h).is_err() {
                    return;
                }
                let len = u32::from_be_bytes([0, h[0], h[1], h[2]]) as usize;
                let mut p = vec![0u8; len];
                if conn.read_exact(&mut p).is_err() {
                    return;
                }
                if h[3] == h2::DATA && len > 0 {
                    let f = h2::frame(h2::DATA, 0, 1, &p);
                    if conn.write_all(&f).is_err() {
                        return;
                    }
                }
            }
        });
        let mut s = srv();
        s.port = port;
        let backend = new(&s).unwrap();
        let mut st = backend.dial("127.0.0.1:9").expect("dial");
        st.write_all(b"ping-payload").unwrap();
        st.set_nonblocking(true).unwrap();
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 64];
        while std::time::Instant::now() < deadline && got.len() < 12 {
            match st.read(&mut buf) {
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5))
                }
                Err(e) => panic!("read: {e}"),
            }
        }
        assert_eq!(got, b"ping-payload", "DATA echo through the tunnel");
    }

    /// `END_STREAM`/`RST_STREAM` on the stream surface as EOF/error, and a
    /// non-200 response fails the read once the stream closes.
    #[test]
    fn rst_and_refusal_surface() {
        let ln = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = ln.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let mut conn = ln.accept().unwrap().0;
            let mut preface = vec![0u8; 24 + 9 + 24 + 9 + 4];
            conn.read_exact(&mut preface).unwrap();
            let mut head = [0u8; 9];
            conn.read_exact(&mut head).unwrap();
            let hlen = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
            let mut hb = vec![0u8; hlen];
            conn.read_exact(&mut hb).unwrap();
            let mut resp = Vec::new();
            resp.extend_from_slice(&h2::frame(h2::SETTINGS, 0, 0, &[]));
            let block = h2::hpack::encode(&[(":status", "403")]);
            resp.extend_from_slice(&h2::frame(
                h2::HEADERS,
                h2::FLAG_END_HEADERS | h2::FLAG_END_STREAM,
                1,
                &block,
            ));
            conn.write_all(&resp).unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let mut s = srv();
        s.port = port;
        let backend = new(&s).unwrap();
        let mut st = backend.dial("127.0.0.1:9").expect("dial");
        st.set_nonblocking(true).unwrap();
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let mut buf = [0u8; 64];
        let got = loop {
            match st.read(&mut buf) {
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline);
                    std::thread::sleep(Duration::from_millis(5));
                }
                other => break other,
            }
        };
        let err = got.expect_err("a refused CONNECT surfaces as an error");
        assert!(
            err.to_string().contains("403"),
            "the :status rides the error: {err}"
        );
    }

    /// The datagram dial opens the same CONNECT with the magic authority,
    /// then speaks `[len][payload]` frames inside DATA (v2: `[01][addr]`
    /// once).
    #[test]
    fn udp_uses_the_magic_authority_and_uot_frames() {
        let ln = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = ln.local_addr().unwrap().port();
        let (tx, rx) = mpsc::channel();
        std::thread::spawn(move || {
            let mut conn = ln.accept().unwrap().0;
            let mut preface = vec![0u8; 24 + 9 + 24 + 9 + 4];
            conn.read_exact(&mut preface).unwrap();
            let mut head = [0u8; 9];
            conn.read_exact(&mut head).unwrap();
            let hlen = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
            let mut hb = vec![0u8; hlen];
            conn.read_exact(&mut hb).unwrap();
            let mut dec = h2::hpack::Decoder::new();
            let fields = dec.decode(&hb).unwrap();
            tx.send(fields).unwrap();
            let mut resp = Vec::new();
            resp.extend_from_slice(&h2::frame(h2::SETTINGS, 0, 0, &[]));
            let block = h2::hpack::encode(&[(":status", "200")]);
            resp.extend_from_slice(&h2::frame(h2::HEADERS, h2::FLAG_END_HEADERS, 1, &block));
            conn.write_all(&resp).unwrap();
            // Reflect: read DATA payload → parse `[01][addr][len][p]` → echo `[len][p]`.
            let mut h = [0u8; 9];
            conn.read_exact(&mut h).unwrap();
            let len = u32::from_be_bytes([0, h[0], h[1], h[2]]) as usize;
            let mut p = vec![0u8; len];
            conn.read_exact(&mut p).unwrap();
            assert_eq!(h[3], h2::DATA);
            assert_eq!(p[0], 0x01, "v2 request tag");
            // addr: 1|ipv4(4)|port(2) — v2 uses `sub_1000C1C14` std atyp,
            // not the mapped 0/1/2 alphabet v1 frames carry.
            assert_eq!(p[1], 1, "v2 addr atyp is the std alphabet");
            let plen = u16::from_be_bytes([p[8], p[9]]) as usize;
            let payload = &p[10..10 + plen];
            let mut echo = Vec::new();
            echo.extend_from_slice(&(plen as u16).to_be_bytes());
            echo.extend_from_slice(payload);
            conn.write_all(&h2::frame(h2::DATA, 0, 1, &echo)).unwrap();
            std::thread::sleep(Duration::from_millis(200));
        });
        let mut s = srv();
        s.port = port;
        s.uot = 2;
        let backend = new(&s).unwrap();
        let mut chan = backend
            .dial_udp("127.0.0.1", 5353, 1, false)
            .expect("dial_udp");
        let fields = take(&rx, Duration::from_secs(5));
        assert!(
            fields
                .iter()
                .any(|(n, v)| n == ":authority" && v == "sp.v2.udp-over-tcp.arpa:0"),
            "magic authority: {fields:?}"
        );
        chan.send(b"udp!").expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let mut buf = [0u8; 64];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], b"udp!");
                    break;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline);
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
    }

    /// `DLWTrustTunnelBackend` — `init` sets `isTrustTunnel=1`, so the UDP
    /// CONNECT rides `:authority: _udp2` under UA `TrustTunnel/1.0` and the
    /// datagrams switch to `[len:4BE][hdr][payload]` frames.
    #[test]
    fn trusttunnel_udp_uses_udp2_authority_and_framed_datagrams() {
        let ln = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = ln.local_addr().unwrap().port();
        let (tx, rx) = mpsc::channel();
        std::thread::spawn(move || {
            let mut conn = ln.accept().unwrap().0;
            let mut preface = vec![0u8; 24 + 9 + 24 + 9 + 4];
            conn.read_exact(&mut preface).unwrap();
            let mut head = [0u8; 9];
            conn.read_exact(&mut head).unwrap();
            let hlen = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
            let mut hb = vec![0u8; hlen];
            conn.read_exact(&mut hb).unwrap();
            let mut dec = h2::hpack::Decoder::new();
            let fields = dec.decode(&hb).unwrap();
            tx.send(fields).unwrap();
            let mut resp = Vec::new();
            resp.extend_from_slice(&h2::frame(h2::SETTINGS, 0, 0, &[]));
            let block = h2::hpack::encode(&[(":status", "200")]);
            resp.extend_from_slice(&h2::frame(h2::HEADERS, h2::FLAG_END_HEADERS, 1, &block));
            conn.write_all(&resp).unwrap();
            // Client datagram → `[BE32(p+37)][37B hdr][p]` inside DATA.
            let mut h = [0u8; 9];
            conn.read_exact(&mut h).unwrap();
            let len = u32::from_be_bytes([0, h[0], h[1], h[2]]) as usize;
            let mut p = vec![0u8; len];
            conn.read_exact(&mut p).unwrap();
            assert_eq!(h[3], h2::DATA);
            assert_eq!(p.len(), 4 + 37 + 4, "frame = len+hdr37+payload");
            assert_eq!(
                u32::from_be_bytes(p[..4].try_into().unwrap()) as usize,
                37 + 4,
                "len field counts hdr+payload"
            );
            assert_eq!(&p[34..38], &[127, 0, 0, 1], "v4 dest at offset 34");
            assert_eq!(&p[38..40], &5353u16.to_be_bytes(), "port at 38");
            assert_eq!(&p[41..], b"tt!!");
            // Reply in the recv dialect — `[BE32(36+p)][36B hdr][p]`,
            // split mid-header to exercise the accumulate gate.
            let mut frame = Vec::new();
            frame.extend_from_slice(&((36 + 4) as u32).to_be_bytes());
            frame.extend_from_slice(&[0u8; 36]);
            frame.extend_from_slice(b"tt!!");
            conn.write_all(&h2::frame(h2::DATA, 0, 1, &frame[..20]))
                .unwrap();
            conn.write_all(&h2::frame(h2::DATA, 0, 1, &frame[20..]))
                .unwrap();
            std::thread::sleep(Duration::from_millis(200));
        });
        let mut s = srv();
        s.kind = "TrustTunnel".into();
        s.port = port;
        let backend = new(&s).unwrap();
        let mut chan = backend
            .dial_udp("127.0.0.1", 5353, 1, false)
            .expect("dial_udp");
        let fields = take(&rx, Duration::from_secs(5));
        let fields: Vec<(&str, &str)> = fields
            .iter()
            .map(|(a, b)| (a.as_str(), b.as_str()))
            .collect();
        assert!(fields.contains(&(":authority", "_udp2")), "{fields:?}");
        assert!(
            fields.contains(&("user-agent", "TrustTunnel/1.0")),
            "{fields:?}"
        );
        chan.send(b"tt!!").expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let mut buf = [0u8; 64];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], b"tt!!");
                    break;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline);
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
    }

    /// The TCP stream keeps the ordinary CONNECT authority but carries the
    /// TrustTunnel UA instead of the browser string.
    #[test]
    fn trusttunnel_tcp_carries_the_tt_user_agent() {
        let ln = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = ln.local_addr().unwrap().port();
        let (tx, rx) = mpsc::channel();
        std::thread::spawn(move || {
            let mut conn = ln.accept().unwrap().0;
            let mut preface = vec![0u8; 24 + 9 + 24 + 9 + 4];
            conn.read_exact(&mut preface).unwrap();
            let mut head = [0u8; 9];
            conn.read_exact(&mut head).unwrap();
            let hlen = u32::from_be_bytes([0, head[0], head[1], head[2]]) as usize;
            let mut hb = vec![0u8; hlen];
            conn.read_exact(&mut hb).unwrap();
            let mut dec = h2::hpack::Decoder::new();
            tx.send(dec.decode(&hb).unwrap()).unwrap();
            std::thread::sleep(Duration::from_millis(100));
        });
        let mut s = srv();
        s.kind = "TrustTunnel".into();
        s.port = port;
        let backend = new(&s).unwrap();
        let _st = backend.dial("example.com:443").expect("dial");
        let fields = take(&rx, Duration::from_secs(5));
        let fields: Vec<(&str, &str)> = fields
            .iter()
            .map(|(a, b)| (a.as_str(), b.as_str()))
            .collect();
        assert!(
            fields.contains(&(":authority", "example.com:443")),
            "{fields:?}"
        );
        assert!(
            fields.contains(&("user-agent", "TrustTunnel/1.0")),
            "{fields:?}"
        );
    }

    /// Live leg — `interop.sh` spawns the Go `-http2` CONNECT node
    /// (`x/net/http2`, an independent stack).
    #[test]
    #[ignore]
    fn http2_tcp_reaches_the_origin_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_HTTP2_INTEROP")
            .expect("set SHADOWCORE_HTTP2_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let mut s = srv();
        s.host = host.into();
        s.port = port.parse().expect("port");
        if let Ok(u) = std::env::var("SHADOWCORE_HTTP2_USER") {
            s.user = u;
        }
        if let Ok(p) = std::env::var("SHADOWCORE_HTTP2_PASS") {
            s.password = p;
        }
        let backend = new(&s).expect("backend");
        let target =
            std::env::var("SHADOWCORE_HTTP2_TARGET").unwrap_or_else(|_| "127.0.0.1:1".into());
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
            .expect("write");
        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 1024];
        while std::time::Instant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("read: {e}"),
            }
            if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                break;
            }
        }
        let text = String::from_utf8_lossy(&got);
        assert!(
            text.contains("SHADOWCORE-ORIGIN-OK"),
            "response through http2 connect: {text:?}"
        );
    }

    /// Live datagram leg — `SHADOWCORE_HTTP2_UOT` picks the dialect; the
    /// peer relays `[len][payload]` frames onto a UDP socket to the
    /// latched target.
    #[test]
    #[ignore]
    fn http2_udp_carries_a_datagram_both_ways_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_HTTP2_INTEROP")
            .expect("set SHADOWCORE_HTTP2_INTEROP=host:port (scripts/interop.sh does)");
        let target = std::env::var("SHADOWCORE_INTEROP_UDP_TARGET")
            .expect("set SHADOWCORE_INTEROP_UDP_TARGET");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let mut s = srv();
        s.host = host.into();
        s.port = port.parse().expect("port");
        s.uot = std::env::var("SHADOWCORE_HTTP2_UOT")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(2);
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable());
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-HTTP2-UDP";
        chan.send(MSG).expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "http2 udp: peer stalled; the echo never arrived"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("http2 udp: {e}"),
            }
        }
    }

    /// Live TrustTunnel leg — the same Go `-http2` peer answers `_udp2`
    /// with the `[len:4BE][36B hdr][payload]` reply dialect.
    #[test]
    #[ignore]
    fn trusttunnel_udp_carries_a_datagram_both_ways_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_HTTP2_INTEROP")
            .expect("set SHADOWCORE_HTTP2_INTEROP=host:port (scripts/interop.sh does)");
        let target = std::env::var("SHADOWCORE_INTEROP_UDP_TARGET")
            .expect("set SHADOWCORE_INTEROP_UDP_TARGET");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let mut s = srv();
        s.kind = "TrustTunnel".into();
        s.host = host.into();
        s.port = port.parse().expect("port");
        let backend = new(&s).expect("backend");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-TT-UDP";
        chan.send(MSG).expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "trusttunnel udp: peer stalled; the echo never arrived"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("trusttunnel udp: {e}"),
            }
        }
    }
}
