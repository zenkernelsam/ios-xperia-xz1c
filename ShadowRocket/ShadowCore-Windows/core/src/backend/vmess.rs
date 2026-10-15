//! U2: the VMess and VLESS backends - one registry entry, two protocols.
//!
//! The author has one class here too (`DLWVmessBackend`), which is why the
//! registry's two type strings share one builder. Below the class the engine
//! keeps one C object per protocol, and the wrappers here are their shape: the
//! head goes out once through `backendWriteVmessData` / `backendWriteVlessData`,
//! and the read side is a state machine - the author's `backendReadData:state:`
//! - rather than a chain of readers.
//!
//! Each wrapper owns its buffers, which is not a style choice: a chunk that
//! arrives in pieces has to be reassembled rather than decoded twice, because the
//! socket is non-blocking on purpose. That is the same contract `SsStream` keeps,
//! and it is what lets `poll_pipe` drive one of these.

use super::{mkcp, obfs, ws, Backend, Datagrams, H2Pool, Server};
use crate::io_util::Stream;
use crate::tls;
use crate::vmess::{self, Body, Keys, Sec, RESP_LEN_RECORD};
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

/// Plaintext one chunk carries. The format's length field is sixteen bits; 16 KiB
/// is what the record codecs elsewhere use and it keeps a chunk inside one
/// segment.
const MAX_CHUNK: usize = 16 * 1024;

/// How much one read may pull off the socket.
const READ_CHUNK: usize = 16 * 1024;

/// A 16-byte authentication tag, which is what every sealed record here adds.
const TAG: usize = 16;

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// The current time as the protocol counts it.
fn now_secs() -> i64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0)
}

/// The socket a node speaks through, before any of this backend's framing touches
/// it. TLS is opened here rather than later so the handshake is complete before
/// the relay can hand the stream to a poll loop, which is the same contract the
/// Trojan backend keeps.
fn open_socket(srv: &Server) -> io::Result<Box<dyn Stream>> {
    if srv.is_single_quic() {
        // `setServer:` socket type 4 — `DLWQuicSocket` carries this
        // backend's bytes on one bidirectional stream; QUIC's TLS does the
        // peer-name/pin work `selfTLS` would on TCP.
        return quic_socket(srv);
    }
    if srv.obfs == "mkcp" {
        return mkcp_socket(srv);
    }
    let tcp = crate::chain_proxy::connect_server(srv)?;
    // `plugin=shadow-tls` — the mimic handshake wraps the node socket before
    // the backend's own stage (`supportsPluginForward`).
    let io = srv.shadow_tls_over(tcp)?;
    if !srv.tls {
        return Ok(io);
    }
    let sni = if srv.sni.is_empty() {
        srv.host.clone()
    } else {
        srv.sni.clone()
    };
    let roots = Arc::new(tls::public_roots());
    Ok(Box::new(tls::connect_over_resolved(
        io,
        &sni,
        &srv.host,
        roots,
        &srv.alpns(),
        srv.allow_insecure,
        &srv.fragment_cfg(),
        srv.pin_sha256(),
        srv.client_auth(),
    )?))
}

/// `-[DLWQuicSocket setupQuicConnection]` for the non-Snell classes: QUIC
/// v1 to the node, one bidi stream, `sni` (else host) as the peer name, the
/// `hpkp`/`pinSHA256`/`allow_insecure` for verification, and `hq-29`/`h2` ALPN
/// defaults — the same TLS-source contract `backendTlsSettings` encodes.
fn quic_socket(srv: &Server) -> io::Result<Box<dyn Stream>> {
    let remote =
        crate::dns_tunnel::resolve_udp_dial(&srv.dial_host(), srv.final_port()).map_err(|_| {
            io::Error::new(
                io::ErrorKind::NotFound,
                format!("{}: cannot resolve {}:{}", srv.kind, srv.host, srv.port),
            )
        })?;
    let mut cfg = if srv.allow_insecure {
        tls::insecure_config()
    } else if let Some(pin) = srv.pin_sha256() {
        rustls::ClientConfig::builder()
            .dangerous()
            .with_custom_certificate_verifier(Arc::new(tls::PinVerify::new(pin)))
            .with_no_client_auth()
    } else {
        let roots = tls::public_roots();
        rustls::ClientConfig::builder()
            .with_root_certificates(roots)
            .with_no_client_auth()
    };
    cfg.alpn_protocols = if srv.alpn.is_empty() {
        vec![b"hq-29".to_vec(), b"h2".to_vec()]
    } else {
        srv.alpn
            .split(',')
            .map(|s| s.trim().as_bytes().to_vec())
            .collect()
    };
    let sni = if srv.sni.is_empty() {
        &srv.host
    } else {
        &srv.sni
    };
    // `backendTlsSettings` flag 0x200000 (`obfs=quic`) lifts
    // `obfsParams.options["header"]` into `DLWQuicScoketObfsHeader` — an
    // mkcp-obfs head stamped on every datagram. Empty/"none"/unknown all
    // land `obfs=nil` (`obfsWithName:config:` returns nil); the config
    // passed to the obfs is always the empty dict — no `domain`.
    let obfs = srv
        .obfs_options()
        .get("header")
        .and_then(|v| v.as_str().map(str::to_string))
        .filter(|h| !h.is_empty() && h != "none")
        .and_then(|h| mkcp::Obfs::new(&h, None));
    let transport = crate::quic::transport_config_quicsocket(srv.keepalive, &srv.proto);
    let cfg = Arc::new(cfg);
    Ok(Box::new(match obfs {
        Some(o) => crate::quic::QuicStream::new_obfs(remote, sni, cfg, transport, Box::new(o))?,
        None => crate::quic::QuicStream::new(remote, sni, cfg, transport)?,
    }))
}

/// `obfs=mkcp` — `DLWV2raySession`'s `kcp` arm: a `DLWMkcpConnection` is the
/// transport (UDP to the node, `obfsParams.options` → `DLWMkcpConfig`), and a
/// `tls=` server TLS-wraps the kcp stream (the `kcpSSL*` BIO pair — in Rust
/// that is just `connect_over_with` over the stream, the same TLS records).
fn mkcp_socket(srv: &Server) -> io::Result<Box<dyn Stream>> {
    let opts = srv.obfs_options();
    let cfg = mkcp::Cfg::from_options(Some(&serde_json::Value::Object(opts)));
    let addr = crate::dns_tunnel::resolve_udp_dial(&srv.dial_host(), srv.final_port())
        .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "resolve fail"))?;
    let io = mkcp::connect(addr, cfg)?.stream();
    if !srv.tls {
        return Ok(Box::new(io));
    }
    let sni = if srv.sni.is_empty() {
        srv.host.clone()
    } else {
        srv.sni.clone()
    };
    let roots = Arc::new(tls::public_roots());
    Ok(Box::new(tls::connect_over_resolved(
        Box::new(io),
        sni.as_str(),
        &srv.host,
        roots,
        &srv.alpns(),
        srv.allow_insecure,
        &srv.fragment_cfg(),
        srv.pin_sha256(),
        srv.client_auth(),
    )?))
}

/// The obfs dispatch `backendConnectWithHost`/`backendHandshake` encodes in
/// the flags: `websocket` → 0x20 → `DLWWSBackend` (real WS frames);
/// `httpupgrade` → 0x40000 → the shared fake upgrade prefix. With an `ed=`
/// early-data channel the request head rides the handshake base64url'd and
/// is never written on the stream — `earlyDataToStringWithMaxLength:` plus
/// flags|2 ("request sent"). The head the caller built goes out on the
/// transport in every other case, exactly like `backendWriteRequest` after
/// the prologue.
fn open_obfs(srv: &Server, head: &[u8], h2: &H2Pool) -> io::Result<Box<dyn Stream>> {
    let io = open_socket(srv)?;
    open_obfs_over(srv, io, head, h2)
}

/// `open_obfs` over an already-open transport — `-[DLWChainBackend]`'s
/// exit leg. The pipe already carries whatever TLS the chain wrap spoke;
/// a `tls=` server's own `open_socket` TLS stage is skipped wholesale.
fn open_obfs_over(
    srv: &Server,
    io: Box<dyn Stream>,
    head: &[u8],
    h2: &H2Pool,
) -> io::Result<Box<dyn Stream>> {
    // `-[DLWChainSocket switchToHTTP2]` — a `supportsHTTP2` exit leg
    // re-parents the forward pipe into a fresh `DLWHTTP2Session`; the
    // request head is the member's first DATA. `H2Pool::attach` arms the
    // leg socket's TLS per `backendTlsSettings` (`Server::chain_leg_tls`)
    // before the session speaks. Direct h2 never reaches here
    // (`mux_route` intercepted it); the predicate form covers
    // `plugin mode=http2|grpc`, which leaves `obfs` empty.
    if srv.supports_http2() {
        let sess = h2.attach(io, srv)?;
        let mut member = sess.open()?;
        member.write_all(head)?;
        member.flush()?;
        return Ok(Box::new(member));
    }
    match srv.obfs.as_str() {
        // `quic`/`mkcp` never reach a wrap — `isSingleQuic`/`obfs=mkcp`
        // already swapped the transport underneath, so the head writes like
        // the plain arm.
        "" | "quic" | "mkcp" => {
            let mut io = io;
            io.write_all(head)?;
            io.flush()?;
            Ok(io)
        }
        "websocket" => {
            let cfg = ws::Cfg::for_server(srv, srv.tls);
            let arg = (cfg.early.via != 0).then(|| obfs::base64url_nopad(head));
            let mut io = ws::WsStream::over(io, &cfg, arg.as_deref())?;
            if arg.is_none() {
                io.write_all(head)?;
                io.flush()?;
            }
            Ok(Box::new(io))
        }
        "httpupgrade" => {
            // `isKindOfClass DLWVmessBackend` makes the response status a
            // pass-whatever — both protocols ride this class.
            let (io, tail) = obfs::handshake(io, srv, srv.tls, true)?;
            let mut io = obfs::SeedStream::new(tail, io);
            io.write_all(head)?;
            io.flush()?;
            Ok(Box::new(io))
        }
        "http" => {
            // flag 0x10: `backendHandshake` runs `backendWriteRequest`
            // straight through — the head rides as the GET body under
            // `Content-Length` (the wrap's `httpRequstWrap:&buf` form) and
            // flag 2 ("request sent") lands at once: no response is waited
            // for here. The response headers arrive prepended to the first
            // upstream bytes, so the read side strips them lazily — the
            // `flags & 8 && !(flags & 4)` `httpResponseParse` pass in
            // `backendParseData`.
            let mut wrap = obfs::request_wrap(srv, srv.tls, false, Some(head.len()));
            wrap.extend_from_slice(head);
            let mut io = io;
            io.write_all(&wrap)?;
            io.flush()?;
            Ok(Box::new(obfs::ResponseStrip::new(io, true)))
        }
        other => Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            format!(
                "{other}: not one of the obfs transports this backend speaks \
                 (websocket, httpupgrade and http are)"
            ),
        )),
    }
}

/// Push queued ciphertext. A partial write keeps the tail rather than losing a
/// record that only half fits.
fn write_pending(inner: &mut dyn Stream, out: &mut Vec<u8>, off: &mut usize) -> io::Result<()> {
    while *off < out.len() {
        match inner.write(&out[*off..]) {
            // Not an error: a session whose own buffer is full accepts nothing
            // rather than reporting would-block, and the caller must back off.
            Ok(0) => return Ok(()),
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

/// Drop consumed bytes once nothing ahead of the cursor is needed. Every cursor
/// here moves as bytes are consumed, so this is always safe to call.
fn compact(wire: &mut Vec<u8>, off: &mut usize) {
    if *off == 0 {
        return;
    }
    if *off == wire.len() {
        wire.clear();
    } else {
        wire.drain(..*off);
    }
    *off = 0;
}

/// Registry entry for both type strings this class serves.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err(format!("{} needs a host and a port", srv.kind));
    }
    // `canSwitchToHTTP2` — an `h2`-flagged, TLS-armed, non-ws node promotes
    // to `obfs=h2`. The binary mutates lazily in `socketDidConnectOrSecure`
    // (TCP+TLS first, then the h2 session rides that socket); doing it at
    // build keeps `mux_session_kind` honest — `h2_switched` carries the
    // marker so the first session's ALPN matches the pre-switch handshake.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    // The obfs names `backendConnectWithHost` maps for this class: websocket,
    // httpupgrade, http, h2, grpc, xhttp and mkcp are implemented.
    match srv.obfs.as_str() {
        // `quic` is `isSingleQuic` — the DLWQuicSocket transport; `h2`/`grpc`
        // are `supportsHTTP2` — the DLWHTTP2Session mux transport; `xhttp`
        // is `supportsXHTTP` — the DLWXHTTPSession transport; `mkcp` is the
        // `kcp` arm — a `DLWMkcpConnection` over UDP.
        "" | "websocket" | "httpupgrade" | "http" | "quic" | "h2" | "grpc" | "xhttp" | "mkcp" => {}
        other => {
            return Err(format!(
                "{other}: not one of the obfs transports {} speaks \
                 (websocket, httpupgrade, http, mkcp, h2, grpc and xhttp are)",
                srv.kind
            ))
        }
    }
    // A uuid is this backend's credential, and this subset of DLWServer has one
    // credential field, so it lives where the other backends keep theirs. A real
    // Shadowrocket config spells the field `uuid`; widening the subset is its own
    // change and is not smuggled in here.
    let uuid = vmess::parse_uuid(&srv.password)?;
    let legacy = legacy_ids_for(srv, &uuid);
    match srv.kind.as_str() {
        "Vmess" => Ok(Box::new(vmess_backend(srv, uuid, legacy))),
        "VLESS" => Ok(Box::new(Vless {
            srv: srv.clone(),
            uuid,
            mux_sessions: Mutex::new(Vec::new()),
            h2_pool: super::H2Pool::new(srv),
            xhttp_sessions: Mutex::new(Vec::new()),
            cloak_sessions: Mutex::new(Vec::new()),
            kcp_sessions: Mutex::new(Vec::new()),
            gost_sessions: Mutex::new(Vec::new()),
        })),
        other => Err(format!(
            "{other} is not one of the two protocols this backend serves"
        )),
    }
}

/// `sub_1001D1FBC`'s `+114` gate — itself `-[DLWServer parseSettings]`'s
/// alterId arm: only the literal string `"0"` arms the AEAD seal. Everything
/// else — absent, empty, `"00"`, a sign, a non-number — builds the legacy id
/// table, whose chain holds `min(intValue, 64)` entries (a non-positive read
/// chains nothing, the uuid itself authenticating).
fn legacy_ids_for(srv: &Server, uuid: &[u8; 16]) -> Option<vmess::LegacyIds> {
    if srv.kind == "Vmess" && srv.alter_id != "0" {
        Some(vmess::LegacyIds::new(
            uuid,
            vmess::alter_id_value(&srv.alter_id),
        ))
    } else {
        None
    }
}

fn vmess_backend(srv: &Server, uuid: [u8; 16], legacy: Option<vmess::LegacyIds>) -> Vmess {
    Vmess {
        srv: srv.clone(),
        uuid,
        legacy,
        // `sub_1001D1FBC`'s method table: auto/empty/unrecognized →
        // aes-128-gcm, plus chacha20-poly1305, none and zero — and for
        // `isSingleQuic` (a4==2) the parse never runs, which leaves the
        // security at the calloc'd 0 = none. QUIC carries its own TLS.
        sec: if srv.is_single_quic() {
            vmess::Sec::None_
        } else {
            vmess::security(&srv.method)
        },
        mux_sessions: Mutex::new(Vec::new()),
        h2_pool: super::H2Pool::new(srv),
        xhttp_sessions: Mutex::new(Vec::new()),
        cloak_sessions: Mutex::new(Vec::new()),
        kcp_sessions: Mutex::new(Vec::new()),
        gost_sessions: Mutex::new(Vec::new()),
    }
}

struct Vmess {
    srv: Server,
    uuid: [u8; 16],
    /// `settings+114 == 0` — the legacy alterId table when the config's
    /// alterId is anything but the literal `"0"`.
    legacy: Option<vmess::LegacyIds>,
    sec: Sec,
    /// `DLWMuxSessionGroup`: the sessions this node keeps (cmd-3 head, no
    /// target), reused until dead, full (`total > 7`), or idle-expired —
    /// `sessionForConnection:`'s pool selection. Vmess is neither
    /// `isSingleMux` nor pool-mode (AnyTLS/Snell), so it lands on the
    /// default reuse-first-usable rule.
    mux_sessions: Mutex<Vec<Arc<crate::mux_cool::MuxSession>>>,
    /// The `DLWHTTP2Session` group — same reuse rule, h2/grpc obfs only.
    h2_pool: super::H2Pool,
    /// The `DLWXHTTPSession` group — `obfs=xhttp` members each get their
    /// own `DLWXHTTP1Socket` conn pair inside the pooled session.
    xhttp_sessions: Mutex<Vec<Arc<crate::xhttp::XhttpSession>>>,
    /// The `DLWCloakSession` group — `plugin=cloak` members.
    cloak_sessions: Mutex<Vec<Arc<crate::cloak::Session>>>,
    /// The `DLWKcpSession` group — `plugin=kcptun` members.
    kcp_sessions: Mutex<Vec<Arc<crate::backend::kcptun::Session>>>,
    /// The `DLWGostSession` group — `plugin=gost` members.
    gost_sessions: Mutex<Vec<Arc<crate::gostmux::Session>>>,
}

impl Vmess {
    /// The binary's `var115` for this class: `tls || obfs in {quic,wss,ssl}`.
    /// The obfs whitelist here has none of those, so it reduces to `tls` —
    /// and `isSingleQuic`, whose settings[115]=2 keeps the SHAKE masker off
    /// exactly like selfTLS does (`sub_1001D19E0`'s `!a1[115]` gate).
    fn masked(&self) -> bool {
        !self.srv.tls && !self.srv.is_single_quic()
    }

    /// `mux=1` dial: one mux stream on the shared session. The stream's first
    /// write is `[port:2BE][atype][addr][data]` — `DLWV2rayFrame marshal`
    /// lifts the prefix into the New frame's metadata.
    fn dial_mux(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let meta = mux_meta(target)?;
        let sess = self.mux_conn()?;
        Ok(Box::new(sess.open(meta, false)?))
    }

    /// The datagram twin: a network-2 mux stream on the same session, one
    /// packet per frame (`MuxDatagrams` keeps the boundaries).
    fn dial_udp_mux(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        let meta = mux_meta(&format!("{host}:{port}"))?;
        let sess = self.mux_conn()?;
        Ok(Box::new(crate::mux_cool::MuxDatagrams::new(
            sess.open(meta, true)?,
        )?))
    }

    /// `obfs=h2|grpc` dial: one `DLWHTTP2Session` stream carries the whole
    /// VMess exchange — `backendConnectWithHost` clears flags 0x400/0x1000 so
    /// the member runs its own head + body crypto as stream DATA, and the
    /// first write submits the request headers with it
    /// (`writePayload:` number==0 → `submitRequestHeaders` + `submitPayload`).
    fn dial_h2(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let sess = self.h2_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        Ok(Box::new(
            VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    /// The h2 datagram twin: a member stream whose first DATA carries the
    /// cmd-2 head; the body keeps vmess's per-chunk datagram framing.
    fn dial_udp_h2(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        let sess = self.h2_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        member.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                true,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &format!("{host}:{port}"))?,
        }))
    }

    /// `obfs=xhttp` dial: a `DLWXHTTPSession` member — same layering as the
    /// h2 arm (`backendConnectWithHost` clears 0x400/0x1000), except the
    /// byte stream is a `DLWXHTTP1Socket` conn pair: packet-up sends each
    /// write as a fresh sequenced POST, stream modes ride the chunked
    /// upload channel.
    fn dial_xhttp(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let sess = self.xhttp_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        Ok(Box::new(
            VmessStream::new(
                member,
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    /// The xhttp datagram twin: cmd-2 head as the member's first uplink
    /// payload; datagrams keep vmess's per-chunk boundary framing.
    fn dial_udp_xhttp(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        let sess = self.xhttp_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        member.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(
                member,
                keys,
                self.sec,
                self.masked(),
                true,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &format!("{host}:{port}"))?,
        }))
    }

    /// The `DLWHTTP2Session` pool — `sessionForConnection:`'s same
    /// reuse-first-usable pick; `isFull` is `reuseTimes > 16..31` or >7 live
    /// streams (`-[DLWHTTP2Session isFull]`).
    fn h2_conn(&self) -> io::Result<Arc<crate::h2mux::H2MuxSession>> {
        self.h2_pool.conn(&self.srv)
    }

    /// The `DLWXHTTPSession` pool — same pick rule.
    fn xhttp_conn(&self) -> io::Result<Arc<crate::xhttp::XhttpSession>> {
        let mut g = self.xhttp_sessions.lock().unwrap();
        if let Some(s) = mux_pick(&mut g, mux_idle_timeout(&self.srv)) {
            return Ok(s);
        }
        let s = crate::xhttp::XhttpSession::connect(&self.srv)?;
        g.push(s.clone());
        Ok(s)
    }

    /// `sessionWithServer:` — reuse the first live, non-full session or open
    /// a fresh VMess connection with the `flags & 0x800` head (cmd 3, no
    /// destination). Dead and idle-expired sessions are evicted here, keeping
    /// one idle session alive like `minIdleSession = 1`.
    fn mux_conn(&self) -> io::Result<Arc<crate::mux_cool::MuxSession>> {
        let mut g = self.mux_sessions.lock().unwrap();
        if let Some(s) = mux_pick(&mut g, mux_idle_timeout(&self.srv)) {
            return Ok(s);
        }
        let (head, keys) = vmess::request_header_mux(
            &self.uuid,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        let inner = open_obfs(&self.srv, &head, &self.h2_pool)?;
        let io = VmessStream::new(
            inner,
            keys,
            self.sec,
            self.masked(),
            false,
            self.legacy.is_some(),
        )
        .map_err(invalid)?;
        let s = crate::mux_cool::MuxSession::new(Box::new(io), self.srv.supports_xudp())?;
        g.push(s.clone());
        Ok(s)
    }

    fn cloak_conn(&self) -> io::Result<Arc<crate::cloak::Session>> {
        let mut g = self.cloak_sessions.lock().unwrap();
        cloak_conn(&self.srv, &mut g)
    }

    fn kcp_conn_pool(&self) -> io::Result<Arc<crate::backend::kcptun::Session>> {
        let mut g = self.kcp_sessions.lock().unwrap();
        kcp_conn(&self.srv, &mut g)
    }

    /// `plugin=kcptun` dial: a `DLWKcpSession` smux member stream carries
    /// the whole VMess exchange — same member contract as the h2/cloak arms.
    fn dial_kcp(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let sess = self.kcp_conn_pool()?;
        let mut member = crate::backend::kcptun::open(&sess)?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        Ok(Box::new(
            VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    /// The kcptun datagram twin: cmd-2 head on the member, vmess per-chunk
    /// datagram framing on top.
    fn dial_udp_kcp(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        let sess = self.kcp_conn_pool()?;
        let mut member = crate::backend::kcptun::open(&sess)?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        member.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                true,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &format!("{host}:{port}"))?,
        }))
    }

    /// `plugin=cloak` dial: a `DLWCloakSession` member stream carries the
    /// whole VMess exchange — same layering as the h2 arm (the member runs
    /// its own head + body crypto as stream DATA).
    fn dial_cloak(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let sess = self.cloak_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        Ok(Box::new(
            VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    /// The cloak datagram twin: cmd-2 head on the member, vmess per-chunk
    /// datagram framing on top.
    fn dial_udp_cloak(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        let sess = self.cloak_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        member.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                true,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &format!("{host}:{port}"))?,
        }))
    }

    fn gost_conn(&self) -> io::Result<Arc<crate::gostmux::Session>> {
        let mut g = self.gost_sessions.lock().unwrap();
        gost_conn(&self.srv, &mut g)
    }

    /// `plugin=gost` dial: a `DLWGostSession` member stream carries the
    /// whole VMess exchange — same member contract as the cloak arm.
    fn dial_gost(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let sess = self.gost_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        Ok(Box::new(
            VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    /// The gost datagram twin: cmd-2 head on the member, vmess per-chunk
    /// datagram framing on top (`isDatagram` is dropped at the gost frame
    /// layer — the binary carries them identically).
    fn dial_udp_gost(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        let sess = self.gost_conn()?;
        let mut member = sess.open()?;
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        member.write_all(&head)?;
        member.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(
                Box::new(member),
                keys,
                self.sec,
                self.masked(),
                true,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &format!("{host}:{port}"))?,
        }))
    }
}

/// `-[DLWMuxSessionGroup initWithServer:manager:]` — `setIdleOptionWithString:`
/// (the `keepalive` "check,timeout,min" triple) runs for AnyTLS and Snell
/// only; those are `isPoolMode` groups whose pick-time predicate is
/// `shouldCleanupAfterIdleTimeout:idleSessionTimeout`. Every other mux
/// session leaves `idleSessionTimeout = 0`, so that check never fires —
/// its empty sessions are killed by the per-session `idleTimer` instead:
/// `resumeIdleTimer` arms `_idleTimeout` (the init constant 10s) on the
/// last stream's removal and the expiry block disconnects the session.
/// The lazy pick-time equivalent is a fixed 10s `idle_expired`.
pub(crate) fn mux_idle_timeout(srv: &Server) -> std::time::Duration {
    if !matches!(srv.kind.as_str(), "AnyTLS" | "Snell") {
        return std::time::Duration::from_secs(10);
    }
    // `setIdleOptionWithString:` — `keepalive` carries "check,timeout,min";
    // a lone number lands on `check`, `timeout < 5` falls back to the
    // (possibly clamped) check interval, `check < 5` to
    // `15 + arc4random_uniform(15)`.
    let secs = if srv.keepalive >= 5 {
        srv.keepalive
    } else {
        let mut b = [0u8; 1];
        let _ = getrandom::fill(&mut b);
        15 + (b[0] % 15) as u64
    };
    std::time::Duration::from_secs(secs)
}

/// The session-pool contract `sessionForConnection:` needs — implemented by
/// `DLWV2raySession` (mux.cool), `DLWHTTP2Session`, `DLWKcpSession`, and the
/// xhttp session.
pub(crate) trait SessionPool {
    fn usable(&self) -> bool;
    fn stream_count(&self) -> usize;
    fn idle_expired(&self, timeout: std::time::Duration) -> bool;
    fn is_full(&self) -> bool;
    /// Timer-aware sessions can reserve reuse before `open` begins.
    fn try_claim(&self, _idle: std::time::Duration) -> bool {
        true
    }
}

impl SessionPool for crate::mux_cool::MuxSession {
    fn usable(&self) -> bool {
        self.usable()
    }
    fn stream_count(&self) -> usize {
        self.stream_count()
    }
    fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        self.idle_expired(timeout)
    }
    fn is_full(&self) -> bool {
        self.is_full()
    }
}

impl SessionPool for crate::h2mux::H2MuxSession {
    fn usable(&self) -> bool {
        self.usable()
    }
    fn stream_count(&self) -> usize {
        self.stream_count()
    }
    fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        self.idle_expired(timeout)
    }
    fn is_full(&self) -> bool {
        self.is_full()
    }
}

impl SessionPool for crate::xhttp::XhttpSession {
    fn usable(&self) -> bool {
        self.usable()
    }
    fn stream_count(&self) -> usize {
        self.stream_count()
    }
    fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        self.idle_expired(timeout)
    }
    fn is_full(&self) -> bool {
        self.is_full()
    }
    fn try_claim(&self, idle: std::time::Duration) -> bool {
        self.claim_for_pool(idle)
    }
}

impl SessionPool for crate::backend::kcptun::Session {
    fn usable(&self) -> bool {
        self.usable()
    }
    fn stream_count(&self) -> usize {
        self.stream_count()
    }
    fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        self.idle_expired(timeout)
    }
    fn is_full(&self) -> bool {
        self.is_full()
    }
}

impl SessionPool for crate::cloak::Session {
    fn usable(&self) -> bool {
        self.usable()
    }
    fn stream_count(&self) -> usize {
        self.stream_count()
    }
    fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        self.idle_expired(timeout)
    }
    fn is_full(&self) -> bool {
        self.is_full()
    }
}

impl SessionPool for crate::gostmux::Session {
    fn usable(&self) -> bool {
        self.usable()
    }
    fn stream_count(&self) -> usize {
        self.stream_count()
    }
    fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        self.idle_expired(timeout)
    }
    fn is_full(&self) -> bool {
        self.is_full()
    }
}

/// `sessionWithServer:` for `plugin=kcptun` — pick-or-open against the
/// `DLWKcpSession` group; shared by every backend kind whose server can
/// name the plugin (Vmess/VLESS too — `sessionClass` doesn't gate on kind).
pub(crate) fn kcp_conn(
    srv: &Server,
    pool: &mut Vec<Arc<crate::backend::kcptun::Session>>,
) -> io::Result<Arc<crate::backend::kcptun::Session>> {
    if let Some(s) = mux_pick(pool, mux_idle_timeout(srv)) {
        return Ok(s);
    }
    let cfg = srv
        .plugin_param_dict()
        .map(|m| crate::backend::kcptun::Cfg::from_plugin_params(&m))
        .unwrap_or_default();
    let addr = crate::dns_tunnel::resolve_udp_dial(&srv.dial_host(), srv.final_port())
        .map_err(|_| invalid(format!("{}:{} resolves to nothing", srv.host, srv.port)))?;
    let sess = crate::backend::kcptun::connect(addr, cfg)?;
    let sess = Arc::new(sess);
    pool.push(sess.clone());
    Ok(sess)
}

/// `sessionWithServer:` for `plugin=cloak` — pick-or-open against the
/// `DLWCloakSession` group; shared by every backend kind whose server can
/// name the plugin. `initWithOptions:` fails hard without an option dict.
pub(crate) fn cloak_conn(
    srv: &Server,
    pool: &mut Vec<Arc<crate::cloak::Session>>,
) -> io::Result<Arc<crate::cloak::Session>> {
    if let Some(s) = mux_pick(pool, mux_idle_timeout(srv)) {
        return Ok(s);
    }
    let map = srv
        .plugin_param_dict()
        .ok_or_else(|| invalid("cloak: pluginParam carries no option dict".into()))?;
    let cfg = crate::cloak::Cfg::from_plugin_params(&map)?;
    let sess = crate::cloak::connect(srv, &cfg)?;
    pool.push(sess.clone());
    Ok(sess)
}

/// `sessionWithServer:` for `plugin=gost` and mux-Trojan — pick-or-open
/// against the `DLWGostSession` group; `Cfg::for_server` resolves the
/// trojan-vs-route arms from the server itself.
pub(crate) fn gost_conn(
    srv: &Server,
    pool: &mut Vec<Arc<crate::gostmux::Session>>,
) -> io::Result<Arc<crate::gostmux::Session>> {
    if let Some(s) = mux_pick(pool, mux_idle_timeout(srv)) {
        return Ok(s);
    }
    let sess = crate::gostmux::Session::connect(srv)?;
    pool.push(sess.clone());
    Ok(sess)
}

/// `sessionWithServer:` — the pick predicate removes each entry that is
/// `shouldRemove` (dead transport, or the per-session `_idleTimeout = 10s`
/// empty kill the `idle` argument emulates lazily), idle-expired under the
/// group's `idleSessionTimeout` (only AnyTLS/Snell pool groups set one —
/// callers pass 10s for the non-pool session timer), or stale under
/// `server.updated` (our pools are per-server, so that arm never applies).
/// A session that is `isFull` when the scan reaches it is dropped in
/// non-pool mode (pool mode would stop the scan instead — no caller is a
/// pool). The first survivor wins; `open` marks it active.
pub(crate) fn mux_pick<S: SessionPool>(
    pool: &mut Vec<Arc<S>>,
    idle: std::time::Duration,
) -> Option<Arc<S>> {
    pool.retain(|s| s.usable() && !s.idle_expired(idle) && !s.is_full());
    pool.iter().find(|s| s.try_claim(idle)).cloned()
}

/// The mux branch of `-[DLWChainSocket setServer:]` for this class: socket
/// type 2 plus the `sessionClass` dialect — `DLWV2raySession` (mux.cool)
/// and `DLWHTTP2Session` are implemented; every other dialect the dispatch
/// can name gets an honest refusal instead of the wrong framing.
fn mux_route(srv: &Server, datagram: bool) -> io::Result<Option<crate::backend::MuxSessionKind>> {
    match srv.socket_kind(datagram) {
        crate::backend::SocketKind::Mux => match srv.mux_session_kind() {
            kind @ (crate::backend::MuxSessionKind::V2ray
            | crate::backend::MuxSessionKind::Http2
            | crate::backend::MuxSessionKind::Xhttp
            | crate::backend::MuxSessionKind::Cloak
            | crate::backend::MuxSessionKind::Kcp
            | crate::backend::MuxSessionKind::Gost) => Ok(Some(kind)),
            kind => Err(io::Error::new(
                io::ErrorKind::Unsupported,
                format!(
                    "{}: mux session kind {kind:?} is the binary's choice but \
                     only DLWV2raySession (mux.cool), DLWHTTP2Session, \
                     DLWXHTTPSession (h1 dialect), DLWCloakSession, \
                     DLWKcpSession and DLWGostSession are implemented",
                    srv.kind
                ),
            )),
        },
        // Socket type 4 — `open_socket` already swaps in the QUIC stream,
        // so this backend dials plain (not mux) over it.
        crate::backend::SocketKind::SingleQuic => Ok(None),
        _ => Ok(None),
    }
}

/// The New-frame metadata prefix: `[port:2BE][atype][addr]` in the v2ray
/// address-type numbering (`addr_and_port` already remaps).
fn mux_meta(target: &str) -> io::Result<Vec<u8>> {
    let (addr, port) = vmess::addr_and_port(target).map_err(invalid)?;
    let mut meta = Vec::with_capacity(2 + addr.len());
    meta.extend_from_slice(&port);
    meta.extend_from_slice(&addr);
    Ok(meta)
}

impl Backend for Vmess {
    fn name(&self) -> &str {
        "Vmess"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // `-[DLWChainSocket setServer:]` → `sessionClass` — the mux socket's
        // dialect decides whether the conn rides mux.cool or HTTP/2.
        match mux_route(&self.srv, false)? {
            Some(crate::backend::MuxSessionKind::V2ray) => return self.dial_mux(target),
            Some(crate::backend::MuxSessionKind::Http2) => return self.dial_h2(target),
            Some(crate::backend::MuxSessionKind::Xhttp) => return self.dial_xhttp(target),
            Some(crate::backend::MuxSessionKind::Cloak) => return self.dial_cloak(target),
            Some(crate::backend::MuxSessionKind::Kcp) => return self.dial_kcp(target),
            Some(crate::backend::MuxSessionKind::Gost) => return self.dial_gost(target),
            _ => {}
        }
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        let inner = open_obfs(&self.srv, &head, &self.h2_pool)?;
        // The header is the first thing on the wire, and the body's first chunk
        // follows it without a gap - which is what the author's
        // `backendEncodePacketWithBuffer:` plus `backendWriteVmessData` produce
        // (or the handshake carries it whole when `?ed=` embeds early data).
        Ok(Box::new(
            VmessStream::new(
                inner,
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    /// The chain leg — the forward hop's pipe already reaches this node and
    /// carries whatever TLS the wrap spoke. Mux sessions stay un-chained
    /// here (`forwardAllowingMux:`'s YES arm would pool them over the
    /// forwarded pipe; a single plain conn is the bounded fold).
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let (head, keys) = vmess::request_header(
            &self.uuid,
            target,
            vmess::CMD_TCP,
            now_secs(),
            self.sec,
            self.masked(),
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        let inner = open_obfs_over(&self.srv, transport, &head, &self.h2_pool)?;
        Ok(Box::new(
            VmessStream::new(
                inner,
                keys,
                self.sec,
                self.masked(),
                false,
                self.legacy.is_some(),
            )
            .map_err(invalid)?,
        ))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// UDP on the chain's forward transport — the cmd-2 head and datagram
    /// framing ride the ws-chain's stream like the binary's UoT member.
    /// Mux arms never apply here: a session owns its own socket.
    fn udp_over_transport(&self) -> bool {
        true
    }

    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let target = format!("{host}:{port}");
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            false,
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        let inner = open_obfs_over(&self.srv, transport, &head, &self.h2_pool)?;
        inner.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(inner, keys, self.sec, false, true, self.legacy.is_some())
                .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &target)?,
        }))
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        // `setServer:` sends datagrams down the mux socket too (only Snell
        // is exempted) — a network-2 stream, not a cmd-2 head.
        match mux_route(&self.srv, true)? {
            Some(crate::backend::MuxSessionKind::V2ray) => return self.dial_udp_mux(host, port),
            Some(crate::backend::MuxSessionKind::Http2) => return self.dial_udp_h2(host, port),
            Some(crate::backend::MuxSessionKind::Xhttp) => {
                return self.dial_udp_xhttp(host, port);
            }
            Some(crate::backend::MuxSessionKind::Cloak) => {
                return self.dial_udp_cloak(host, port);
            }
            Some(crate::backend::MuxSessionKind::Kcp) => {
                return self.dial_udp_kcp(host, port);
            }
            Some(crate::backend::MuxSessionKind::Gost) => {
                return self.dial_udp_gost(host, port);
            }
            _ => {}
        }
        // The UDP command runs on the same connection the stream dial would
        // open; only the header's command byte and the body's per-chunk
        // datagram boundary differ.
        let target = format!("{host}:{port}");
        let (head, keys) = vmess::request_header(
            &self.uuid,
            &udp_head_target(&self.srv, host, port),
            vmess::CMD_UDP,
            now_secs(),
            self.sec,
            false,
            self.legacy.as_ref(),
        )
        .map_err(invalid)?;
        let inner = open_obfs(&self.srv, &head, &self.h2_pool)?;
        // The datagram channel runs non-blocking like the relay sockets it
        // stands in for: `recv` reports WouldBlock when no packet arrived, and
        // `send` keeps the caller's plaintext on a full queue.
        inner.set_nonblocking(true)?;
        Ok(Box::new(VmessUdp {
            stream: VmessStream::new(inner, keys, self.sec, false, true, self.legacy.is_some())
                .map_err(invalid)?,
            addr: vmess_udp_addr(&self.srv, &target)?,
        }))
    }
}

struct Vless {
    srv: Server,
    uuid: [u8; 16],
    /// The same session group as `Vmess` — `sub_1001D3B20(a3=0)` writes the
    /// cmd-3 no-target VLESS head each session rides on.
    mux_sessions: Mutex<Vec<Arc<crate::mux_cool::MuxSession>>>,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` members each carry
    /// their own VLESS head + body on a stream.
    h2_pool: super::H2Pool,
    /// The `DLWXHTTPSession` group — `obfs=xhttp`.
    xhttp_sessions: Mutex<Vec<Arc<crate::xhttp::XhttpSession>>>,
    /// The `DLWCloakSession` group — `plugin=cloak` members.
    cloak_sessions: Mutex<Vec<Arc<crate::cloak::Session>>>,
    /// The `DLWKcpSession` group — `plugin=kcptun` members.
    kcp_sessions: Mutex<Vec<Arc<crate::backend::kcptun::Session>>>,
    /// The `DLWGostSession` group — `plugin=gost` members.
    gost_sessions: Mutex<Vec<Arc<crate::gostmux::Session>>>,
}

impl Vless {
    fn mux_conn(&self) -> io::Result<Arc<crate::mux_cool::MuxSession>> {
        let mut g = self.mux_sessions.lock().unwrap();
        if let Some(s) = mux_pick(&mut g, mux_idle_timeout(&self.srv)) {
            return Ok(s);
        }
        // The session backend (0x800) never takes `server.mux`'s 0x400, so
        // `v16` holds and `vlessStreamInit` always runs on the session
        // transport: the response-head strip lives in `VlessStream`, and
        // xtls==2 arms vision on the mux socket itself.
        let xt = head_xtls(&self.srv);
        let head = crate::vless::request_head_mux(&self.uuid, xt);
        let inner = open_obfs(&self.srv, &head, &self.h2_pool)?;
        let s = crate::mux_cool::MuxSession::new(
            vision_wrap_xtls(VlessStream::new(inner), xt, self.uuid),
            self.srv.supports_xudp(),
        )?;
        g.push(s.clone());
        Ok(s)
    }

    /// The `DLWHTTP2Session` pool — same `sessionForConnection:` pick as
    /// the mux.cool group.
    fn h2_conn(&self) -> io::Result<Arc<crate::h2mux::H2MuxSession>> {
        self.h2_pool.conn(&self.srv)
    }

    /// The `DLWXHTTPSession` pool — same pick rule.
    fn xhttp_conn(&self) -> io::Result<Arc<crate::xhttp::XhttpSession>> {
        let mut g = self.xhttp_sessions.lock().unwrap();
        if let Some(s) = mux_pick(&mut g, mux_idle_timeout(&self.srv)) {
            return Ok(s);
        }
        let s = crate::xhttp::XhttpSession::connect(&self.srv)?;
        g.push(s.clone());
        Ok(s)
    }

    fn cloak_conn(&self) -> io::Result<Arc<crate::cloak::Session>> {
        let mut g = self.cloak_sessions.lock().unwrap();
        cloak_conn(&self.srv, &mut g)
    }

    fn kcp_conn_pool(&self) -> io::Result<Arc<crate::backend::kcptun::Session>> {
        let mut g = self.kcp_sessions.lock().unwrap();
        kcp_conn(&self.srv, &mut g)
    }

    fn gost_conn(&self) -> io::Result<Arc<crate::gostmux::Session>> {
        let mut g = self.gost_sessions.lock().unwrap();
        gost_conn(&self.srv, &mut g)
    }

    /// h2/xhttp member arm: flag 0x400 (`server.mux` — mux.cool) is clear
    /// on these paths, so `vlessStreamInit` still applies — an enc
    /// server wraps the member the same way `dial` wraps `open_obfs`.
    fn vless_member(&self, member: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        if let Some(ctx) = crate::vless_enc::EncCtx::parse(&self.srv.encryption).map_err(invalid)? {
            let head =
                crate::vless::request_head(&self.uuid, vmess::CMD_TCP, target, enc_xtls(&self.srv))
                    .map_err(invalid)?;
            return Ok(Box::new(EncVlessStream::new(
                member,
                ctx,
                enc_xtls(&self.srv),
                self.uuid,
                &head,
            )?));
        }
        // The member's head uses the end-backend a5 — h2/grpc cleared
        // 0x1000 in their arm so only the xtls==2 path survives there —
        // and xtls==2 still arms vision on the member itself.
        let xt = end_xtls(&self.srv);
        let head =
            crate::vless::request_head(&self.uuid, vmess::CMD_TCP, target, xt).map_err(invalid)?;
        let mut member = member;
        member.write_all(&head)?;
        Ok(vision_wrap_xtls(VlessStream::new(member), xt, self.uuid))
    }

    /// The UoT twin of `vless_member`: same 0x400-clear enc wrapping,
    /// plus the `[len][payload]` datagram framing on top.
    fn vless_udp_member(
        &self,
        member: Box<dyn Stream>,
        target: &str,
    ) -> io::Result<Box<dyn Datagrams>> {
        // `v19` picks the head shape: xudp (flag 0x100000 — `udp == 3`)
        // means a cmd-3 session head and xudp-framed packets on the member;
        // UoT keeps the cmd-2 targeted head and `[len][payload]` frames.
        let xudp = self.srv.udp == 3;
        let stream: Box<dyn Stream> = if let Some(ctx) =
            crate::vless_enc::EncCtx::parse(&self.srv.encryption).map_err(invalid)?
        {
            let head = if xudp {
                crate::vless::request_head_mux(&self.uuid, enc_xtls_udp(&self.srv))
            } else {
                crate::vless::request_head(
                    &self.uuid,
                    vmess::CMD_UDP,
                    target,
                    enc_xtls_udp(&self.srv),
                )
                .map_err(invalid)?
            };
            let s = EncVlessStream::new(member, ctx, enc_xtls_udp(&self.srv), self.uuid, &head)?;
            Box::new(s)
        } else {
            let xt = head_xtls_udp(&self.srv);
            let head = if xudp {
                crate::vless::request_head_mux(&self.uuid, xt)
            } else {
                crate::vless::request_head(&self.uuid, vmess::CMD_UDP, target, xt)
                    .map_err(invalid)?
            };
            let mut member = member;
            member.write_all(&head)?;
            vision_wrap_xtls(VlessStream::new(member), xt, self.uuid)
        };
        stream.set_nonblocking(true)?;
        if xudp {
            return Ok(Box::new(VlessXudp::new(stream, target)?));
        }
        Ok(Box::new(VlessUdp {
            stream,
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
        }))
    }
}

impl Backend for Vless {
    fn name(&self) -> &str {
        "VLESS"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // Mux wins over VLESS Encryption: `backendConnectWithHost`
        // LABEL_47 calls `vlessStreamFree` (not `vlessStreamInit`)
        // whenever flag 0x400 (mux) is set — enc is inert under mux.
        // Same `setServer:`/`sessionClass` gate as `Vmess` — VLESS shares
        // `DLWVmessBackend` in the binary.
        match mux_route(&self.srv, false)? {
            Some(crate::backend::MuxSessionKind::V2ray) => {
                let meta = mux_meta(target)?;
                return Ok(Box::new(self.mux_conn()?.open(meta, false)?));
            }
            Some(crate::backend::MuxSessionKind::Http2) => {
                // The member's first DATA is the whole VLESS request head —
                // `submitRequestHeaders` + `submitPayload` on write #0.
                let sess = self.h2_conn()?;
                let member = sess.open()?;
                return self.vless_member(Box::new(member), target);
            }
            Some(crate::backend::MuxSessionKind::Xhttp) => {
                // The xhttp member's first uplink payload is the VLESS head.
                let sess = self.xhttp_conn()?;
                let member = sess.open()?;
                return self.vless_member(member, target);
            }
            Some(crate::backend::MuxSessionKind::Cloak) => {
                // The cloak member carries the VLESS head as its first
                // payload — same member contract as h2/xhttp.
                let sess = self.cloak_conn()?;
                let member = sess.open()?;
                return self.vless_member(Box::new(member), target);
            }
            Some(crate::backend::MuxSessionKind::Kcp) => {
                // `plugin=kcptun` — a smux member on `DLWKcpSession`.
                let sess = self.kcp_conn_pool()?;
                let member = crate::backend::kcptun::open(&sess)?;
                return self.vless_member(Box::new(member), target);
            }
            Some(crate::backend::MuxSessionKind::Gost) => {
                // `plugin=gost` — a smux member on `DLWGostSession`.
                let sess = self.gost_conn()?;
                let member = sess.open()?;
                return self.vless_member(Box::new(member), target);
            }
            _ => {}
        }
        // VLESS Encryption (mux-off only): `vlessStreamInit` owns the
        // whole connection — the head rides inside the tunnel and this
        // object replaces the plain VlessStream/vision_wrap pair.
        let enc_ctx = crate::vless_enc::EncCtx::parse(&self.srv.encryption).map_err(invalid)?;
        if let Some(ctx) = enc_ctx {
            let head =
                crate::vless::request_head(&self.uuid, vmess::CMD_TCP, target, enc_xtls(&self.srv))
                    .map_err(invalid)?;
            let inner = open_obfs(&self.srv, &[], &self.h2_pool)?;
            return Ok(Box::new(EncVlessStream::new(
                inner,
                ctx,
                enc_xtls(&self.srv),
                self.uuid,
                &head,
            )?));
        }
        let head =
            crate::vless::request_head(&self.uuid, vmess::CMD_TCP, target, end_xtls(&self.srv))
                .map_err(invalid)?;
        let inner = open_obfs(&self.srv, &head, &self.h2_pool)?;
        Ok(vision_wrap(VlessStream::new(inner), &self.srv, self.uuid))
    }

    /// The chain leg — VLESS head over the forward hop's pipe. An `xtls`
    /// exit is `needsTLSWrapBackend`-exempt in the binary (its Vision
    /// splice owns TLS); the plain head is the bounded fold here too.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        if let Some(ctx) = crate::vless_enc::EncCtx::parse(&self.srv.encryption).map_err(invalid)? {
            let head =
                crate::vless::request_head(&self.uuid, vmess::CMD_TCP, target, enc_xtls(&self.srv))
                    .map_err(invalid)?;
            let inner = open_obfs_over(&self.srv, transport, &[], &self.h2_pool)?;
            return Ok(Box::new(EncVlessStream::new(
                inner,
                ctx,
                enc_xtls(&self.srv),
                self.uuid,
                &head,
            )?));
        }
        let head =
            crate::vless::request_head(&self.uuid, vmess::CMD_TCP, target, end_xtls(&self.srv))
                .map_err(invalid)?;
        let inner = open_obfs_over(&self.srv, transport, &head, &self.h2_pool)?;
        Ok(vision_wrap(VlessStream::new(inner), &self.srv, self.uuid))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// UDP on the chain's forward transport — `plugin=gost route=ws|wss`
    /// (and v2ray-plugin's non-mux websocket) put the cmd-2 head and the
    /// datagram framing on the ws-chain's stream. Mux arms never apply:
    /// a session owns its own socket.
    fn udp_over_transport(&self) -> bool {
        true
    }

    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let target = format!("{host}:{port}");
        let xudp = self.srv.udp == 3;
        if let Some(ctx) = crate::vless_enc::EncCtx::parse(&self.srv.encryption).map_err(invalid)? {
            let head = if xudp {
                crate::vless::request_head_mux(&self.uuid, enc_xtls_udp(&self.srv))
            } else {
                crate::vless::request_head(
                    &self.uuid,
                    vmess::CMD_UDP,
                    &target,
                    enc_xtls_udp(&self.srv),
                )
                .map_err(invalid)?
            };
            let inner = open_obfs_over(&self.srv, transport, &[], &self.h2_pool)?;
            let s = EncVlessStream::new(inner, ctx, enc_xtls_udp(&self.srv), self.uuid, &head)?;
            s.set_nonblocking(true)?;
            let stream: Box<dyn Stream> = Box::new(s);
            return Ok(if xudp {
                Box::new(VlessXudp::new(stream, &target)?)
            } else {
                Box::new(VlessUdp {
                    stream,
                    out: Vec::new(),
                    out_off: 0,
                    wire: Vec::new(),
                    wire_off: 0,
                })
            });
        }
        let xt = head_xtls_udp(&self.srv);
        let head = if xudp {
            crate::vless::request_head_mux(&self.uuid, xt)
        } else {
            crate::vless::request_head(&self.uuid, vmess::CMD_UDP, &target, xt).map_err(invalid)?
        };
        let inner = open_obfs_over(&self.srv, transport, &head, &self.h2_pool)?;
        inner.set_nonblocking(true)?;
        let stream = vision_wrap_xtls(VlessStream::new(inner), xt, self.uuid);
        Ok(if xudp {
            Box::new(VlessXudp::new(stream, &target)?) as Box<dyn Datagrams>
        } else {
            Box::new(VlessUdp {
                stream,
                out: Vec::new(),
                out_off: 0,
                wire: Vec::new(),
                wire_off: 0,
            }) as Box<dyn Datagrams>
        })
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        match mux_route(&self.srv, true)? {
            Some(crate::backend::MuxSessionKind::V2ray) => {
                let meta = mux_meta(&format!("{host}:{port}"))?;
                return Ok(Box::new(crate::mux_cool::MuxDatagrams::new(
                    self.mux_conn()?.open(meta, true)?,
                )?));
            }
            Some(crate::backend::MuxSessionKind::Http2) => {
                // cmd-2 head on the member's first DATA; per-packet
                // `[len][payload]` framing rides the stream after it.
                let sess = self.h2_conn()?;
                let member = sess.open()?;
                return self.vless_udp_member(Box::new(member), &format!("{host}:{port}"));
            }
            Some(crate::backend::MuxSessionKind::Xhttp) => {
                let sess = self.xhttp_conn()?;
                let member = sess.open()?;
                return self.vless_udp_member(member, &format!("{host}:{port}"));
            }
            Some(crate::backend::MuxSessionKind::Cloak) => {
                let sess = self.cloak_conn()?;
                let member = sess.open()?;
                return self.vless_udp_member(Box::new(member), &format!("{host}:{port}"));
            }
            Some(crate::backend::MuxSessionKind::Kcp) => {
                let sess = self.kcp_conn_pool()?;
                let member = crate::backend::kcptun::open(&sess)?;
                return self.vless_udp_member(Box::new(member), &format!("{host}:{port}"));
            }
            Some(crate::backend::MuxSessionKind::Gost) => {
                let sess = self.gost_conn()?;
                let member = sess.open()?;
                return self.vless_udp_member(Box::new(member), &format!("{host}:{port}"));
            }
            _ => {}
        }
        // UDP over TCP: the destination goes in the head with cmd 0x02, and
        // every datagram after it is `[len(2)][payload]` — no address per
        // packet, one destination per channel.
        let target = format!("{host}:{port}");
        // `v19`: the xudp backend (0x100000) writes the cmd-3 session head
        // and xudp-framed packets; UoT keeps the cmd-2 targeted head.
        let xudp = self.srv.udp == 3;
        // The enc arm wraps the channel the same way `dial` does —
        // `vlessStreamInit` applies `settings[0]` to every VLESS stream.
        if let Some(ctx) = crate::vless_enc::EncCtx::parse(&self.srv.encryption).map_err(invalid)? {
            let head = if xudp {
                crate::vless::request_head_mux(&self.uuid, enc_xtls_udp(&self.srv))
            } else {
                crate::vless::request_head(
                    &self.uuid,
                    vmess::CMD_UDP,
                    &target,
                    enc_xtls_udp(&self.srv),
                )
                .map_err(invalid)?
            };
            let inner = open_obfs(&self.srv, &[], &self.h2_pool)?;
            let s = EncVlessStream::new(inner, ctx, enc_xtls_udp(&self.srv), self.uuid, &head)?;
            s.set_nonblocking(true)?;
            let stream: Box<dyn Stream> = Box::new(s);
            return Ok(if xudp {
                Box::new(VlessXudp::new(stream, &target)?)
            } else {
                Box::new(VlessUdp {
                    stream,
                    out: Vec::new(),
                    out_off: 0,
                    wire: Vec::new(),
                    wire_off: 0,
                })
            });
        }
        let xt = head_xtls_udp(&self.srv);
        let head = if xudp {
            crate::vless::request_head_mux(&self.uuid, xt)
        } else {
            crate::vless::request_head(&self.uuid, vmess::CMD_UDP, &target, xt).map_err(invalid)?
        };
        let inner = open_obfs(&self.srv, &head, &self.h2_pool)?;
        inner.set_nonblocking(true)?;
        let stream = vision_wrap_xtls(VlessStream::new(inner), xt, self.uuid);
        Ok(if xudp {
            Box::new(VlessXudp::new(stream, &target)?) as Box<dyn Datagrams>
        } else {
            Box::new(VlessUdp {
                stream,
                out: Vec::new(),
                out_off: 0,
                wire: Vec::new(),
                wire_off: 0,
            }) as Box<dyn Datagrams>
        })
    }
}

/// A VLESS UDP-over-TCP channel on top of `VlessStream`: the response head is
/// stripped by the stream, and the datagram framing is a two-byte length then
/// the payload, in each direction.
struct VlessUdp {
    /// `Box<dyn Stream>` rather than `VlessStream` so the `xtls == 2` arm
    /// can swap in a `VisionStream` wrap — the mux members above keep
    /// plain `VlessStream` through the same helper.
    stream: Box<dyn Stream>,
    /// The queued `[len][payload]` frame, owned by the channel once the
    /// caller's plaintext has been encoded — the same contract `TrojanUdp`
    /// keeps: a partially flushed frame is committed, `wants_write` asks the
    /// poll loop to keep waking.
    out: Vec<u8>,
    out_off: usize,
    wire: Vec<u8>,
    wire_off: usize,
}

impl VlessUdp {
    fn flush_pending(&mut self) -> io::Result<()> {
        while self.out_off < self.out.len() {
            match self.stream.write(&self.out[self.out_off..]) {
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

    /// One whole `[len][payload]` frame off the wire buffer, or `None` while
    /// the length or payload is still in flight. An oversized payload is
    /// truncated to `buf`, matching the datagram backends.
    fn take_packet(&mut self, buf: &mut [u8]) -> Option<usize> {
        let avail = &self.wire[self.wire_off..];
        if avail.len() < 2 {
            return None;
        }
        let len = u16::from_be_bytes([avail[0], avail[1]]) as usize;
        if avail.len() < 2 + len {
            return None;
        }
        let payload = &avail[2..2 + len];
        let n = payload.len().min(buf.len());
        buf[..n].copy_from_slice(&payload[..n]);
        self.wire_off += 2 + len;
        if self.wire_off == self.wire.len() {
            self.wire.clear();
            self.wire_off = 0;
        } else if self.wire_off > 65536 {
            self.wire.drain(..self.wire_off);
            self.wire_off = 0;
        }
        Some(n)
    }
}

impl Datagrams for VlessUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if data.len() > u16::MAX as usize {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "vless uot datagram exceeds the two-byte length field",
            ));
        }
        match self.flush_pending() {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                return Err(io::ErrorKind::WouldBlock.into())
            }
            other => other?,
        }
        self.out
            .extend_from_slice(&(data.len() as u16).to_be_bytes());
        self.out.extend_from_slice(data);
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
            if let Some(n) = self.take_packet(buf) {
                return Ok(n);
            }
            let mut tmp = [0u8; 16384];
            match self.stream.read(&mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "the vless uot channel closed",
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
        self.stream.poll_socket()
    }

    fn wants_write(&self) -> bool {
        !self.out.is_empty() || self.stream.wants_write()
    }
}

/// `backendXUDPPacketWithBuffer:data:` — an xudp channel on a non-mux
/// VLESS backend (flag 0x100000, `udp == 3`). The head is the cmd-3
/// session head (`v19` forces `v27 = 0`), and each datagram then frames
/// as `[metaLen:2BE][00 00 status 01 02][port+atype+addr][globalId:8BE
/// on the first send][len:2BE][payload]`, where `metaLen` covers the
/// `00 00` id through the optional globalId (`v13 + 3`). `status` 1
/// marks the globalId-bearing first packet, 2 the steady ones.
struct VlessXudp {
    stream: Box<dyn Stream>,
    /// `sub_1001D28B4`'s serialized endpoint — `[port:2BE][atype][addr]`.
    addr: Vec<u8>,
    /// `self->globalId` — allocated off `qword_1008015F8` on the first
    /// send, emitted 8-byte big-endian on that packet only.
    global_id: u64,
    sent: bool,
    out: Vec<u8>,
    out_off: usize,
    wire: Vec<u8>,
    wire_off: usize,
}

/// `qword_1008015F8` — the process-wide xudp global-id counter.
static XUDP_GLOBAL_ID: std::sync::atomic::AtomicU64 = std::sync::atomic::AtomicU64::new(0);

impl VlessXudp {
    fn new(stream: Box<dyn Stream>, target: &str) -> io::Result<VlessXudp> {
        let (addr, port) = vmess::addr_and_port(target).map_err(invalid)?;
        let mut a = Vec::with_capacity(2 + addr.len());
        a.extend_from_slice(&port);
        a.extend_from_slice(&addr);
        Ok(VlessXudp {
            stream,
            addr: a,
            global_id: 0,
            sent: false,
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
        })
    }

    fn flush_pending(&mut self) -> io::Result<()> {
        while self.out_off < self.out.len() {
            match self.stream.write(&self.out[self.out_off..]) {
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

    /// One `[metaLen][meta][len][payload]` packet off the wire buffer.
    /// `metaLen` counts the whole meta region — the `00 00` id prefix
    /// included — so `len` sits at `2 + metaLen`, exactly where the
    /// binary's per-byte parser (`parseXUDPBuffer` states 0→14) lands on
    /// `chunkLength` after skipping id/status/option/network/port/addr.
    fn take_packet(&mut self, buf: &mut [u8]) -> Option<usize> {
        let avail = &self.wire[self.wire_off..];
        if avail.len() < 4 {
            return None;
        }
        let meta = u16::from_be_bytes([avail[0], avail[1]]) as usize;
        if avail.len() < 2 + meta + 2 {
            return None;
        }
        let len = u16::from_be_bytes([avail[2 + meta], avail[3 + meta]]) as usize;
        if avail.len() < 2 + meta + 2 + len {
            return None;
        }
        let payload = &avail[2 + meta + 2..2 + meta + 2 + len];
        let n = payload.len().min(buf.len());
        buf[..n].copy_from_slice(&payload[..n]);
        self.wire_off += 2 + meta + 2 + len;
        if self.wire_off == self.wire.len() {
            self.wire.clear();
            self.wire_off = 0;
        } else if self.wire_off > 65536 {
            self.wire.drain(..self.wire_off);
            self.wire_off = 0;
        }
        Some(n)
    }
}

impl Datagrams for VlessXudp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if data.len() > u16::MAX as usize {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "vless xudp datagram exceeds the two-byte length field",
            ));
        }
        match self.flush_pending() {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                return Err(io::ErrorKind::WouldBlock.into())
            }
            other => other?,
        }
        // The globalId is emitted only inside the first-packet arm — the
        // flag `0x400000` marks it spent for the life of the channel.
        let first = !self.sent;
        let status = if first { 1 } else { 2 };
        if first {
            self.sent = true;
            self.global_id = XUDP_GLOBAL_ID.fetch_add(1, std::sync::atomic::Ordering::Relaxed) + 1;
        }
        // `v15 = v13 + 3`: the meta length is every byte between itself
        // and the chunk length — `00 00` + `status + option + network +
        // port + atype + addr` (+8 for the globalId). The binary counts
        // the id prefix inside the field, so meta = 5 + addr (+8).
        let gid = if first && self.global_id != 0 { 8 } else { 0 };
        let meta = 5 + self.addr.len() + gid;
        self.out.extend_from_slice(&(meta as u16).to_be_bytes());
        self.out.extend_from_slice(&[0, 0, status, 1, 2]);
        self.out.extend_from_slice(&self.addr);
        if gid != 0 {
            self.out.extend_from_slice(&self.global_id.to_be_bytes());
        }
        self.out
            .extend_from_slice(&(data.len() as u16).to_be_bytes());
        self.out.extend_from_slice(data);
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
            // `parseXUDPBuffer` rejects `metaLength > 0x200` — a parse
            // failure, not a short read.
            let avail = &self.wire[self.wire_off..];
            if avail.len() >= 2 && u16::from_be_bytes([avail[0], avail[1]]) > 0x200 {
                return Err(invalid("vless xudp metaLength exceeds 0x200".into()));
            }
            if let Some(n) = self.take_packet(buf) {
                return Ok(n);
            }
            let mut tmp = [0u8; 16384];
            match self.stream.read(&mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "the vless xudp channel closed",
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
        self.stream.poll_socket()
    }

    fn wants_write(&self) -> bool {
        !self.out.is_empty() || self.stream.wants_write()
    }
}

/// The write direction: a chunk sender and the ciphertext that has not reached
/// the socket yet.
struct WriteSide {
    sender: Body,
    out: Vec<u8>,
    out_off: usize,
}

/// Where the read side is. This is `backendReadData:state:` written down: the
/// response head arrives in two sealed pieces and the body arrives as sealed
/// chunks, so what comes next is known before it is read.
enum In {
    HeadLen,
    HeadPayload(usize),
    Body,
}

struct ReadSide {
    keys: Keys,
    /// The legacy response head is a bare CFB record — no sealed length
    /// precedes it (`sub_1001D2F38`'s else arm).
    legacy: bool,
    state: In,
    receiver: Body,
    /// Bytes read but not yet consumed as a whole record.
    wire: Vec<u8>,
    wire_off: usize,
    /// Set once a chunk's length is decoded, so a payload split across reads is
    /// reassembled instead of a second length being expected.
    awaiting: Option<usize>,
    /// Decrypted bytes not yet handed to the caller.
    plain: Vec<u8>,
    off: usize,
}

/// A VMess connection. `dup` shares the state because a relay uses each half in
/// one direction only, so the locks are uncontended.
pub struct VmessStream {
    inner: Box<dyn Stream>,
    w: Arc<Mutex<WriteSide>>,
    r: Arc<Mutex<ReadSide>>,
}

/// What one pass over the read side produced.
enum Decoded {
    /// A payload is waiting in `plain`.
    Plain,
    /// More bytes are needed before anything can be decoded.
    Need,
}

impl VmessStream {
    fn new(
        inner: Box<dyn Stream>,
        keys: Keys,
        sec: Sec,
        masked: bool,
        datagram: bool,
        legacy: bool,
    ) -> Result<VmessStream, String> {
        let sender = Body::new(sec, keys.body_key, keys.body_iv, masked, datagram)?;
        let receiver = Body::new(sec, keys.resp_key, keys.resp_iv, masked, datagram)?;
        Ok(VmessStream {
            inner,
            w: Arc::new(Mutex::new(WriteSide {
                sender,
                out: Vec::new(),
                out_off: 0,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                keys,
                legacy,
                state: In::HeadLen,
                receiver,
                wire: Vec::new(),
                wire_off: 0,
                awaiting: None,
                plain: Vec::new(),
                off: 0,
            })),
        })
    }
}

/// Take one record as far as the bytes in hand allow.
fn try_decode(r: &mut ReadSide) -> Result<Decoded, String> {
    loop {
        match r.state {
            In::HeadLen => {
                if r.legacy {
                    // `sub_1001D2F38`'s else arm: four CFB-opened bytes say
                    // how long the head runs — `[auth opt cmd M]`, the M
                    // option bytes following in place.
                    let avail = r.wire.len() - r.wire_off;
                    if avail < 4 {
                        compact(&mut r.wire, &mut r.wire_off);
                        return Ok(Decoded::Need);
                    }
                    let need = vmess::open_response_head_legacy(
                        &r.keys,
                        &r.wire[r.wire_off..r.wire_off + 4],
                    )?;
                    if avail < need {
                        compact(&mut r.wire, &mut r.wire_off);
                        return Ok(Decoded::Need);
                    }
                    r.wire_off += need;
                    r.state = In::Body;
                    compact(&mut r.wire, &mut r.wire_off);
                    continue;
                }
                if r.wire.len() - r.wire_off < RESP_LEN_RECORD {
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Need);
                }
                let mut rec = [0u8; RESP_LEN_RECORD];
                rec.copy_from_slice(&r.wire[r.wire_off..r.wire_off + RESP_LEN_RECORD]);
                r.wire_off += RESP_LEN_RECORD;
                let len = vmess::open_response_len(&r.keys, &rec)?;
                r.state = In::HeadPayload(len);
            }
            In::HeadPayload(len) => {
                let need = len + TAG;
                if r.wire.len() - r.wire_off < need {
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Need);
                }
                let rec = r.wire[r.wire_off..r.wire_off + need].to_vec();
                r.wire_off += need;
                // This is the one check the protocol offers that the node read
                // *this* request rather than merely accepting a connection.
                vmess::open_response_head(&r.keys, &rec)?;
                r.state = In::Body;
                compact(&mut r.wire, &mut r.wire_off);
            }
            In::Body => {
                // `zero` on a stream carries no framing at all — the binary
                // skips `sub_1001D20E8` for enum 2 when `+232 < 0x10`, so every
                // byte that arrives is payload.
                if r.receiver.passthrough() {
                    let avail = r.wire.len() - r.wire_off;
                    if avail == 0 {
                        compact(&mut r.wire, &mut r.wire_off);
                        return Ok(Decoded::Need);
                    }
                    r.plain.clear();
                    r.plain.extend_from_slice(&r.wire[r.wire_off..]);
                    r.wire_off = r.wire.len();
                    r.off = 0;
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Plain);
                }
                let len = match r.awaiting {
                    Some(n) => n,
                    None => {
                        if r.wire.len() - r.wire_off < 2 {
                            compact(&mut r.wire, &mut r.wire_off);
                            return Ok(Decoded::Need);
                        }
                        let field = [r.wire[r.wire_off], r.wire[r.wire_off + 1]];
                        r.wire_off += 2;
                        // `sub_1001D3944`: the decoded value is the whole
                        // record — ciphertext and tag plus the trailing pad —
                        // and the shake bytes are spent exactly once, here at
                        // the boundary, so a split payload never re-reads them.
                        let n = r.receiver.read_len(field);
                        r.awaiting = Some(n);
                        n
                    }
                };
                let need = len;
                if r.wire.len() - r.wire_off < need {
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Need);
                }
                let rec = r.wire[r.wire_off..r.wire_off + need].to_vec();
                r.wire_off += need;
                r.awaiting = None;
                let plain = r.receiver.open_frame(&rec)?;
                r.plain.clear();
                r.plain.extend_from_slice(&plain);
                r.off = 0;
                compact(&mut r.wire, &mut r.wire_off);
                if r.plain.is_empty() {
                    // A zero-length chunk carries nothing; keep reading rather
                    // than reporting an end that has not happened.
                    continue;
                }
                return Ok(Decoded::Plain);
            }
        }
    }
}

fn fill(r: &mut ReadSide, inner: &mut dyn Stream) -> io::Result<usize> {
    let mut buf = [0u8; READ_CHUNK];
    let n = inner.read(&mut buf)?;
    r.wire.extend_from_slice(&buf[..n]);
    Ok(n)
}

impl Read for VmessStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        loop {
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                return Ok(n);
            }
            match try_decode(&mut r).map_err(invalid)? {
                Decoded::Plain => continue,
                Decoded::Need => {}
            }
            match fill(&mut r, &mut *self.inner) {
                Ok(0) => {
                    // Clean only if nothing is half-read; a record that stops
                    // mid-way is a cut stream, not an end.
                    if r.wire.len() == r.wire_off {
                        return Ok(0);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl VmessStream {
    /// One body chunk, whole — the UDP command's datagram boundary. The chunk
    /// stream already frames each packet, so a datagram is exactly one decoded
    /// `plain`; a buffer smaller than the packet truncates it the way a short
    /// UDP receive does.
    fn read_chunk(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().expect("read side");
        loop {
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                // Whatever did not fit is this datagram's tail: dropped, not
                // carried into the next read the way a stream would carry it.
                r.off = r.plain.len();
                return Ok(n);
            }
            match try_decode(&mut r).map_err(invalid)? {
                Decoded::Plain => continue,
                Decoded::Need => {}
            }
            match fill(&mut r, &mut *self.inner) {
                Ok(0) => {
                    if r.wire.len() == r.wire_off {
                        return Ok(0);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for VmessStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        // Anything still queued goes first. If it cannot, the caller keeps its
        // plaintext (the F5 layer retains it) and the order is preserved.
        if !w.out.is_empty() {
            write_pending(&mut *self.inner, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        let n = buf.len().min(MAX_CHUNK);
        // Sealed straight into the queue, so a chunk costs no allocation.
        w.sender.seal_into(&buf[..n], &mut w.out).map_err(invalid)?;
        write_pending(&mut *self.inner, &mut w.out, &mut w.out_off)?;
        // The plaintext is ours now: the ciphertext is queued or already gone.
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        write_pending(&mut *self.inner, &mut w.out, &mut w.out_off)?;
        self.inner.flush()
    }
}

impl Stream for VmessStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.inner.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(VmessStream {
            inner: self.inner.dup()?,
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.inner.poll_events(readable, writable || queued)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.inner
            .poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        // The framing is ours; the descriptor is the node's socket (or the TLS
        // session's), and that is what a poll loop has to watch.
        self.inner.poll_socket()
    }

    fn wants_write(&self) -> bool {
        let queued = match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        };
        queued || self.inner.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // Half-close is the end of the body here: the protocol has no end marker
        // for a stream transfer, so the FIN is what says the request is over. The
        // queue is pushed first, or the peer would see a cut mid-chunk.
        {
            let mut guard = self
                .w
                .lock()
                .map_err(|_| io::Error::other("vmess write side poisoned"))?;
            let w: &mut WriteSide = &mut guard;
            // `inner` may be a TLS session whose write side is shared with the
            // read half; a duplicate handle drives the same queue without
            // borrowing self.inner across the lock. A dead socket (BrokenPipe,
            // reset) or a failed duplicate is a real error, not backpressure:
            // it must surface rather than masquerade as WouldBlock, or the
            // relay retries a corpse forever.
            let mut same = self.inner.dup()?;
            write_pending(&mut *same, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                // The FIN must not overtake queued ciphertext: report
                // WouldBlock so the relay retries once the socket drains it.
                return Err(io::ErrorKind::WouldBlock.into());
            }
        }
        self.inner.shutdown_write()
    }
}

/// The UDP command's channel: the same `VmessStream` machinery, but `send`
/// seals exactly one chunk per datagram — the protocol's packet boundary —
/// and `recv` reads exactly one chunk back.
struct VmessUdp {
    stream: VmessStream,
    /// `backendEncodePacketWithBuffer` — flag `0x80000` wraps each packet
    /// as `[atype][addr][port][payload]`, but only under cipher 2
    /// (`security=zero`); for every other security the head already pins
    /// the endpoint and the write stays bare. Empty when inactive.
    addr: Vec<u8>,
}

/// `sub_1001D2980` writes the endpoint `[atype][addr][port]` — the vmess
/// head's order — ahead of the packet payload. Flag `0x80000` is set for
/// any non-session Vmess datagram with `udp=2` (`backendConnectWithHost`
/// LABEL_51), independent of the cipher — the head then names the
/// `sp.packet-addr.v2fly.arpa` sentinel and each packet self-describes.
fn vmess_udp_addr(srv: &Server, target: &str) -> io::Result<Vec<u8>> {
    if srv.udp != 2 {
        return Ok(Vec::new());
    }
    let (addr, port) = vmess::addr_and_port(target).map_err(invalid)?;
    let mut out = Vec::with_capacity(addr.len() + 2);
    out.extend_from_slice(&addr);
    out.extend_from_slice(&port);
    Ok(out)
}

/// `backendWriteRequest`'s `0x80000` arm substitutes the real endpoint
/// with the v2fly packet-addr sentinel — the server reads each packet's
/// own `[atype][addr][port]` prefix instead.
const PACKET_ADDR_TARGET: &str = "sp.packet-addr.v2fly.arpa:0";

/// The cmd-UDP head's target: the sentinel under `udp=2`, else the real
/// destination. Session transports (h2/xhttp/kcp/cloak/gost) take the
/// same substitution — flag `0x40` marks the vless type, not them.
fn udp_head_target(srv: &Server, host: &str, port: u16) -> String {
    if srv.udp == 2 {
        PACKET_ADDR_TARGET.to_string()
    } else {
        format!("{host}:{port}")
    }
}

impl Datagrams for VmessUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if data.len() > MAX_CHUNK {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "a datagram cannot straddle chunks",
            ));
        }
        // `write` seals the whole buffer into one chunk, so a datagram maps to
        // one wire record. A partial accept means backpressure kept it queued;
        // the plaintext stays the caller's to retry, like the stream's own
        // contract.
        let pkt;
        let data = if self.addr.is_empty() {
            data
        } else {
            pkt = [self.addr.as_slice(), data].concat();
            pkt.as_slice()
        };
        let n = self.stream.write(data)?;
        if n != data.len() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        self.stream.flush()
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        // Queued ciphertext drains on any servicing, not only on send: a
        // channel whose queue filled is still owed its earlier datagrams.
        match self.stream.flush() {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
            other => other?,
        }
        self.stream.read_chunk(buf)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.stream.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.stream.wants_write()
    }
}

/// How much of the response head has been consumed. VLESS puts a head on the wire
/// too, and it has to be gone before the caller sees a body byte.
enum Head {
    /// `[version][addons length]`: the length is only known once both are in.
    Length,
    /// The addons block itself, which this implementation never sends but must
    /// still skip if a node does.
    Addons(u8),
    Done,
}

struct VlessRead {
    state: Head,
    wire: Vec<u8>,
    off: usize,
}

/// A VLESS connection: the head is a prefix on the way in, and the body is the
/// transport's business.
/// `vlessStreamInit`'s `xtls == 2` arm — the `VLESS_VISION` splice filter
/// wraps the post-head stream. `xtls == 1` maps to the socket-level
/// `GCDXTLSParser` raw mode (writeRaw/readRaw — passthrough with counters),
/// which is a wire no-op, so only 2 wraps.
fn vision_wrap_xtls(s: VlessStream, xtls: u8, uuid: [u8; 16]) -> Box<dyn Stream> {
    if xtls == 2 {
        Box::new(crate::xtls::VisionStream::new(Box::new(s), uuid))
    } else {
        Box::new(s)
    }
}

fn vision_wrap(s: VlessStream, srv: &Server, uuid: [u8; 16]) -> Box<dyn Stream> {
    vision_wrap_xtls(s, srv.xtls, uuid)
}

/// `backendWriteRequest`'s a5 — `srv.xtls` only while flag 0x2000 stands
/// on the writing backend: the non-mux `v16` path sets it for a
/// TLS-bearing socket (0x1000 — `server.tls`, forced on quic) or the
/// vision arm (`xtls == 2` on a VLESS backend). h2/grpc member backends
/// cleared 0x1000 in their own arm, and mkcp's 0x400 kills `v16` outright.
fn head_xtls(srv: &Server) -> u8 {
    if srv.obfs == "mkcp" {
        return 0;
    }
    if srv.xtls == 2 || srv.obfs == "quic" || (srv.tls && srv.obfs != "h2" && srv.obfs != "grpc") {
        srv.xtls
    } else {
        0
    }
}

/// The session backend (0x800) skips the `server.mux` arm, so its a5 is
/// the raw `head_xtls`. END backends die under `server.mux`'s 0x400 —
/// except h2/grpc members, whose own arm clears the flag again.
fn end_xtls(srv: &Server) -> u8 {
    if srv.mux && srv.obfs != "h2" && srv.obfs != "grpc" {
        0
    } else {
        head_xtls(srv)
    }
}

/// The enc stream's head addon keys on the stream's own vision flag
/// (0x4000000) — `xtls == 2` under the same `v16` path.
fn enc_xtls(srv: &Server) -> u8 {
    if srv.xtls == 2 {
        end_xtls(srv)
    } else {
        0
    }
}

/// The datagram arm: `v16` needs `udp == 3` on a datagram backend — a
/// plain UoT head (cmd 2 + target) never carries the addon at all.
fn head_xtls_udp(srv: &Server) -> u8 {
    if srv.udp == 3 {
        end_xtls(srv)
    } else {
        0
    }
}

/// The enc twin of `head_xtls_udp` — the stream's vision flag on a
/// datagram backend arms only for `xtls == 2` with `udp == 3`.
fn enc_xtls_udp(srv: &Server) -> u8 {
    if srv.udp == 3 {
        enc_xtls(srv)
    } else {
        0
    }
}

/// `EVP_has_aes_hardware` — the binary's AEAD selector: AES-256-GCM on
/// AES-capable hardware, ChaCha20-Poly1305 elsewhere.
fn aes_hw() -> bool {
    #[cfg(any(target_arch = "x86", target_arch = "x86_64"))]
    {
        std::arch::is_x86_feature_detected!("aes")
    }
    #[cfg(target_arch = "aarch64")]
    {
        std::arch::is_aarch64_feature_detected!("aes")
    }
    #[cfg(not(any(target_arch = "x86", target_arch = "x86_64", target_arch = "aarch64")))]
    {
        false
    }
}

/// `vlessStreamInit` + `set_enc_ctx` — the VLESS Encryption arm. The
/// `vless_stream` object owns the tunnel end to end: the flight and
/// the VLESS head (via `write_handshake`, inside the tunnel) go out on
/// open, app bytes ride `write`, inbound wire feeds `feed_network`
/// and `get_plaintext` already strips the response head. With
/// `xtls == 2` the vision arm attaches inside the same object — this
/// replaces both `VlessStream` and `vision_wrap`.
pub struct EncVlessStream {
    inner: Box<dyn Stream>,
    vs: Arc<Mutex<crate::vless_stream::VlessStream>>,
    pt: Vec<u8>,
    pt_off: usize,
}

fn vs_err(vs: &crate::vless_stream::VlessStream) -> io::Error {
    let (c, sub) = vs.error();
    io::Error::new(
        io::ErrorKind::Other,
        format!("vless stream error {c}/{sub}"),
    )
}

impl EncVlessStream {
    /// `set_compact_memory(1)` → `set_direct_ciphertext(1)` →
    /// `set_enc_ctx(settings[0])` → `set_client(1)` (+ the xtls==2
    /// vision attach) → `set_vless_enable(1)`, then
    /// `vlessStreamHandshake`: connect + head + flight push.
    fn new(
        inner: Box<dyn Stream>,
        ctx: crate::vless_enc::EncCtx,
        xtls: u8,
        uuid: [u8; 16],
        head: &[u8],
    ) -> io::Result<Self> {
        let mut vs = crate::vless_stream::VlessStream::new();
        vs.set_compact_memory(true);
        vs.set_direct_ciphertext(true);
        vs.set_client(true);
        if xtls == 2 {
            vs.set_enable_xtls(true);
        }
        if vs.set_enc_ctx(ctx, aes_hw()) < 0 {
            return Err(vs_err(&vs));
        }
        if xtls == 2 {
            vs.enable_vision(uuid);
        }
        vs.set_vless_enable(true);
        let mut s = EncVlessStream {
            inner,
            vs: Arc::new(Mutex::new(vs)),
            pt: Vec::new(),
            pt_off: 0,
        };
        {
            let mut g = s.vs.lock().expect("enc stream");
            if g.handshake() < 0 {
                return Err(vs_err(&g));
            }
            if g.write_handshake(head) < 0 {
                return Err(vs_err(&g));
            }
        }
        s.push_ciphertext()?;
        Ok(s)
    }

    /// Test seam — wrap a caller-prepared `VlessStream` (engine already
    /// attached; `handshake` is re-driven harmlessly when finished).
    #[cfg(test)]
    fn new_with_vs(
        inner: Box<dyn Stream>,
        vs: crate::vless_stream::VlessStream,
        head: &[u8],
    ) -> io::Result<Self> {
        let mut s = EncVlessStream {
            inner,
            vs: Arc::new(Mutex::new(vs)),
            pt: Vec::new(),
            pt_off: 0,
        };
        {
            let mut g = s.vs.lock().expect("enc stream");
            if g.handshake() < 0 {
                return Err(vs_err(&g));
            }
            if g.write_handshake(head) < 0 {
                return Err(vs_err(&g));
            }
        }
        s.push_ciphertext()?;
        Ok(s)
    }

    /// Drain `get_ciphertext` onto the transport until dry.
    fn push_ciphertext(&mut self) -> io::Result<()> {
        loop {
            let (chunk, n) = {
                let mut g = self.vs.lock().expect("enc stream");
                let ct = g.get_ciphertext();
                if ct.is_empty() {
                    break;
                }
                (ct.to_vec(), ct.len())
            };
            self.inner.write_all(&chunk)?;
            self.vs.lock().expect("enc stream").consume_ciphertext(n);
        }
        Ok(())
    }
}

impl Read for EncVlessStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        loop {
            if self.pt_off < self.pt.len() {
                let n = out.len().min(self.pt.len() - self.pt_off);
                out[..n].copy_from_slice(&self.pt[self.pt_off..self.pt_off + n]);
                self.pt_off += n;
                if self.pt_off == self.pt.len() {
                    self.pt.clear();
                    self.pt_off = 0;
                }
                return Ok(n);
            }
            let produced = {
                let mut g = self.vs.lock().expect("enc stream");
                match g.get_plaintext() {
                    Ok(p) if !p.is_empty() => {
                        let v = p.to_vec();
                        g.consume_plaintext(v.len());
                        Some(v)
                    }
                    Ok(_) => None,
                    Err(_) => return Err(vs_err(&g)),
                }
            };
            if let Some(v) = produced {
                self.pt = v;
                continue;
            }
            let mut buf = [0u8; 8192];
            let n = self.inner.read(&mut buf)?;
            if n == 0 {
                return Ok(0);
            }
            let r = self.vs.lock().expect("enc stream").feed_network(&buf[..n]);
            if r < 0 {
                return Err(vs_err(&self.vs.lock().expect("enc stream")));
            }
            self.push_ciphertext()?;
        }
    }
}

impl Write for EncVlessStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let n = {
            let mut g = self.vs.lock().expect("enc stream");
            let r = g.write(buf);
            if r < 0 {
                return Err(vs_err(&g));
            }
            r as usize
        };
        self.push_ciphertext()?;
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        self.push_ciphertext()?;
        self.inner.flush()
    }
}

impl Stream for EncVlessStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.inner.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(EncVlessStream {
            inner: self.inner.dup()?,
            vs: Arc::clone(&self.vs),
            pt: Vec::new(),
            pt_off: 0,
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.inner.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.inner.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.shutdown_write()
    }

    fn kill(&self) -> io::Result<()> {
        self.inner.kill()
    }
}

pub struct VlessStream {
    inner: Box<dyn Stream>,
    r: Arc<Mutex<VlessRead>>,
}

impl VlessStream {
    fn new(inner: Box<dyn Stream>) -> VlessStream {
        VlessStream {
            inner,
            r: Arc::new(Mutex::new(VlessRead {
                state: Head::Length,
                wire: Vec::new(),
                off: 0,
            })),
        }
    }
}

/// Consume the response head, reading from the peer as needed. Would-block is the
/// caller's to handle, which is why it is not swallowed here.
fn strip_head(r: &mut VlessRead, inner: &mut dyn Stream) -> io::Result<()> {
    while !matches!(r.state, Head::Done) {
        let need = match r.state {
            Head::Length => 2,
            Head::Addons(n) => n as usize,
            Head::Done => break,
        };
        if r.wire.len() - r.off < need {
            let mut buf = [0u8; READ_CHUNK];
            let n = inner.read(&mut buf)?;
            if n == 0 {
                return Err(invalid("the peer closed before its response head".into()));
            }
            r.wire.extend_from_slice(&buf[..n]);
            continue;
        }
        match r.state {
            Head::Length => {
                let addons = r.wire[r.off + 1];
                r.off += 2;
                r.state = if addons == 0 {
                    Head::Done
                } else {
                    Head::Addons(addons)
                };
            }
            Head::Addons(_) => {
                r.off += need;
                r.state = Head::Done;
            }
            Head::Done => {}
        }
    }
    compact(&mut r.wire, &mut r.off);
    Ok(())
}

impl Read for VlessStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut guard = self.r.lock().expect("read side");
        // A reborrow so the two fields below can be borrowed one at a time: field
        // splitting does not reach through a guard's `DerefMut`.
        let r: &mut VlessRead = &mut guard;
        strip_head(r, &mut *self.inner)?;
        if r.off < r.wire.len() {
            let n = out.len().min(r.wire.len() - r.off);
            out[..n].copy_from_slice(&r.wire[r.off..r.off + n]);
            r.off += n;
            compact(&mut r.wire, &mut r.off);
            return Ok(n);
        }
        // Nothing buffered: from here the body is a pass-through, which is what
        // an identity transform means.
        self.inner.read(out)
    }
}

impl Write for VlessStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.write(buf)
    }

    fn flush(&mut self) -> io::Result<()> {
        self.inner.flush()
    }
}

impl Stream for VlessStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.inner.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(VlessStream {
            inner: self.inner.dup()?,
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.inner.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.inner.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.shutdown_write()
    }

    fn kill(&self) -> io::Result<()> {
        self.inner.kill()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The body the origin serves, asserted on rather than counted. The Go
    /// peer's `-origin` mode writes it; a python http.server does not.
    const MARKER: &[u8] = b"SHADOWCORE-ORIGIN-OK";

    fn node(kind: &str) -> Server {
        Server {
            kind: kind.into(),
            host: "127.0.0.1".into(),
            port: 1080,
            password: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            ..Server::default()
        }
    }

    /// `backendWriteRequest`'s a5 — flag 0x2000 on the non-mux `v16` path:
    /// TLS-bearing sockets (0x1000) or the vision arm (xtls==2) pass the
    /// server's raw xtls to the head addon; h2/grpc cleared 0x1000 first,
    /// mkcp kills `v16`, and `server.mux` kills it on END backends.
    #[test]
    fn head_xtls_gate_matches_the_2000_flag() {
        let mut srv = node("vless");
        // Direct socket, no TLS: only the vision arm (xtls==2) survives.
        srv.xtls = 1;
        assert_eq!(head_xtls(&srv), 0);
        srv.xtls = 2;
        assert_eq!(head_xtls(&srv), 2);
        // A TLS-bearing socket keeps 0x1000 → the raw xtls passes through.
        srv.tls = true;
        srv.xtls = 1;
        assert_eq!(head_xtls(&srv), 1);
        // h2/grpc cleared 0x1000 in their own arm → back to xtls==2 only.
        srv.obfs = "h2".into();
        assert_eq!(head_xtls(&srv), 0);
        srv.xtls = 2;
        assert_eq!(head_xtls(&srv), 2);
        // quic forces 0x1000; mkcp's 0x400 kills v16 on every backend.
        srv.obfs = "quic".into();
        srv.xtls = 1;
        assert_eq!(head_xtls(&srv), 1);
        srv.obfs = "mkcp".into();
        srv.xtls = 2;
        assert_eq!(head_xtls(&srv), 0);
        // END backends: server.mux raises 0x400 — except h2/grpc clear it.
        srv.obfs = "".into();
        srv.mux = true;
        assert_eq!(end_xtls(&srv), 0);
        srv.obfs = "grpc".into();
        assert_eq!(end_xtls(&srv), 2);
        // The enc stream keys on its own vision flag — xtls==2 only.
        srv.obfs = "".into();
        srv.mux = false;
        srv.xtls = 1;
        assert_eq!(enc_xtls(&srv), 0);
        srv.xtls = 2;
        assert_eq!(enc_xtls(&srv), 2);
        // Datagrams: the whole gate sits under v16's `udp == 3`.
        srv.udp = 2;
        assert_eq!(head_xtls_udp(&srv), 0);
        srv.udp = 3;
        assert_eq!(head_xtls_udp(&srv), 2);
        srv.xtls = 1;
        assert_eq!(head_xtls_udp(&srv), 1); // tls still stands → a5 = 1
        srv.tls = false;
        assert_eq!(head_xtls_udp(&srv), 0);
    }

    /// One request up and a body back down, through a node this project did not
    /// write.
    ///
    /// That the peer is independent is the whole point: these two protocols carry
    /// their own crypto, and a server built from the same notes as the client would
    /// agree with a shared misunderstanding. Xray is a production implementation
    /// nobody here wrote, and it is a peer rather than a dependency - nothing under
    /// `core/` links or imports it.
    fn reaches_through(kind: &str, env_var: &str) {
        reaches_with(kind, env_var, "", "");
    }

    /// `reaches_through` behind an obfs transport: `obfs` is the server
    /// field's value (`websocket`, `httpupgrade`), `path` the configured
    /// request path — including any `ed=` early-data token.
    fn reaches_with(kind: &str, env_var: &str, obfs: &str, path: &str) {
        reaches_opts(kind, env_var, obfs, path, false)
    }

    /// The h2/grpc session legs ride TLS with the peer's self-signed cert
    /// (ALPN `h2`, SNI `<kind>-h2.test`); `security=none` keeps the body the
    /// plain `[len][payload]` frame the peer's codec relays.
    fn reaches_h2(kind: &str, env_var: &str, obfs: &str) {
        reaches_opts(kind, env_var, obfs, "/", true)
    }

    fn reaches_opts(kind: &str, env_var: &str, obfs: &str, path: &str, tls: bool) {
        reaches_opts_xtls(kind, env_var, obfs, path, tls, 0)
    }

    /// `reaches_opts` with the `xtls` parser version — the
    /// `flow=xtls-rprx-vision` leg is `xtls=2` over a TLS transport.
    fn reaches_opts_xtls(kind: &str, env_var: &str, obfs: &str, path: &str, tls: bool, xtls: u8) {
        let addr = std::env::var(env_var).unwrap_or_else(|_| panic!("set {env_var}=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut srv = node(kind);
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        srv.obfs = obfs.into();
        srv.path = path.into();
        srv.xtls = xtls;
        if obfs == "mkcp" {
            // `SHADOWCORE_INTEROP_MKCP_OPTIONS` is the `DLWMkcpConfig` object —
            // `header`/`seed`/`mtu`/`tti`, matching the peer's finalmask.
            let opts =
                std::env::var("SHADOWCORE_INTEROP_MKCP_OPTIONS").unwrap_or_else(|_| "{}".into());
            srv.obfs_param = format!("{{\"options\":{opts}}}");
        }
        if tls {
            srv.tls = true;
            srv.sni = format!("{}-h2.test", kind.to_lowercase());
            srv.method = "none".into();
        }
        // `SHADOWCORE_INTEROP_METHOD` selects the VMess security; the node
        // negotiates it from the request head's nibble.
        if let Ok(m) = std::env::var("SHADOWCORE_INTEROP_METHOD") {
            srv.method = m;
        }
        // `SHADOWCORE_INTEROP_CERT` pins the node's DER for TLS/QUIC legs;
        // `SHADOWCORE_INTEROP_INSECURE=1` skips verification instead, and
        // `SHADOWCORE_INTEROP_SNI` overrides the peer name the cert carries.
        if let Ok(c) = std::env::var("SHADOWCORE_INTEROP_CERT") {
            srv.hpkp = crate::tls::pin_hex_of_file(&c).expect("pin");
        }
        if let Ok(s) = std::env::var("SHADOWCORE_INTEROP_SNI") {
            srv.sni = s;
        }
        if std::env::var("SHADOWCORE_INTEROP_INSECURE").as_deref() == Ok("1") {
            srv.allow_insecure = true;
        }
        let backend = new(&srv).expect("backend");

        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(format!("GET / HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
            .expect("request");
        conn.flush().expect("flush");

        // Exit on the marker, never on a byte count: a count once reported a lost
        // packet that had not been lost, because the response head is longer than
        // the body it was counting.
        // A peer that accepts the request and then stalls must fail the test,
        // not park it: non-blocking reads plus an outer deadline.
        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(MARKER.len()).any(|w| w == MARKER) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "{kind}: node stalled; the body never arrived within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("{kind}: read through the node: {e:?} (kind {:?})", e.kind()),
            }
        }
        assert!(
            got.windows(MARKER.len()).any(|w| w == MARKER),
            "{kind}: the body never arrived; {} bytes came back",
            got.len()
        );
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_carries_a_body_both_ways_through_a_node() {
        reaches_through("VLESS", "SHADOWCORE_VLESS_INTEROP");
    }

    use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};

    /// VLESS/TCP against sing-box's own inbound — request head, dial, and
    /// the response path all validated by code we did not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vless_tcp_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vless","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}]}"#,
        );
        let mut srv = node("VLESS");
        srv.port = port;
        srv.method = "none".into();
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vless node");
        assert_echo(&mut *conn, MARKER, "vless/sing-box");
        let _ = node_proc.kill();
    }

    /// VMess/TCP aes-128-gcm through the same shape — sing-box's `auto`
    /// security negotiates our request head's nibble.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vmess_tcp_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vmess","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}]}"#,
        );
        let mut srv = node("Vmess");
        // This peer is configured for VMess AEAD, not legacy authentication.
        srv.alter_id = "0".into();
        srv.port = port;
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vmess node");
        assert_echo(&mut *conn, MARKER, "vmess/sing-box");
        let _ = node_proc.kill();
    }

    /// The same wire against a *different* codebase — xray's vmess
    /// inbound is a second independent verdict on our request head and
    /// aead framing.
    #[test]
    #[ignore = "needs .tools/peers xray — run with --ignored"]
    fn vmess_tcp_exchanges_with_an_xray_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = crate::backend::interop_test::xray_node(
            r#"{"listen":"127.0.0.1","port":__PORT__,"protocol":"vmess","settings":{"clients":[{"id":"de305d54-75b4-431b-adb2-eb6b9e546014"}]}}"#,
        );
        let mut srv = node("Vmess");
        // This peer is configured for VMess AEAD, not legacy authentication.
        srv.alter_id = "0".into();
        srv.port = port;
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the xray vmess node");
        assert_echo(&mut *conn, MARKER, "vmess/xray");
        let _ = node_proc.kill();
    }

    /// VLESS's cleartext head against xray too — sing-box's vmess parser
    /// and xray's vless parser come from different codebases entirely.
    #[test]
    #[ignore = "needs .tools/peers xray — run with --ignored"]
    fn vless_tcp_exchanges_with_an_xray_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = crate::backend::interop_test::xray_node(
            r#"{"listen":"127.0.0.1","port":__PORT__,"protocol":"vless","settings":{"clients":[{"id":"de305d54-75b4-431b-adb2-eb6b9e546014"}],"decryption":"none"}}"#,
        );
        let mut srv = node("VLESS");
        srv.port = port;
        srv.method = "none".into();
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the xray vless node");
        assert_echo(&mut *conn, MARKER, "vless/xray");
        let _ = node_proc.kill();
    }

    /// `obfs=websocket` — the flag-0x20 `DLWWSBackend` handshake and masked
    /// binary frames, validated by sing-box's own vmess+ws inbound.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vmess_ws_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vmess","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}],"transport":{"type":"ws","path":"/ws","max_early_data":0}}"#,
        );
        let mut srv = node("Vmess");
        // This peer is configured for VMess AEAD, not legacy authentication.
        srv.alter_id = "0".into();
        srv.port = port;
        srv.obfs = "websocket".into();
        srv.path = "/ws".into();
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vmess+ws node");
        assert_echo(&mut *conn, MARKER, "vmess+ws/sing-box");
        let _ = node_proc.kill();
    }

    /// VLESS rides the same ws transport flag — one more cell closes the
    /// {vless,vmess}×{tcp,ws} interop square against the independent node.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vless_ws_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vless","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}],"transport":{"type":"ws","path":"/ws","max_early_data":0}}"#,
        );
        let mut srv = node("VLESS");
        srv.port = port;
        srv.method = "none".into();
        srv.obfs = "websocket".into();
        srv.path = "/ws".into();
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vless+ws node");
        assert_echo(&mut *conn, MARKER, "vless+ws/sing-box");
        let _ = node_proc.kill();
    }

    /// `obfs=h2` over TLS — one `PUT` h2 stream carries the vmess conn
    /// against sing-box's http transport.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vmess_h2_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vmess","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}],"transport":{"type":"http","host":["www.example.com"],"path":"/"},"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut srv = node("Vmess");
        // This peer is configured for VMess AEAD, not legacy authentication.
        srv.alter_id = "0".into();
        srv.port = port;
        srv.obfs = "h2".into();
        srv.path = "/".into();
        srv.tls = true;
        srv.sni = "pkcs12-test".into();
        srv.allow_insecure = true;
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vmess+h2 node");
        assert_echo(&mut *conn, MARKER, "vmess+h2/sing-box");
        let _ = node_proc.kill();
    }

    /// `obfs=grpc` over TLS — the POST+`application/grpc` member dialect
    /// against sing-box's grpc transport (`service_name` → `/{svc}/Tun`).
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vmess_grpc_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vmess","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}],"transport":{"type":"grpc","service_name":"svc"},"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut srv = node("Vmess");
        // This peer is configured for VMess AEAD, not legacy authentication.
        srv.alter_id = "0".into();
        srv.port = port;
        srv.obfs = "grpc".into();
        srv.path = "svc".into();
        srv.tls = true;
        srv.sni = "pkcs12-test".into();
        srv.allow_insecure = true;
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vmess+grpc node");
        assert_echo(&mut *conn, MARKER, "vmess+grpc/sing-box");
        let _ = node_proc.kill();
    }

    /// VLESS over the same grpc transport — the plaintext head and raw
    /// member bytes inside `/{svc}/Tun` POST DATA payloads.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vless_grpc_exchanges_with_a_sing_box_node() {
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vless","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}],"transport":{"type":"grpc","service_name":"svc"},"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let mut srv = node("VLESS");
        srv.port = port;
        srv.method = "none".into();
        srv.obfs = "grpc".into();
        srv.path = "svc".into();
        srv.tls = true;
        srv.sni = "pkcs12-test".into();
        srv.allow_insecure = true;
        let backend = new(&srv).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box vless+grpc node");
        assert_echo(&mut *conn, MARKER, "vless+grpc/sing-box");
        let _ = node_proc.kill();
    }

    /// vmess cmd-2 UDP associate on the same TCP session — the per-chunk
    /// datagram framing round-trips through sing-box's vmess inbound.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vmess_carries_a_datagram_through_a_sing_box_node() {
        let origin = crate::backend::interop_test::udp_echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vmess","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}]}"#,
        );
        let mut srv = node("Vmess");
        // This peer is configured for VMess AEAD, not legacy authentication.
        srv.alter_id = "0".into();
        srv.port = port;
        let backend = new(&srv).expect("backend");
        let mut chan = backend
            .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
            .expect("dial_udp");
        crate::backend::interop_test::assert_udp_echo(&mut *chan, MARKER, "vmess-udp/sing-box");
        let _ = node_proc.kill();
    }

    /// VLESS cmd-2 UDP associate — the plaintext head with the same
    /// datagram framing through sing-box's vless inbound.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn vless_carries_a_datagram_through_a_sing_box_node() {
        let origin = crate::backend::interop_test::udp_echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"vless","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","uuid":"de305d54-75b4-431b-adb2-eb6b9e546014"}]}"#,
        );
        let mut srv = node("VLESS");
        srv.port = port;
        srv.method = "none".into();
        let backend = new(&srv).expect("backend");
        let mut chan = backend
            .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
            .expect("dial_udp");
        crate::backend::interop_test::assert_udp_echo(&mut *chan, MARKER, "vless-udp/sing-box");
        let _ = node_proc.kill();
    }

    /// The `xtls == 2` splice path end-to-end: an Xray `vless+tls` inbound
    /// with `flow=xtls-rprx-vision` frames our writes and de-frames its own.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_vision_carries_a_body_both_ways_through_a_node() {
        reaches_opts_xtls("VLESS", "SHADOWCORE_VLESS_VISION_INTEROP", "", "", true, 2);
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_carries_a_body_both_ways_through_a_node() {
        reaches_through("Vmess", "SHADOWCORE_VMESS_INTEROP");
    }

    /// `obfs=websocket` — the flag-0x20 `DLWWSBackend` path: upgrade
    /// handshake, then every vmess byte inside masked binary frames. The peer
    /// is Xray's `ws` transport.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_websocket_reaches_through_a_node() {
        let path = std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/ws".into());
        reaches_with("Vmess", "SHADOWCORE_VMESS_WS_INTEROP", "websocket", &path);
    }

    /// `obfs=websocket` with `?ed=2048` — the request head leaves the stream
    /// entirely and rides the handshake's `Sec-WebSocket-Protocol` header,
    /// base64url'd, exactly like `earlyDataToStringWithMaxLength:` produces.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_websocket_early_data_reaches_through_a_node() {
        let path =
            std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/ws?ed=2048".into());
        reaches_with("Vmess", "SHADOWCORE_VMESS_WSED_INTEROP", "websocket", &path);
    }

    /// `obfs=http` — flag 0x10: the head rides as the GET body under
    /// `Content-Length`, upgrade block included; the response parses
    /// accept-any on this class, then the stream is raw.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_http_reaches_through_a_node() {
        let path = std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/".into());
        reaches_with("Vmess", "SHADOWCORE_VMESS_HTTP_INTEROP", "http", &path);
    }

    /// `obfs=httpupgrade` — flag 0x40000: the fake upgrade prefix then the
    /// raw vmess stream. The peer is Xray's `httpupgrade` transport.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_httpupgrade_reaches_through_a_node() {
        let path = std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/hu".into());
        reaches_with("Vmess", "SHADOWCORE_VMESS_HU_INTEROP", "httpupgrade", &path);
    }

    /// `obfs=mkcp` — the `DLWMkcpConnection` transport: a reliable ARQ stream
    /// over UDP datagrams, `obfsParam.options` → `DLWMkcpConfig`. The peer is
    /// Xray's `network: "mkcp"` with finalmask udp masks standing in for the
    /// legacy config keys: `mkcp-original` is the FNV/xor scrambler,
    /// `mkcp-aes128gcm` is `seed`, and `header-*` are the obfs prefixes.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_mkcp_reaches_through_a_node() {
        reaches_with("Vmess", "SHADOWCORE_VMESS_MKCP_INTEROP", "mkcp", "");
    }

    /// `obfs=h2` — `DLWHTTP2Session`: TLS (ALPN `h2`), one `PUT` stream per
    /// member conn, the vmess head+body as DATA payloads. The peer is the Go
    /// harness's h2 server, not this engine.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_h2_reaches_through_a_node() {
        reaches_h2("Vmess", "SHADOWCORE_VMESS_H2_INTEROP", "h2");
    }

    /// `obfs=grpc` — the same session in the gRPC dialect: `POST`,
    /// `content-type: application/grpc`, and every DATA payload inside
    /// `00 || len:4BE || 0A || varint || bytes` messages.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_grpc_reaches_through_a_node() {
        reaches_h2("Vmess", "SHADOWCORE_VMESS_GRPC_INTEROP", "grpc");
    }

    /// `obfs=h2` on VLESS — same shared session, the plaintext head and raw
    /// stream inside DATA.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_over_h2_reaches_through_a_node() {
        reaches_h2("VLESS", "SHADOWCORE_VLESS_H2_INTEROP", "h2");
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_over_grpc_reaches_through_a_node() {
        reaches_h2("VLESS", "SHADOWCORE_VLESS_GRPC_INTEROP", "grpc");
    }

    /// Two member conns dialed through one backend land on the same HTTP/2
    /// transport: the pool hands the second `dial` the live session, so the
    /// members run as two streams over one TLS connection — the
    /// `sessionForConnection:` reuse rule.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_h2_two_members_share_the_session() {
        let addr = std::env::var("SHADOWCORE_VMESS_H2_INTEROP")
            .unwrap_or_else(|_| panic!("set SHADOWCORE_VMESS_H2_INTEROP=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut srv = node("Vmess");
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        srv.obfs = "h2".into();
        srv.path = "/".into();
        srv.tls = true;
        srv.sni = "vmess-h2.test".into();
        srv.method = "none".into();
        if let Ok(c) = std::env::var("SHADOWCORE_INTEROP_CERT") {
            srv.hpkp = crate::tls::pin_hex_of_file(&c).expect("pin");
        }
        let backend = vmess_backend(&srv, vmess::parse_uuid(&srv.password).unwrap(), None);

        let marker_a = b"GET /a HTTP/1.0\r\n\r\n";
        let marker_b = b"GET /b HTTP/1.0\r\n\r\n";
        let mut a = backend.dial(&target).expect("dial a");
        let mut b = backend.dial(&target).expect("dial b");
        a.write_all(marker_a).expect("write a");
        a.flush().expect("flush a");
        b.write_all(marker_b).expect("write b");
        b.flush().expect("flush b");

        assert_eq!(
            backend.h2_pool.len(),
            1,
            "the two members must share one HTTP/2 session"
        );

        for (label, conn) in [("a", &mut a), ("b", &mut b)] {
            conn.set_nonblocking(true).expect("nonblocking");
            let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
            let mut got = Vec::new();
            let mut buf = [0u8; 4096];
            loop {
                match conn.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        got.extend_from_slice(&buf[..n]);
                        if got.windows(MARKER.len()).any(|w| w == MARKER) {
                            break;
                        }
                    }
                    Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                        assert!(
                            std::time::Instant::now() < deadline,
                            "member {label}: the body never arrived within the deadline"
                        );
                        std::thread::sleep(std::time::Duration::from_millis(5));
                    }
                    Err(e) => panic!("member {label}: read: {e}"),
                }
            }
            assert!(
                got.windows(MARKER.len()).any(|w| w == MARKER),
                "member {label}: the body never arrived; {} bytes came back",
                got.len()
            );
        }
    }

    /// `obfs=http` on VLESS — the same class, so the same flag-0x10
    /// contract: head as GET body, lazy response strip, raw stream after.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_over_http_reaches_through_a_node() {
        let path = std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/".into());
        reaches_with("VLESS", "SHADOWCORE_VLESS_HTTP_INTEROP", "http", &path);
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_over_websocket_reaches_through_a_node() {
        let path = std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/ws".into());
        reaches_with("VLESS", "SHADOWCORE_VLESS_WS_INTEROP", "websocket", &path);
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_over_httpupgrade_reaches_through_a_node() {
        let path = std::env::var("SHADOWCORE_INTEROP_PATH").unwrap_or_else(|_| "/hu".into());
        reaches_with("VLESS", "SHADOWCORE_VLESS_HU_INTEROP", "httpupgrade", &path);
    }

    /// `obfs=quic` — the `isSingleQuic` socket type: one QUIC conn, one bidi
    /// stream, and the AEAD head + `none`-security unmasked frames on it.
    /// `sub_1001D1FBC` forces security=0 when the settings' transport byte is
    /// 2, and `sub_1001D19E0`'s `!settings[115]` gate keeps the SHAKE length
    /// masker off — the peer is the Go quic-go leg that decodes exactly that.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_over_quic_reaches_through_a_node() {
        reaches_with("Vmess", "SHADOWCORE_VMESS_QUIC_INTEROP", "quic", "");
    }

    /// `obfs=quic` on VLESS — the same `isSingleQuic` socket swap, but the
    /// head stays plaintext (`[0][uuid][0][cmd][port][atyp][addr]`) on the
    /// QUIC stream; the peer is the Go quic-go leg that decodes it.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_over_quic_reaches_through_a_node() {
        reaches_with("VLESS", "SHADOWCORE_VLESS_QUIC_INTEROP", "quic", "");
    }

    /// `mux=1` — the `DLWMuxSocket`/`DLWV2raySession` shape: both dials ride
    /// one VMess connection whose head carries command 3 and no destination.
    /// The peer is Xray's mux.cool server (`"mux":{"enabled":true}` on the
    /// inbound); each stream's target travels in its New frame's metadata.
    #[test]
    #[ignore = "needs a mux-enabled node: run artifacts/a37_mux_interop.sh"]
    fn vmess_mux_carries_two_streams_on_one_session() {
        let addr = std::env::var("SHADOWCORE_VMESS_MUX_INTEROP")
            .unwrap_or_else(|_| panic!("set SHADOWCORE_VMESS_MUX_INTEROP=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut srv = node("Vmess");
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        srv.mux = true;
        let backend = new(&srv).expect("backend");

        // Two logical streams — `sessionWithServer:` makes them share one
        // physical connection; interleave their writes and reads.
        let mut c1 = backend.dial(&target).expect("dial 1");
        let mut c2 = backend.dial(&target).expect("dial 2");
        for (i, c) in [&mut c1, &mut c2].iter_mut().enumerate() {
            c.write_all(format!("GET /s{i} HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
                .expect("request");
            c.flush().expect("flush");
        }
        c1.set_nonblocking(true).expect("nonblocking 1");
        c2.set_nonblocking(true).expect("nonblocking 2");

        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = [Vec::new(), Vec::new()];
        let mut buf = [0u8; 4096];
        loop {
            for (i, c) in [&mut c1, &mut c2].iter_mut().enumerate() {
                match c.read(&mut buf) {
                    Ok(0) => {}
                    Ok(n) => got[i].extend_from_slice(&buf[..n]),
                    Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {}
                    Err(e) => panic!("stream {i}: read through the node: {e}"),
                }
            }
            if got
                .iter()
                .all(|g| g.windows(MARKER.len()).any(|w| w == MARKER))
            {
                break;
            }
            assert!(
                std::time::Instant::now() < deadline,
                "mux: the bodies never arrived; {} and {} bytes came back",
                got[0].len(),
                got[1].len()
            );
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
    }

    /// The datagram half of `mux=1` — a network-2 stream carrying one packet
    /// per frame, muxed onto the same session the TCP streams would use.
    #[test]
    #[ignore = "needs a mux-enabled node: run artifacts/a37_mux_interop.sh"]
    fn vmess_mux_udp_carries_a_datagram_through_a_node() {
        let addr = std::env::var("SHADOWCORE_VMESS_MUX_INTEROP")
            .unwrap_or_else(|_| panic!("set SHADOWCORE_VMESS_MUX_INTEROP=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let mut srv = node("Vmess");
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        srv.mux = true;
        let backend = new(&srv).expect("backend");

        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 0, false)
            .expect("dial_udp");
        chan.send(b"mux-udp-probe").expect("send");

        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], b"mux-udp-probe", "mux udp: echo body");
                    break;
                }
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "mux udp: the echo never arrived"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("mux udp: recv: {e}"),
            }
        }
    }

    /// One datagram up the UDP command's chunk stream and the echo back down,
    /// through a node this project did not write — the same independence
    /// argument `reaches_through` makes for TCP.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_udp_carries_a_datagram_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_VMESS_INTEROP")
            .unwrap_or_else(|_| panic!("set SHADOWCORE_VMESS_INTEROP=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let mut srv = node("Vmess");
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        let backend = new(&srv).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");

        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-UDP-ECHO";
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
                        "vmess udp: node stalled; the echo never arrived within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("vmess udp: read through the node: {e}"),
            }
        }
    }

    /// The VLESS UDP-over-TCP leg through the same independent nodes: cmd
    /// 0x02 in the head, then `[len][payload]` frames — asserted against a
    /// UDP echo so the round trip is end to end.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_udp_carries_a_datagram_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_VLESS_INTEROP")
            .unwrap_or_else(|_| panic!("set SHADOWCORE_VLESS_INTEROP=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let mut srv = node("VLESS");
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        let backend = new(&srv).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");

        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-VLESS-UOT";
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
                        "vless uot: node stalled; the echo never arrived within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("vless uot: read through the node: {e}"),
            }
        }
    }

    /// Both type strings are served by this one builder, which is the registry's
    /// aliasing claim made concrete.
    #[test]
    fn one_builder_serves_both_type_strings() {
        assert_eq!(new(&node("Vmess")).unwrap().name(), "Vmess");
        assert_eq!(new(&node("VLESS")).unwrap().name(), "VLESS");
    }

    #[test]
    fn a_node_without_a_credential_is_refused() {
        let mut s = node("VLESS");
        s.password = String::new();
        assert!(new(&s).err().expect("refused").contains("32 hex digits"));

        let mut s = node("Vmess");
        s.password = "not-a-uuid".into();
        assert!(new(&s).is_err());

        assert!(new(&node("Vmess")).is_ok());
    }

    /// Every method the engine's table knows builds a backend: `auto`, the
    /// empty string and unrecognized names land on the AEAD default, while
    /// `chacha20-poly1305`, `none` and `zero` select their own securities.
    #[test]
    fn every_vmess_security_the_engine_knows_builds() {
        for method in [
            "",
            "auto",
            "aes-128-gcm",
            "chacha20-poly1305",
            "none",
            "zero",
            "unrecognized",
        ] {
            let mut s = node("Vmess");
            s.method = method.into();
            assert!(new(&s).is_ok(), "method {method:?} should build");
        }
    }

    /// `settings[115]=2` (isSingleQuic): `sub_1001D1FBC` never runs the method
    /// parse, so the security stays at the calloc'd 0 = `none` — even when the
    /// config names a cipher. QUIC's own TLS is the confidentiality layer.
    #[test]
    fn obfs_quic_forces_security_none() {
        for method in ["", "auto", "aes-128-gcm", "chacha20-poly1305", "zero"] {
            let mut s = node("Vmess");
            s.obfs = "quic".into();
            s.method = method.into();
            let v = vmess_backend(&s, vmess::parse_uuid(&s.password).unwrap(), None);
            assert!(
                matches!(v.sec, vmess::Sec::None_),
                "obfs=quic + method {method:?} must stay security none"
            );
        }
    }

    /// `sub_1001D19E0` gates SHAKE length masking on `!settings[115]` — only
    /// plain TCP (0) masks. `obfs=quic` (2) does not, exactly like selfTLS (1).
    #[test]
    fn obfs_quic_disables_the_shake_masker() {
        let mut s = node("Vmess");
        s.obfs = "quic".into();
        let v = vmess_backend(&s, vmess::parse_uuid(&s.password).unwrap(), None);
        assert!(!v.masked(), "quic must not SHAKE-mask frame lengths");

        let mut s = node("Vmess");
        s.tls = true;
        let v = vmess_backend(&s, vmess::parse_uuid(&s.password).unwrap(), None);
        assert!(!v.masked(), "selfTLS must not SHAKE-mask frame lengths");

        let v = vmess_backend(
            &node("Vmess"),
            vmess::parse_uuid(&node("Vmess").password).unwrap(),
            None,
        );
        assert!(v.masked(), "plain TCP keeps the SHAKE masker");
    }

    /// `-[DLWServer parseSettings]`'s gate at the builder level: only the
    /// literal `"0"` leaves the AEAD seal armed — `"16"` builds a chain,
    /// `"abc"`/`"00"`/absent all collapse to the uuid-only table, and VLESS
    /// never builds one at all.
    #[test]
    fn only_the_literal_zero_alter_id_leaves_legacy_unarmed() {
        let mut s = node("Vmess");
        s.alter_id = "0".into();
        let uuid = vmess::parse_uuid(&s.password).unwrap();
        assert!(legacy_ids_for(&s, &uuid).is_none());
        for alter in ["16", "abc", "", "00"] {
            s.alter_id = alter.into();
            assert!(
                legacy_ids_for(&s, &uuid).is_some(),
                "alterId {alter:?} rides the legacy table"
            );
        }
        let mut v = node("VLESS");
        v.alter_id = "16".into();
        assert!(
            legacy_ids_for(&v, &uuid).is_none(),
            "VLESS has no alterId arm"
        );
    }

    #[test]
    fn an_incomplete_node_and_a_foreign_type_are_refused() {
        let mut s = node("VLESS");
        s.host = String::new();
        assert!(new(&s).is_err());
        let mut s = node("VLESS");
        s.port = 0;
        assert!(new(&s).is_err());

        let e = new(&node("Trojan")).err().expect("refused");
        assert!(e.contains("not one of the two protocols"), "got: {e}");
    }

    /// TLS builds without `cert` — PacketTunnel verifies against the
    /// platform trust store (`cert` is client-auth material, never a
    /// trust anchor). `hpkp`/`pinSHA256` is the server-cert pin surface.
    #[test]
    fn tls_without_an_anchor_builds_on_public_roots() {
        let mut s = node("VLESS");
        s.tls = true;
        assert!(new(&s).is_ok());
        s.hpkp = "00".repeat(32);
        assert!(new(&s).is_ok());
    }

    /// R000-F05: a transport whose writes are wedged, then dead. `write`
    /// accepts nothing so ciphertext stays queued; `dup` hands back a copy
    /// that reports `kind` once `dead` is set — which is what a reset peer
    /// looks like to the shutdown flush.
    struct Gated {
        dead: Arc<std::sync::atomic::AtomicBool>,
        kind: io::ErrorKind,
        fin: Arc<std::sync::atomic::AtomicBool>,
    }

    impl Read for Gated {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::WouldBlock.into())
        }
    }

    impl Write for Gated {
        fn write(&mut self, _: &[u8]) -> io::Result<usize> {
            if self.dead.load(std::sync::atomic::Ordering::SeqCst) {
                Err(io::Error::from(self.kind))
            } else {
                Ok(0) // full buffer: the queue stays parked
            }
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    impl Stream for Gated {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Gated {
                dead: Arc::clone(&self.dead),
                kind: self.kind,
                fin: Arc::clone(&self.fin),
            }))
        }
        fn shutdown_write(&self) -> io::Result<()> {
            self.fin.store(true, std::sync::atomic::Ordering::SeqCst);
            Ok(())
        }
    }

    fn gated_vmess(
        kind: io::ErrorKind,
    ) -> (
        VmessStream,
        Arc<std::sync::atomic::AtomicBool>,
        Arc<std::sync::atomic::AtomicBool>,
    ) {
        let dead = Arc::new(std::sync::atomic::AtomicBool::new(false));
        let fin = Arc::new(std::sync::atomic::AtomicBool::new(false));
        let keys = Keys {
            body_key: [1; 16],
            body_iv: [2; 16],
            resp_key: [3; 16],
            resp_iv: [4; 16],
            response_auth: 5,
        };
        let s = VmessStream::new(
            Box::new(Gated {
                dead: Arc::clone(&dead),
                kind,
                fin: Arc::clone(&fin),
            }),
            keys,
            Sec::AesGcm,
            true,
            false,
            false,
        )
        .expect("stream");
        (s, dead, fin)
    }

    /// A dead socket mid-shutdown is a fatal error, not backpressure: the old
    /// code swallowed it into WouldBlock and the relay retried a corpse
    /// forever. The queued ciphertext stays queued, the error surfaces as
    /// itself, and no FIN is claimed.
    #[test]
    fn shutdown_write_surfaces_a_dead_transport() {
        use std::sync::atomic::Ordering;
        for kind in [io::ErrorKind::BrokenPipe, io::ErrorKind::ConnectionReset] {
            let (mut s, dead, fin) = gated_vmess(kind);
            s.write_all(b"GET / HTTP/1.0\r\n\r\n").expect("queued");
            dead.store(true, Ordering::SeqCst);
            let e = s.shutdown_write().expect_err("a dead peer must fail");
            assert_eq!(
                e.kind(),
                kind,
                "the transport's own error must surface unchanged"
            );
            assert_ne!(
                e.kind(),
                io::ErrorKind::WouldBlock,
                "a fatal error relabelled backpressure is an infinite retry"
            );
            assert!(!fin.load(Ordering::SeqCst), "no FIN may be claimed");
        }
    }

    /// The two other branches of the same contract: a parked tail answers
    /// WouldBlock (the relay retries once the socket drains it), and a queue
    /// that drains reaches the real FIN on the transport.
    #[test]
    fn shutdown_write_reports_backpressure_only_while_a_tail_is_parked() {
        use std::sync::atomic::Ordering;
        let (mut s, _dead, fin) = gated_vmess(io::ErrorKind::BrokenPipe);
        s.write_all(b"data").expect("queued");
        let e = s.shutdown_write().expect_err("still queued");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
        assert!(!fin.load(Ordering::SeqCst));

        // A transport that takes everything drains the queue; shutdown then
        // reaches the real FIN.
        struct Drain {
            fin: Arc<std::sync::atomic::AtomicBool>,
        }
        impl Read for Drain {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for Drain {
            fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
                Ok(buf.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Drain {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Ok(Box::new(Drain {
                    fin: Arc::clone(&self.fin),
                }))
            }
            fn shutdown_write(&self) -> io::Result<()> {
                self.fin.store(true, Ordering::SeqCst);
                Ok(())
            }
        }
        let fin2 = Arc::new(std::sync::atomic::AtomicBool::new(false));
        let keys = Keys {
            body_key: [1; 16],
            body_iv: [2; 16],
            resp_key: [3; 16],
            resp_iv: [4; 16],
            response_auth: 5,
        };
        let mut s2 = VmessStream::new(
            Box::new(Drain {
                fin: Arc::clone(&fin2),
            }),
            keys,
            Sec::AesGcm,
            true,
            false,
            false,
        )
        .expect("stream");
        s2.write_all(b"data").expect("written");
        s2.shutdown_write().expect("clean FIN");
        assert!(fin2.load(Ordering::SeqCst));
    }

    /// A scriptable transport for the UoT channel: writes are recorded (or
    /// refused while `writable` is false), reads replay a script then answer
    /// WouldBlock — or EOF once `closed` is set. The test keeps a handle.
    #[derive(Default)]
    struct PipeState {
        written: Vec<u8>,
        reads: std::collections::VecDeque<Vec<u8>>,
        writable: bool,
        closed: bool,
    }

    struct Pipe {
        state: Arc<std::sync::Mutex<PipeState>>,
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

    /// A channel whose peer has already sent its two-byte response head
    /// (`version, addons-len 0`) followed by the scripted frames.
    fn uot_channel(reads: &[&[u8]]) -> (VlessUdp, Arc<std::sync::Mutex<PipeState>>) {
        let state = Arc::new(std::sync::Mutex::new(PipeState {
            written: Vec::new(),
            reads: reads.iter().map(|c| c.to_vec()).collect(),
            writable: true,
            closed: false,
        }));
        let chan = VlessUdp {
            stream: Box::new(VlessStream::new(Box::new(Pipe {
                state: Arc::clone(&state),
            }))),
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
        };
        (chan, state)
    }

    /// Each datagram is `[len(2)][payload]` — the UoT frame carries no
    /// address because the head already fixed the destination.
    #[test]
    fn uot_send_frames_length_then_payload() {
        let (mut chan, st) = uot_channel(&[]);
        chan.send(b"hello").expect("send");
        assert_eq!(
            st.lock().unwrap().written,
            &[0, 5, b'h', b'e', b'l', b'l', b'o'][..]
        );
    }

    /// The same backpressure contract every stream channel keeps: a full
    /// socket queues the frame (send reports success — the plaintext is
    /// already encoded and owned), the next send answers WouldBlock, and the
    /// queue drains in order once the socket takes bytes again.
    #[test]
    fn uot_a_busy_socket_queues_the_frame_instead_of_dropping_it() {
        let (mut chan, st) = uot_channel(&[]);
        st.lock().unwrap().writable = false;
        chan.send(b"one").expect("queued, not dropped");
        assert!(chan.wants_write());
        let e = chan.send(b"two").expect_err("the second send cannot queue");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);

        st.lock().unwrap().writable = true;
        chan.send(b"two").expect("first drains, second queues");
        assert_eq!(
            st.lock().unwrap().written,
            &[0, 3, b'o', b'n', b'e', 0, 3, b't', b'w', b'o'][..]
        );
        assert!(!chan.wants_write());
    }

    /// The response head is consumed before the first frame: `[0,0]` then
    /// `[len][payload]` yields exactly the payload, and a frame split across
    /// reads is backpressure, not corruption.
    #[test]
    fn uot_recv_strips_the_response_head_and_reassembles_frames() {
        let (mut chan, st) = uot_channel(&[&[0, 0, 0, 4, b'p'], &[b'i', b'n', b'g']]);
        let mut buf = [0u8; 64];
        // The first call drains head + first chunk + second chunk until the
        // frame is whole — one recv returns the payload.
        assert_eq!(chan.recv(&mut buf).expect("frame"), 4);
        assert_eq!(&buf[..4], b"ping");

        // A frame whose length alone has not fully arrived answers
        // WouldBlock and completes when the rest lands.
        st.lock().unwrap().reads.push_back(vec![0]);
        let e = chan.recv(&mut buf).expect_err("half a length byte");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
        st.lock()
            .unwrap()
            .reads
            .push_back(vec![3, b'a', b'b', b'c']);
        assert_eq!(chan.recv(&mut buf).unwrap(), 3);
        assert_eq!(&buf[..3], b"abc");
    }

    /// The channel closing ends the flow. Which error surfaces depends on
    /// where the close lands: before the response head it is the stream's own
    /// "peer closed" InvalidData; after the head it is the channel's
    /// UnexpectedEof — either way an Err, and the proxy flow tears down.
    #[test]
    fn uot_a_closed_channel_is_an_error_not_a_retry() {
        let (mut chan, st) = uot_channel(&[]);
        st.lock().unwrap().closed = true;
        let mut buf = [0u8; 16];
        let e = chan.recv(&mut buf).expect_err("closed before the head");
        assert_eq!(e.kind(), io::ErrorKind::InvalidData);

        let (mut chan, st) = uot_channel(&[&[0, 0]]);
        assert_eq!(
            chan.recv(&mut buf)
                .expect_err("only the head arrived")
                .kind(),
            io::ErrorKind::WouldBlock
        );
        st.lock().unwrap().closed = true;
        let e = chan.recv(&mut buf).expect_err("closed after the head");
        assert_eq!(e.kind(), io::ErrorKind::UnexpectedEof);
    }

    // ---- xudp (`VlessXudp`, `backendXUDPPacketWithBuffer`) ------------

    /// A `VlessXudp` on a scripted pipe; the wrapped `VlessStream` strips
    /// the `[0,0]` response head the same way the live path does.
    fn xudp_channel(reads: &[&[u8]]) -> (VlessXudp, Arc<std::sync::Mutex<PipeState>>) {
        let state = Arc::new(std::sync::Mutex::new(PipeState {
            written: Vec::new(),
            reads: reads.iter().map(|c| c.to_vec()).collect(),
            writable: true,
            closed: false,
        }));
        let chan = VlessXudp::new(
            Box::new(VlessStream::new(Box::new(Pipe {
                state: Arc::clone(&state),
            }))),
            "1.2.3.4:80",
        )
        .expect("xudp channel");
        (chan, state)
    }

    /// `backendXUDPPacketWithBuffer`: the first send carries status 1 and the
    /// 8-byte globalId; steady sends drop it and report status 2. The meta
    /// length counts the whole meta region — `00 00` id included
    /// (`v13 + 3`, i.e. 5 + addr + optional globalId).
    #[test]
    fn xudp_first_packet_carries_the_global_id_later_ones_do_not() {
        let (mut chan, st) = xudp_channel(&[]);
        chan.send(b"hi").expect("first");
        let first = st.lock().unwrap().written.clone();
        // [metaLen][00 00 01 01 02][port+atype+addr][globalId:8][len][hi]
        let addr = [0, 80, 1, 1, 2, 3, 4]; // 1.2.3.4:80 = [port][atype][v4]
        let meta = 5 + addr.len() + 8;
        assert_eq!(first.len(), 2 + meta + 2 + 2);
        assert_eq!(&first[..2], &[0, meta as u8][..]);
        assert_eq!(&first[2..7], &[0, 0, 1, 1, 2][..]);
        assert_eq!(&first[7..7 + addr.len()], &addr[..]);
        let gid = 7 + addr.len();
        assert_ne!(&first[gid..gid + 8], &[0; 8][..]);
        let off = gid + 8;
        assert_eq!(&first[off..off + 4], &[0, 2, b'h', b'i'][..]);

        st.lock().unwrap().written.clear();
        chan.send(b"yo").expect("steady");
        let next = st.lock().unwrap().written.clone();
        let meta2 = 5 + addr.len();
        assert_eq!(next.len(), 2 + meta2 + 2 + 2);
        assert_eq!(&next[..2], &[0, meta2 as u8][..]);
        assert_eq!(&next[2..5], &[0, 0, 2][..]); // status 2
        assert_eq!(&next[7..7 + addr.len()], &addr[..]);
        let off2 = 2 + meta2;
        assert_eq!(&next[off2..off2 + 4], &[0, 2, b'y', b'o'][..]);
    }

    /// One whole packet reassembled across arbitrary read splits: the meta
    /// region (`metaLen` bytes, id prefix included) is skipped whole, then
    /// `[len][data]`.
    #[test]
    fn xudp_recv_skips_meta_and_reassembles_split_packets() {
        // inbound status-2 packet to the same endpoint, payload "ping"
        let pkt = [
            &[0, 12][..],
            &[0, 0, 2, 1, 2][..],
            &[0, 80, 1, 1, 2, 3, 4][..],
            &[0, 4][..],
            b"ping".as_ref(),
        ]
        .concat();
        let head = [0, 0]; // vless response head consumed by the stream wrap
        let wire = [&head[..], &pkt[..]].concat();
        // split mid-meta and mid-payload to prove the state machine reassembles
        let (mut chan, _st) = xudp_channel(&[&wire[..7], &wire[7..13], &wire[13..]]);
        let mut buf = [0u8; 64];
        assert_eq!(chan.recv(&mut buf).expect("packet"), 4);
        assert_eq!(&buf[..4], b"ping");
    }

    /// `parseXUDPBuffer` rejects metaLength > 0x200 — a parse failure kills
    /// the channel rather than buffering forever.
    #[test]
    fn xudp_oversized_meta_is_a_parse_failure() {
        let (mut chan, _st) = xudp_channel(&[&[0, 0, 2, 1][..]]);
        // vless head [0,0], then metaLen = 0x0201
        let mut buf = [0u8; 16];
        assert_eq!(
            chan.recv(&mut buf).expect_err("oversized meta").kind(),
            io::ErrorKind::InvalidData
        );
    }

    /// `0x80000`: `udp=2` wraps `[atype][addr][port]` per packet for a
    /// non-vless Vmess backend regardless of cipher (`flags & 0x40` marks
    /// the vless type, not the cipher), and the head names the v2fly
    /// packet-addr sentinel instead of the real endpoint.
    #[test]
    fn vmess_zero_wraps_each_packet_in_the_endpoint() {
        let mut srv = node("Vmess");
        srv.method = "zero".into();
        srv.udp = 2;
        assert_eq!(
            vmess_udp_addr(&srv, "1.2.3.4:80").unwrap(),
            vec![1, 1, 2, 3, 4, 0, 80]
        );
        srv.method = "aes-128-gcm".into();
        assert_eq!(
            vmess_udp_addr(&srv, "1.2.3.4:80").unwrap(),
            vec![1, 1, 2, 3, 4, 0, 80]
        );
        assert_eq!(
            udp_head_target(&srv, "1.2.3.4", 80),
            "sp.packet-addr.v2fly.arpa:0"
        );
        srv.udp = 3;
        assert_eq!(vmess_udp_addr(&srv, "1.2.3.4:80").unwrap().len(), 0);
        assert_eq!(udp_head_target(&srv, "1.2.3.4", 80), "1.2.3.4:80");
    }

    // ---- VLESS Encryption (`EncVlessStream`) -------------------------

    /// In-memory duplex for the enc arm: `out` captures bytes the
    /// transport would carry, `inq` feeds inbound wire on `read`.
    #[derive(Default)]
    struct Cap {
        out: Vec<u8>,
        inq: std::collections::VecDeque<u8>,
        closed: bool,
    }

    struct CapStream(Arc<Mutex<Cap>>);

    impl Read for CapStream {
        fn read(&mut self, b: &mut [u8]) -> io::Result<usize> {
            let mut c = self.0.lock().unwrap();
            if c.closed && c.inq.is_empty() {
                return Ok(0);
            }
            let n = b.len().min(c.inq.len());
            for i in 0..n {
                b[i] = c.inq.pop_front().unwrap();
            }
            Ok(n)
        }
    }

    impl Write for CapStream {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            self.0.lock().unwrap().out.extend_from_slice(b);
            Ok(b.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    impl Stream for CapStream {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(CapStream(Arc::clone(&self.0))))
        }
    }

    /// The full enc arm: `new_with_vs` drives `write_handshake` (head
    /// inside the tunnel), `write` frames the body through ENC, and the
    /// inbound arm strips the response head — all against the same
    /// server-mirror `EncSession` the stream tests use.
    #[test]
    fn enc_stream_roundtrips_head_body_and_reply() {
        use crate::vless::request_head;
        use crate::vless_enc::session_tests::{b64_key, server_open_flight};
        use crate::vless_enc::{build_client_flight, x25519_keypair, EncCtx, EncSession};
        use crate::vless_stream::{EncEngine, VlessStream as EncStream};
        use crate::vmess::CMD_TCP;

        const UUID: [u8; 16] = [7u8; 16];
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = EncCtx::parse(&format!(
            "mlkem768x25519plus.native.1rtt.{}",
            b64_key(&srv_pub)
        ))
        .unwrap()
        .unwrap();
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let (swire, sw, sr, keymat, _siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);

        let mut vs = EncStream::new();
        vs.set_client(true);
        vs.set_vless_enable(true);
        vs.set_direct_ciphertext(true);
        vs.attach_engine(EncEngine::new(ctx.clone(), flight, true).unwrap());
        assert_eq!(vs.handshake(), 0);
        let fw = vs.get_ciphertext().to_vec();
        vs.consume_ciphertext(fw.len());
        assert_eq!(vs.feed_network(&swire), swire.len() as i64);
        assert!(vs.is_enc_finished());

        let cap = Arc::new(Mutex::new(Cap::default()));
        let inner = Box::new(CapStream(Arc::clone(&cap)));
        let head = request_head(&UUID, CMD_TCP, "example.com:443", 0).unwrap();
        let mut s = EncVlessStream::new_with_vs(inner, vs, &head).unwrap();

        // Ctor pushed the head through the tunnel — the mirror
        // session must decrypt it as plain records.
        let mut srv = EncSession {
            write_aead: sw,
            read_aead: Some(sr),
            keymat,
            aes_hardware: true,
            write_ctr: None,
            read_ctr: None,
            hdr: [0; 5],
            hdr_have: 0,
            expect: -1,
            ct: Vec::new(),
            pending: Vec::new(),
            seed_left: 0,
            seed: [0; 16],
            alert_once: false,
            done: false,
            tail_stage: 3,
            tail_ticket: None,
        };
        let wire = std::mem::take(&mut cap.lock().unwrap().out);
        assert_eq!(srv.feed(&wire).unwrap().concat(), head);

        // Body write → records on the capture → server decrypts.
        s.write_all(b"enc-body").unwrap();
        let wire = std::mem::take(&mut cap.lock().unwrap().out);
        assert_eq!(srv.feed(&wire).unwrap().concat(), b"enc-body");

        // Reply: [rsp head][payload] from the server, injected into the
        // transport — `read` surfaces only the payload.
        let mut rsp = vec![0u8, 0u8];
        rsp.extend_from_slice(b"enc-pong");
        let wire = srv.encode_write(&rsp).unwrap();
        cap.lock().unwrap().inq.extend(wire);
        let mut buf = [0u8; 64];
        let n = s.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"enc-pong");
    }

    /// `sessionWithServer:`'s pick predicate — every entry that is dead,
    /// idle-expired (the non-pool `_idleTimeout = 10s` kill emulated
    /// lazily) or `isFull` is removed from the group; the first survivor
    /// is the pick. Non-pool mode has no `minIdleSession` keep.
    #[test]
    fn mux_pick_evicts_dead_idle_and_full() {
        use std::sync::atomic::{AtomicBool, Ordering};
        struct S {
            usable: bool,
            empty: bool,
            expired: bool,
            full: bool,
            opened: AtomicBool,
        }
        impl S {
            fn s(usable: bool, empty: bool, expired: bool, full: bool) -> S {
                S {
                    usable,
                    empty,
                    expired,
                    full,
                    opened: AtomicBool::new(false),
                }
            }
        }
        impl SessionPool for S {
            fn usable(&self) -> bool {
                self.usable
            }
            fn stream_count(&self) -> usize {
                usize::from(!self.empty)
            }
            fn idle_expired(&self, _t: std::time::Duration) -> bool {
                self.empty && self.expired
            }
            fn is_full(&self) -> bool {
                self.full
            }
        }
        let dead = Arc::new(S::s(false, true, false, false));
        let idle = Arc::new(S::s(true, true, true, false));
        let full = Arc::new(S::s(true, false, false, true));
        let good = Arc::new(S::s(true, false, false, false));
        let spare = Arc::new(S::s(true, true, false, false));
        let mut pool: Vec<Arc<S>> = vec![
            dead.clone(),
            idle.clone(),
            full.clone(),
            good.clone(),
            spare.clone(),
        ];
        let pick = mux_pick(&mut pool, std::time::Duration::from_secs(10)).unwrap();
        assert!(Arc::ptr_eq(&pick, &good));
        let remaining: Vec<bool> = pool
            .iter()
            .map(|s| Arc::ptr_eq(s, &good) || Arc::ptr_eq(s, &spare))
            .collect();
        assert_eq!(pool.len(), 2);
        assert!(remaining.iter().all(|x| *x));
        // `markSessionActive` rides `open` — the pool only hands back refs.
        good.opened.store(true, Ordering::SeqCst);
        let _ = Ordering::SeqCst;
    }

    /// `initWithServer:manager:` — the keepalive triple applies to the
    /// AnyTLS/Snell pool groups; every other mux kind keeps
    /// `idleSessionTimeout = 0` and its empties fall to the per-session
    /// `_idleTimeout = 10` kill.
    #[test]
    fn mux_idle_timeout_is_kind_gated() {
        let mut srv = node("Vmess");
        srv.keepalive = 300;
        assert_eq!(mux_idle_timeout(&srv), std::time::Duration::from_secs(10));
        srv.kind = "Snell".into();
        srv.keepalive = 30;
        assert_eq!(mux_idle_timeout(&srv), std::time::Duration::from_secs(30));
        // `timeout < 5` → the clamped check interval `15 + arc4random(15)`.
        srv.keepalive = 0;
        let t = mux_idle_timeout(&srv).as_secs();
        assert!((15..30).contains(&t));
    }
}
