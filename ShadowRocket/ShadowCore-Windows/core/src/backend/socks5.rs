//! A8: the Socks5/SSocks5 backend (`DLWSocksBackend` clone, evidence-driven).
//!
//! Wire contract recovered from the PacketTunnel binary:
//!
//! - Greeting: `05 02 00 02` by default (offer no-auth + userpass); `strict`
//!   method -> `05 01 00`/`05 01 02` by credentials; `random` -> a shuffled
//!   method list of 3+arc4random(0xF8) ids (with `methods[1]` overwritten to
//!   the count when no credentials are configured — cloned literally).
//! - Auth: method 0 -> straight to CONNECT; 2 -> RFC1929 `01 ulen u plen p`;
//!   3 -> CHAP sub-negotiation `01 02 | 11 01 85 | 02 ulen user`, replying to
//!   att-3 challenges with `01 04 04 10 || HMAC-MD5(password, challenge)`
//!   (password >64B is MD5'd first); att 0 status 0 ends the round.
//! - Request: `05 01 00 atyp addr port` CONNECT, `05 03 00 ...` UDP ASSOCIATE.
//! - Reply: byte-driven state machine — ver 05, rep must be 0, rsv 0, atyp
//!   (domain allowed on TCP, rejected for datagrams), addr, port.
//! - UDP: associate yields the bound sockaddr; datagrams ride a real UDP
//!   socket framed `00 00 00 atyp addr port payload`; replies must carry a
//!   literal IP (atyp 3 is an error in the original's datagram parser).
//! - TLS: `SSocks5` is in `supportsSelfTLS`'s type list (with HTTPS et al),
//!   so it wraps the whole exchange in TLS like `HTTPS` does for HTTP.

use super::{Backend, Datagrams, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::socks::{decode_addr, encode_addr_parts};
use crate::tls;
use md5::{Digest, Md5};
use std::io;
use std::net::UdpSocket;
use std::sync::Arc;

/// CMD CONNECT.
const CMD_CONNECT: u8 = 0x01;
/// CMD UDP ASSOCIATE.
const CMD_UDP: u8 = 0x03;

fn invalid(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, format!("socks5: {msg}"))
}

fn refused(msg: String) -> io::Error {
    io::Error::new(io::ErrorKind::ConnectionRefused, format!("socks5: {msg}"))
}

/// Reply-code strings, mirroring `off_1007E8620` for the log/error text.
fn rep_str(rep: u8) -> &'static str {
    match rep {
        1 => "general failure",
        2 => "not allowed",
        3 => "network unreachable",
        4 => "host unreachable",
        5 => "connection refused",
        6 => "ttl expired",
        7 => "command not supported",
        8 => "address type not supported",
        _ => "unknown",
    }
}

/// The greeting the original builds for a server `method` name.
/// `has_creds` is `user` AND `password` both non-empty.
fn greeting(method: &str, has_creds: bool) -> Vec<u8> {
    match method {
        "random" => {
            // `[05][3+rand(0xF8)][ids 0..N-1 Fisher-Yates]`; without credentials
            // the second method byte is overwritten with N (`v12[3] = v10+3`).
            let extra = rand_below(0xF8) as usize;
            let n = extra + 3;
            let mut out = Vec::with_capacity(2 + n);
            out.push(5);
            out.push(n as u8);
            for i in 0..n {
                out.push(i as u8);
            }
            if !has_creds {
                out[3] = n as u8;
            }
            // Fisher-Yates over the method region: v24 walks the tail down
            // while the swap index's bound shrinks one per round (`--v25`).
            let mut v25 = n;
            for v24 in (4..=n + 1).rev() {
                let j = 2 + rand_below(v25 as u32) as usize;
                out.swap(v24, j);
                v25 -= 1;
            }
            out
        }
        "strict" => {
            if has_creds {
                vec![5, 1, 2]
            } else {
                vec![5, 1, 0]
            }
        }
        _ => vec![5, 2, 0, 2],
    }
}

/// arc4random_uniform stand-in over OS entropy, the same Lemire multiply
/// map the original effectively gets from `arc4random_uniform`.
fn rand_below(bound: u32) -> u32 {
    let mut b = [0u8; 4];
    let _ = getrandom::fill(&mut b);
    ((u32::from_le_bytes(b) as u64) * bound as u64 >> 32) as u32
}

/// `socksUserPassAuth` — RFC 1929 `01 ulen user plen pass`.
fn userpass_req(user: &str, pass: &str) -> Vec<u8> {
    let u = user.as_bytes();
    let p = pass.as_bytes();
    let mut out = Vec::with_capacity(3 + u.len() + p.len());
    out.push(1);
    out.push(u.len() as u8);
    out.extend_from_slice(u);
    out.push(p.len() as u8);
    out.extend_from_slice(p);
    out
}

/// `socksChapAuth` — `01 02 | 11 01 85 | 02 ulen user`:
/// ver 1, two attributes — algorithms=[0x85 HMAC-MD5], username.
fn chap_req(user: &str) -> Vec<u8> {
    let u = user.as_bytes();
    let mut out = Vec::with_capacity(7 + u.len());
    out.extend_from_slice(&[0x01, 0x02, 0x11, 0x01, 0x85, 0x02, u.len() as u8]);
    out.extend_from_slice(u);
    out
}

/// `socksChapHmacMD5` — `01 04 04 10 || HMAC-MD5(key=password, msg=challenge)`.
/// Keys longer than 64 bytes are replaced by their MD5 first (HMAC spec).
fn chap_resp(password: &str, challenge: &[u8]) -> Vec<u8> {
    let key = {
        let p = password.as_bytes();
        if p.len() > 64 {
            Md5::digest(p).to_vec()
        } else {
            p.to_vec()
        }
    };
    let mut ipad = [0x36u8; 64];
    let mut opad = [0x5cu8; 64];
    for (i, b) in key.iter().enumerate().take(64) {
        ipad[i] ^= b;
        opad[i] ^= b;
    }
    let mut h = Md5::new();
    h.update(ipad);
    h.update(challenge);
    let inner = h.finalize();
    let mut h = Md5::new();
    h.update(opad);
    h.update(inner);
    let digest = h.finalize();
    let mut out = Vec::with_capacity(20);
    out.extend_from_slice(&[0x01, 0x04, 0x04, 0x10]);
    out.extend_from_slice(&digest);
    out
}

/// `socksPacketWithData:` — `05 cmd 00 atyp addr port` with no payload, or
/// `00 00 00 atyp addr port payload` for datagram writes.
fn request(cmd: u8, addr: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(3 + addr.len());
    out.extend_from_slice(&[5, cmd, 0]);
    out.extend_from_slice(addr);
    out
}

fn udp_frame_into(out: &mut Vec<u8>, addr: &[u8], payload: &[u8]) {
    out.clear();
    out.reserve(3 + addr.len() + payload.len());
    out.extend_from_slice(&[0, 0, 0]);
    out.extend_from_slice(addr);
    out.extend_from_slice(payload);
}

#[cfg(test)]
fn udp_frame(addr: &[u8], payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::new();
    udp_frame_into(&mut out, addr, payload);
    out
}

/// What the state machine wants written next, or the final outcome.
#[derive(Debug)]
enum Step {
    Need(u8),
    Write(Vec<u8>),
    Connected,
    AssocDone(Vec<u8>),
}

/// `parseBuffer:length:state:` — the byte-driven reply parser. Consumes one
/// byte per call and reports the next state transition or terminal event.
/// `chap` holds the TLV-collection state for CHAP rounds.
struct Shake {
    state: u8,
    atyp: u8,
    addr_len: usize,
    addr: Vec<u8>,
    // CHAP round state: natt remaining, current att, len, collected bytes.
    natt: u8,
    att: u8,
    val_len: u8,
    val: Vec<u8>,
}

impl Shake {
    fn new() -> Self {
        Shake {
            state: 0,
            atyp: 0,
            addr_len: 0,
            addr: Vec::new(),
            natt: 0,
            att: 0,
            val_len: 0,
            val: Vec::new(),
        }
    }

    /// Feed one byte; `ctx` carries user/password for the auth transitions and
    /// `assoc` selects CONNECT vs UDP-ASSOCIATE at state 4.
    fn feed(&mut self, b: u8, ctx: &Ctx) -> io::Result<Step> {
        match self.state {
            // greeting reply: version
            0 => {
                if b != 5 {
                    return Err(invalid("invalid version"));
                }
                self.state = 1;
            }
            // greeting reply: chosen method
            1 => match b {
                0 => {
                    self.state = 4;
                    return Ok(Step::Write(request(
                        if ctx.assoc { CMD_UDP } else { CMD_CONNECT },
                        &ctx.addr,
                    )));
                }
                2 => {
                    self.state = 2;
                    return Ok(Step::Write(userpass_req(&ctx.user, &ctx.password)));
                }
                3 => {
                    if ctx.user.is_empty() || ctx.password.is_empty() {
                        return Err(refused("require user pass".into()));
                    }
                    self.state = 7;
                    return Ok(Step::Write(chap_req(&ctx.user)));
                }
                m => return Err(refused(format!("invalid method {m}"))),
            },
            // userpass reply: sub-neg version
            2 => {
                if b != 1 {
                    return Err(refused("invalid user or password".into()));
                }
                self.state = 3;
            }
            // userpass reply: status
            3 => {
                if b != 0 {
                    return Err(refused(
                        "invalid status and connection must be closed".into(),
                    ));
                }
                self.state = 4;
                return Ok(Step::Write(request(
                    if ctx.assoc { CMD_UDP } else { CMD_CONNECT },
                    &ctx.addr,
                )));
            }
            // request reply: version
            4 => {
                if b != 5 {
                    return Err(invalid("invalid version2"));
                }
                self.state = 5;
            }
            // request reply: rep code
            5 => {
                if b != 0 {
                    return Err(refused(format!(
                        "invalid status => {} => {}",
                        b,
                        rep_str(b)
                    )));
                }
                self.state = 6;
            }
            // request reply: rsv
            6 => {
                if b != 0 {
                    return Err(invalid("invalid rsv value"));
                }
                self.state = 0xF;
            }
            // CHAP reply: version
            7 => {
                if b != 1 {
                    return Err(refused("invalid chap".into()));
                }
                self.state = 8;
            }
            // CHAP reply: attribute count
            8 => {
                if b == 0 {
                    return Err(refused(
                        "invalid status and connection must be closed".into(),
                    ));
                }
                self.natt = b;
                self.state = 9;
            }
            // CHAP reply: attribute id
            9 => {
                if self.natt == 0 {
                    return Err(refused("chap over-run".into()));
                }
                self.natt -= 1;
                self.att = b;
                self.state = 0xA;
            }
            // CHAP reply: attribute length
            0xA => {
                self.val_len = b;
                self.val.clear();
                self.state = 0xB;
            }
            // CHAP reply: attribute value bytes
            0xB => {
                if self.att == 3 {
                    self.val.push(b);
                }
                self.val_len -= 1;
                if self.val_len != 0 {
                    return Ok(Step::Need(0xB));
                }
                match self.att {
                    // att 3: challenge -> HMAC-MD5 response, read next round.
                    3 => {
                        self.state = 7;
                        return Ok(Step::Write(chap_resp(&ctx.password, &self.val)));
                    }
                    // att 0: status byte — 0 ends CHAP and sends the request.
                    0 => {
                        if b != 0 {
                            return Err(refused("chap error auth".into()));
                        }
                        self.state = 4;
                        return Ok(Step::Write(request(
                            if ctx.assoc { CMD_UDP } else { CMD_CONNECT },
                            &ctx.addr,
                        )));
                    }
                    // att 0x11: algorithms — last byte must be 0x85 (HMAC-MD5).
                    0x11 => {
                        if b != 0x85 {
                            return Err(refused("chap not supported".into()));
                        }
                        self.state = 9;
                    }
                    _ => self.state = 9,
                }
            }
            // reply bound-addr / request-addr: atyp
            0xF => {
                self.atyp = b;
                match b {
                    1 => {
                        self.addr_len = 4;
                        self.state = 0x10;
                    }
                    4 => {
                        self.addr_len = 16;
                        self.state = 0x11;
                    }
                    3 => {
                        if ctx.assoc {
                            // Datagram replies must carry a literal address.
                            return Err(invalid("address type error => domain address"));
                        }
                        self.state = 0x13;
                    }
                    _ => return Err(invalid("invalid address type")),
                }
                self.addr.clear();
            }
            // literal address bytes
            0x10 | 0x11 | 0x12 => {
                self.addr.push(b);
                if self.addr.len() == self.addr_len {
                    self.state = 0x14;
                }
            }
            // domain length
            0x13 => {
                self.addr_len = b as usize;
                self.state = 0x12;
            }
            // port high byte
            0x14 => {
                self.addr.push(b);
                self.state = 0x15;
            }
            // port low byte — terminal for both TCP and datagram handshakes
            0x15 => {
                self.addr.push(b);
                self.state = 0x16;
                if ctx.assoc {
                    // `atyp + addr + port`, the sockaddr material the
                    // original's backendReadData hands the transport.
                    let mut bound = vec![self.atyp];
                    bound.extend_from_slice(&self.addr);
                    return Ok(Step::AssocDone(bound));
                }
                return Ok(Step::Connected);
            }
            _ => {}
        }
        Ok(Step::Need(self.state))
    }
}

/// The constants the handshake needs beyond the wire itself.
struct Ctx {
    user: String,
    password: String,
    addr: Vec<u8>,
    assoc: bool,
}

/// Drive the handshake to completion on a blocking stream: write requests as
/// the parser emits them, feed reply bytes one at a time. `first` is the
/// greeting already decided by `server.method`.
fn shake(stream: &mut dyn Stream, first: Vec<u8>, ctx: &Ctx) -> io::Result<Vec<u8>> {
    stream.write_all(&first)?;
    stream.flush()?;
    let mut p = Shake::new();
    let mut byte = [0u8; 1];
    loop {
        match stream.read(&mut byte) {
            Ok(0) => return Err(io::Error::new(io::ErrorKind::UnexpectedEof, "socks5: eof")),
            Ok(_) => {}
            Err(e) => return Err(e),
        }
        match p.feed(byte[0], ctx)? {
            Step::Need(_) => {}
            Step::Write(req) => {
                stream.write_all(&req)?;
                stream.flush()?;
            }
            Step::Connected => return Ok(Vec::new()),
            Step::AssocDone(bound) => return Ok(bound),
        }
    }
}

/// The backend: `Socks5` speaks the exchange in cleartext, `SSocks5` wraps it
/// in TLS (`supportsSelfTLS`'s type list). `usesUDPTransport` is false — the
/// associate opens a separate UDP socket after the TCP handshake, exactly as
/// the original's datagram path does once `*a4 == 8`.
struct Socks {
    host: String,
    port: u16,
    /// `finalHost:finalPort` — the node address `connect` dials.
    dial: super::DialAddr,
    user: String,
    password: String,
    method: String,
    tls: Option<(
        String,
        Option<crate::tls::ClientAuth>,
        bool,
        crate::fragment::FragCfg,
        Option<[u8; 32]>,
    )>,
    /// `socket_kind != Plain` — a mux/L3-classified server bypasses the
    /// global chain proxy (`connectToAddress:server:`'s `type <= 1` gate).
    exempt: bool,
    /// `supportsTFO` — the `setFastOpenEnabled:` the socket takes.
    tfo: bool,
    /// `plugin=shadow-tls` — `supportsPluginForward`'s socket-level wrap.
    stls: Option<crate::shadowtls::ShadowTlsCfg>,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
    srv: Server,
}

/// Registry entry for `Socks5` and `SSocks5`.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // greeting then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Socks5 needs a host and a port".into());
    }
    let tls = if srv.tls || srv.kind == "SSocks5" {
        let sni = if srv.sni.is_empty() {
            srv.host.clone()
        } else {
            srv.sni.clone()
        };
        Some((
            sni,
            srv.client_auth(),
            srv.allow_insecure,
            srv.fragment_cfg(),
            srv.pin_sha256(),
        ))
    } else {
        None
    };
    Ok(Box::new(Socks {
        host: srv.host.clone(),
        port: srv.port,
        dial: srv.dial_addr(),
        user: srv.user.clone(),
        password: srv.password.clone(),
        method: srv.method.clone(),
        tls,
        exempt: srv.socket_kind(false) != super::SocketKind::Plain,
        tfo: srv.socket_fast_open(),
        stls: srv.shadow_tls_cfg(),
        h2_pool: super::H2Pool::new(srv),
        srv: srv.clone(),
    }))
}

impl Socks {
    fn connect(&self) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`;
        // the greeting/request exchange rides a member stream.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.conn(&self.srv)?;
            return Ok(Box::new(sess.open()?));
        }
        let stream = crate::chain_proxy::connect_gated_tfo(
            self.dial.host(),
            self.dial.port(),
            self.exempt,
            self.tfo,
        )?;
        // `plugin=shadow-tls` wraps the socket under the TLS stage.
        let io: Box<dyn Stream> = match &self.stls {
            Some(cfg) => Box::new(crate::shadowtls::connect(stream, cfg)?),
            None => Box::new(TcpStreamBox::new(stream)),
        };
        match &self.tls {
            Some((sni, auth, insecure, frag, pin)) => {
                let roots = Arc::new(tls::public_roots());
                Ok(Box::new(tls::connect_over_resolved(
                    io,
                    sni,
                    &self.host,
                    roots,
                    &self.srv.alpns(),
                    *insecure,
                    frag,
                    *pin,
                    auth.clone(),
                )?))
            }
            None => Ok(io),
        }
    }

    fn dial_inner(
        &self,
        transport: Option<Box<dyn Stream>>,
        target: &str,
    ) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid("bad target"))?;
        let host = host
            .strip_prefix('[')
            .and_then(|h| h.strip_suffix(']'))
            .unwrap_or(host);
        let port: u16 = port.parse().map_err(|_| invalid("bad port"))?;
        let addr = encode_addr_parts(host, port).map_err(|e| invalid(&e))?;
        let mut s = match transport {
            // `-[DLWChainSocket switchToHTTP2]` — the chain leg's pipe
            // re-parents into a pooled h2 member stream.
            Some(t) if self.srv.supports_http2() => {
                let sess = self.h2_pool.attach(t, &self.srv)?;
                Box::new(sess.open()?)
            }
            Some(t) => t,
            None => self.connect()?,
        };
        let ctx = Ctx {
            user: self.user.clone(),
            password: self.password.clone(),
            addr,
            assoc: false,
        };
        let first = greeting(
            &self.method,
            !self.user.is_empty() && !self.password.is_empty(),
        );
        shake(&mut *s, first, &ctx)?;
        Ok(s)
    }
}

impl Backend for Socks {
    fn name(&self) -> &str {
        "socks5"
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(None, target)
    }

    /// The chain leg — the greeting/request exchange rides the forward
    /// hop's pipe (an SSocks5 exit arrives already TLS'd by the wrap).
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(Some(transport), target)
    }

    /// UDP ASSOCIATE over the control stream, then a connected UDP socket to
    /// the bound address the server answered — the `*a4 == 8` handoff.
    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let addr = encode_addr_parts(host, port).map_err(|e| invalid(&e))?;
        let mut ctrl = self.connect()?;
        let ctx = Ctx {
            user: self.user.clone(),
            password: self.password.clone(),
            addr: addr.clone(),
            assoc: true,
        };
        let first = greeting(
            &self.method,
            !self.user.is_empty() && !self.password.is_empty(),
        );
        let bound = shake(&mut *ctrl, first, &ctx)?;
        // bound = atyp + addr + port, already collected by the parser.
        // `*state == 8` + `lookupHost:port:` — the binary binds
        // `server.finalHost` (plugin `address` override or `host`) at the
        // learned PORT only; the answered bound host is logged, never
        // dialed (a `0.0.0.0`/stale bound answer still reaches the node).
        let (_bhost, bport, _, _) =
            decode_addr(&bound).ok_or_else(|| invalid("bad bound address"))?;
        Ok(Box::new(SocksUdp::new(
            ctrl,
            Box::new(DirectUdp::connect(self.dial.host(), bport)?),
            addr,
        )?))
    }

    /// `socketWithServer:`'s `supportsRelay` arm — the UDP-associate
    /// exchange rides the forward hop's pipe (`DLWTcpRelaySocket` → the
    /// chain socket carries the control session). The endpoint the server
    /// answers is the `backendReadData:` `*state == 8` arm: it re-dispatches
    /// `socketWithServer:` on `backend.forward.server`, so the bound relay
    /// runs through the forward hop's own UDP channel (`hop.dial_udp`),
    /// not a bare socket. `udpTransportWriteData:` drops to
    /// `backend.backend` in that arm — only the inner socks5 head wraps
    /// each datagram while the nested relay applies the forward cipher.
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let addr = encode_addr_parts(host, port).map_err(|e| invalid(&e))?;
        // `-[DLWChainSocket switchToHTTP2]` — the associate control pipe
        // re-parents into a pooled h2 member like the TCP leg's.
        let mut ctrl: Box<dyn Stream> = if self.srv.supports_http2() {
            Box::new(self.h2_pool.attach(transport, &self.srv)?.open()?)
        } else {
            transport
        };
        let ctx = Ctx {
            user: self.user.clone(),
            password: self.password.clone(),
            addr: addr.clone(),
            assoc: true,
        };
        let first = greeting(
            &self.method,
            !self.user.is_empty() && !self.password.is_empty(),
        );
        let bound = shake(&mut *ctrl, first, &ctx)?;
        let (_bhost, bport, _batyp, _) =
            decode_addr(&bound).ok_or_else(|| invalid("bad bound address"))?;
        // `connectToHost:port:` gets `finalHost:learnedPort` — the exit
        // node's own address at the bound port, not the answered host.
        let target = self.dial.host().to_string();
        let atyp = if target.parse::<std::net::Ipv4Addr>().is_ok() {
            1
        } else if target.parse::<std::net::Ipv6Addr>().is_ok() {
            4
        } else {
            3
        };
        let chan: Box<dyn Datagrams> = match hop {
            Some(f) => f.dial_udp(&target, bport, atyp, false)?,
            // `udpRelayForwardServer` nil — a chain-less head binds direct.
            None => Box::new(DirectUdp::connect(&target, bport)?),
        };
        Ok(Box::new(SocksUdp::new(ctrl, chan, addr)?))
    }

    /// `udp && supportsUdp` — Socks5's datagram channel is always the
    /// associate exchange over its control stream.
    fn udp_over_transport(&self) -> bool {
        true
    }
}

/// A connected `UdpSocket` as a `Datagrams` channel — the binary's bare
/// `DLWUdpSocket` arm for a learned endpoint when `udpRelayForwardServer`
/// is nil (the head carries no forward chain).
struct DirectUdp(UdpSocket);

impl DirectUdp {
    fn connect(host: &str, port: u16) -> io::Result<Self> {
        let addr = crate::dns_tunnel::resolve_udp_dial(host, port)?;
        let udp = UdpSocket::bind(if addr.is_ipv4() {
            "0.0.0.0:0"
        } else {
            "[::]:0"
        })?;
        udp.connect(addr)?;
        crate::poller::udp_no_connreset(&udp);
        udp.set_nonblocking(true)?;
        Ok(DirectUdp(udp))
    }
}

impl Datagrams for DirectUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        self.0.send(data).map(|_| ())
    }
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.0.recv(buf)
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.0))
    }
}

/// The datagram channel: `00 00 00 atyp addr port payload` per send, replies
/// strip the same head — literal IPs only, as the original's parser requires.
/// `chan` is the bound carrier: a direct socket unchained, or the forward
/// hop's nested relay socket (`socketWithServer:` on `forward.server`).
struct SocksUdp {
    ctrl: Box<dyn Stream>,
    chan: Box<dyn Datagrams>,
    addr: Vec<u8>,
    send_buffer: Vec<u8>,
    receive_buffer: Vec<u8>,
    closed: bool,
}

impl SocksUdp {
    fn new(ctrl: Box<dyn Stream>, chan: Box<dyn Datagrams>, addr: Vec<u8>) -> io::Result<Self> {
        ctrl.set_nonblocking(true)?;
        if ctrl.poll_socket().is_none() {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                "SOCKS UDP control stream has no readiness source",
            ));
        }
        Ok(Self {
            ctrl,
            chan,
            addr,
            send_buffer: Vec::new(),
            receive_buffer: Vec::new(),
            closed: false,
        })
    }

    fn check_open(&self) -> io::Result<()> {
        if self.closed {
            Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "SOCKS UDP association closed",
            ))
        } else {
            Ok(())
        }
    }

    fn control_ready(&mut self) -> io::Result<()> {
        if self.ctrl.wants_write() {
            match self.ctrl.flush() {
                Ok(()) => {}
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(e) => return Err(e),
            }
        }
        // RFC 1928 section 6 binds the association to this connection's
        // lifetime. DLWTcpRelaySocket tcpSocketDidDisconnect:withError:
        // (0x1000b7060) closes both its UDP socket and any nested relay.
        // Read only for a reported control event, never on every datagram.
        let mut discard = [0u8; 4096];
        for _ in 0..32 {
            match self.ctrl.read(&mut discard) {
                Ok(0) => return Err(io::ErrorKind::BrokenPipe.into()),
                Ok(_) => {}
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        Ok(())
    }
}

impl Datagrams for SocksUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        self.check_open()?;
        udp_frame_into(&mut self.send_buffer, &self.addr, data);
        self.chan.send(&self.send_buffer)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.check_open()?;
        let capacity = buf
            .len()
            .checked_add(24)
            .ok_or_else(|| invalid("UDP buffer size overflow"))?;
        if self.receive_buffer.len() < capacity {
            self.receive_buffer.resize(capacity, 0);
        }
        let n = self.chan.recv(&mut self.receive_buffer[..capacity])?;
        // A nested relay drops nil-decrypts as `Ok(0)` — silence, not a
        // zero-length frame for the head parser to reject.
        if n == 0 {
            return Err(io::Error::from(io::ErrorKind::WouldBlock));
        }
        if n > capacity {
            return Err(invalid("UDP carrier exceeded the receive buffer"));
        }
        let pkt = &self.receive_buffer[..n];
        // `parseBuffer` datagram head — rsv0/rsv1/frag are checked
        // byte-wise in the binary.
        if pkt.len() < 4 {
            return Err(invalid("invalid udp rsv0"));
        }
        if pkt[0] != 0 {
            return Err(invalid("invalid udp rsv0"));
        }
        if pkt[1] != 0 {
            return Err(invalid("invalid udp rsv1"));
        }
        if pkt[2] != 0 {
            return Err(invalid("invalid udp frag"));
        }
        // Only the framing length is needed. Formatting an unused IP string
        // here allocated on every received datagram.
        let offset = match pkt[3] {
            1 => 10,
            4 => 22,
            3 => {
                let length = *pkt.get(4).ok_or_else(|| invalid("invalid address type"))? as usize;
                if pkt.len() < 7 + length {
                    return Err(invalid("invalid address type"));
                }
                return Err(invalid("address type error => domain address"));
            }
            _ => return Err(invalid("invalid address type")),
        };
        let payload = pkt
            .get(offset..)
            .ok_or_else(|| invalid("invalid address type"))?;
        let n = payload.len().min(buf.len());
        buf[..n].copy_from_slice(&payload[..n]);
        Ok(n)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.chan.poll_socket()
    }

    fn wants_write(&self) -> bool {
        !self.closed && (self.chan.wants_write() || self.ctrl.wants_write())
    }

    fn poll_set(&self, out: &mut Vec<crate::poller::PollFd>, write: bool) {
        use crate::poller::{PollFd, POLLIN, POLLOUT};
        if self.closed {
            return;
        }
        self.chan.poll_set(out, write);
        if let Some(fd) = self.ctrl.poll_socket() {
            out.push(PollFd::new(
                fd,
                POLLIN | if self.ctrl.wants_write() { POLLOUT } else { 0 },
            ));
        }
    }

    fn on_ready(&mut self, event: &crate::poller::PollFd) -> io::Result<()> {
        self.check_open()?;
        if event.revents == 0 {
            return Ok(());
        }
        let result = if self.ctrl.poll_socket() == Some(event.fd) {
            self.control_ready()
        } else {
            self.chan.on_ready(event)
        };
        if result.is_err() {
            self.closed = true;
            let _ = self.ctrl.kill();
        }
        result
    }
}

#[cfg(test)]
mod buffer_tests;

#[cfg(test)]
mod control_tests;

#[cfg(test)]
mod tests {
    use super::*;

    fn ctx(assoc: bool) -> Ctx {
        Ctx {
            user: "alice".into(),
            password: "hunter2".into(),
            addr: encode_addr_parts("example.com", 443).unwrap(),
            assoc,
        }
    }

    /// Feed a byte string through the parser, collecting writes until a
    /// terminal event (or exhaustion) — mirrors `shake`'s drive loop.
    fn drive(p: &mut Shake, ctx: &Ctx, bytes: &[u8]) -> (Vec<Vec<u8>>, Option<Step>) {
        let mut writes = Vec::new();
        for &b in bytes {
            match p.feed(b, ctx).unwrap() {
                Step::Need(_) => {}
                Step::Write(w) => writes.push(w),
                done @ (Step::Connected | Step::AssocDone(_)) => return (writes, Some(done)),
            }
        }
        (writes, None)
    }

    #[test]
    fn greeting_shapes_match_the_original() {
        assert_eq!(greeting("", false), vec![5, 2, 0, 2]);
        assert_eq!(greeting("strict", false), vec![5, 1, 0]);
        assert_eq!(greeting("strict", true), vec![5, 1, 2]);
        let g = greeting("random", true);
        assert_eq!(g[0], 5);
        let n = g[1] as usize;
        assert!(n >= 3 && g.len() == 2 + n, "random greeting shape {g:?}");
        // Methods are a permutation of ids 0..n-1.
        let mut ids = g[2..].to_vec();
        ids.sort();
        assert_eq!(ids, (0..n as u8).collect::<Vec<_>>());
        // Without credentials methods[1] is overwritten with n *before* the
        // shuffle, so n appears once somewhere in the method region.
        let g = greeting("random", false);
        let n = g[1];
        assert!(
            g[2..].contains(&n),
            "no-creds random greeting {g:?} must contain {n} once"
        );
    }

    #[test]
    fn auth_requests_match_the_binary() {
        assert_eq!(
            userpass_req("alice", "hunter2"),
            b"\x01\x05alice\x07hunter2"
        );
        // `01 02 | 11 01 85 | 02 ulen user` — ver, natt, algs=[HMAC-MD5], name.
        assert_eq!(
            chap_req("alice"),
            vec![0x01, 0x02, 0x11, 0x01, 0x85, 0x02, 0x05, b'a', b'l', b'i', b'c', b'e']
        );
    }

    /// RFC 2202 HMAC-MD5 KAT inside the CHAP response envelope: the digest
    /// field is a real HMAC-MD5, not a plain MD5.
    #[test]
    fn chap_resp_is_hmac_md5() {
        // key=16x0x0b, data="Hi There" -> 9294727a3638bb1c13f48ef8158bfc9d
        // Build the same HMAC through a password that survives the 64-byte
        // key path: 16 x 0x0b is under 64 so it is the key itself.
        let pass = String::from_utf8(vec![0x0b; 16]).unwrap();
        let resp = chap_resp(&pass, b"Hi There");
        assert_eq!(&resp[..4], &[0x01, 0x04, 0x04, 0x10]);
        assert_eq!(
            resp[4..]
                .iter()
                .map(|b| format!("{b:02x}"))
                .collect::<String>(),
            "9294727a3638bb1c13f48ef8158bfc9d"
        );
    }

    #[test]
    fn tcp_handshake_no_auth_reaches_connected() {
        let c = ctx(false);
        let mut p = Shake::new();
        let (writes, done) = drive(&mut p, &c, &[5, 0, 5, 0, 0, 1, 1, 2, 3, 4, 0x01, 0xbb]);
        assert_eq!(writes.len(), 1);
        assert_eq!(writes[0][..3], [5, 1, 0]); // CONNECT request
        assert!(matches!(done, Some(Step::Connected)));
    }

    #[test]
    fn tcp_handshake_userpass_full_path() {
        let c = ctx(false);
        let mut p = Shake::new();
        // greeting picks method 2 -> userpass write; `01 00` -> CONNECT write;
        // `05 00 00 03 len host port` -> Connected (domain bound addr is fine).
        let mut seq = vec![5, 2, 1, 0, 5, 0, 0, 3, 4];
        seq.extend_from_slice(b"host");
        seq.extend_from_slice(&[0x00, 0x50]);
        let (writes, done) = drive(&mut p, &c, &seq);
        assert_eq!(writes.len(), 2);
        assert_eq!(writes[0], userpass_req("alice", "hunter2"));
        assert_eq!(writes[1][..3], [5, 1, 0]);
        assert!(matches!(done, Some(Step::Connected)));
    }

    #[test]
    fn chap_round_trip_through_the_state_machine() {
        let c = ctx(false);
        let mut p = Shake::new();
        // `05 03` -> chap_req write. Reply: ver 1, 2 attrs: algs=[0x85],
        // challenge (att 3, len 4, "abcd") -> chap_resp write.
        let (writes, _) = drive(&mut p, &c, &[5, 3]);
        assert_eq!(writes[0], chap_req("alice"));
        let (writes2, _) = drive(
            &mut p,
            &c,
            &[1, 2, 0x11, 1, 0x85, 3, 4, b'a', b'b', b'c', b'd'],
        );
        assert_eq!(writes2.len(), 1);
        assert_eq!(&writes2[0][..4], &[1, 4, 4, 0x10]);
        // Final round: ver 1, 1 attr: att 0 len 1 status 0 -> CONNECT write.
        let (writes3, _) = drive(&mut p, &c, &[1, 1, 0, 1, 0]);
        assert_eq!(writes3[0][..3], [5, 1, 0]);
        // Bad algorithm byte is a hard refusal.
        let mut p2 = Shake::new();
        let _ = drive(&mut p2, &c, &[5, 3]);
        assert!(p2.feed(1, &c).is_ok());
        assert!(p2.feed(1, &c).is_ok());
        assert!(p2.feed(0x11, &c).is_ok());
        assert!(p2.feed(1, &c).is_ok());
        assert!(p2.feed(0x80, &c).is_err());
    }

    #[test]
    fn udp_associate_yields_the_bound_address() {
        let c = ctx(true);
        let mut p = Shake::new();
        let (writes, done) = drive(&mut p, &c, &[5, 0, 5, 0, 0, 1, 127, 0, 0, 1, 0x1f, 0x90]);
        assert_eq!(writes[0][..3], [5, 3, 0]); // UDP ASSOCIATE request
        match done {
            Some(Step::AssocDone(bound)) => {
                let (h, port, atyp, used) = decode_addr(&bound).unwrap();
                assert_eq!(used, bound.len());
                assert_eq!((h.as_str(), port, atyp), ("127.0.0.1", 8080, 1));
            }
            _ => panic!("expected AssocDone, got {done:?}"),
        }
        // A domain bound address is rejected for datagrams.
        let mut p2 = Shake::new();
        let _ = drive(&mut p2, &c, &[5, 0]);
        assert!(p2.feed(5, &c).is_ok());
        assert!(p2.feed(0, &c).is_ok());
        assert!(p2.feed(0, &c).is_ok());
        assert!(p2.feed(3, &c).is_err());
    }

    #[test]
    fn every_error_path_is_named() {
        let c = ctx(false);
        let mut p = Shake::new();
        assert!(p.feed(4, &c).is_err()); // bad version
        let mut p = Shake::new();
        assert!(p.feed(5, &c).is_ok());
        assert!(p.feed(0xff, &c).is_err()); // no acceptable method
        let mut p = Shake::new();
        assert!(p.feed(5, &c).is_ok());
        assert!(p.feed(2, &c).is_ok());
        assert!(p.feed(2, &c).is_err()); // bad subneg version
        let mut p = Shake::new();
        assert!(p.feed(5, &c).is_ok());
        assert!(p.feed(2, &c).is_ok());
        assert!(p.feed(1, &c).is_ok());
        assert!(p.feed(1, &c).is_err()); // userpass failed
        let mut p = Shake::new();
        let _ = drive(&mut p, &c, &[5, 0]);
        assert!(p.feed(5, &c).is_ok());
        assert!(p.feed(7, &c).is_err()); // rep != 0 -> named refusal
                                         // Partial input never errors — each byte is a state.
        let mut p = Shake::new();
        for b in [5u8, 0] {
            assert!(matches!(
                p.feed(b, &c).unwrap(),
                Step::Need(_) | Step::Write(_)
            ));
        }
    }

    #[test]
    fn udp_frame_and_reply_shape() {
        let addr = encode_addr_parts("8.8.8.8", 53).unwrap();
        let f = udp_frame(&addr, b"dns");
        assert_eq!(&f[..3], &[0, 0, 0]);
        assert_eq!(&f[3..8], &addr[..5]);
        assert_eq!(&f[f.len() - 3..], b"dns");
    }
}

#[cfg(test)]
mod interop {
    use super::*;
    use crate::backend::Server;
    use std::io::{Read, Write};

    fn env_addr(name: &str) -> (String, u16) {
        let v = std::env::var(name).unwrap_or_else(|_| panic!("{name} not set"));
        let (h, p) = v.rsplit_once(':').unwrap();
        (h.to_string(), p.parse().unwrap())
    }

    fn node(host: &str, port: u16, kind: &str) -> Server {
        Server {
            kind: kind.into(),
            host: host.into(),
            port,
            user: std::env::var("SHADOWCORE_SOCKS5_USER").unwrap_or_default(),
            password: std::env::var("SHADOWCORE_SOCKS5_PASS").unwrap_or_default(),
            sni: if kind == "SSocks5" {
                "ssocks5.test".into()
            } else {
                String::new()
            },
            hpkp: std::env::var("SHADOWCORE_SSOCKS5_CERT")
                .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
                .unwrap_or_default(),
            ..Default::default()
        }
    }

    fn tcp_round_trip(kind: &str) {
        let (host, port) = env_addr(if kind == "SSocks5" {
            "SHADOWCORE_SSOCKS5_INTEROP"
        } else {
            "SHADOWCORE_SOCKS5_INTEROP"
        });
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&node(&host, port, kind)).expect("backend");
        let mut s = backend.dial(&format!("{thost}:{tport}")).expect("dial");
        s.write_all(b"GET / HTTP/1.0\r\nHost: x\r\n\r\n")
            .expect("request");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        loop {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        return;
                    }
                }
                Err(e) => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "{kind} tcp: stalled waiting for the origin: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        panic!("{kind} tcp: origin never answered: {got:?}");
    }

    /// Plain Socks5 CONNECT against the independent Go server — both auth
    /// branches ride on which env credentials the harness sets.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn socks5_tcp_round_trips_through_the_go_node() {
        tcp_round_trip("Socks5");
    }

    /// SSocks5: the same exchange wrapped in pinned-cert TLS.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn ssocks5_tcp_round_trips_over_tls() {
        tcp_round_trip("SSocks5");
    }

    /// UDP ASSOCIATE: `05 03 00` on TCP, bound-addr reply, then `00 00 00`
    /// framed datagrams to the Go relay and back.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn socks5_udp_carries_a_datagram_both_ways() {
        let (host, port) = env_addr("SHADOWCORE_SOCKS5_INTEROP");
        let (thost, tport) = env_addr("SHADOWCORE_INTEROP_UDP_TARGET");
        let backend = new(&node(&host, port, "Socks5")).expect("backend");
        let mut chan = backend.dial_udp(&thost, tport, 1, false).expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-SOCKS5-UDP";
        chan.send(MSG).expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG);
                    return;
                }
                Err(e) => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "socks5 udp: stalled waiting for the echo: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
    }
}
