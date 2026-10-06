//! U2: the Trojan backend's request framing (§2.7's registry entry).
//!
//! Trojan authenticates with a hash of the password rather than a cipher. The
//! request is
//!
//! ```text
//! hex(SHA-224(password)) CRLF cmd ATYP addr CRLF payload
//! ```
//!
//! with `cmd = 0x01` for CONNECT and an ATYP address identical to SOCKS5's, so
//! F1's `encode_addr` is reused verbatim rather than reimplemented.
//!
//! The TLS wrap is wired: `srv.tls` routes the stream through
//! `tls::connect_over_resolved` (or `shadow_tls_over` first when
//! configured), then the obfs layer (`websocket`/`httpupgrade`) or a
//! `SeedStream` seed. Live legs against the Go peer are `#[ignore]`d and
//! driven by scripts/interop.sh.

use super::{obfs, ws, Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::socks::{decode_addr, encode_addr, encode_addr_parts};
use crate::tls;
use sha2::{Digest, Sha224};
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

/// CONNECT.
pub const CMD_CONNECT: u8 = 0x01;
/// UDP ASSOCIATE: after the head the same stream carries datagrams framed
/// `ATYP addr port len(2) CRLF payload`, per the spec §2.7 ports.
pub const CMD_UDP_ASSOCIATE: u8 = 0x03;

/// `generateAuthData`'s flag-8 arm: `server.xtls && !isDatagram &&
/// (flags & 0x26) == 0` swaps CONNECT for `0xF0` — the node's signal that
/// this stream speaks XTLS. The read/write/close paths never test flag 8,
/// so the head is the whole difference.
pub const CMD_XTLS_CONNECT: u8 = 0xF0;

/// The credential a Trojan request carries: the lowercase hex SHA-224 of the
/// password, 56 characters.
pub fn password_hash(password: &str) -> String {
    let digest = Sha224::digest(password.as_bytes());
    let mut out = String::with_capacity(56);
    for byte in digest {
        out.push_str(&format!("{byte:02x}"));
    }
    out
}

/// The request head: hash, CRLF, command, address, CRLF. Whatever payload
/// follows rides after the second CRLF, on the same stream.
pub fn request_head(password: &str, cmd: u8, target: &str) -> Result<Vec<u8>, String> {
    let addr = encode_addr(target)?;
    let mut out = Vec::with_capacity(56 + 2 + 1 + addr.len() + 2);
    out.extend_from_slice(password_hash(password).as_bytes());
    out.extend_from_slice(b"\r\n");
    out.push(cmd);
    out.extend_from_slice(&addr);
    out.extend_from_slice(b"\r\n");
    Ok(out)
}

struct Trojan {
    host: String,
    port: u16,
    password: String,
    /// When set, the request is spoken inside TLS, which is what a real node
    /// expects. The anchor is pinned rather than taken from a bundled root
    /// store, so a self-signed node can be used deliberately.
    tls: Option<String>,
    /// The node description — the obfs layers (`websocket`/`httpupgrade`)
    /// draw their path/Host/headers from it.
    srv: Server,
    /// `mux=1`'s `DLWMuxSessionGroup` — pooled `DLWGostSession`s; members'
    /// first payload is `generateMuxData`'s `[cmd][wa_address]`.
    gost_sessions: Mutex<Vec<Arc<crate::gostmux::Session>>>,
    /// `proto=shadowsocks`'s `settings->var0`: `protoParam` split at its
    /// first `:`/`;` into the embedded SS `(method, password)`. The whole
    /// stream — request head included — rides the SS record layer under
    /// the obfs disguise (payload → `encryptor` → ws frame).
    ss_overlay: Option<(String, String)>,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // request head then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Trojan needs a host and a port".into());
    }
    if srv.password.is_empty() {
        return Err("Trojan needs a password: the request is authenticated by its hash".into());
    }
    // `backendConnectWithHost` maps exactly two obfs names to flags:
    // "websocket" → 2 (the real DLWWSBackend frame layer) and
    // "httpupgrade" → 0x20 (the shared httpRequstWrap prefix). `h2`/`grpc`
    // set no flag — `supportsHTTP2` routes the socket to `DLWHTTP2Session`
    // upstream of the backend's own table. Anything else sets no flag,
    // which would silently run plain — a configured obfs must fail loudly
    // instead.
    match srv.obfs.as_str() {
        "" | "websocket" | "httpupgrade" | "h2" | "grpc" => {}
        other => {
            return Err(format!(
                "Trojan obfs {other:?} is not a recognised obfs mode \
                 (websocket/httpupgrade/h2/grpc)"
            ));
        }
    }
    let tls = if srv.tls {
        Some(if srv.sni.is_empty() {
            srv.host.clone()
        } else {
            srv.sni.clone()
        })
    } else {
        None
    };
    // `parseSettings`'s Trojan arm: `proto == "shadowsocks"` replaces the
    // generic `settings->var0` with `sub_10017AC88(protoParam split at the
    // first `:;`)` — an embedded SS cipher block. No separator means no
    // overlay (the generic arm's var0 stays and `backendConnectWithHost`
    // never sets flag 4). The method is validated now so a typo fails at
    // config time like `parseSettings` does.
    let ss_overlay = if srv.proto == "shadowsocks" {
        match srv.proto_param.find(|c| c == ':' || c == ';') {
            Some(i) => {
                let (method, password) = (
                    srv.proto_param[..i].to_string(),
                    srv.proto_param[i + 1..].to_string(),
                );
                super::ss::params_for(&method, &password)?;
                Some((method, password))
            }
            None => None,
        }
    } else {
        None
    };
    Ok(Box::new(Trojan {
        host: srv.host.clone(),
        port: srv.port,
        password: srv.password.clone(),
        tls,
        srv: srv.clone(),
        gost_sessions: Mutex::new(Vec::new()),
        ss_overlay,
        h2_pool: super::H2Pool::new(srv),
    }))
}

impl Trojan {
    /// The node connection: TCP to the Trojan server, TLS-wrapped when the
    /// node description pins a certificate, then the obfs layer the node's
    /// flags select. The request head is written by the caller, so CONNECT
    /// and UDP ASSOCIATE share this path.
    fn connect(&self) -> io::Result<Box<dyn Stream>> {
        self.connect_over(None)
    }

    /// `connect` with the transport already open — `dial_over`'s chained
    /// form, where the forward hop's stream replaces the node's TCP dial.
    fn connect_over(&self, transport: Option<Box<dyn Stream>>) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — the socket IS the session: `obfs` carries no
        // flag, the request bytes ride a pooled member stream. A chained
        // pipe already carries the wrap's TLS (`needsTLSWrapBackend` moved
        // it into the forward link), so it attaches plain. The predicate —
        // not the obfs string — so `plugin mode=http2|grpc` (obfs stays
        // empty) and `type=HTTP2` route here too.
        if self.srv.supports_http2() {
            let sess = match transport {
                Some(t) => self.h2_pool.attach(t, &self.srv)?,
                None => self.h2_pool.conn(&self.srv)?,
            };
            return self.wrap_overlay(Box::new(sess.open()?));
        }
        let chained = transport.is_some();
        let stream: Box<dyn Stream> = match transport {
            Some(t) => t,
            None => {
                let stream = crate::chain_proxy::connect_server(&self.srv)?;
                self.srv.shadow_tls_over(stream)?
            }
        };
        // Over TLS the handshake is completed during dial, so the poll loop
        // only ever sees a session that is ready to carry records. A chained
        // pipe already carries the wrap's TLS — `needsTLSWrapBackend` moved
        // it into the forward link — so the stage must not run twice.
        let base: Box<dyn Stream> = match &self.tls {
            Some(sni) if !chained => {
                let roots = Arc::new(tls::public_roots());
                Box::new(tls::connect_over_resolved(
                    stream,
                    sni,
                    &self.srv.host,
                    roots,
                    &self.srv.alpns(),
                    self.srv.allow_insecure,
                    &self.srv.fragment_cfg(),
                    self.srv.pin_sha256(),
                    self.srv.client_auth(),
                )?)
            }
            _ => stream,
        };
        let out: Box<dyn Stream> = match self.srv.obfs.as_str() {
            "" => base,
            // flag 2 — `DLWWSBackend` decorates the transport: upgrade
            // handshake, then every trojan byte inside masked binary frames.
            "websocket" => Box::new(ws::WsStream::over(
                base,
                &ws::Cfg::for_server(&self.srv, self.tls.is_some()),
                None,
            )?),
            // flag 0x20 — the shared fake HTTP upgrade prefix, then the raw
            // trojan stream (any tail after the response stays on the wire).
            _ => {
                let (io, tail) = obfs::handshake(base, &self.srv, self.tls.is_some(), false)?;
                Box::new(obfs::SeedStream::new(tail, io))
            }
        };
        // `backendWriteData`'s flag-4 arm runs before the ws frame wrap —
        // SS ciphertext is what the disguise carries — so the record layer
        // goes outermost here: writes encrypt first, then get framed.
        self.wrap_overlay(out)
    }

    /// `flags & 4` — `proto=shadowsocks`'s `encryptor`/`decryptor` pair as
    /// the `RecordStream` wrapper: every byte (request head and datagram
    /// frames alike) goes through the embedded SS cipher before hitting the
    /// disguise stream. `mux=1` never reaches this — its session skips the
    /// whole flags block.
    fn wrap_overlay(&self, io: Box<dyn Stream>) -> io::Result<Box<dyn Stream>> {
        match &self.ss_overlay {
            Some((method, password)) => Ok(Box::new(super::ss::RecordStream::over(
                io,
                super::ss::params_for(method, password)
                    .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?,
            )?)),
            None => Ok(io),
        }
    }

    /// `sessionWithServer:` for the mux-Trojan pool — pick-or-open against
    /// pooled `DLWGostSession`s (the `supportsTrojan` arm of `sessionClass`).
    fn gost_session(&self) -> io::Result<Arc<crate::gostmux::Session>> {
        let mut pool = self.gost_sessions.lock().unwrap();
        super::vmess::gost_conn(&self.srv, &mut pool)
    }

    /// `backendConnectWithHost`'s flag-8 arm: `xtls && !isDatagram &&
    /// !(flags & 0x26)` — 0x26 being ws(2)/ss(4)/httpupgrade(0x20). h2/grpc
    /// set no flag, so a promoted member stream keeps 0xF0; mux never
    /// reaches this (`supportsMux` gates xtls out, and `generateMuxData`
    /// has no xtls arm anyway). Datagram heads stay `0x03`.
    fn connect_cmd(&self) -> u8 {
        if self.srv.xtls != 0
            && self.ss_overlay.is_none()
            && !matches!(self.srv.obfs.as_str(), "websocket" | "httpupgrade")
        {
            CMD_XTLS_CONNECT
        } else {
            CMD_CONNECT
        }
    }

    /// `dial`'s body with the node transport parameterised — `dial_over`
    /// hands in the forward hop's pipe instead of a fresh TCP connect.
    fn dial_inner(
        &self,
        transport: Option<Box<dyn Stream>>,
        target: &str,
    ) -> io::Result<Box<dyn Stream>> {
        let head = request_head(&self.password, self.connect_cmd(), target)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        // The head goes first, and the relay's first write of payload follows
        // it on the same stream, which is exactly the wire layout.
        let mut out = self.connect_over(transport)?;
        out.write_all(&head)?;
        out.flush()?;
        Ok(out)
    }
}

/// The ceiling on a framed datagram's declared length field — `len` is two
/// bytes, and a head that cannot decode inside the first 263 bytes (ATYP 3's
/// maximum: 1 + 1 + 255 + 2, then len + CRLF) is malformed, not short.
#[cfg(test)]
const MAX_UDP_HEAD: usize = 1 + 1 + 255 + 2 + 2 + 2;

/// A UDP associate channel: datagrams framed on the request stream as
/// `ATYP addr port len(2) CRLF payload`. The head's address field carries
/// the requested destination; each packet then repeats its own address so a
/// node could multiplex — replies are read the same way.
struct TrojanUdp {
    inner: Box<dyn Stream>,
    /// `encode_addr_parts` of the destination this channel was dialed for.
    addr: Vec<u8>,
    /// The framed packet queue: a send that cannot fully write stays queued
    /// here and drains under POLLOUT or the next servicing — the caller's
    /// plaintext is already encoded, so a partially flushed frame is still
    /// committed.
    out: Vec<u8>,
    out_off: usize,
    /// Inbound bytes not yet assembled into a whole packet.
    wire: Vec<u8>,
    wire_off: usize,
}

impl TrojanUdp {
    fn flush_pending(&mut self) -> io::Result<()> {
        while self.out_off < self.out.len() {
            match self.inner.write(&self.out[self.out_off..]) {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => self.out_off += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
        self.out.clear();
        self.out_off = 0;
        Ok(())
    }

    /// One complete packet off the wire buffer, or `None` while the head,
    /// length, or payload has not fully arrived. `sub_10013E09C` never
    /// rejects a malformed frame — an undecodable ATYP, a bad CRLF and a
    /// short payload all answer -1 and the bytes stay buffered, so the
    /// channel stalls until the flow's idle timeout ends it rather than
    /// tearing down early. A payload longer than `buf` is truncated to
    /// it — the datagram-size convention the other backends follow.
    fn take_packet(&mut self, buf: &mut [u8]) -> io::Result<Option<usize>> {
        let avail = &self.wire[self.wire_off..];
        let Some((_host, _port, _atyp, head)) = decode_addr(avail) else {
            return Ok(None);
        };
        if avail.len() < head + 4 {
            return Ok(None);
        }
        let len = u16::from_be_bytes([avail[head], avail[head + 1]]) as usize;
        if &avail[head + 2..head + 4] != b"\r\n" {
            return Ok(None);
        }
        if avail.len() < head + 4 + len {
            return Ok(None);
        }
        let payload = &avail[head + 4..head + 4 + len];
        let n = payload.len().min(buf.len());
        buf[..n].copy_from_slice(&payload[..n]);
        self.wire_off += head + 4 + len;
        if self.wire_off == self.wire.len() {
            self.wire.clear();
            self.wire_off = 0;
        } else if self.wire_off > 65536 {
            self.wire.drain(..self.wire_off);
            self.wire_off = 0;
        }
        Ok(Some(n))
    }
}

impl Datagrams for TrojanUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if data.len() > u16::MAX as usize {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "trojan udp datagram exceeds the two-byte length field",
            ));
        }
        match self.flush_pending() {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                return Err(io::ErrorKind::WouldBlock.into())
            }
            other => other?,
        }
        self.out.extend_from_slice(&self.addr);
        self.out
            .extend_from_slice(&(data.len() as u16).to_be_bytes());
        self.out.extend_from_slice(b"\r\n");
        self.out.extend_from_slice(data);
        // Whatever could not go immediately stays queued; wants_write tells
        // the poll loop to keep waking for it.
        match self.flush_pending() {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => Ok(()),
            other => other,
        }
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        match self.flush_pending() {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
            other => other?,
        }
        loop {
            if let Some(n) = self.take_packet(buf)? {
                return Ok(n);
            }
            let mut tmp = [0u8; 16384];
            match self.inner.read(&mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "the udp associate channel closed",
                    ))
                }
                Ok(n) => self.wire.extend_from_slice(&tmp[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }

    fn wants_write(&self) -> bool {
        !self.out.is_empty() || self.inner.wants_write()
    }
}

impl Backend for Trojan {
    fn name(&self) -> &str {
        "Trojan"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // `mux=1` → socket type 2, `DLWGostSession`: the member's first
        // payload is `generateMuxData`'s `[0x01][wa_address]` — cmd 1
        // (`SOCKS_CONNECT`) with the Trojan ATYP block — then raw data.
        // `sessionClass` ranks `supportsHTTP2` above this arm — an h2
        // node's member comes through `dial_inner`'s `connect_over`.
        if !self.srv.supports_http2() && self.srv.supports_trojan() {
            let sess = self.gost_session()?;
            let mut member = sess.open()?;
            let mut head = vec![CMD_CONNECT];
            head.extend_from_slice(
                &encode_addr(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?,
            );
            member.write_all(&head)?;
            member.flush()?;
            return Ok(Box::new(member));
        }
        self.dial_inner(None, target)
    }

    /// `-[DLWChainBackend]`'s second connect leg — the forward hop already
    /// reached this node; the request head rides its stream.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(Some(transport), target)
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// The chain leg — UDP-associate rides the forward hop's transport (the
    /// ws-chain's framed stream), same `connect` minus the TCP dial.
    fn udp_over_transport(&self) -> bool {
        true
    }

    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        atyp: u8,
        quic: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        if !self.srv.supports_http2() && self.srv.supports_trojan() {
            // The gost session owns its socket; a transport never applies.
            return self.dial_udp(host, port, atyp, quic);
        }
        let target = format!("{host}:{port}");
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let head = request_head(&self.password, CMD_UDP_ASSOCIATE, &target)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut inner = self.connect_over(Some(transport))?;
        inner.write_all(&head)?;
        inner.flush()?;
        inner.set_nonblocking(true)?;
        Ok(Box::new(TrojanUdp {
            inner,
            addr,
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
        }))
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let target = format!("{host}:{port}");
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        if !self.srv.supports_http2() && self.srv.supports_trojan() {
            // `generateMuxData`'s datagram arm: `[0x03][wa_address]` on a
            // gost member, Trojan's `[addr][len:2][CRLF][payload]` framing
            // on top.
            let sess = self.gost_session()?;
            let mut member = sess.open()?;
            let mut head = vec![CMD_UDP_ASSOCIATE];
            head.extend_from_slice(&addr);
            member.write_all(&head)?;
            member.flush()?;
            member.set_nonblocking(true)?;
            return Ok(Box::new(TrojanUdp {
                inner: Box::new(member),
                addr,
                out: Vec::new(),
                out_off: 0,
                wire: Vec::new(),
                wire_off: 0,
            }));
        }
        let head = request_head(&self.password, CMD_UDP_ASSOCIATE, &target)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let addr = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut inner = self.connect()?;
        inner.write_all(&head)?;
        inner.flush()?;
        inner.set_nonblocking(true)?;
        Ok(Box::new(TrojanUdp {
            inner,
            addr,
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
        }))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn node(host: &str, port: u16) -> Server {
        Server {
            kind: "Trojan".into(),
            host: host.into(),
            port,
            password: "shadowcore-trojan".into(),
            method: String::new(),
            forward: false,
            tls: false,
            sni: String::new(),
            cert: String::new(),
            ..Default::default()
        }
    }

    /// The hash is the whole credential, so it is pinned to a value an
    /// independent implementation produced: `printf %s <pw> | openssl dgst
    /// -sha224`.
    #[test]
    fn the_password_hash_matches_openssl() {
        assert_eq!(
            password_hash("shadowcore-trojan"),
            "bb92a459ffca02fe28d7506778b5c8cd64a25fccc28e1873020c5e94"
        );
        assert_eq!(
            password_hash("password"),
            "d63dc919e201d7bc4c825630d2cf25fdc93d4b2f0d46706d29038d01"
        );
        assert_eq!(password_hash("x").len(), 56, "SHA-224 hex is 56 characters");
        assert_ne!(password_hash("a"), password_hash("b"));
    }

    #[test]
    fn the_request_head_layout_is_the_wire_format() {
        let head = request_head("pw", CMD_CONNECT, "example.com:443").unwrap();
        // Asserted on the bytes, not on a lossy string: the port's 0xbb is not
        // valid UTF-8, and lossy conversion would silently shift every offset.
        assert_eq!(
            std::str::from_utf8(&head[..56]).unwrap(),
            password_hash("pw")
        );
        assert_eq!(&head[56..58], b"\r\n");
        assert_eq!(head[58], CMD_CONNECT);
        // ATYP 3 (domain), length, name, port, then the closing CRLF.
        assert_eq!(head[59], 3);
        assert_eq!(head[60], "example.com".len() as u8);
        assert_eq!(&head[61..72], b"example.com");
        assert_eq!(&head[72..74], &[0x01, 0xbb]); // 443
        assert_eq!(&head[74..], b"\r\n");
    }

    #[test]
    fn an_ipv4_target_uses_atyp_one() {
        let head = request_head("pw", CMD_CONNECT, "1.2.3.4:80").unwrap();
        let addr = &head[56 + 2 + 1..];
        assert_eq!(addr[0], 1);
        assert_eq!(&addr[1..5], &[1, 2, 3, 4]);
        assert_eq!(&addr[5..7], &[0, 80]);
        assert_eq!(&addr[7..], b"\r\n");
    }

    /// A scriptable transport for the datagram channel: writes are recorded
    /// (or refused with WouldBlock while `writable` is false), and reads
    /// replay a script of chunks before answering WouldBlock — or EOF once
    /// `closed` is set. The test keeps a handle on the shared state.
    #[derive(Default)]
    struct PipeState {
        written: Vec<u8>,
        reads: std::collections::VecDeque<Vec<u8>>,
        writable: bool,
        closed: bool,
    }

    struct Pipe {
        state: std::sync::Arc<std::sync::Mutex<PipeState>>,
    }

    impl Read for Pipe {
        fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
            let mut st = self.state.lock().unwrap();
            if let Some(chunk) = st.reads.pop_front() {
                let n = chunk.len().min(buf.len());
                buf[..n].copy_from_slice(&chunk[..n]);
                Ok(n)
            } else if st.closed {
                Ok(0)
            } else {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
    }

    impl Write for Pipe {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            let mut st = self.state.lock().unwrap();
            if !st.writable {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st.written.extend_from_slice(buf);
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    impl Stream for Pipe {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            unimplemented!()
        }
        fn shutdown_write(&self) -> io::Result<()> {
            Ok(())
        }
    }

    fn udp_channel(reads: &[&[u8]]) -> (TrojanUdp, std::sync::Arc<std::sync::Mutex<PipeState>>) {
        let state = std::sync::Arc::new(std::sync::Mutex::new(PipeState {
            written: Vec::new(),
            reads: reads.iter().map(|c| c.to_vec()).collect(),
            writable: true,
            closed: false,
        }));
        let chan = TrojanUdp {
            inner: Box::new(Pipe {
                state: std::sync::Arc::clone(&state),
            }),
            addr: encode_addr_parts("1.2.3.4", 53).unwrap(),
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
        };
        (chan, state)
    }

    /// `generateAuthData`'s flag-8 arm: `xtls && !isDatagram &&
    /// !(flags & 0x26)` swaps CONNECT for `0xF0` — ws(2), the SS
    /// overlay(4) and httpupgrade(0x20) each keep `0x01`; h2/grpc set no
    /// flag and keep `0xF0`.
    #[test]
    fn an_xtls_node_sends_command_f0() {
        let trojan = |obfs: &str, xtls: u8, ss_overlay: Option<(String, String)>| {
            let srv = Server {
                obfs: obfs.into(),
                xtls,
                ..node("n.example", 443)
            };
            Trojan {
                host: srv.host.clone(),
                port: srv.port,
                password: srv.password.clone(),
                tls: None,
                gost_sessions: Mutex::new(Vec::new()),
                ss_overlay,
                h2_pool: crate::backend::H2Pool::new(&srv),
                srv,
            }
        };
        assert_eq!(trojan("", 1, None).connect_cmd(), CMD_XTLS_CONNECT);
        assert_eq!(trojan("", 2, None).connect_cmd(), CMD_XTLS_CONNECT);
        assert_eq!(trojan("", 0, None).connect_cmd(), CMD_CONNECT);
        assert_eq!(trojan("h2", 1, None).connect_cmd(), CMD_XTLS_CONNECT);
        assert_eq!(trojan("grpc", 1, None).connect_cmd(), CMD_XTLS_CONNECT);
        assert_eq!(trojan("websocket", 1, None).connect_cmd(), CMD_CONNECT);
        assert_eq!(trojan("httpupgrade", 1, None).connect_cmd(), CMD_CONNECT);
        assert_eq!(
            trojan("", 1, Some(("aes-128-gcm".into(), "pw".into()))).connect_cmd(),
            CMD_CONNECT
        );
    }

    /// The `0xF0` actually reaches the wire: a chained `dial_over` on a
    /// plain transport writes hash, CRLF, `0xF0`, then the address block.
    #[test]
    fn the_xtls_head_goes_on_the_wire() {
        let state = std::sync::Arc::new(std::sync::Mutex::new(PipeState {
            writable: true,
            ..Default::default()
        }));
        let srv = Server {
            xtls: 1,
            ..node("n.example", 443)
        };
        let backend = new(&srv).unwrap();
        backend
            .dial_over(
                Box::new(Pipe {
                    state: std::sync::Arc::clone(&state),
                }),
                "example.com:443",
            )
            .unwrap();
        let written = state.lock().unwrap().written.clone();
        assert_eq!(
            std::str::from_utf8(&written[..56]).unwrap(),
            password_hash("shadowcore-trojan")
        );
        assert_eq!(&written[56..59], &[b'\r', b'\n', CMD_XTLS_CONNECT]);
        assert_eq!(written[59], 3, "ATYP 3 — domain");
        assert_eq!(&written[written.len() - 2..], b"\r\n");
    }

    /// The associate head is the same layout with cmd 0x03 and the dialed
    /// target in the address field.
    #[test]
    fn the_associate_head_carries_command_three() {
        let head = request_head("pw", CMD_UDP_ASSOCIATE, "1.2.3.4:53").unwrap();
        assert_eq!(&head[56..58], b"\r\n");
        assert_eq!(head[58], CMD_UDP_ASSOCIATE);
        let addr = &head[59..];
        assert_eq!(addr[0], 1);
        assert_eq!(&addr[1..5], &[1, 2, 3, 4]);
        assert_eq!(&addr[5..7], &[0, 53]);
        assert_eq!(&addr[7..], b"\r\n");
    }

    /// Each datagram is `ATYP addr port len(2) CRLF payload` — the same
    /// framing trojan-go and the reference implementation put on the wire.
    #[test]
    fn send_frames_a_datagram_with_address_length_and_crlf() {
        let (mut chan, st) = udp_channel(&[]);
        chan.send(b"hello").expect("send");
        let written = st.lock().unwrap().written.clone();
        assert_eq!(
            written,
            &[1, 1, 2, 3, 4, 0, 53, 0, 5, b'\r', b'\n', b'h', b'e', b'l', b'l', b'o'][..],
            "addr | len | CRLF | payload"
        );
    }

    /// A full socket queue must not drop the datagram: send queues the frame
    /// internally and reports success, wants_write tells the poll loop to
    /// keep waking, and a following send answers WouldBlock with the
    /// caller's plaintext still unqueued. Once the socket drains, both
    /// frames come out in order.
    #[test]
    fn a_busy_socket_queues_the_frame_instead_of_dropping_it() {
        let (mut chan, st) = udp_channel(&[]);
        st.lock().unwrap().writable = false;
        chan.send(b"one").expect("queued, not dropped");
        assert!(chan.wants_write(), "the poll loop must wake for the tail");
        let e = chan.send(b"two").expect_err("the second send cannot queue");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);

        st.lock().unwrap().writable = true;
        chan.send(b"two").expect("first drains, second queues");
        let frame1: &[u8] = &[1, 1, 2, 3, 4, 0, 53, 0, 3, b'\r', b'\n', b'o', b'n', b'e'];
        let frame2: &[u8] = &[1, 1, 2, 3, 4, 0, 53, 0, 3, b'\r', b'\n', b't', b'w', b'o'];
        let mut want = frame1.to_vec();
        want.extend_from_slice(frame2);
        assert_eq!(st.lock().unwrap().written, want, "frames drained in order");
        assert!(!chan.wants_write());
    }

    /// A packet split across stream reads is backpressure, not corruption:
    /// recv answers WouldBlock until the head, length, and payload have all
    /// arrived, then hands back exactly the payload.
    #[test]
    fn recv_reassembles_a_frame_across_reads() {
        let frame: &[u8] = &[
            1, 9, 8, 7, 6, 0, 53, 0, 4, b'\r', b'\n', b'p', b'i', b'n', b'g',
        ];
        let (mut chan, st) = udp_channel(&[&frame[..6]]);
        let mut buf = [0u8; 64];
        let e = chan.recv(&mut buf).expect_err("half a head cannot parse");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
        st.lock().unwrap().reads.push_back(frame[6..].to_vec());
        assert_eq!(chan.recv(&mut buf).expect("now complete"), 4);
        assert_eq!(&buf[..4], b"ping");
    }

    /// Two packets may arrive in one read: the first answers, the second
    /// stays buffered for the next recv without another socket read.
    #[test]
    fn recv_serves_back_to_back_packets_from_one_read() {
        let mut wire = vec![1, 1, 1, 1, 1, 0, 1, 0, 2, b'\r', b'\n', b'a', b'b'];
        wire.extend_from_slice(&[1, 2, 2, 2, 2, 0, 2, 0, 3, b'\r', b'\n', b'x', b'y', b'z']);
        let (mut chan, _st) = udp_channel(&[&wire]);
        let mut buf = [0u8; 16];
        assert_eq!(chan.recv(&mut buf).unwrap(), 2);
        assert_eq!(&buf[..2], b"ab");
        assert_eq!(chan.recv(&mut buf).unwrap(), 3);
        assert_eq!(&buf[..3], b"xyz");
    }

    /// A datagram larger than the caller's buffer is truncated to it — the
    /// same convention the datagram sockets follow — and the remainder is
    /// consumed, not replayed.
    #[test]
    fn recv_truncates_an_oversized_payload() {
        let frame: &[u8] = &[
            1, 5, 6, 7, 8, 0, 9, 0, 6, b'\r', b'\n', b'1', b'2', b'3', b'4', b'5', b'6',
        ];
        let (mut chan, _st) = udp_channel(&[frame]);
        let mut buf = [0u8; 4];
        assert_eq!(chan.recv(&mut buf).unwrap(), 4);
        assert_eq!(&buf, b"1234");
    }

    /// `sub_10013E09C` never rejects a malformed frame — an undecodable
    /// head and a bad CRLF both answer -1, so the bytes stay buffered and
    /// recv reports backpressure, not an error. Nothing is consumed, so
    /// the poisoned stream simply waits for more.
    #[test]
    fn malformed_packets_are_backpressure_not_errors() {
        let bad_crlf: &[u8] = &[1, 1, 2, 3, 4, 0, 53, 0, 2, b'X', b'X', b'o', b'k'];
        let (mut chan, _st) = udp_channel(&[bad_crlf]);
        let mut buf = [0u8; 16];
        let e = chan.recv(&mut buf).expect_err("bad CRLF waits");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);

        let (mut chan, _st) = udp_channel(&[&[0xff; MAX_UDP_HEAD + 1]]);
        let e = chan.recv(&mut buf).expect_err("undecodable head waits");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
    }

    /// The associate channel closing is the end of the flow, not a retryable
    /// pause: UnexpectedEof is what the proxy flow treats as teardown.
    #[test]
    fn a_closed_channel_is_unexpected_eof() {
        let (mut chan, st) = udp_channel(&[]);
        st.lock().unwrap().closed = true;
        let mut buf = [0u8; 16];
        let e = chan.recv(&mut buf).expect_err("closed");
        assert_eq!(e.kind(), io::ErrorKind::UnexpectedEof);
    }

    /// A queued frame also drains while the channel is being serviced for
    /// reads — the poll loop does not depend on POLLOUT alone making
    /// progress.
    #[test]
    fn recv_flushes_a_queued_frame_before_reading() {
        let (mut chan, st) = udp_channel(&[]);
        st.lock().unwrap().writable = false;
        chan.send(b"queued").expect("queued");
        st.lock().unwrap().writable = true;
        let mut buf = [0u8; 16];
        let e = chan.recv(&mut buf).expect_err("nothing to read yet");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
        assert!(
            !st.lock().unwrap().written.is_empty(),
            "the queued frame drained during recv"
        );
    }

    /// The UDP associate leg: cmd 0x03 in the head, then framed datagrams —
    /// proven against the independent Go node (scripts/interop.sh) which
    /// routes each packet by its own address and frames replies back. A UDP
    /// echo is the destination, so the round trip is asserted end to end.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_udp_carries_a_datagram_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_TROJAN_INTEROP")
            .expect("set SHADOWCORE_TROJAN_INTEROP=host:port (scripts/interop.sh does)");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let backend = new(&node(host, port.parse().expect("port"))).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-TROJAN-UDP";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "trojan udp: node stalled; the echo never arrived within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("trojan udp: read through the node: {e}"),
            }
        }
    }

    /// The associate over TLS: a real deployment never speaks Trojan in
    /// plaintext, so the datagram framing must ride the pinned channel too.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_udp_over_tls_carries_a_datagram_both_ways() {
        let addr = std::env::var("SHADOWCORE_TROJAN_TLS_INTEROP")
            .expect("set SHADOWCORE_TROJAN_TLS_INTEROP=host:port (scripts/interop.sh does)");
        let cert = std::env::var("SHADOWCORE_TROJAN_TLS_CERT").expect("cert path");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        s.sni = "shadowcore.test".into();
        let backend = new(&s).expect("backend");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("TLS dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-TROJAN-UDP-TLS";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "trojan udp over TLS: node stalled; the echo never arrived"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("trojan udp over TLS: read through the node: {e}"),
            }
        }
    }

    /// The U2 gate for the framing: the request this backend builds, against a
    /// node written in Go that checks the credential and the command. Run by
    /// scripts/interop.sh.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_backend_reaches_the_go_server() {
        use std::io::Read;

        let addr = std::env::var("SHADOWCORE_TROJAN_INTEROP")
            .expect("set SHADOWCORE_TROJAN_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let backend = new(&node(host, port.parse().expect("port"))).expect("backend");

        let mut conn = backend.dial("example.com:443").expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-TROJAN-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner");
        assert_eq!(&banner, BANNER, "the node did not accept the request head");

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo");
        assert_eq!(&echo, b"ping", "the payload after the head did not arrive");
    }

    /// Trojan as a real node speaks it: inside TLS, with the node's
    /// certificate pinned. The Go node mints a self-signed certificate and
    /// writes its DER out, so this pins exactly what the server presents.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_over_tls_reaches_the_go_server() {
        use std::io::Read;

        let addr = std::env::var("SHADOWCORE_TROJAN_TLS_INTEROP")
            .expect("set SHADOWCORE_TROJAN_TLS_INTEROP=host:port (scripts/interop.sh does)");
        let cert = std::env::var("SHADOWCORE_TROJAN_TLS_CERT").expect("cert path");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        s.sni = "shadowcore.test".into();
        let backend = new(&s).expect("backend");

        let mut conn = backend.dial("example.com:443").expect("TLS dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-TROJAN-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner over TLS");
        assert_eq!(&banner, BANNER);

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo over TLS");
        assert_eq!(&echo, b"ping");
    }

    /// `obfs=websocket` over TLS — flag 2: the real RFC 6455 layer carries
    /// the trojan head and payload inside masked binary frames.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_websocket_over_tls_reaches_the_go_server() {
        use std::io::Read;

        let addr = std::env::var("SHADOWCORE_TROJAN_WS_INTEROP")
            .expect("set SHADOWCORE_TROJAN_WS_INTEROP=host:port");
        let cert = std::env::var("SHADOWCORE_TROJAN_WS_CERT").expect("cert path");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        s.sni = "shadowcore.test".into();
        s.obfs = "websocket".into();
        let backend = new(&s).expect("backend");

        let mut conn = backend.dial("example.com:443").expect("ws dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-TROJAN-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner over ws");
        assert_eq!(&banner, BANNER);

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo over ws");
        assert_eq!(&echo, b"ping");
    }

    /// `obfs=httpupgrade` over TLS — flag 0x20: the fake HTTP upgrade prefix,
    /// then the raw trojan stream (no WebSocket frames).
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_httpupgrade_over_tls_reaches_the_go_server() {
        use std::io::Read;

        let addr = std::env::var("SHADOWCORE_TROJAN_HU_INTEROP")
            .expect("set SHADOWCORE_TROJAN_HU_INTEROP=host:port");
        let cert = std::env::var("SHADOWCORE_TROJAN_HU_CERT").expect("cert path");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        s.sni = "shadowcore.test".into();
        s.obfs = "httpupgrade".into();
        let backend = new(&s).expect("backend");

        let mut conn = backend.dial("example.com:443").expect("httpupgrade dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-TROJAN-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner)
            .expect("banner over httpupgrade");
        assert_eq!(&banner, BANNER);

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo over httpupgrade");
        assert_eq!(&echo, b"ping");
    }

    /// The TLS leg must fail closed: pinning a certificate that is not the
    /// node's issuer is a refusal, not a fallback to plaintext or an
    /// untrusted accept. scripts/interop.sh points
    /// `SHADOWCORE_TROJAN_TLS_CERT_FOREIGN` at a DER minted by a different CA.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_tls_refuses_an_unpinned_certificate() {
        let addr = std::env::var("SHADOWCORE_TROJAN_TLS_INTEROP")
            .expect("set SHADOWCORE_TROJAN_TLS_INTEROP=host:port (scripts/interop.sh does)");
        let cert = std::env::var("SHADOWCORE_TROJAN_TLS_CERT_FOREIGN")
            .expect("foreign cert path (scripts/interop.sh sets it)");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        s.sni = "shadowcore.test".into();
        let backend = new(&s).expect("backend");
        assert!(
            backend.dial("example.com:443").is_err(),
            "a certificate from an unpinned issuer must refuse the dial"
        );
    }

    /// And the pinned issuer cannot rescue a wrong name: a dial whose SNI is
    /// not a name the certificate carries must refuse even when the chain
    /// itself verifies.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_tls_refuses_a_mismatched_name() {
        let addr = std::env::var("SHADOWCORE_TROJAN_TLS_INTEROP")
            .expect("set SHADOWCORE_TROJAN_TLS_INTEROP=host:port (scripts/interop.sh does)");
        let cert = std::env::var("SHADOWCORE_TROJAN_TLS_CERT").expect("cert path");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        s.sni = "not-the-node.invalid".into();
        let backend = new(&s).expect("backend");
        assert!(
            backend.dial("example.com:443").is_err(),
            "an SNI the certificate does not carry must refuse the dial"
        );
    }

    #[test]
    fn the_backend_refuses_an_incomplete_node() {
        assert!(new(&node("127.0.0.1", 443)).is_ok());
        assert!(new(&node("", 443)).is_err());
        assert!(new(&node("127.0.0.1", 0)).is_err());
        // Without a password there is no credential to present.
        let mut s = node("127.0.0.1", 443);
        s.password = String::new();
        assert!(new(&s).err().expect("refused").contains("password"));
    }

    /// TLS builds without `cert` — PacketTunnel verifies against the
    /// platform trust store (`cert` is client-auth material, never a
    /// trust anchor). `hpkp`/`pinSHA256` is the server-cert pin surface.
    #[test]
    fn tls_without_an_anchor_builds_on_public_roots() {
        let mut s = node("127.0.0.1", 443);
        s.tls = true;
        assert!(new(&s).is_ok());
        s.hpkp = "00".repeat(32);
        assert!(new(&s).is_ok());
    }

    /// `proto=shadowsocks` — `backendConnectWithHost`'s flag-4 arm wraps
    /// the whole stream (request head included) in the embedded SS record
    /// layer. A scripted transport sees ciphertext that a second
    /// `RecordStream` built from the same `protoParam` pair decrypts back
    /// to the exact head.
    #[test]
    fn shadowsocks_overlay_encrypts_head_and_payload() {
        let mut s = node("127.0.0.1", 443);
        s.proto = "shadowsocks".into();
        s.proto_param = "aes-256-gcm:sspw".into();
        let backend = new(&s).expect("backend");
        let st = std::sync::Arc::new(std::sync::Mutex::new(PipeState {
            written: Vec::new(),
            reads: Default::default(),
            writable: true,
            closed: false,
        }));
        let mut stream = backend
            .dial_over(
                Box::new(Pipe {
                    state: std::sync::Arc::clone(&st),
                }),
                "example.com:443",
            )
            .expect("dial_over");
        stream.write_all(b"ping").unwrap();
        stream.flush().unwrap();
        let wire = st.lock().unwrap().written.clone();
        let plain_head = request_head("shadowcore-trojan", CMD_CONNECT, "example.com:443").unwrap();
        assert_ne!(&wire[..plain_head.len()], plain_head.as_slice());
        // Decrypt the wire bytes back through the same params — the head
        // and the payload must come out verbatim.
        let reader_state = std::sync::Arc::new(std::sync::Mutex::new(PipeState {
            written: Vec::new(),
            reads: [wire].into_iter().collect(),
            writable: true,
            closed: true,
        }));
        let mut dec = crate::backend::ss::RecordStream::over(
            Box::new(Pipe {
                state: reader_state,
            }),
            crate::backend::ss::params_for("aes-256-gcm", "sspw").unwrap(),
        )
        .unwrap();
        let mut out = vec![0u8; plain_head.len() + 4];
        let mut got = 0;
        while got < out.len() {
            match dec.read(&mut out[got..]) {
                Ok(0) => break,
                Ok(n) => got += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => continue,
                Err(e) => panic!("read: {e}"),
            }
        }
        out.truncate(got);
        assert_eq!(&out[..plain_head.len()], plain_head.as_slice());
        assert_eq!(&out[plain_head.len()..], b"ping");
    }

    /// No `:`/`;` separator in `protoParam` means `settings->var0` keeps the
    /// generic arm's value — flag 4 never sets, the stream stays plaintext.
    #[test]
    fn shadowsocks_overlay_needs_a_separator() {
        let mut s = node("127.0.0.1", 443);
        s.proto = "shadowsocks".into();
        s.proto_param = "aes-256-gcm".into();
        let backend = new(&s).expect("backend");
        let st = std::sync::Arc::new(std::sync::Mutex::new(PipeState {
            written: Vec::new(),
            reads: Default::default(),
            writable: true,
            closed: false,
        }));
        backend
            .dial_over(
                Box::new(Pipe {
                    state: std::sync::Arc::clone(&st),
                }),
                "example.com:443",
            )
            .expect("dial_over");
        let wire = st.lock().unwrap().written.clone();
        let head = request_head("shadowcore-trojan", CMD_CONNECT, "example.com:443").unwrap();
        assert_eq!(wire, head, "no separator → the head goes out verbatim");
    }

    /// `;` separates `method;password` the same as `:` — and a method the
    /// cipher table does not know fails the node like `parseSettings` does.
    #[test]
    fn shadowsocks_overlay_splits_on_semicolon_and_validates() {
        let mut s = node("127.0.0.1", 443);
        s.proto = "shadowsocks".into();
        s.proto_param = "chacha20-ietf-poly1305;pw".into();
        assert!(new(&s).is_ok());
        s.proto_param = "not-a-cipher:pw".into();
        assert!(new(&s).is_err());
    }

    /// Trojan over TLS against sing-box's own inbound — hash, request head,
    /// and the TLS session all validated by an implementation we did not
    /// write. `allow_insecure` because the fixture cert is only a transport
    /// for the protocol check, not a name-verification exercise.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn trojan_tls_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"trojan","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-trojan"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut s = node("127.0.0.1", port);
        s.tls = true;
        s.sni = "pkcs12-test".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box trojan node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "trojan+tls/sing-box");
        let _ = node_proc.kill();
    }

    /// Trojan UDP-associate over the same TLS session — the `[0x03][addr]`
    /// head plus `[addr][len:2][CRLF][payload]` datagram framing checked
    /// by sing-box's own inbound.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn trojan_carries_a_datagram_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_udp_echo, sing_box_node, udp_echo_origin};
        let origin = udp_echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"trojan","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-trojan"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut s = node("127.0.0.1", port);
        s.tls = true;
        s.sni = "pkcs12-test".into();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
            .expect("dial_udp");
        assert_udp_echo(&mut *chan, b"SHADOWCORE-ORIGIN-OK", "trojan-udp/sing-box");
        let _ = node_proc.kill();
    }
}
