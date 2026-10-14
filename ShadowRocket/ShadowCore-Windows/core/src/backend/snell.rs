//! A6: the Snell backend — `DLWSnellBackend`'s single-stream paths.
//!
//! Versions 1–3 carry the handshake and payload inside a Shadowsocks AEAD
//! stream (`wa_shadowsocks_crypto_s`), so this file reuses `ss.rs`'s stream
//! and only differs in the head that rides first. Versions 4/5 use the
//! AES-128-GCM record layer from `snell.rs` (argon2id key, spliced pad on the
//! first record, 16 KB chunks). UDP is the same stream with `cmd = 6` and
//! `[0x01][addr][payload]` per packet — the original's non-QUIC datagram
//! transport is TCP underneath.
//!
//! v6 `v6Mode` coverage is complete: `shaped` (psk-seeded prefix/pad
//! distributions, IV scatter, pad↔payload mixing), `unshaped` (pad-0
//! records) and `unsafe-raw` (plaintext records) are all wired, as are the
//! cmd-5 session streams and the LABEL_29 obfs — `http` (flag 4, GET-body
//! wrap) and `tls` (flag 8, ClientHello disguise) on the v1–v5 legacy
//! paths, with selfTLS (`server.tls`/`obfs=wss|ssl`) wrapping the socket
//! underneath everywhere, the `usesQUICProxy` UDP channel — a plain
//! UDP socket to the server whose first datagram is a sealed v5 bind
//! record and whose remaining traffic rides raw (`flags & 0x80`) — and
//! `obfs=quic`, the `isSingleQuic` chain socket: `DLWQuicSocket`, QUIC v1
//! with one bidirectional stream carrying the snell bytes unchanged.

use super::{Backend, Datagrams, Server};
use crate::backend::ss::RecordStream;
use crate::cipher::{self, ss};
use crate::io_util::Stream;
use crate::snell;
use crate::tls;
use std::io::{self, Read, Write};
use std::net::{TcpStream, UdpSocket};
use std::sync::{Arc, Mutex};

struct Snell {
    /// The full node — `httpRequstWrap`/`randomHost` need the obfs knobs
    /// (path, headers, random_hosts, peer), not just the dial fields.
    srv: Server,
    host: String,
    port: u16,
    /// `finalHost:finalPort` — fresh port pick per connect.
    dial: super::DialAddr,
    /// `server.proto` intValue, 1..=5 supported (0 means 1).
    version: u8,
    /// The pre-shared key — `password` in the node description.
    psk: String,
    /// v1–3 cipher id, same table Shadowsocks uses.
    method: String,
    /// `server.udp`; 2 with v5 + a QUIC sniff makes the original pick QUIC.
    udp_mode: u8,
    /// `v6Mode`: 0 shaped, 1 unshaped, 2 unsafe-raw. Only meaningful for v6.
    v6mode: u8,
    /// `reuse=true` on the node — `server.mux`, which gates session streams
    /// on v4–v6. v2 is a session stream regardless.
    mux: bool,
    /// TLS session transport — `supportsBackendTLS` (`obfs=wss|ssl`, or an
    /// explicit `tls` flag). Pinned-cert only, same as Trojan/SSocks5.
    tls: Option<String>,
    /// `DLWMuxSessionGroup` for this node — `isPoolMode`: reuse the first
    /// non-full session, open another conn when every session has a member.
    mux_sessions: Mutex<Vec<Arc<SnellMuxSession>>>,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // handshake then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Snell needs a host and a port".into());
    }
    if srv.password.is_empty() {
        return Err("Snell needs a psk (password field)".into());
    }
    // `-[DLWSnellBackend backendConnectWithHost:]` reads
    // `[server proto] intValue` — the reader copies `version=` into
    // `proto`; `0`→1, `>6` fails.
    let version = if !srv.proto.is_empty() {
        crate::backend::ns_int_value(&srv.proto).clamp(0, u8::MAX as i64) as u8
    } else {
        srv.version
    };
    let version = if version == 0 { 1 } else { version };
    if version > 6 {
        return Err(format!("snell version {version} is above the known range"));
    }
    let mut v6mode = 0u8;
    if version == 6 {
        match snell::v6_mode(&srv.mode) {
            None => {
                return Err(format!("snell v6: unknown v6Mode {:?}", srv.mode));
            }
            Some(m) => v6mode = m,
        }
    }
    // `supportsBackendTLS`: selfTLS covers `obfs=wss|ssl`; `quic` is the
    // `isSingleQuic` chain socket (`DLWQuicSocket`) whose TLS lives inside
    // QUIC itself. pluginTLS covers shadow-tls/quic-route/wss-route.
    // `obfs=http|tls` are the simple-obfs buffer wraps — flag 4/8 in
    // `backendConnectWithHost`'s LABEL_29, reached only on the v1–v5 legacy
    // (non-session, non-quic) path; v6 and session nodes run unwrapped even
    // when obfs is set, which is the original's own silent behavior.
    let wants_tls = srv.tls || matches!(srv.obfs.as_str(), "wss" | "ssl");
    match srv.obfs.as_str() {
        "" | "wss" | "ssl" | "http" | "tls" | "quic" | "h2" | "grpc" => {}
        _ => {
            return Err(format!(
                "snell obfs {:?} is not one of the names its table knows \
                 (http, tls, wss, ssl, quic, h2, grpc)",
                srv.obfs
            ));
        }
    }
    // `obfs=quic` carries TLS inside the QUIC transport (`backendTlsSettings`
    // feeds `DLWQuicSocket` directly) — the selfTLS wrap does not apply.
    let tls = if wants_tls && srv.obfs != "quic" {
        Some(if srv.sni.is_empty() {
            srv.host.clone()
        } else {
            srv.sni.clone()
        })
    } else {
        None
    };
    let method = if version <= 3 {
        if srv.method.is_empty() {
            "aes-256-gcm".to_string()
        } else {
            srv.method.clone()
        }
    } else {
        String::new()
    };
    Ok(Box::new(Snell {
        srv: srv.clone(),
        host: srv.host.clone(),
        port: srv.port,
        dial: srv.dial_addr(),
        version,
        psk: srv.password.clone(),
        method,
        udp_mode: srv.udp,
        v6mode,
        mux: srv.mux,
        tls,
        mux_sessions: Mutex::new(Vec::new()),
        h2_pool: crate::backend::H2Pool::new(srv),
    }))
}

impl Snell {
    /// `usesSessionCrypto` — `supportsMux && version ∈ {2,4,5,6}` on a
    /// standalone (non-mux, non-datagram) connection, which is what this
    /// backend object models. `supports_mux` is the binary's exact gate:
    /// Snell v2 always; v4–v6 only with `reuse`; v1/v3 plus the obfs/plugin
    /// overrides (`mkcp`/`quic`/`xhttp`/`h2`/`grpc`, plugin mux) the type
    /// list adds.
    fn uses_session_crypto(&self) -> bool {
        self.srv.supports_mux() && matches!(self.version, 2 | 4 | 5 | 6)
    }

    /// `connectCommand`: 5 when `usesSessionCrypto` or version==2, else 1.
    fn connect_command(&self) -> u8 {
        if self.uses_session_crypto() || self.version == 2 {
            snell::CMD_CONNECT_SESSION
        } else {
            snell::CMD_CONNECT
        }
    }

    fn tcp(&self) -> io::Result<TcpStream> {
        let t = crate::chain_proxy::connect_server(&self.srv)?;
        Ok(t)
    }

    /// `backendConnectWithHost`'s LABEL_29 is reached only when the legacy
    /// encryptor initialized — v1–v5 without session crypto and without the
    /// QUIC proxy. v6, `usesSessionCrypto`, and `usesQUICProxy` return
    /// before it, so an obfs name on those nodes runs unwrapped — the
    /// original's own (silent) behavior, cloned here.
    fn legacy_obfs(&self) -> bool {
        !self.uses_session_crypto() && self.version <= 5
    }

    /// `DLWChainSocket` before LABEL_29 — the plain/selfTLS TCP, or for
    /// `obfs=quic` the `DLWQuicSocket` transport (`isSingleQuic` sets the
    /// chain socket type 4). QUIC carries its own TLS, so selfTLS does not
    /// apply on it.
    fn base_transport(&self) -> io::Result<Box<dyn Stream>> {
        self.base_transport_over(None)
    }

    /// `base_transport` parameterised on the transport — `dial_over` hands
    /// in the forward hop's pipe. A chained exit arrives with TLS already
    /// spoken by the wrap, so the `self.tls` stage is skipped; `obfs=quic`
    /// has no datagram transport to ride and degrades to the plain pipe.
    fn base_transport_over(&self, over: Option<Box<dyn Stream>>) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`, so
        // selfTLS and the LABEL_29 wraps never run: the session owns the
        // TCP+TLS connect directly, or the chain leg's pipe re-parents into
        // it (`-[DLWChainSocket switchToHTTP2]`).
        if self.srv.supports_http2() {
            let sess = match over {
                Some(t) => self.h2_pool.attach(t, &self.srv)?,
                None => self.h2_pool.conn(&self.srv)?,
            };
            return Ok(Box::new(sess.open()?));
        }
        if self.srv.obfs == "quic" && over.is_none() {
            return self.quic_transport();
        }
        let chained = over.is_some();
        let io: Box<dyn Stream> = match over {
            Some(t) => t,
            None => {
                let tcp = self.tcp()?;
                self.srv.shadow_tls_over(tcp)?
            }
        };
        Ok(match &self.tls {
            Some(sni) if !chained => {
                let roots = std::sync::Arc::new(tls::public_roots());
                Box::new(tls::connect_over_resolved(
                    io,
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
            _ => io,
        })
    }

    /// `-[DLWQuicSocket setupQuicConnection]`: QUIC v1 over UDP to the node,
    /// one bidirectional stream carrying the snell bytes unchanged. The TLS
    /// settings come from `backendTlsSettings` — `sni` (else the server
    /// host) as the peer name, `hpkp`/`pinSHA256` or `allow_insecure`
    /// for verification, and `alpns` else the `hq-29`/`h2` defaults.
    fn quic_transport(&self) -> io::Result<Box<dyn Stream>> {
        let remote = crate::dns_tunnel::resolve_udp_dial(self.dial.host(), self.dial.port())
            .map_err(|_| {
                io::Error::new(
                    io::ErrorKind::NotFound,
                    format!("snell: cannot resolve {}:{}", self.host, self.port),
                )
            })?;
        let mut cfg = if self.srv.allow_insecure {
            tls::insecure_config()
        } else if let Some(pin) = self.srv.pin_sha256() {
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
        // `DLWQuicSocket::setupQuicConnection` — the settings' ALPN key
        // carries `server.alpns` (charset split) when non-empty; absent
        // or empty (an all-separator `alpn=` parses to nothing) → the
        // `05 hq-29 02 h2` literal.
        let alpns = self.srv.alpns();
        cfg.alpn_protocols = if alpns.is_empty() {
            vec![b"hq-29".to_vec(), b"h2".to_vec()]
        } else {
            alpns
        };
        let sni = if self.srv.sni.is_empty() {
            self.host.as_str()
        } else {
            self.srv.sni.as_str()
        };
        Ok(Box::new(crate::quic::QuicStream::new(
            remote,
            sni,
            Arc::new(cfg),
            crate::quic::transport_config_quicsocket(self.srv.keepalive, &self.srv.proto),
        )?))
    }

    /// The transport the record/handshake layers sit on. selfTLS
    /// (`server.tls`, or `obfs=wss|ssl` per `supportsSelfTLS`) is the
    /// socket layer — real TLS on the TCP before any write flag applies —
    /// and LABEL_29 then wraps the writes: `obfs=http`→flag 4 (`HttpWrap`;
    /// Snell is not the VMess class, so the response accepts only
    /// 101/200), `obfs=tls`→flag 8 (`TlsObfs` over `randomHost`).
    fn obfs_transport(&self) -> io::Result<Box<dyn Stream>> {
        self.obfs_transport_over(None)
    }

    fn obfs_transport_over(&self, over: Option<Box<dyn Stream>>) -> io::Result<Box<dyn Stream>> {
        let mut io = self.base_transport_over(over)?;
        if self.legacy_obfs() {
            io = match self.srv.obfs.as_str() {
                "http" => Box::new(super::obfs::HttpWrap::new(io, &self.srv, false, false)),
                "tls" => Box::new(super::obfs::TlsObfs::new(
                    io,
                    super::obfs::random_host(&self.srv),
                )),
                _ => io,
            };
        }
        Ok(io)
    }

    /// The v1–3 connect: a Shadowsocks stream whose first plaintext is the
    /// snell handshake rather than an SS address header.
    fn dial13(&self, head: &[u8], over: Option<Box<dyn Stream>>) -> io::Result<Box<dyn Stream>> {
        let key_len = cipher::key_len_for(&self.method).ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::InvalidInput,
                format!("unsupported snell method {:?}", self.method),
            )
        })?;
        // The same SS record layer on the connect transport — `RecordStream`
        // is `SsStream`'s sides unchanged, so bare TCP, selfTLS, and the
        // LABEL_29 wraps all carry identical wire bytes.
        let mut inner: Box<dyn Stream> = Box::new(RecordStream::over(
            self.obfs_transport_over(over)?,
            super::ss::Params {
                master: ss::evp_bytes_to_key(self.psk.as_bytes(), key_len),
                method: self.method.clone(),
                key_len,
                salt_len: key_len,
                cap: ss::MAX_CHUNK,
                read_cap: ss::MAX_CHUNK,
                subkey: super::ss::Subkey::Ss,
                s2022: None,
                len_width: 2,
                prefix: None,
            },
        )?);
        inner.write_all(head)?;
        inner.flush()?;
        Ok(Box::new(Snell13 {
            inner,
            status_seen: false,
        }))
    }

    /// The session transport: plain TCP, pinned-cert TLS when the node
    /// says `obfs=wss|ssl`/`tls`, or the QUIC stream for `obfs=quic` — the
    /// chain socket is `isSingleQuic`-driven for every connect command.
    fn transport(&self) -> io::Result<Box<dyn Stream>> {
        self.base_transport_over(None)
    }

    fn transport_over(&self, over: Option<Box<dyn Stream>>) -> io::Result<Box<dyn Stream>> {
        self.base_transport_over(over)
    }

    /// The session connect (`cmd 5`): the handshake is plaintext inside the
    /// transport, the one-byte status reply still applies, then the stream
    /// passes through untouched — the session's crypto lives in TLS, not
    /// the record layer.
    fn dial_session(&self, head: &[u8], over: Option<Box<dyn Stream>>) -> io::Result<SnellSession> {
        let mut s = self.transport_over(over)?;
        s.write_all(head)?;
        Ok(SnellSession::new(s))
    }

    /// The v4/v5 connect: seal the handshake into the first records, blocking
    /// until it is on the wire like every other backend's dial.
    fn dial45(&self, head: &[u8], over: Option<Box<dyn Stream>>) -> io::Result<Snell45> {
        self.dial45_with(
            head,
            snell::RecSealer::V45(snell::V45Sealer::client(self.psk.as_bytes())?),
            snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
            over,
        )
    }

    /// The v6 `shaped` connect: the seeded-distribution record layer —
    /// prefix/pad sizes, IV scatter and pad↔payload mixing all psk-derived.
    fn dial60(&self, head: &[u8], over: Option<Box<dyn Stream>>) -> io::Result<Snell45> {
        self.dial45_with(
            head,
            snell::RecSealer::V60(snell::V60Sealer::client(self.psk.as_bytes())?),
            snell::RecOpener::V60(snell::V60Opener::client(self.psk.as_bytes())?),
            over,
        )
    }

    /// The v6 `unshaped` connect uses the identical record layer, only the
    /// first record's pad field is zero — so this is `dial45` with the
    /// caller's codec pair.
    fn dial45_with(
        &self,
        head: &[u8],
        sealer: snell::RecSealer,
        opener: snell::RecOpener,
        over: Option<Box<dyn Stream>>,
    ) -> io::Result<Snell45> {
        let io = self.obfs_transport_over(over)?;
        let s = Snell45::new(io, sealer, opener);
        let mut sealed = Vec::new();
        s.w.lock()
            .expect("write side")
            .sealer
            .seal(&mut sealed, head, false)?;
        s.tcp.lock().expect("transport").write_all(&sealed)?;
        Ok(s)
    }

    /// The v6 `unsafe-raw` connect: `04 00 00 pad:2 len:2` + plaintext —
    /// no IV, no key schedule, FIN is the same empty record unsigned.
    /// selfTLS still wraps the socket; LABEL_29 does not apply to v6.
    fn dial6(&self, head: &[u8], over: Option<Box<dyn Stream>>) -> io::Result<Snell6> {
        let s = Snell6::new(self.obfs_transport_over(over)?);
        let mut head_wire = Vec::new();
        snell::seal_v6_raw(&mut head_wire, head, false)?;
        s.tcp.lock().expect("transport").write_all(&head_wire)?;
        Ok(s)
    }
}

impl Snell {
    /// `-[DLWMuxSessionGroup sessionWithServer:]` — Snell is `isPoolMode`:
    /// iterate the map head→tail reaping dead sessions, and let the FIRST
    /// live session decide — `isFull` (any member present) dials another
    /// conn, idle reuses it. `addSession` tail-inserts. The whole pick and
    /// the member attach run under the pool lock, the same serialization
    /// the group's dispatch queue gives the original.
    fn mux_session(&self, host: &str, port: u16) -> io::Result<SnellMuxStream> {
        let mut pool = self.mux_sessions.lock().unwrap();
        while !pool.is_empty() {
            if !pool[0].usable() {
                pool.remove(0);
                continue;
            }
            if pool[0].is_full() {
                break;
            }
            return pool[0].open(host, port);
        }
        let s = SnellMuxSession::connect(self)?;
        let stream = s.open(host, port)?;
        pool.push(s);
        Ok(stream)
    }
}

impl Backend for Snell {
    fn name(&self) -> &str {
        "Snell"
    }

    /// `setServer:` socket dispatch — `isSingleQuic` wins over mux
    /// (`obfs=quic` conns each ride their own QUIC stream), then
    /// `supportsMux` picks the type-2 mux socket whose `sessionClass`
    /// for Snell is `DLWSnellSession`, never mux.cool.
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(None, target)
    }

    /// The chain leg — same connect-command dispatch over the forward
    /// hop's pipe. Mux pools are not shared across a forwarded transport,
    /// so a mux-eligible exit runs its own single conn.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(Some(transport), target)
    }
}

impl Snell {
    fn dial_inner(
        &self,
        over: Option<Box<dyn Stream>>,
        target: &str,
    ) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidInput, "want host:port"))?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;
        let host = host.trim_matches(|c| c == '[' || c == ']');
        // `sessionClass` ranks `supportsHTTP2` above `Snell` — a promoted /
        // `obfs=h2` node's multiplexing is the `DLWHTTP2Session` pool; the
        // native SnellSession mux arm is skipped, but `usesSessionCrypto`
        // (which `supportsMux` still feeds via the h2 obfs names) keeps the
        // cmd-5 handshake and session crypto running *on* the member.
        if over.is_none()
            && self.srv.supports_mux()
            && !self.srv.is_single_quic()
            && !self.srv.supports_http2()
        {
            return Ok(Box::new(self.mux_session(host, port)?));
        }
        let head = snell::handshake(self.connect_command(), host, port)?;
        if self.uses_session_crypto() {
            return Ok(Box::new(self.dial_session(&head, over)?));
        }
        if self.version <= 3 {
            self.dial13(&head, over)
        } else if self.version == 6 {
            match self.v6mode {
                0 => Ok(Box::new(self.dial60(&head, over)?)),
                1 => Ok(Box::new(self.dial45_with(
                    &head,
                    snell::RecSealer::V45(snell::V45Sealer::client_unpadded(self.psk.as_bytes())?),
                    snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
                    over,
                )?)),
                _ => Ok(Box::new(self.dial6(&head, over)?)),
            }
        } else {
            // Snell45 consumes the status byte itself on the read side; the
            // Snell13 wrapper only belongs on the Shadowsocks inner stream.
            Ok(Box::new(self.dial45(&head, over)?))
        }
    }

    fn udp_capable(&self) -> bool {
        self.version >= 3
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        atyp: u8,
        quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        if self.version < 3 {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                "snell udp needs version >= 3",
            ));
        }
        // `-[DLWSnellBackend usesQUICProxy]`: `!mux && isDatagram &&
        // quicMatched && server.udp==2 && version==5 && (obfs empty|"none")`.
        // `usesUDPTransport` runs that channel over a plain UDP socket to
        // the server (`DLWTcpRelaySocket` → `DLWUdpSocket`), not the
        // TCP-backed datagram path below.
        if quic_matched
            && self.udp_mode == 2
            && self.version == 5
            && !self.mux
            && matches!(self.srv.obfs.as_str(), "" | "none")
        {
            return Ok(Box::new(SnellQuicUdp::connect(
                self.dial.host(),
                self.dial.port(),
                &self.psk,
                host,
                port,
            )?));
        }
        let addr = snell::udp_addr(host, port, atyp)?;
        let head = snell::handshake_udp();
        if self.version <= 3 {
            let inner = self.dial13(&head, None)?;
            Ok(Box::new(Snell13Udp {
                inner,
                addr,
                pending: std::collections::VecDeque::new(),
            }))
        } else if self.version == 6 {
            match self.v6mode {
                0 | 1 => {
                    let s = if self.v6mode == 0 {
                        self.dial60(&head, None)?
                    } else {
                        self.dial45_with(
                            &head,
                            snell::RecSealer::V45(snell::V45Sealer::client_unpadded(
                                self.psk.as_bytes(),
                            )?),
                            snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
                            None,
                        )?
                    };
                    s.tcp.lock().expect("transport").set_nonblocking(true)?;
                    Ok(Box::new(Snell45Udp {
                        tcp: s.tcp,
                        w: s.w,
                        r: s.r,
                        addr,
                        status_seen: false,
                    }))
                }
                _ => {
                    let s = self.dial6(&head, None)?;
                    s.tcp.lock().expect("transport").set_nonblocking(true)?;
                    Ok(Box::new(Snell6Udp {
                        tcp: s.tcp,
                        w: Arc::clone(&s.w),
                        r: Arc::clone(&s.r),
                        addr,
                        status_seen: false,
                    }))
                }
            }
        } else {
            let s = self.dial45(&head, None)?;
            s.tcp.lock().expect("transport").set_nonblocking(true)?;
            Ok(Box::new(Snell45Udp {
                tcp: s.tcp,
                w: s.w,
                r: s.r,
                addr,
                status_seen: false,
            }))
        }
    }

    /// `socketWithServer:`'s `supportsRelay` arm — `udp && supportsUdp` is
    /// `DLWTcpRelaySocket`: the association handshake rides the forward
    /// hop's pipe (`over` threads into every dial variant). The v5
    /// `usesUDPTransport` arm stays on its own UDP socket — a chained TCP
    /// pipe cannot carry its QUIC datagrams, matching the binary where that
    /// channel bypasses the chain too.
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        atyp: u8,
        quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        if self.version < 3 {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                "snell udp needs version >= 3",
            ));
        }
        if quic_matched
            && self.udp_mode == 2
            && self.version == 5
            && !self.mux
            && matches!(self.srv.obfs.as_str(), "" | "none")
        {
            return Ok(Box::new(SnellQuicUdp::connect(
                self.dial.host(),
                self.dial.port(),
                &self.psk,
                host,
                port,
            )?));
        }
        let addr = snell::udp_addr(host, port, atyp)?;
        let head = snell::handshake_udp();
        let over = Some(transport);
        if self.version <= 3 {
            let inner = self.dial13(&head, over)?;
            Ok(Box::new(Snell13Udp {
                inner,
                addr,
                pending: std::collections::VecDeque::new(),
            }))
        } else if self.version == 6 {
            match self.v6mode {
                0 | 1 => {
                    let s = if self.v6mode == 0 {
                        self.dial60(&head, over)?
                    } else {
                        self.dial45_with(
                            &head,
                            snell::RecSealer::V45(snell::V45Sealer::client_unpadded(
                                self.psk.as_bytes(),
                            )?),
                            snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
                            over,
                        )?
                    };
                    s.tcp.lock().expect("transport").set_nonblocking(true)?;
                    Ok(Box::new(Snell45Udp {
                        tcp: s.tcp,
                        w: s.w,
                        r: s.r,
                        addr,
                        status_seen: false,
                    }))
                }
                _ => {
                    let s = self.dial6(&head, over)?;
                    s.tcp.lock().expect("transport").set_nonblocking(true)?;
                    Ok(Box::new(Snell6Udp {
                        tcp: s.tcp,
                        w: Arc::clone(&s.w),
                        r: Arc::clone(&s.r),
                        addr,
                        status_seen: false,
                    }))
                }
            }
        } else {
            let s = self.dial45(&head, over)?;
            s.tcp.lock().expect("transport").set_nonblocking(true)?;
            Ok(Box::new(Snell45Udp {
                tcp: s.tcp,
                w: s.w,
                r: s.r,
                addr,
                status_seen: false,
            }))
        }
    }

    /// `supportsRelay` for a Snell head is `udp && supportsUdp` —
    /// `supportsUdp` is version-gated to `proto > 2`, the same floor
    /// `dial_udp` enforces.
    fn udp_over_transport(&self) -> bool {
        self.version >= 3
    }
}

/// v1–3 stream: the status byte on top of a Shadowsocks stream. Reads are
/// deferred through the same check the original's `flags & 0x20` branch does.
struct Snell13 {
    inner: Box<dyn Stream>,
    status_seen: bool,
}

impl Read for Snell13 {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        if !self.status_seen {
            let mut one = [0u8; 1];
            match self.inner.read(&mut one) {
                Ok(0) => return Err(invalid("snell: stream closed before connect status".into())),
                Ok(_) => {
                    self.status_seen = true;
                    if one[0] != 0 {
                        let mut rest = Vec::new();
                        let mut tmp = [0u8; 256];
                        if let Ok(n) = self.inner.read(&mut tmp) {
                            rest.extend_from_slice(&tmp[..n]);
                        }
                        let reason = String::from_utf8_lossy(rest.get(1..).unwrap_or(&[]));
                        return Err(invalid(format!(
                            "snell: connect refused ({}): {}",
                            one[0], reason
                        )));
                    }
                }
                Err(e) => return Err(e),
            }
        }
        self.inner.read(out)
    }
}

impl Write for Snell13 {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.inner.flush()
    }
}

impl Stream for Snell13 {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.inner.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        // The status byte is consumed once per association, so a dup shares
        // the seen flag's effect through the shared inner stream.
        Ok(Box::new(Snell13 {
            inner: self.inner.dup()?,
            status_seen: self.status_seen,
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

/// The v4/v5 record stream: `WriteSide`/`ReadSide` under the same lock shape
/// `SsStream` uses, with the status byte consumed on the read side.
struct W45 {
    sealer: snell::RecSealer,
    out: Vec<u8>,
    out_off: usize,
    fin_sent: bool,
}

struct R45 {
    opener: snell::RecOpener,
    plain: Vec<u8>,
    off: usize,
    fin: bool,
    status_seen: bool,
    udp: bool,
}

struct Snell45 {
    /// The transport is mutex-guarded like `RecordStream`'s: `dup` clones
    /// the Arc rather than the socket, so a relay's two halves share the
    /// wrapper's pending-frame queue instead of overtaking it.
    tcp: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<W45>>,
    r: Arc<Mutex<R45>>,
}

impl Snell45 {
    fn new(io: Box<dyn Stream>, sealer: snell::RecSealer, opener: snell::RecOpener) -> Self {
        Snell45 {
            tcp: Arc::new(Mutex::new(io)),
            w: Arc::new(Mutex::new(W45 {
                sealer,
                out: Vec::new(),
                out_off: 0,
                fin_sent: false,
            })),
            r: Arc::new(Mutex::new(R45 {
                opener,
                plain: Vec::new(),
                off: 0,
                fin: false,
                status_seen: false,
                udp: false,
            })),
        }
    }
}

/// Move decrypted records into `plain`. `Some(false)` = FIN seen.
fn decode45(r: &mut R45) -> io::Result<bool> {
    match r.opener.next()? {
        None => Ok(false),
        Some(snell::V45Record::Data(d)) => {
            r.plain.extend_from_slice(&d);
            Ok(true)
        }
        Some(snell::V45Record::Fin) => {
            r.fin = true;
            Ok(true)
        }
    }
}

/// Consume the connect-status byte out of the decrypted stream.
fn status45(r: &mut R45) -> io::Result<()> {
    if r.status_seen {
        return Ok(());
    }
    if r.off < r.plain.len() {
        let code = r.plain[r.off];
        r.off += 1;
        r.status_seen = true;
        if code != 0 {
            let reason =
                String::from_utf8_lossy(r.plain.get(r.off + 1..).unwrap_or(&[])).into_owned();
            return Err(invalid(format!(
                "snell: connect refused ({code}): {reason}"
            )));
        }
    }
    Ok(())
}

fn write_pending<W: Write + ?Sized>(
    tcp: &mut W,
    out: &mut Vec<u8>,
    off: &mut usize,
) -> io::Result<()> {
    while *off < out.len() {
        match tcp.write(&out[*off..]) {
            Ok(0) => return Err(io::Error::new(io::ErrorKind::WriteZero, "peer closed")),
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

impl Read for Snell45 {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        loop {
            status45(&mut r)?;
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                if r.off == r.plain.len() {
                    r.plain.clear();
                    r.off = 0;
                }
                return Ok(n);
            }
            r.plain.clear();
            r.off = 0;
            if r.fin {
                return Ok(0);
            }
            if decode45(&mut r)? {
                continue;
            }
            let mut buf = [0u8; 16384];
            match self.tcp.lock().expect("transport").read(&mut buf) {
                Ok(0) => {
                    if r.opener.pending() == 0 {
                        return Ok(0);
                    }
                    return Err(invalid("snell: stream ended inside a record".into()));
                }
                Ok(n) => r.opener.feed(&buf[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for Snell45 {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut g = self.w.lock().expect("write side");
        let w: &mut W45 = &mut g;
        let mut io = self.tcp.lock().expect("transport");
        if !w.out.is_empty() {
            write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        w.sealer
            .seal(&mut w.out, buf, false)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut g = self.w.lock().expect("write side");
        let w: &mut W45 = &mut g;
        let mut io = self.tcp.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        io.flush()
    }
}

impl Stream for Snell45 {
    // This facade shares one I/O lock across both directions.
    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Snell45 {
            tcp: Arc::clone(&self.tcp),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.tcp.lock().expect("transport").set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.tcp
            .lock()
            .expect("transport")
            .poll_events(readable, writable || queued)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.tcp
            .lock()
            .expect("transport")
            .poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.tcp.lock().expect("transport").poll_socket()
    }
    fn wants_write(&self) -> bool {
        match self.w.lock() {
            Ok(w) => {
                !w.out.is_empty() || self.tcp.lock().map(|io| io.wants_write()).unwrap_or(false)
            }
            Err(_) => false,
        }
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let mut g = self
            .w
            .lock()
            .map_err(|_| io::Error::other("snell write side poisoned"))?;
        let w: &mut W45 = &mut g;
        if w.sealer.iv_sent() && !w.fin_sent {
            w.sealer.seal_fin(&mut w.out)?;
            w.fin_sent = true;
        }
        let mut io = self.tcp.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        if !w.out.is_empty() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        io.shutdown_write()
    }
}

/// The `usesQUICProxy` channel: a plain UDP socket to the server
/// (`usesUDPTransport` swaps the relay's TCP socket for `DLWUdpSocket`).
/// The first datagram is `sub_100157FEC`'s sealed bind — one v5 record
/// whose plaintext is `01 01 00 ‖ hlen ‖ host ‖ port:2BE ‖ payload`,
/// naming the UDP *target* (the relay's `-[DLWBackend host]/port`), not
/// the server. Flag 0x80 latches on success so every later write is the
/// raw payload, and `backendReadData` returns datagrams untouched — the
/// "QUIC" is the sniffed client traffic this mode exists to carry, not a
/// QUIC stack underneath.
struct SnellQuicUdp {
    udp: UdpSocket,
    psk: String,
    /// `01 01 00 ‖ hlen ‖ host ‖ port:2BE` — the bind prefix the first
    /// `send` seals ahead of its payload.
    head: Vec<u8>,
    bound: bool,
}

impl SnellQuicUdp {
    fn connect(
        srv_host: &str,
        srv_port: u16,
        psk: &str,
        host: &str,
        port: u16,
    ) -> io::Result<Self> {
        let hb = host.as_bytes();
        if hb.is_empty() || hb.len() > 0xFF {
            return Err(invalid("snell quic host must be 1..=255 bytes".into()));
        }
        let addr = crate::dns_tunnel::resolve_udp_dial(srv_host, srv_port).map_err(|_| {
            io::Error::new(
                io::ErrorKind::NotFound,
                format!("{srv_host} resolved to nothing"),
            )
        })?;
        let bind: &str = if addr.is_ipv4() {
            "0.0.0.0:0"
        } else {
            "[::]:0"
        };
        let udp = UdpSocket::bind(bind)?;
        udp.connect(addr)?;
        crate::poller::udp_no_connreset(&udp);
        udp.set_nonblocking(true)?;
        let mut head = Vec::with_capacity(6 + hb.len());
        head.extend_from_slice(&[0x01, 0x01, 0x00]);
        head.push(hb.len() as u8);
        head.extend_from_slice(hb);
        head.extend_from_slice(&port.to_be_bytes());
        Ok(SnellQuicUdp {
            udp,
            psk: psk.to_string(),
            head,
            bound: false,
        })
    }
}

impl Datagrams for SnellQuicUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if self.bound {
            // `flags & 0x80` → LABEL_8: raw payload passthrough.
            return self.udp.send(data).map(|_| ());
        }
        let mut pt = Vec::with_capacity(self.head.len() + data.len());
        pt.extend_from_slice(&self.head);
        pt.extend_from_slice(data);
        // `sub_100157FEC` builds a fresh ctx — new IV, new derived key —
        // on every call, so a failed send retries under a new derivation.
        let mut sealed = Vec::with_capacity(pt.len() + 16 + snell::HEADER_SEALED + 16);
        snell::V45Sealer::client_unpadded(self.psk.as_bytes())?.seal_once(&mut sealed, &pt)?;
        self.udp.send(&sealed)?;
        self.bound = true;
        Ok(())
    }
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        // `backendReadData`'s usesQUICProxy branch returns data unchanged.
        self.udp.recv(buf)
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.udp))
    }
}

/// v3 datagrams: each packet is `[0x01][addr][payload]` written through the
/// Shadowsocks stream; replies strip the `[4|6][addr][port]` header off one
/// read's plaintext, matching `dataFromUDPBuffer:` on the decrypted chunk.
/// The connect-status byte is consumed by the `Snell13` inner stream — one
/// layer, one status check.
struct Snell13Udp {
    inner: Box<dyn Stream>,
    addr: Vec<u8>,
    pending: std::collections::VecDeque<Vec<u8>>,
}

impl Datagrams for Snell13Udp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        self.pending.push_back(snell::udp_frame(&self.addr, data));
        self.flush_pending()
    }
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut chunk = vec![0u8; buf.len().max(2048)];
        let n = self.inner.read(&mut chunk)?;
        if n == 0 {
            return Err(io::Error::new(
                io::ErrorKind::UnexpectedEof,
                "snell udp channel closed",
            ));
        }
        chunk.truncate(n);
        let payload = snell::udp_response(&chunk)
            .ok_or_else(|| invalid("snell: invalid udp response".into()))?;
        let n = payload.len().min(buf.len());
        buf[..n].copy_from_slice(&payload[..n]);
        Ok(n)
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }
    fn wants_write(&self) -> bool {
        !self.pending.is_empty() || self.inner.wants_write()
    }
}

impl Snell13Udp {
    fn flush_pending(&mut self) -> io::Result<()> {
        while let Some(mut frame) = self.pending.pop_front() {
            match self.inner.write(&frame) {
                Ok(0) => {
                    self.pending.push_front(frame);
                    return Ok(());
                }
                Ok(n) if n < frame.len() => {
                    self.pending.push_front(frame.split_off(n));
                    return Ok(());
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    self.pending.push_front(frame);
                    return Ok(());
                }
                Err(e) => return Err(e),
            }
        }
        self.inner.flush()
    }
}

/// v4/v5 datagrams: one record per packet on the same record stream.
struct Snell45Udp {
    tcp: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<W45>>,
    r: Arc<Mutex<R45>>,
    addr: Vec<u8>,
    status_seen: bool,
}

impl Datagrams for Snell45Udp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut g = self.w.lock().expect("write side");
        let w: &mut W45 = &mut g;
        let mut io = self.tcp.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        let frame = snell::udp_frame(&self.addr, data);
        w.sealer.seal(&mut w.out, &frame, true)?;
        write_pending(&mut **io, &mut w.out, &mut w.out_off)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().expect("read side");
        loop {
            // The connect-status byte precedes the first reply record's data.
            if !self.status_seen {
                if r.off < r.plain.len() {
                    let code = r.plain[r.off];
                    r.off += 1;
                    self.status_seen = true;
                    if code != 0 {
                        let reason =
                            String::from_utf8_lossy(r.plain.get(r.off + 1..).unwrap_or(&[]));
                        return Err(invalid(format!(
                            "snell: connect refused ({code}): {reason}"
                        )));
                    }
                }
            }
            if r.off < r.plain.len() {
                let datagram = &r.plain[r.off..];
                if let Some(payload) = snell::udp_response(datagram) {
                    let n = payload.len().min(buf.len());
                    buf[..n].copy_from_slice(&payload[..n]);
                    r.off = r.plain.len();
                    return Ok(n);
                }
                return Err(invalid("snell: invalid udp response".into()));
            }
            r.plain.clear();
            r.off = 0;
            if r.fin {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "snell udp channel closed",
                ));
            }
            match r.opener.next()? {
                Some(snell::V45Record::Data(d)) => r.plain.extend_from_slice(&d),
                Some(snell::V45Record::Fin) => r.fin = true,
                None => {}
            }
            if !r.plain.is_empty() || r.fin {
                continue;
            }
            let mut tmp = [0u8; 16384];
            match self.tcp.lock().expect("transport").read(&mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "snell udp channel closed",
                    ))
                }
                Ok(n) => r.opener.feed(&tmp[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.tcp.lock().expect("transport").poll_socket()
    }
    fn wants_write(&self) -> bool {
        match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        }
    }
}

/// v6 `unsafe-raw`: the `04 00 00 pad:2 len:2` record framing with no AEAD
/// at all. Same lock shape as `Snell45` — a `dup` shares the opener and the
/// pending write buffer so neither side loses state mid-record.
struct W6 {
    out: Vec<u8>,
    out_off: usize,
    fin_sent: bool,
}

struct R6 {
    opener: snell::V6RawOpener,
    plain: Vec<u8>,
    off: usize,
    fin: bool,
    status_seen: bool,
}

struct Snell6 {
    /// Same lock shape as `Snell45`'s transport: `dup` shares the Arc so
    /// selfTLS (or any future wrapper) keeps one pending-write queue.
    tcp: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<W6>>,
    r: Arc<Mutex<R6>>,
}

impl Snell6 {
    fn new(io: Box<dyn Stream>) -> Self {
        Snell6 {
            tcp: Arc::new(Mutex::new(io)),
            w: Arc::new(Mutex::new(W6 {
                out: Vec::new(),
                out_off: 0,
                fin_sent: false,
            })),
            r: Arc::new(Mutex::new(R6 {
                opener: snell::V6RawOpener::new(),
                plain: Vec::new(),
                off: 0,
                fin: false,
                status_seen: false,
            })),
        }
    }
}

/// Consume the connect-status byte out of the plaintext stream — same
/// semantics as `status45`, on the raw codec's lock.
fn status6(r: &mut R6) -> io::Result<()> {
    if r.status_seen {
        return Ok(());
    }
    if r.off < r.plain.len() {
        let code = r.plain[r.off];
        r.off += 1;
        r.status_seen = true;
        if code != 0 {
            let reason =
                String::from_utf8_lossy(r.plain.get(r.off + 1..).unwrap_or(&[])).into_owned();
            return Err(invalid(format!(
                "snell: connect refused ({code}): {reason}"
            )));
        }
    }
    Ok(())
}

impl Read for Snell6 {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        loop {
            status6(&mut r)?;
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                if r.off == r.plain.len() {
                    r.plain.clear();
                    r.off = 0;
                }
                return Ok(n);
            }
            r.plain.clear();
            r.off = 0;
            if r.fin {
                return Ok(0);
            }
            match r.opener.next()? {
                Some(snell::V45Record::Data(d)) => {
                    r.plain.extend_from_slice(&d);
                    continue;
                }
                Some(snell::V45Record::Fin) => {
                    r.fin = true;
                    continue;
                }
                None => {}
            }
            let mut buf = [0u8; 16384];
            match self.tcp.lock().expect("transport").read(&mut buf) {
                Ok(0) => {
                    if r.opener.pending() == 0 {
                        return Ok(0);
                    }
                    return Err(invalid("snell: stream ended inside a record".into()));
                }
                Ok(n) => r.opener.feed(&buf[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for Snell6 {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut g = self.w.lock().expect("write side");
        let w: &mut W6 = &mut g;
        let mut io = self.tcp.lock().expect("transport");
        if !w.out.is_empty() {
            write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        snell::seal_v6_raw(&mut w.out, buf, false)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        let mut g = self.w.lock().expect("write side");
        let w: &mut W6 = &mut g;
        let mut io = self.tcp.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        io.flush()
    }
}

impl Stream for Snell6 {
    // This facade shares one I/O lock across both directions.
    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Snell6 {
            tcp: Arc::clone(&self.tcp),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.tcp.lock().expect("transport").set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.tcp
            .lock()
            .expect("transport")
            .poll_events(readable, writable || queued)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.tcp
            .lock()
            .expect("transport")
            .poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.tcp.lock().expect("transport").poll_socket()
    }
    fn wants_write(&self) -> bool {
        match self.w.lock() {
            Ok(w) => {
                !w.out.is_empty() || self.tcp.lock().map(|io| io.wants_write()).unwrap_or(false)
            }
            Err(_) => false,
        }
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let mut g = self
            .w
            .lock()
            .map_err(|_| io::Error::other("snell write side poisoned"))?;
        let w: &mut W6 = &mut g;
        if !w.fin_sent {
            snell::seal_v6_raw(&mut w.out, &[], false)?;
            w.fin_sent = true;
        }
        let mut io = self.tcp.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        if !w.out.is_empty() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        io.shutdown_write()
    }
}

/// v6-raw datagrams: `[0x01][addr][payload]` inside raw records; replies
/// still strip `[4|6][addr][port]`.
struct Snell6Udp {
    tcp: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<W6>>,
    r: Arc<Mutex<R6>>,
    addr: Vec<u8>,
    status_seen: bool,
}

impl Datagrams for Snell6Udp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut g = self.w.lock().expect("write side");
        let w: &mut W6 = &mut g;
        let mut io = self.tcp.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        let frame = snell::udp_frame(&self.addr, data);
        snell::seal_v6_raw(&mut w.out, &frame, true)?;
        write_pending(&mut **io, &mut w.out, &mut w.out_off)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().expect("read side");
        loop {
            if !self.status_seen {
                if r.off < r.plain.len() {
                    let code = r.plain[r.off];
                    r.off += 1;
                    self.status_seen = true;
                    if code != 0 {
                        let reason =
                            String::from_utf8_lossy(r.plain.get(r.off + 1..).unwrap_or(&[]));
                        return Err(invalid(format!(
                            "snell: connect refused ({code}): {reason}"
                        )));
                    }
                }
            }
            if r.off < r.plain.len() {
                let datagram = &r.plain[r.off..];
                if let Some(payload) = snell::udp_response(datagram) {
                    let n = payload.len().min(buf.len());
                    buf[..n].copy_from_slice(&payload[..n]);
                    r.off = r.plain.len();
                    return Ok(n);
                }
                return Err(invalid("snell: invalid udp response".into()));
            }
            r.plain.clear();
            r.off = 0;
            if r.fin {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "snell udp channel closed",
                ));
            }
            match r.opener.next()? {
                Some(snell::V45Record::Data(d)) => r.plain.extend_from_slice(&d),
                Some(snell::V45Record::Fin) => r.fin = true,
                None => {}
            }
            if !r.plain.is_empty() || r.fin {
                continue;
            }
            let mut tmp = [0u8; 16384];
            match self.tcp.lock().expect("transport").read(&mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "snell udp channel closed",
                    ))
                }
                Ok(n) => r.opener.feed(&tmp[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.tcp.lock().expect("transport").poll_socket()
    }
    fn wants_write(&self) -> bool {
        match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        }
    }
}

/// The session stream (`usesSessionCrypto`): the transport carries the
/// plaintext handshake and payload — crypto is the session's (TLS) job.
/// The one-byte connect status is still consumed on the read side, and the
/// FIN path is the transport's own close (`backendWriteFinal` emits an
/// empty write, so stream-end rides on connection teardown semantics).
struct SnellSession {
    inner: Arc<Mutex<SessInner>>,
}

struct SessInner {
    s: Box<dyn Stream>,
    status_seen: bool,
}

impl SnellSession {
    fn new(s: Box<dyn Stream>) -> Self {
        SnellSession {
            inner: Arc::new(Mutex::new(SessInner {
                s,
                status_seen: false,
            })),
        }
    }
}

impl Read for SnellSession {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner.lock().expect("session");
        loop {
            let n = g.s.read(buf)?;
            if n == 0 || g.status_seen {
                return Ok(n);
            }
            let code = buf[0];
            g.status_seen = true;
            if code != 0 {
                let reason = String::from_utf8_lossy(buf.get(2..n).unwrap_or(&[])).into_owned();
                return Err(invalid(format!(
                    "snell: connect refused ({code}): {reason}"
                )));
            }
            if n == 1 {
                // The status byte alone is not EOF — keep waiting for data.
                continue;
            }
            buf.copy_within(1..n, 0);
            return Ok(n - 1);
        }
    }
}

impl Write for SnellSession {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.lock().expect("session").s.write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.inner.lock().expect("session").s.flush()
    }
}

impl Stream for SnellSession {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SnellSession {
            inner: self.inner.clone(),
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.lock().expect("session").s.shutdown_write()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.lock().expect("session").s.set_nonblocking(on)
    }
    fn shareable_across_threads(&self) -> bool {
        self.inner
            .lock()
            .expect("session")
            .s
            .shareable_across_threads()
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.inner
            .lock()
            .expect("session")
            .s
            .poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.inner
            .lock()
            .expect("session")
            .s
            .poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("session").s.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.inner.lock().expect("session").s.wants_write()
    }
}

// ---------------------------------------------------------------------------
// `DLWSnellSession` — the snell mux dialect, NOT the V2Ray mux.cool codec.
// A pooled, record-ciphered session conn carries member streams strictly
// serially:
//
// * init — `skipIdleTimer`/`closeWait`, a `DLWChainSocket` to the server,
//   and a `DLWSnellBackend` (`isMux=1`, so `usesSessionCrypto` is 0 and the
//   version's record cipher IS initialized) bound to `server.host:finalPort`.
// * connect — `backendHandshake` emits the session head
//   `[01][cmd][00][hlen][server][port]` (cmd is 5 on v2, else 1), sealed by
//   the version cipher.
// * member write #0 — the member's own head `[01][05][00][hlen][t][port]`
//   plaintext, which the session's `backendWriteData` seals like payload.
// * `writePayload` queues `DLWSnellWritePacket`s; `maybeWrite` flushes one
//   at a time (`currentWrite` + `didWriteDataWithTag`); a `Mutex` plays that
//   serializer here.
// * `closeStreamWithId` sets `flags|=1` and queues a nil-data packet →
//   `backendWriteFinal` — a sealed zero-length record — tag `-sid`.
// * `didReadData` opens records and delivers plaintext to
//   `streamIds.firstIndex`; `receivedFinal` (empty record) is
//   `didFinishClosing`/`didDisconnectWithStreamId` on that sid and clears
//   `flags&1`.
// * `isFull` = any stream present — Snell groups are `isPoolMode`, so a
//   busy session never gets a second stream and an idle one is reused.
// ---------------------------------------------------------------------------

/// One inbound unit off the session conn — `backendReadData` splits the
/// record layer's three ends for `didReadData`.
enum SessUnit {
    Data(Vec<u8>),
    /// `receivedFinal` — the zero-length record.
    Fin,
    /// Transport EOF.
    Eof,
}

/// The session conn's read half (`decryptor.legacy`) plus its record
/// opener; v2's cipher IS the SS record stream itself.
enum SessRd {
    /// v2 — `sub_110978` + `sub_157B80`: `RecordStream` records.
    Legacy(RecordStream),
    /// v4/v5/v6 — `sub_158104`/`sub_1597C0`: a `RecOpener` over the socket.
    Rec {
        io: Box<dyn Stream>,
        opener: snell::RecOpener,
    },
    /// v6 `unsafe-raw` — plaintext records.
    Raw6 {
        io: Box<dyn Stream>,
        opener: snell::V6RawOpener,
    },
}

impl SessRd {
    /// `backendReadData` — one unit off the wire: payload, the record FIN
    /// (`receivedFinal`), or transport EOF. The socket is nonblocking, so a
    /// starved read reports WouldBlock for the pump's poll loop.
    fn next(&mut self) -> io::Result<SessUnit> {
        match self {
            SessRd::Legacy(rs) => Ok(match rs.next_unit()? {
                super::ss::RecordUnit::Data(d) => SessUnit::Data(d),
                super::ss::RecordUnit::Fin => SessUnit::Fin,
                super::ss::RecordUnit::Eof => SessUnit::Eof,
            }),
            SessRd::Rec { io, opener } => sess_open(&mut **io, opener),
            SessRd::Raw6 { io, opener } => sess_open(&mut **io, opener),
        }
    }

    /// The descriptor the pump parks on between WouldBlock reads.
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        match self {
            SessRd::Legacy(rs) => rs.poll_socket(),
            SessRd::Rec { io, .. } | SessRd::Raw6 { io, .. } => io.poll_socket(),
        }
    }
}

/// `fill` + `opener.next()` loop shared by the two non-legacy read sides.
/// WouldBlock propagates: the transport may share one lock with the writer
/// (TLS/QUIC), so a blocking read here would starve every member write.
fn sess_open(io: &mut dyn Stream, opener: &mut dyn SnellOpener) -> io::Result<SessUnit> {
    let mut buf = [0u8; 16 * 1024];
    loop {
        match opener.next()? {
            Some(snell::V45Record::Data(d)) => return Ok(SessUnit::Data(d)),
            Some(snell::V45Record::Fin) => return Ok(SessUnit::Fin),
            None => {}
        }
        match io.read(&mut buf) {
            // A close mid-record is indistinguishable from a clean end on
            // the wire — `tcpSocketDidDisconnect` err==nil either way.
            Ok(0) => return Ok(SessUnit::Eof),
            Ok(n) => opener.feed(&buf[..n]),
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) => return Err(e),
        }
    }
}

/// The common shape `RecOpener`/`V6RawOpener` already share.
trait SnellOpener {
    fn feed(&mut self, data: &[u8]);
    fn pending(&self) -> usize;
    fn next(&mut self) -> io::Result<Option<snell::V45Record>>;
}
impl SnellOpener for snell::RecOpener {
    fn feed(&mut self, data: &[u8]) {
        snell::RecOpener::feed(self, data)
    }
    fn pending(&self) -> usize {
        snell::RecOpener::pending(self)
    }
    fn next(&mut self) -> io::Result<Option<snell::V45Record>> {
        snell::RecOpener::next(self)
    }
}
impl SnellOpener for snell::V6RawOpener {
    fn feed(&mut self, data: &[u8]) {
        snell::V6RawOpener::feed(self, data)
    }
    fn pending(&self) -> usize {
        snell::V6RawOpener::pending(self)
    }
    fn next(&mut self) -> io::Result<Option<snell::V45Record>> {
        snell::V6RawOpener::next(self)
    }
}

/// The session conn's write half (`encryptor.legacy`) — `backendWriteData`
/// seals each member packet, `backendWriteFinal` seals the empty record.
/// `kick` is the writer's half of the close pipe: a parked POLLOUT wait
/// must end when the session dies, or its `Arc` keeps the socket alive.
enum SessWr {
    /// v2 — `sub_110228`: write on the SS record stream; the empty datagram
    /// is `backendWriteFinal`'s zero chunk.
    Legacy { rs: RecordStream, kick: UdpSocket },
    /// v4/v5/v6 — `sub_157D10`/`sub_1590C0`.
    Rec {
        io: Box<dyn Stream>,
        sealer: snell::RecSealer,
        out: Vec<u8>,
        off: usize,
        kick: UdpSocket,
    },
    /// v6 `unsafe-raw` — `seal_v6_raw`.
    Raw6 {
        io: Box<dyn Stream>,
        out: Vec<u8>,
        off: usize,
        kick: UdpSocket,
    },
}

impl SessWr {
    /// `writePayload`/`backendWriteData` — seal one member packet and push
    /// it out. The session socket is nonblocking so the read pump never
    /// starves a writer behind a shared-session lock; what the socket
    /// would not take is driven out under POLLOUT, the binary's
    /// `maybeWrite`/`didWriteDataWithTag` loop.
    fn write_unit(&mut self, data: &[u8]) -> io::Result<()> {
        match self {
            SessWr::Legacy { rs, kick } => {
                // `sub_110228`: the record stream buffers what the socket
                // refused — `Ok(0)` means only the backlog needs draining.
                let mut done = 0;
                while done < data.len() {
                    match rs.write(&data[done..]) {
                        Ok(0) => {}
                        Ok(n) => done += n,
                        Err(e) => return Err(e),
                    }
                    if done < data.len() {
                        wait_writable(rs, true, kick)?;
                        flush_attempt(rs)?;
                    }
                }
                while rs.wants_write() {
                    wait_writable(rs, false, kick)?;
                    flush_attempt(rs)?;
                }
                Ok(())
            }
            SessWr::Rec {
                io,
                sealer,
                out,
                off,
                kick,
            } => {
                sealer.seal(out, data, false)?;
                drain_out(&mut **io, out, off, kick)
            }
            SessWr::Raw6 { io, out, off, kick } => {
                snell::seal_v6_raw(out, data, false)?;
                drain_out(&mut **io, out, off, kick)
            }
        }
    }

    /// `backendWriteFinal` — the sealed zero-length record.
    fn write_fin(&mut self) -> io::Result<()> {
        match self {
            SessWr::Legacy { rs, kick } => {
                rs.send_datagram(&[])?;
                while rs.wants_write() {
                    wait_writable(rs, false, kick)?;
                    flush_attempt(rs)?;
                }
                Ok(())
            }
            SessWr::Rec {
                io,
                sealer,
                out,
                off,
                kick,
            } => {
                sealer.seal_fin(out)?;
                drain_out(&mut **io, out, off, kick)
            }
            SessWr::Raw6 { io, out, off, kick } => {
                snell::seal_v6_raw(out, &[], false)?;
                drain_out(&mut **io, out, off, kick)
            }
        }
    }
}

/// Wait for a session socket to take more output — the transport the writer
/// shares with the pump may carry an internal plaintext queue (TLS), which
/// `wants_write` reports separately. `kick` ends the wait on session close.
fn wait_writable(io: &dyn Stream, writable: bool, kick: &UdpSocket) -> io::Result<()> {
    match io.poll_socket() {
        Some(_) => {
            let mut fds = Vec::with_capacity(3);
            fds.push(crate::poller::PollFd::new(
                crate::poller::socket(kick),
                crate::poller::POLLIN,
            ));
            io.poll_stream_set(&mut fds, false, writable)?;
            crate::poller::poll(&mut fds, -1)?;
            if fds[0].revents & crate::poller::POLLIN != 0 {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    "snell session closed",
                ));
            }
            Ok(())
        }
        None => {
            std::thread::yield_now();
            Ok(())
        }
    }
}

/// Readiness permits another attempt, not necessarily a complete flush.
fn flush_attempt(io: &mut (impl Write + ?Sized)) -> io::Result<()> {
    match io.flush() {
        Err(e)
            if matches!(
                e.kind(),
                io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
            ) =>
        {
            Ok(())
        }
        result => result,
    }
}

/// `maybeWrite` for the explicit record layers: flush `out`, then any
/// transport-internal queue (`wants_write` — TLS ciphertext, QUIC frames).
fn drain_out(
    io: &mut dyn Stream,
    out: &mut Vec<u8>,
    off: &mut usize,
    kick: &UdpSocket,
) -> io::Result<()> {
    loop {
        write_pending(io, out, off)?;
        if *off < out.len() {
            wait_writable(io, true, kick)?;
            continue;
        }
        if !io.wants_write() {
            return Ok(());
        }
        flush_attempt(io)?;
        if !io.wants_write() {
            return Ok(());
        }
        wait_writable(io, false, kick)?;
    }
}

/// `streamIds` slot — inbound plaintext queue plus its wake pipe.
struct SessSlot {
    q: std::collections::VecDeque<u8>,
    /// `receivedFinal` delivered to this member (`ended` drains to EOF).
    ended: bool,
    /// The member backend's `flags & 0x20` — one status byte is consumed
    /// from the first payload the conn sees.
    status_seen: bool,
    /// The last member handle is gone — once the peer's FIN lands the slot
    /// is freed outright rather than parked in `detached` for a drain
    /// nobody will read.
    handle_gone: bool,
    wake: UdpSocket,
}

struct SMuxSt {
    /// `NSMutableIndexSet streamIds` — `firstIndex` (lowest sid) is the
    /// active member; later sids only exist when `isFull` was bypassed.
    streams: std::collections::BTreeMap<u16, SessSlot>,
    /// Members past `removeStreamId`: the peer's zero record (or a local
    /// teardown) freed the sid so `isFull` clears, but the conn object may
    /// still drain queued payload until it is dropped.
    detached: std::collections::BTreeMap<u16, SessSlot>,
    next_sid: u16,
    /// `flags & 1` — a member FIN is in flight or awaiting the peer's own
    /// zero record (`waitingForFIN` is this plus a non-empty stream set).
    fin_sent: bool,
    /// `flags & 2` — `requestSessionClose` ran.
    closing: bool,
    dead: Option<String>,
}

impl SMuxSt {
    /// A member's slot wherever it currently lives — active or detached.
    fn slot_mut(&mut self, sid: u16) -> Option<&mut SessSlot> {
        if self.streams.contains_key(&sid) {
            self.streams.get_mut(&sid)
        } else {
            self.detached.get_mut(&sid)
        }
    }
}

struct SMux {
    st: Mutex<SMuxSt>,
    /// `avail` — signalled on delivery, member end, and session death.
    cv: std::sync::Condvar,
    /// `writeQueue`/`currentWrite`/`maybeWrite` — the one-at-a-time writer.
    wr: Mutex<SessWr>,
    /// The pump's second poll fd — `close` pokes it to end a parked read.
    kick_wr: UdpSocket,
    /// The writer-side pipe — a member parked on POLLOUT must die with the
    /// session, since its own `Arc` is what keeps the socket open.
    wr_kick_wr: UdpSocket,
}

/// `DLWSnellSession`. `open` attaches a member (`addStream:`), the pump
/// thread plays `tcpSocket:didReadData:withTag:`.
pub(crate) struct SnellMuxSession {
    core: Arc<SMux>,
}

/// `tcpSocket:didReadData:withTag:` — open one unit, deliver to the lowest
/// live sid, turn the record FIN into that member's end.
fn smux_pump(mut rd: SessRd, kick_rd: UdpSocket, core: Arc<SMux>) {
    loop {
        let unit = rd.next();
        let mut st = core.st.lock().unwrap();
        match unit {
            Ok(SessUnit::Data(d)) => {
                // `muxSession:didReadData:withStreamId:firstIndex` — every
                // payload goes to the lowest live stream id.
                if let Some((_, slot)) = st.streams.iter_mut().next() {
                    slot.q.extend(d);
                    let _ = slot.wake.send(&[0]);
                }
            }
            Ok(SessUnit::Fin) => {
                // `receivedFinal`: `flags&1` chooses didFinishClosing vs
                // didDisconnect; either way the lowest sid ends and the
                // flag clears (`resetFinal`). The conn teardown then runs
                // `removeStreamId` — the slot leaves `streamIds` so the
                // session reports not-full again, while a live conn keeps
                // its queued payload for a final drain.
                st.fin_sent = false;
                if let Some(&sid) = st.streams.keys().next() {
                    let mut slot = st.streams.remove(&sid).unwrap();
                    slot.ended = true;
                    let _ = slot.wake.send(&[0]);
                    if !slot.handle_gone {
                        st.detached.insert(sid, slot);
                    }
                }
            }
            Ok(SessUnit::Eof) => {
                // `tcpSocketDidDisconnect` with err==nil — a clean end:
                // every live member drains to EOF (`ended` precedes the
                // `dead` check in `read`), while the session itself takes
                // no new members.
                for (_, slot) in st.streams.iter_mut() {
                    slot.ended = true;
                    let _ = slot.wake.send(&[0]);
                }
                for (_, slot) in st.detached.iter_mut() {
                    slot.ended = true;
                    let _ = slot.wake.send(&[0]);
                }
                st.dead = Some("snell session EOF".into());
            }
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                if st.dead.is_some() {
                    return;
                }
                drop(st);
                // The socket is nonblocking — a `shareable_across_threads`
                // transport (TLS, QUIC) holds one session lock, so a parked
                // blocking read would starve every member write. Park on the
                // descriptor plus the close pipe instead, like the binary's
                // queue-driven socket.
                let mut fds = [
                    crate::poller::PollFd::new(
                        rd.poll_socket().unwrap_or(crate::poller::INVALID_SOCKET),
                        crate::poller::POLLIN,
                    ),
                    crate::poller::PollFd::new(
                        crate::poller::socket(&kick_rd),
                        crate::poller::POLLIN,
                    ),
                ];
                if crate::poller::poll(&mut fds, -1).is_err() {
                    let mut st = core.st.lock().unwrap();
                    if st.dead.is_none() {
                        st.dead = Some("snell session poll".into());
                    }
                    core_wake_all(&core, &mut st);
                    return;
                }
                let mut sink = [0u8; 8];
                while kick_rd.recv(&mut sink).is_ok() {}
                continue;
            }
            Err(e) => {
                st.dead = Some(if e.kind() == io::ErrorKind::InvalidData {
                    // `backendReadData` state=2 → `failWithReason:`.
                    "decrypt failed".into()
                } else {
                    format!("snell session read: {e}")
                });
            }
        }
        let dead = st.dead.is_some();
        if dead {
            for (_, slot) in st.streams.iter_mut() {
                let _ = slot.wake.send(&[0]);
            }
        }
        core.cv.notify_all();
        drop(st);
        if dead {
            return;
        }
    }
}

impl SnellMuxSession {
    /// `initWithDelegate:address:server:queue:sessionId:` — dial the server,
    /// install the version cipher, write the self-target session head, and
    /// start the read pump.
    fn connect(b: &Snell) -> io::Result<Arc<SnellMuxSession>> {
        // The session backend is `isMux` → `usesSessionCrypto` is 0 → the
        // record cipher initializes and the LABEL_29 obfs wraps apply for
        // v1–v5 (v6 skips them). `legacy_obfs` on the *client* side is the
        // same condition minus the mux flag.
        let io = {
            let mut t = b.base_transport()?;
            if b.version <= 5 {
                t = match b.srv.obfs.as_str() {
                    "http" => Box::new(super::obfs::HttpWrap::new(t, &b.srv, false, false)),
                    "tls" => Box::new(super::obfs::TlsObfs::new(
                        t,
                        super::obfs::random_host(&b.srv),
                    )),
                    _ => t,
                };
            }
            // The session is pump-driven: a blocking read on a shared-state
            // transport (TLS, QUIC) would hold its lock and starve writes.
            t.set_nonblocking(true)?;
            t
        };
        let psk = b.psk.as_bytes();
        // Two close pipes: one parks the read pump's poll, one parks a
        // writer's POLLOUT wait — a shared pipe would be drained by whoever
        // polled first, leaving the other parked on a live socket.
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair()?;
        let (wr_kick_rd, wr_kick_wr) = crate::mux_cool::wake_pair()?;
        let (rd, mut wr) = match b.version {
            // `sub_157AC8` — the v1–3 Shadowsocks record stream; v2's mux
            // sessions ride it unconditionally, v1/v3 reach it only through
            // the `supportsMux` obfs overrides (`mkcp`/`xhttp`).
            1..=3 => {
                let key_len = cipher::key_len_for(&b.method).ok_or_else(|| {
                    io::Error::new(
                        io::ErrorKind::InvalidInput,
                        format!("unsupported snell method {:?}", b.method),
                    )
                })?;
                let rs = RecordStream::over(
                    io,
                    super::ss::Params {
                        master: ss::evp_bytes_to_key(psk, key_len),
                        method: b.method.clone(),
                        key_len,
                        salt_len: key_len,
                        cap: ss::MAX_CHUNK,
                        read_cap: ss::MAX_CHUNK,
                        subkey: super::ss::Subkey::Ss,
                        s2022: None,
                        len_width: 2,
                        prefix: None,
                    },
                )?;
                let rd = rs.dup_inner()?;
                (
                    SessRd::Legacy(rd),
                    SessWr::Legacy {
                        rs,
                        kick: wr_kick_rd,
                    },
                )
            }
            6 => match b.v6mode {
                // `sub_1585CC` shaped → V60; `unshaped` → V45 pad-0;
                // `unsafe-raw` → plaintext records.
                0 => {
                    let (rio, wio) = (io.dup()?, io);
                    (
                        SessRd::Rec {
                            io: rio,
                            opener: snell::RecOpener::V60(snell::V60Opener::client(psk)?),
                        },
                        SessWr::Rec {
                            io: wio,
                            sealer: snell::RecSealer::V60(snell::V60Sealer::client(psk)?),
                            out: Vec::new(),
                            off: 0,
                            kick: wr_kick_rd,
                        },
                    )
                }
                1 => {
                    let (rio, wio) = (io.dup()?, io);
                    (
                        SessRd::Rec {
                            io: rio,
                            opener: snell::RecOpener::V45(snell::V45Opener::client(psk)),
                        },
                        SessWr::Rec {
                            io: wio,
                            sealer: snell::RecSealer::V45(snell::V45Sealer::client_unpadded(psk)?),
                            out: Vec::new(),
                            off: 0,
                            kick: wr_kick_rd,
                        },
                    )
                }
                _ => {
                    let (rio, wio) = (io.dup()?, io);
                    (
                        SessRd::Raw6 {
                            io: rio,
                            opener: snell::V6RawOpener::new(),
                        },
                        SessWr::Raw6 {
                            io: wio,
                            out: Vec::new(),
                            off: 0,
                            kick: wr_kick_rd,
                        },
                    )
                }
            },
            // v4/v5 — `sub_157B90`: the AES-128-GCM record layer.
            _ => {
                let (rio, wio) = (io.dup()?, io);
                (
                    SessRd::Rec {
                        io: rio,
                        opener: snell::RecOpener::V45(snell::V45Opener::client(psk)),
                    },
                    SessWr::Rec {
                        io: wio,
                        sealer: snell::RecSealer::V45(snell::V45Sealer::client(psk)?),
                        out: Vec::new(),
                        off: 0,
                        kick: wr_kick_rd,
                    },
                )
            }
        };
        // `backendHandshake` → `writeProxyWithData` — the connect-to-self
        // session head, sealed like any other payload (`connectCommand` is
        // 5 on v2 — `usesSessionCrypto` is 0 here — else 1).
        let cmd = if b.version == 2 {
            snell::CMD_CONNECT_SESSION
        } else {
            snell::CMD_CONNECT
        };
        let head = snell::handshake(cmd, &b.host, b.port)?;
        wr.write_unit(&head)?;
        let sess = Arc::new(SnellMuxSession {
            core: Arc::new(SMux {
                st: Mutex::new(SMuxSt {
                    streams: std::collections::BTreeMap::new(),
                    detached: std::collections::BTreeMap::new(),
                    next_sid: 1,
                    fin_sent: false,
                    closing: false,
                    dead: None,
                }),
                cv: std::sync::Condvar::new(),
                wr: Mutex::new(wr),
                kick_wr,
                wr_kick_wr,
            }),
        });
        let pump_core = sess.core.clone();
        std::thread::Builder::new()
            .name("snell-mux-pump".into())
            .spawn(move || smux_pump(rd, kick_rd, pump_core))?;
        Ok(sess)
    }

    /// `isFull` — `streamIds.count != 0`: a snell session takes one member
    /// at a time; `isPoolMode` then opens a second conn for concurrency.
    fn is_full(&self) -> bool {
        !self.core.st.lock().unwrap().streams.is_empty()
    }

    /// The group's `shouldRemove` — a session is reusable while the conn
    /// lives (`skipIdleTimer` means it never expires on its own).
    fn usable(&self) -> bool {
        let st = self.core.st.lock().unwrap();
        st.dead.is_none() && !st.closing
    }

    /// `addStream:` + the member's write #0 — the plaintext
    /// `[01][05][00][hlen][target][port]` head the session seals.
    fn open(self: &Arc<Self>, host: &str, port: u16) -> io::Result<SnellMuxStream> {
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
        let head = snell::handshake(snell::CMD_CONNECT_SESSION, host, port)?;
        let sid = {
            let mut st = self.core.st.lock().unwrap();
            if let Some(d) = &st.dead {
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, d.clone()));
            }
            let sid = st.next_sid;
            st.next_sid = st.next_sid.wrapping_add(1).max(1);
            st.streams.insert(
                sid,
                SessSlot {
                    q: std::collections::VecDeque::new(),
                    ended: false,
                    status_seen: false,
                    handle_gone: false,
                    wake: wake_wr,
                },
            );
            sid
        };
        if let Err(e) = self.core.wr.lock().unwrap().write_unit(&head) {
            let mut st = self.core.st.lock().unwrap();
            st.streams.remove(&sid);
            st.dead = Some(if e.kind() == io::ErrorKind::InvalidData {
                "encrypt failed".into()
            } else {
                format!("snell session write: {e}")
            });
            core_wake_all(&self.core, &mut st);
            return Err(e);
        }
        Ok(SnellMuxStream {
            shared: Arc::new(SMuxShared {
                core: self.core.clone(),
                sid,
                nb: std::sync::atomic::AtomicBool::new(false),
                closed: std::sync::atomic::AtomicBool::new(false),
            }),
            wake_rd,
        })
    }

    /// `requestSessionClose` — `flags|=2` then disconnect the transport.
    /// The kick pipe ends the pump's parked poll.
    fn close(&self) {
        let mut st = self.core.st.lock().unwrap();
        st.closing = true;
        if st.dead.is_none() {
            st.dead = Some("snell session closed".into());
        }
        core_wake_all(&self.core, &mut st);
        drop(st);
        let _ = self.core.kick_wr.send(&[0]);
        let _ = self.core.wr_kick_wr.send(&[0]);
    }
}

impl Drop for SnellMuxSession {
    /// The last reference (pool entry + streams) went away — the binary's
    /// `muxSessionDidDisconnect` teardown.
    fn drop(&mut self) {
        self.close();
    }
}

/// Wake every parked reader and each stream's poll pipe on death.
fn core_wake_all(core: &SMux, st: &mut SMuxSt) {
    for (_, slot) in st.streams.iter_mut().chain(st.detached.iter_mut()) {
        let _ = slot.wake.send(&[0]);
    }
    core.cv.notify_all();
}

/// The shared state every dup'd member handle points at — the conn object.
struct SMuxShared {
    core: Arc<SMux>,
    sid: u16,
    nb: std::sync::atomic::AtomicBool,
    /// Whether `closeStreamWithId` already ran for this member.
    closed: std::sync::atomic::AtomicBool,
}

impl SMuxShared {
    /// `closeStreamWithId:` — `flags|=1` then queue the nil-data packet,
    /// which `maybeWrite` turns into `backendWriteFinal` (a sealed empty
    /// record, tag `-sid`).
    fn close_member(&self) {
        use std::sync::atomic::Ordering;
        if self.closed.swap(true, Ordering::SeqCst) {
            return;
        }
        let mut st = self.core.st.lock().unwrap();
        if st.fin_sent || st.dead.is_some() || st.closing || !st.streams.contains_key(&self.sid) {
            return;
        }
        st.fin_sent = true;
        drop(st);
        let mut wr = self.core.wr.lock().unwrap();
        if let Err(e) = wr.write_fin() {
            let mut st = self.core.st.lock().unwrap();
            if st.dead.is_none() {
                st.dead = Some(if e.kind() == io::ErrorKind::InvalidData {
                    "encrypt failed".into()
                } else {
                    format!("snell session fin: {e}")
                });
            }
            core_wake_all(&self.core, &mut st);
        }
    }
}

impl Drop for SMuxShared {
    /// Conn teardown is `closeStreamWithId` first — the member FIN — then
    /// `removeStreamId` once the peer's zero record lands. A sid outside
    /// `streamIds` only ever lingers in `detached`, which a dead conn
    /// releases immediately.
    fn drop(&mut self) {
        self.close_member();
        let mut st = self.core.st.lock().unwrap();
        if let Some(slot) = st.slot_mut(self.sid) {
            slot.handle_gone = true;
        }
        if st
            .detached
            .get(&self.sid)
            .map(|s| s.handle_gone)
            .unwrap_or(false)
        {
            st.detached.remove(&self.sid);
        }
        core_cv_notify(&self.core);
        drop(st);
    }
}

fn core_cv_notify(core: &SMux) {
    core.cv.notify_all();
}

/// The member conn — a `Stream` over one snell session slot.
pub(crate) struct SnellMuxStream {
    shared: Arc<SMuxShared>,
    wake_rd: UdpSocket,
}

impl SnellMuxStream {
    /// Empty the wake pipe — called whenever the queue ran dry, so the next
    /// delivery's poke is the only byte pending.
    fn drain_wake(&self) {
        let mut sink = [0u8; 64];
        while self.wake_rd.recv(&mut sink).is_ok() {}
    }
}

impl Read for SnellMuxStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        use std::sync::atomic::Ordering;
        loop {
            let mut st = self.shared.core.st.lock().unwrap();
            let (q_len, ended, status_seen) = match st.slot_mut(self.shared.sid) {
                Some(s) => (s.q.len(), s.ended, s.status_seen),
                None => (0, true, true),
            };
            // The member backend's `flags & 0x20`: the first payload byte is
            // the connect status — nonzero means refused (state=2).
            if !status_seen && q_len > 0 {
                let slot = st.slot_mut(self.shared.sid).unwrap();
                let code = slot.q.pop_front().unwrap();
                slot.status_seen = true;
                if code != 0 {
                    // `connect error => %.*s` — the reason sits at offset 2
                    // (`v33+2`, `v32-2`): one reserved byte follows the code.
                    slot.q.pop_front();
                    let reason =
                        String::from_utf8_lossy(&slot.q.iter().copied().collect::<Vec<u8>>())
                            .into_owned();
                    return Err(invalid(format!(
                        "snell: connect refused ({code}): {reason}"
                    )));
                }
                continue;
            }
            if q_len > 0 {
                let slot = st.slot_mut(self.shared.sid).unwrap();
                let n = out.len().min(q_len);
                for b in out[..n].iter_mut() {
                    *b = slot.q.pop_front().unwrap();
                }
                if slot.q.is_empty() {
                    drop(st);
                    self.drain_wake();
                }
                return Ok(n);
            }
            if ended {
                return Ok(0);
            }
            if let Some(d) = &st.dead {
                return Err(io::Error::new(io::ErrorKind::Other, d.clone()));
            }
            if self.shared.nb.load(Ordering::Relaxed) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            self.drain_wake();
            drop(self.shared.core.cv.wait(st).unwrap());
        }
    }
}

impl Write for SnellMuxStream {
    /// `writeData:` → `writePayload` → `maybeWrite` — one sealed packet per
    /// call, serialized by the write mutex.
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        {
            let st = self.shared.core.st.lock().unwrap();
            if let Some(d) = &st.dead {
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, d.clone()));
            }
            // A sid outside `streamIds` is a torn-down conn — the peer's
            // zero record (`detached`) or `removeStreamId` ended it.
            if !st.streams.contains_key(&self.shared.sid) {
                return Err(io::Error::new(
                    io::ErrorKind::BrokenPipe,
                    "snell member closed",
                ));
            }
        }
        let mut wr = self.shared.core.wr.lock().unwrap();
        if let Err(e) = wr.write_unit(buf) {
            let mut st = self.shared.core.st.lock().unwrap();
            if st.dead.is_none() {
                st.dead = Some(if e.kind() == io::ErrorKind::InvalidData {
                    "encrypt failed".into()
                } else {
                    format!("snell session write: {e}")
                });
            }
            core_wake_all(&self.shared.core, &mut st);
            return Err(e);
        }
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

impl Stream for SnellMuxStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SnellMuxStream {
            shared: self.shared.clone(),
            wake_rd: self.wake_rd.try_clone()?,
        }))
    }

    /// The member's half-close — `closeStreamWithId` → `backendWriteFinal`.
    fn shutdown_write(&self) -> io::Result<()> {
        self.shared.close_member();
        Ok(())
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.shared
            .nb
            .store(on, std::sync::atomic::Ordering::Relaxed);
        Ok(())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
    }

    fn wants_write(&self) -> bool {
        false
    }
}

#[cfg(test)]
mod tests {
    #[test]
    fn flush_ownership_retry_does_not_fail_a_live_session() {
        use super::*;
        struct PartialFlush {
            wire: Vec<u8>,
            pending: bool,
            attempts: usize,
        }
        impl Read for PartialFlush {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for PartialFlush {
            fn write(&mut self, data: &[u8]) -> io::Result<usize> {
                self.wire.extend_from_slice(data);
                self.pending = true;
                Ok(data.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                self.attempts += 1;
                if self.attempts == 1 {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                self.pending = false;
                Ok(())
            }
        }
        impl Stream for PartialFlush {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn wants_write(&self) -> bool {
                self.pending
            }
        }
        let mut io = PartialFlush {
            wire: Vec::new(),
            pending: false,
            attempts: 0,
        };
        let (kick, _close) = crate::mux_cool::wake_pair().unwrap();
        let mut out = b"owned".to_vec();
        let mut off = 0;
        drain_out(&mut io, &mut out, &mut off, &kick).unwrap();
        assert_eq!(io.wire, b"owned");
        assert_eq!(io.attempts, 2);
        assert!(out.is_empty() && !io.pending);
    }

    use super::*;
    use std::io::{Read, Write};

    fn node(host: &str, port: u16, version: u8) -> Server {
        Server {
            kind: "Snell".into(),
            host: host.into(),
            port,
            password: "snell-psk".into(),
            version,
            ..Default::default()
        }
    }

    fn node6(host: &str, port: u16, mode: &str) -> Server {
        let mut s = node(host, port, 6);
        s.mode = mode.into();
        s
    }

    /// The two shapes the legs share: env-provided node + target, then the
    /// round trip. Every leg is driven by `scripts/interop.sh`, which spawns
    /// the Go peer — an implementation that shares no code with this one.
    fn env_addr(name: &str) -> (String, u16) {
        let a = std::env::var(name).unwrap_or_else(|_| panic!("set {name}=host:port"));
        let (h, p) = a.rsplit_once(':').expect("host:port");
        (h.to_string(), p.parse().expect("port"))
    }

    fn tcp_round_trip(version: u8) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        tcp_round_trip_node(node(&host, port, version), &format!("v{version}"));
    }

    /// Same round trip with the node's obfs flag — `http` wraps the first
    /// ciphertext in the GET body, `tls` rides it in the fake ClientHello.
    fn tcp_obfs_round_trip(version: u8, obfs: &str) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node(&host, port, version);
        n.obfs = obfs.into();
        tcp_round_trip_node(n, &format!("v{version} obfs={obfs}"));
    }

    fn tcp_round_trip_node(n: Server, tag: &str) {
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&n).expect("backend");
        let mut s = backend
            .dial(&format!("{thost}:{tport}"))
            .expect("dial through snell");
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
                        "snell {tag} tcp: stalled waiting for the origin: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "snell {tag} tcp: origin marker missing in {:?}",
            String::from_utf8_lossy(&got)
        );
    }

    fn udp_round_trip(version: u8) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        udp_round_trip_node(node(&host, port, version), &format!("v{version}"));
    }

    fn udp_obfs_round_trip(version: u8, obfs: &str) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node(&host, port, version);
        n.obfs = obfs.into();
        udp_round_trip_node(n, &format!("v{version} obfs={obfs}"));
    }

    fn udp_round_trip_node(n: Server, tag: &str) {
        let (thost, tport) = env_addr("SHADOWCORE_INTEROP_UDP_TARGET");
        let backend = new(&n).expect("backend");
        assert!(backend.udp_capable(), "snell {tag} advertises udp");
        let mut chan = backend.dial_udp(&thost, tport, 1, false).expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-SNELL-UDP";
        chan.send(MSG).expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "snell {tag}: echo differs");
                    return;
                }
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "snell {tag} udp: node stalled before the echo"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("snell {tag} udp: {e}"),
            }
        }
    }

    /// v4/v5: the argon2id record layer against the Go node — TCP CONNECT
    /// then a streamed HTTP exchange, proving seal/open both directions.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell45_tcp_round_trips_through_the_go_node() {
        tcp_round_trip(5);
    }

    /// v4/v5 datagrams: `[01][addr][payload]` records to the UDP echo and
    /// `[4|6][addr][port]` replies stripped back to the payload.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell45_udp_carries_a_datagram_both_ways() {
        udp_round_trip(5);
    }

    /// v3: the same snell head and status byte riding a Shadowsocks stream —
    /// a different cipher path than v4/v5, exercised end to end.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell3_tcp_round_trips_through_the_go_node() {
        tcp_round_trip(3);
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell3_udp_carries_a_datagram_both_ways() {
        udp_round_trip(3);
    }

    /// Node validation — Snell's obfs table only knows `http`/`tls` (the
    /// LABEL_29 flags) plus the selfTLS names `wss`/`ssl` and `quic`
    /// (rejected for want of the QUIC transport); every other name is
    /// refused rather than silently passed through.
    #[test]
    fn obfs_names_validate_against_the_binary_table() {
        for name in ["", "http", "tls"] {
            let mut s = node("h.test", 443, 4);
            s.obfs = name.into();
            new(&s).unwrap_or_else(|e| panic!("obfs={name:?} should build: {e}"));
        }
        for name in ["wss", "ssl"] {
            let mut s = node("h.test", 443, 4);
            s.obfs = name.into();
            s.cert = "cert.der".into(); // carries a client-cert spec
            new(&s).unwrap_or_else(|e| panic!("obfs={name:?} should build: {e}"));
        }
        // `quic` is `isSingleQuic` — a transport, not a wrap; its TLS lives
        // in QUIC itself.
        {
            let mut s = node("h.test", 443, 4);
            s.obfs = "quic".into();
            new(&s).unwrap_or_else(|e| panic!("obfs=quic should build: {e}"));
        }
        for name in ["websocket", "ws", "httpupgrade", "h1", "cdn", "bogus"] {
            let mut s = node("h.test", 443, 4);
            s.obfs = name.into();
            assert!(new(&s).is_err(), "obfs={name:?} must not build");
        }
    }

    /// `obfs=http` on the SS-stream versions: the snell head's first
    /// ciphertext record is the GET body, the 200-OK prologue is stripped
    /// lazily from the first reply read.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell1_http_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(1, "http");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell1_tls_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(1, "tls");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell3_http_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(3, "http");
    }

    /// `obfs=tls` on v3: the first sealed record rides inside the fake
    /// ClientHello's session_ticket, then `17 03 03` records both ways.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell3_tls_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(3, "tls");
    }

    /// `obfs=http` on the v4/v5 record layer: same wrap, different
    /// ciphertext underneath.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell4_http_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(4, "http");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell4_tls_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(4, "tls");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_http_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(5, "http");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_tls_tcp_round_trips_through_the_go_node() {
        tcp_obfs_round_trip(5, "tls");
    }

    /// Obfs on datagrams: the UDP channel is the same stream connect, so
    /// the disguise applies to it too.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell3_http_udp_carries_a_datagram_both_ways() {
        udp_obfs_round_trip(3, "http");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_tls_udp_carries_a_datagram_both_ways() {
        udp_obfs_round_trip(5, "tls");
    }

    /// `obfs=quic` end to end: the whole v5 session — sealed handshake,
    /// status record, relay — inside the single bidirectional QUIC stream
    /// `isSingleQuic` selects, against the Go peer's independent QUIC node.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_quic_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node(&host, port, 5);
        n.obfs = "quic".into();
        n.hpkp = std::env::var("SHADOWCORE_SNELL_SESSION_CERT")
            .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
            .unwrap_or_default();
        n.sni = "snell-quic.test".into();
        tcp_round_trip_node(n, "v5 obfs=quic");
    }

    /// The datagram channel on `obfs=quic` rides the same QUIC stream —
    /// `usesQUICProxy` is false here (obfs is `quic`, not empty/`none`), so
    /// the cmd-6 records stay inside the stream like the TCP path.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_quic_udp_carries_a_datagram_both_ways() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node(&host, port, 5);
        n.obfs = "quic".into();
        n.hpkp = std::env::var("SHADOWCORE_SNELL_SESSION_CERT")
            .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
            .unwrap_or_default();
        n.sni = "snell-quic.test".into();
        udp_round_trip_node(n, "v5 obfs=quic");
    }

    /// `usesQUICProxy` end to end: v5 + `udp=2` + a QUIC sniff takes the
    /// raw-UDP channel — the Go peer's snell udp relay opens the sealed
    /// bind record and echoes payloads back, proving the bind and the
    /// flag-0x80 raw legs against an independent stack.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_quic_proxy_relay_round_trips() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node(&host, port, 5);
        n.udp = 2;
        let (thost, tport) = env_addr("SHADOWCORE_INTEROP_UDP_TARGET");
        let backend = new(&n).expect("backend");
        let mut chan = backend.dial_udp(&thost, tport, 3, true).expect("dial_udp");
        let mut buf = [0u8; 2048];
        for msg in [
            b"SHADOWCORE-SNELL-QUIC".as_slice(),
            b"raw-second".as_slice(),
        ] {
            chan.send(msg).expect("send");
            let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
            loop {
                match chan.recv(&mut buf) {
                    Ok(got) => {
                        assert_eq!(&buf[..got], msg, "quic udp: echo differs");
                        break;
                    }
                    Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                        assert!(
                            std::time::Instant::now() < deadline,
                            "quic udp: node stalled before the echo"
                        );
                        std::thread::sleep(std::time::Duration::from_millis(5));
                    }
                    Err(e) => panic!("quic udp: {e}"),
                }
            }
        }
    }

    /// selfTLS on a legacy path: `obfs=ssl` is not a LABEL_29 flag — it
    /// wraps the whole socket in pinned-cert TLS and the record layer
    /// rides inside, no obfs flag set.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell4_selftls_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node(&host, port, 4);
        n.obfs = "ssl".into();
        n.hpkp = std::env::var("SHADOWCORE_SNELL_SESSION_CERT")
            .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
            .unwrap_or_default();
        n.sni = "snell-session.test".into();
        tcp_round_trip_node(n, "v4 obfs=ssl");
    }

    /// v6 `unshaped`: the same record layer with pad 0 — proving the version
    /// dispatch reaches the unpadded first record.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_unshaped_tcp_round_trips_through_the_go_node() {
        tcp6_round_trip("unshaped");
    }

    /// v6 `unsafe-raw`: plaintext records — the framing is all that's left.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_raw_tcp_round_trips_through_the_go_node() {
        tcp6_round_trip("unsafe-raw");
    }

    /// v6 `shaped`: the seeded distributions — prefix lengths, pad targets,
    /// the IV scatter and the pad↔payload mixing all derived from the psk.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_shaped_tcp_round_trips_through_the_go_node() {
        tcp6_round_trip("shaped");
    }

    fn tcp6_round_trip(mode: &str) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&node6(&host, port, mode)).expect("backend");
        let mut s = backend
            .dial(&format!("{thost}:{tport}"))
            .expect("dial through snell6");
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
                        "snell6 {mode} tcp: stalled: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "snell6 {mode} tcp: marker missing in {:?}",
            String::from_utf8_lossy(&got)
        );
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_raw_udp_carries_a_datagram_both_ways() {
        udp6_round_trip("unsafe-raw");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_unshaped_udp_carries_a_datagram_both_ways() {
        udp6_round_trip("unshaped");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_shaped_udp_carries_a_datagram_both_ways() {
        udp6_round_trip("shaped");
    }

    fn udp6_round_trip(mode: &str) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let (thost, tport) = env_addr("SHADOWCORE_INTEROP_UDP_TARGET");
        let backend = new(&node6(&host, port, mode)).expect("backend");
        let mut chan = backend.dial_udp(&thost, tport, 1, false).expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-SNELL6-UDP";
        chan.send(MSG).expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "snell6 {mode} udp: echo differs");
                    return;
                }
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "snell6 {mode} udp: node stalled before the echo"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("snell6 {mode} udp: {e}"),
            }
        }
    }
}

#[cfg(test)]
mod session_tests {
    use super::*;
    use std::collections::VecDeque;

    fn snell(version: u8, mux: bool) -> Snell {
        // `supports_mux` reads the server's own fields — the node a real
        // config parse produces, not a bare default.
        let srv = Server {
            kind: "Snell".into(),
            version,
            mux,
            ..Server::default()
        };
        Snell {
            h2_pool: crate::backend::H2Pool::new(&srv),
            srv,
            host: "n.test".into(),
            port: 1,
            dial: crate::backend::DialAddr::fixed("n.test", 1),
            version,
            psk: "k".into(),
            method: "aes-256-gcm".into(),
            udp_mode: 0,
            v6mode: 0,
            mux,
            tls: None,
            mux_sessions: Mutex::new(Vec::new()),
        }
    }

    /// The `connectCommand`/`usesSessionCrypto` matrix from the binary: v2 is
    /// always a session (supportsMux is unconditional), v4–v6 only under
    /// `reuse`, v1/v3 never — `reuse` on v3 changes nothing.
    #[test]
    fn session_matrix_matches_the_binary() {
        for (v, mux, session, cmd) in [
            (1u8, false, false, 1u8),
            (1, true, false, 1),
            (2, false, true, 5),
            (2, true, true, 5),
            (3, false, false, 1),
            (3, true, false, 1), // reuse on v3: supportsMux stays false
            (4, false, false, 1),
            (4, true, true, 5),
            (5, false, false, 1),
            (5, true, true, 5),
            (6, false, false, 1),
            (6, true, true, 5),
        ] {
            let s = snell(v, mux);
            assert_eq!(s.uses_session_crypto(), session, "v{v} mux={mux}");
            assert_eq!(s.connect_command(), cmd, "v{v} mux={mux}");
        }
    }

    /// LABEL_29 reachability, same gate as `backendConnectWithHost`: the
    /// `http`/`tls` flag table applies to legacy v1–v5 streams only — v6
    /// and session streams return before it regardless of the obfs name.
    #[test]
    fn legacy_obfs_matches_the_label29_gate() {
        for (v, mux, expect) in [
            (1u8, false, true),
            (1, true, true),
            (2, false, false), // v2 is always a session
            (2, true, false),
            (3, false, true),
            (3, true, true),
            (4, false, true),
            (4, true, false), // reuse makes v4 a session
            (5, false, true),
            (5, true, false),
            (6, false, false),
            (6, true, false),
        ] {
            assert_eq!(snell(v, mux).legacy_obfs(), expect, "v{v} mux={mux}");
        }
    }

    /// A `dial_udp`-shaped node: `Server::default()` for the obfs field,
    /// loopback server address, and the knobs the QUIC predicate reads.
    fn qnode(sport: u16, v: u8, udp: u8, mux: bool, obfs: &str) -> Snell {
        let srv = Server {
            kind: "Snell".into(),
            obfs: obfs.into(),
            version: v,
            mux,
            ..Default::default()
        };
        Snell {
            h2_pool: crate::backend::H2Pool::new(&srv),
            srv,
            host: "127.0.0.1".into(),
            port: sport,
            dial: crate::backend::DialAddr::fixed("127.0.0.1", sport),
            version: v,
            psk: "snell-psk".into(),
            method: "aes-256-gcm".into(),
            udp_mode: udp,
            v6mode: 0,
            mux,
            tls: None,
            mux_sessions: Mutex::new(Vec::new()),
        }
    }

    /// `usesQUICProxy`'s full predicate — every clause must hold, so each
    /// leg that flips one clause falls through to the TCP-backed datagram
    /// path and dies on a refused connect to a dead port, while the two
    /// accepted obfs spellings ("" and "none") bind a live UDP channel.
    #[test]
    fn quic_proxy_predicate_matches_the_binary() {
        for (v, udp, mux, obfs, matched) in [
            (5u8, 2u8, true, "", true),  // isMux veto
            (5, 1, false, "", true),     // udp != 2
            (5, 2, false, "", false),    // !quicMatched
            (4, 2, false, "", true),     // version != 5
            (6, 2, false, "", true),     // version != 5
            (5, 2, false, "http", true), // obfs nonempty, not "none"
            (5, 2, false, "tls", true),  // same
            (3, 2, false, "", true),     // v3 is too old for the channel
        ] {
            let b = qnode(1, v, udp, mux, obfs);
            assert!(
                b.dial_udp("target.example", 443, 3, matched).is_err(),
                "v{v} udp={udp} mux={mux} obfs={obfs:?} matched={matched} must not take the quic channel"
            );
        }
        // `obfs=""` and `obfs="none"` both take the channel; UDP connect
        // succeeds against the dead port where every TCP leg refused.
        for obfs in ["", "none"] {
            qnode(1, 5, 2, false, obfs)
                .dial_udp("target.example", 443, 3, true)
                .unwrap_or_else(|e| panic!("obfs={obfs:?} must bind the quic channel: {e}"));
        }
    }

    /// The channel itself: first `send` goes out as one sealed v5 record
    /// whose plaintext is `01 01 00 ‖ hlen ‖ host ‖ port:2BE ‖ payload`,
    /// every later `send` is the raw payload, and `recv` returns raw
    /// datagrams — all on a plain UDP socket to the server.
    #[test]
    fn quic_proxy_binds_once_then_rides_raw() {
        let server = UdpSocket::bind("127.0.0.1:0").expect("bind server");
        let sport = server.local_addr().unwrap().port();
        let b = qnode(sport, 5, 2, false, "");
        let mut ch = b.dial_udp("quic.example", 443, 3, true).expect("dial_udp");

        ch.send(b"ping").expect("bind datagram");
        let mut buf = [0u8; 2048];
        let (n, peer) = server.recv_from(&mut buf).expect("bind packet");
        let mut opener = snell::V45Opener::client(b"snell-psk");
        opener.feed(&buf[..n]);
        let mut expected = vec![0x01, 0x01, 0x00, 0x0C];
        expected.extend_from_slice(b"quic.example");
        expected.extend_from_slice(&443u16.to_be_bytes());
        expected.extend_from_slice(b"ping");
        match opener.next().expect("open bind") {
            Some(snell::V45Record::Data(pt)) => assert_eq!(pt, expected),
            _ => panic!("bind packet is not a data record"),
        }

        // Flag 0x80 latched: the next datagram is raw payload.
        ch.send(b"raw-dgram").expect("raw datagram");
        let (n, _) = server.recv_from(&mut buf).expect("raw packet");
        assert_eq!(&buf[..n], b"raw-dgram");

        // Reads pass through untouched.
        server.send_to(b"a-reply", peer).expect("reply");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(2 as u64);
        let n = loop {
            match ch.recv(&mut buf) {
                Ok(n) => break n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "reply never arrived");
                    crate::testscale::idle_pause();
                }
                Err(e) => panic!("recv: {e}"),
            }
        };
        assert_eq!(&buf[..n], b"a-reply");
    }

    struct PipeState {
        reads: VecDeque<Vec<u8>>,
        written: Vec<u8>,
        closed: bool,
    }
    struct Pipe {
        st: Arc<Mutex<PipeState>>,
    }
    impl Read for Pipe {
        fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
            let mut g = self.st.lock().unwrap();
            if let Some(c) = g.reads.pop_front() {
                let n = c.len().min(buf.len());
                buf[..n].copy_from_slice(&c[..n]);
                Ok(n)
            } else if g.closed {
                Ok(0)
            } else {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
    }
    impl Write for Pipe {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.st.lock().unwrap().written.extend_from_slice(buf);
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
    }

    fn session_with(reads: &[&[u8]]) -> (SnellSession, Arc<Mutex<PipeState>>) {
        let st = Arc::new(Mutex::new(PipeState {
            reads: reads.iter().map(|c| c.to_vec()).collect(),
            written: Vec::new(),
            closed: false,
        }));
        let s = SnellSession::new(Box::new(Pipe { st: st.clone() }));
        (s, st)
    }

    /// Status byte 0 then payload passthrough — even when the byte arrives
    /// in the same read as data, and writes go through untouched.
    #[test]
    fn session_consumes_status_then_passes_plaintext() {
        let (mut s, st) = session_with(&[b"\x00hello", b"world"]);
        let mut buf = [0u8; 16];
        let n = s.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"hello");
        let n = s.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"world");
        s.write_all(b"raw-app").unwrap();
        assert_eq!(&st.lock().unwrap().written, b"raw-app");
    }

    /// A nonzero status is a named refusal with the peer's reason text.
    #[test]
    fn session_reports_a_refused_status() {
        let (mut s, _st) = session_with(&[b"\x02\x00busy"]);
        let e = s.read(&mut [0u8; 16]).unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::InvalidData);
        assert!(e.to_string().contains("refused (2)"), "{e}");
        assert!(e.to_string().contains("busy"), "{e}");
    }

    /// A fragmented status byte waits rather than erroring — the session
    /// keeps WouldBlock semantics from the transport.
    #[test]
    fn session_status_wait_preserves_wouldblock() {
        let (mut s, _st) = session_with(&[]);
        let e = s.read(&mut [0u8; 16]).unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
    }

    // --- `DLWSnellSession` loopback harness -------------------------------
    //
    // A minimal snell-v4 session peer: one TCP conn whose record stream
    // carries a self-target `cmd=1` session head then serial `cmd=5`
    // member requests — head record, `[00]` status record, data echo,
    // empty-record FIN both ways. `conns` counts accepted sockets so the
    // tests observe the group's pool behavior; `violations` records any
    // wire-shape breach the peer notices.
    struct SessPeer {
        port: u16,
        conns: Arc<std::sync::atomic::AtomicUsize>,
        violations: Arc<Mutex<Vec<String>>>,
    }

    fn spawn_session_peer() -> SessPeer {
        let l = std::net::TcpListener::bind("127.0.0.1:0").expect("peer bind");
        let port = l.local_addr().unwrap().port();
        let peer = SessPeer {
            port,
            conns: Arc::new(std::sync::atomic::AtomicUsize::new(0)),
            violations: Arc::new(Mutex::new(Vec::new())),
        };
        let (conns, violations) = (peer.conns.clone(), peer.violations.clone());
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let conn = match conn {
                    Ok(c) => c,
                    Err(_) => return,
                };
                conns.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                let v = violations.clone();
                std::thread::spawn(move || session_peer_conn(conn, port, v));
            }
        });
        peer
    }

    /// One accepted conn: `backendReadData`'s mirror — open records until
    /// EOF, heads positionally (after the session head and after every FIN).
    fn session_peer_conn(mut conn: TcpStream, self_port: u16, violations: Arc<Mutex<Vec<String>>>) {
        let mut op = snell::V45Opener::client(b"snell-psk");
        let mut se = snell::V45Sealer::client(b"snell-psk").expect("sealer");
        let mut buf = [0u8; 16 * 1024];
        // 1 = expect the session anchor head, 5 = expect a member head,
        // 0 = relay records for the live member.
        let mut expect_head = 1u8;
        loop {
            let unit = loop {
                match op.next() {
                    Ok(Some(r)) => break r,
                    Ok(None) => {}
                    Err(e) => {
                        violations.lock().unwrap().push(format!("record open: {e}"));
                        return;
                    }
                }
                match conn.read(&mut buf) {
                    Ok(0) => return,
                    Ok(n) => op.feed(&buf[..n]),
                    Err(_) => return,
                }
            };
            match unit {
                snell::V45Record::Fin => {
                    // Member FIN → answer the zero record and arm for the
                    // next member head.
                    let mut out = Vec::new();
                    se.seal_fin(&mut out).expect("fin seal");
                    if conn.write_all(&out).is_err() {
                        return;
                    }
                    expect_head = 5;
                }
                snell::V45Record::Data(d) => {
                    if expect_head == 0 {
                        // Relay payload → echo it back.
                        let mut out = Vec::new();
                        if se.seal(&mut out, &d, false).is_err() || conn.write_all(&out).is_err() {
                            return;
                        }
                        continue;
                    }
                    // A head record: `[01][cmd][00][hlen][host][port:2BE]`.
                    let bad = d.len() < 6
                        || d[0] != 0x01
                        || d[1] != expect_head
                        || d[2] != 0
                        || d.len() != 4 + d[3] as usize + 2;
                    if bad {
                        violations
                            .lock()
                            .unwrap()
                            .push(format!("bad head (want cmd {expect_head}): {d:02x?}"));
                        return;
                    }
                    let hl = d[3] as usize;
                    let host = String::from_utf8_lossy(&d[4..4 + hl]).into_owned();
                    let port = u16::from_be_bytes([d[4 + hl], d[5 + hl]]);
                    if expect_head == 1 {
                        // The session anchor: `handshakeBuffer` targets the
                        // server itself (`backendConnectWithHost` host:port).
                        if host != "127.0.0.1" || port != self_port {
                            violations.lock().unwrap().push(format!(
                                "session head targets {host}:{port}, not self :{self_port}"
                            ));
                            return;
                        }
                        expect_head = 5;
                    } else {
                        // Member head → one `[00]` status record.
                        let mut out = Vec::new();
                        se.seal(&mut out, &[0x00], false).expect("status seal");
                        if conn.write_all(&out).is_err() {
                            return;
                        }
                        expect_head = 0;
                    }
                }
            }
        }
    }

    /// A v4 `reuse` node pointed at the loopback peer.
    fn mux_backend(port: u16) -> Snell {
        let n = Server {
            kind: "Snell".into(),
            host: "127.0.0.1".into(),
            port,
            password: "snell-psk".into(),
            version: 4,
            mux: true,
            ..Default::default()
        };
        Snell {
            h2_pool: crate::backend::H2Pool::new(&n),
            host: n.host.clone(),
            port: n.port,
            dial: n.dial_addr(),
            version: 4,
            psk: n.password.clone(),
            method: String::new(),
            udp_mode: 0,
            v6mode: 0,
            mux: true,
            tls: None,
            srv: n,
            mux_sessions: Mutex::new(Vec::new()),
        }
    }

    /// Read one payload through the status-byte consumption.
    fn read_payload(s: &mut SnellMuxStream) -> Vec<u8> {
        let mut buf = [0u8; 4096];
        let n = s.read(&mut buf).expect("member read");
        buf[..n].to_vec()
    }

    /// The head/echo/status/FIN wire — `open`'s cmd-5 member head gets its
    /// status byte stripped, payloads echo, `shutdown_write` sends the
    /// empty record and the peer's FIN drains to `Ok(0)`. Then the pooled
    /// conn takes member two on the same socket.
    #[test]
    fn snell_mux_members_share_one_conn_sequentially() {
        let peer = spawn_session_peer();
        let backend = mux_backend(peer.port);
        let mut buf = [0u8; 4096];

        let mut m1 = backend.mux_session("target.one", 443).expect("member 1");
        m1.write_all(b"ping-one").expect("m1 write");
        assert_eq!(read_payload(&mut m1), b"ping-one");
        m1.shutdown_write().expect("m1 fin");
        // The peer's zero record ends the member (`removeStreamId`) — the
        // conn goes idle and the pool may reuse it.
        assert_eq!(m1.read(&mut buf).expect("m1 fin read"), 0);
        drop(m1);

        let mut m2 = backend.mux_session("target.two", 8443).expect("member 2");
        m2.write_all(b"ping-two").expect("m2 write");
        assert_eq!(read_payload(&mut m2), b"ping-two");
        drop(m2);

        assert_eq!(
            peer.conns.load(std::sync::atomic::Ordering::SeqCst),
            1,
            "member 2 must reuse the pooled session conn"
        );
        assert!(peer.violations.lock().unwrap().is_empty());
    }

    /// `isFull` = any live member → a second `dial` while member one is
    /// open dials a SECOND conn — the `isPoolMode` branch of
    /// `sessionWithServer`.
    #[test]
    fn snell_mux_full_session_spawns_a_second_conn() {
        let peer = spawn_session_peer();
        let backend = mux_backend(peer.port);
        let mut m1 = backend.mux_session("a.test", 1).expect("member 1");
        let mut m2 = backend.mux_session("b.test", 2).expect("member 2");
        // The sessions are independent conns; each echo comes back on the
        // conn that carried the request.
        m1.write_all(b"one").unwrap();
        m2.write_all(b"two").unwrap();
        assert_eq!(read_payload(&mut m1), b"one");
        assert_eq!(read_payload(&mut m2), b"two");
        drop(m1);
        drop(m2);
        assert_eq!(
            peer.conns.load(std::sync::atomic::Ordering::SeqCst),
            2,
            "a busy session must not take a second member"
        );
        assert!(peer.violations.lock().unwrap().is_empty());
    }

    /// A nonzero member status is a named refusal — code at byte 0,
    /// reserved byte, then the reason text.
    #[test]
    fn snell_mux_member_status_refusal() {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let mut conn = l.accept().unwrap().0;
            let mut op = snell::V45Opener::client(b"snell-psk");
            let mut se = snell::V45Sealer::client(b"snell-psk").unwrap();
            let mut buf = [0u8; 4096];
            let mut heads = 0;
            loop {
                let unit = loop {
                    match op.next() {
                        Ok(Some(r)) => break r,
                        _ => {}
                    }
                    match conn.read(&mut buf) {
                        Ok(0) => return,
                        Ok(n) => op.feed(&buf[..n]),
                        Err(_) => return,
                    }
                };
                if let snell::V45Record::Data(_) = unit {
                    heads += 1;
                    if heads == 2 {
                        // member head → refusal status `[01][00]"busy"`.
                        let mut out = Vec::new();
                        se.seal(&mut out, b"\x01\x00busy", false).unwrap();
                        conn.write_all(&out).unwrap();
                    }
                }
            }
        });
        let backend = mux_backend(port);
        let mut m = backend.mux_session("no.test", 9).expect("member");
        let e = m.read(&mut [0u8; 32]).unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::InvalidData);
        assert!(e.to_string().contains("refused (1)"), "{e}");
        assert!(e.to_string().contains("busy"), "{e}");
    }

    /// Peer-side record read — feed bytes into the opener until a unit
    /// completes; `None` means the conn ended or a record failed.
    fn peer_next(op: &mut snell::V45Opener, conn: &mut TcpStream) -> Option<snell::V45Record> {
        let mut buf = [0u8; 16 * 1024];
        loop {
            if let Ok(Some(r)) = op.next() {
                return Some(r);
            }
            match conn.read(&mut buf) {
                Ok(0) | Err(_) => return None,
                Ok(n) => op.feed(&buf[..n]),
            }
        }
    }

    /// Peer-side record write.
    fn peer_send(se: &mut snell::V45Sealer, conn: &mut TcpStream, data: &[u8]) {
        let mut out = Vec::new();
        se.seal(&mut out, data, false).expect("peer seal");
        conn.write_all(&out).expect("peer write");
    }

    /// Consume the anchor head and answer one member head with `[00]`.
    fn peer_accept_member(
        conn: &mut TcpStream,
        op: &mut snell::V45Opener,
        se: &mut snell::V45Sealer,
    ) {
        let anchor = match peer_next(op, conn) {
            Some(snell::V45Record::Data(d)) => d,
            _ => panic!("anchor missing"),
        };
        assert!(
            anchor.len() >= 6 && anchor[0] == 1 && anchor[1] == 1,
            "anchor {anchor:02x?}"
        );
        let head = match peer_next(op, conn) {
            Some(snell::V45Record::Data(d)) => d,
            _ => panic!("member head missing"),
        };
        assert!(
            head.len() >= 6 && head[0] == 1 && head[1] == 5,
            "member head {head:02x?}"
        );
        peer_send(se, conn, &[0x00]);
    }

    /// `tcpSocketDidDisconnect` with err==nil — the server closed cleanly:
    /// a live member drains its queue then reports `Ok(0)`, never a dead
    /// error.
    #[test]
    fn snell_mux_clean_eof_drains_members_to_eof() {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let mut conn = l.accept().unwrap().0;
            let mut op = snell::V45Opener::client(b"snell-psk");
            let mut se = snell::V45Sealer::client(b"snell-psk").unwrap();
            peer_accept_member(&mut conn, &mut op, &mut se);
            // One payload record, then a clean transport close.
            if let Some(snell::V45Record::Data(d)) = peer_next(&mut op, &mut conn) {
                peer_send(&mut se, &mut conn, &d);
            }
            drop(conn);
        });
        let backend = mux_backend(port);
        let mut m = backend.mux_session("eof.test", 443).expect("member");
        m.write_all(b"tail").unwrap();
        let mut got = Vec::new();
        let mut buf = [0u8; 256];
        loop {
            match m.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) => panic!("clean EOF must end the member, not fail it: {e}"),
            }
        }
        assert_eq!(got, b"tail");
        drop(m);
    }

    /// `waitingForFIN`: while member one's FIN is in flight the session is
    /// still `isFull` — member two gets its own conn — and the peer's late
    /// zero record still lands on member one, not member two.
    #[test]
    fn snell_mux_fin_in_flight_keeps_the_session_full() {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let conns = Arc::new(std::sync::atomic::AtomicUsize::new(0));
        let (fin_tx, fin_rx) = std::sync::mpsc::channel::<()>();
        let conns_t = conns.clone();
        std::thread::spawn(move || {
            let mut fin_rx = Some(fin_rx);
            for conn in l.incoming() {
                let mut conn = conn.unwrap();
                let n = conns_t.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                // Only conn one waits on the gate.
                let gate = fin_rx.take();
                std::thread::spawn(move || {
                    let mut op = snell::V45Opener::client(b"snell-psk");
                    let mut se = snell::V45Sealer::client(b"snell-psk").unwrap();
                    peer_accept_member(&mut conn, &mut op, &mut se);
                    loop {
                        match peer_next(&mut op, &mut conn) {
                            Some(snell::V45Record::Data(d)) => peer_send(&mut se, &mut conn, &d),
                            Some(snell::V45Record::Fin) => {
                                // Conn 1: hold the FIN answer until the
                                // test opens member two — `waitingForFIN`
                                // keeps the session full that long.
                                if n == 0 {
                                    if let Some(rx) = &gate {
                                        rx.recv().ok();
                                    }
                                }
                                let mut out = Vec::new();
                                se.seal_fin(&mut out).unwrap();
                                conn.write_all(&out).ok();
                                return;
                            }
                            None => return,
                        }
                    }
                });
            }
        });
        let backend = mux_backend(port);
        let mut m1 = backend.mux_session("one.test", 1).expect("member 1");
        m1.write_all(b"first").unwrap();
        assert_eq!(read_payload(&mut m1), b"first");
        m1.shutdown_write().expect("m1 fin");
        // The FIN is on the wire but the peer holds its answer — the
        // session stays full, so member two must open conn two.
        let mut m2 = backend.mux_session("two.test", 2).expect("member 2");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        while conns.load(std::sync::atomic::Ordering::SeqCst) < 2 {
            assert!(
                std::time::Instant::now() < deadline,
                "conn two never landed"
            );
            std::thread::sleep(std::time::Duration::from_millis(2));
        }
        m2.write_all(b"second").unwrap();
        assert_eq!(read_payload(&mut m2), b"second");
        // Release conn one's FIN — member one drains to EOF.
        fin_tx.send(()).ok();
        let mut buf = [0u8; 64];
        assert_eq!(m1.read(&mut buf).expect("m1 drains"), 0);
        drop(m1);
        drop(m2);
    }

    /// Two racing `mux_session` calls must not both attach to one idle
    /// session — the binary serializes pick+attach on its queue, so the
    /// pool does the same under one lock.
    #[test]
    fn snell_mux_concurrent_dials_never_double_attach() {
        let peer = spawn_session_peer();
        let backend = Arc::new(mux_backend(peer.port));
        let mut joins = Vec::new();
        for i in 0..2 {
            let b = backend.clone();
            joins.push(std::thread::spawn(move || {
                let mut m = b
                    .mux_session(&format!("t{i}.test"), i as u16)
                    .expect("member");
                m.write_all(format!("ping-{i}").as_bytes()).unwrap();
                let mut buf = [0u8; 64];
                let n = m.read(&mut buf).unwrap();
                assert_eq!(&buf[..n], format!("ping-{i}").as_bytes());
            }));
        }
        for j in joins {
            j.join().unwrap();
        }
        assert_eq!(
            peer.conns.load(std::sync::atomic::Ordering::SeqCst),
            2,
            "racing dials must land on separate session conns"
        );
        assert!(peer.violations.lock().unwrap().is_empty());
    }

    /// A severed conn mid-member is `muxSessionDidDisconnect` with an
    /// error — the member sees Err, not a clean EOF.
    #[test]
    fn snell_mux_broken_transport_is_an_error() {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let mut conn = l.accept().unwrap().0;
            let mut op = snell::V45Opener::client(b"snell-psk");
            let mut se = snell::V45Sealer::client(b"snell-psk").unwrap();
            peer_accept_member(&mut conn, &mut op, &mut se);
            // Corrupt the record stream — a decrypt failure is the
            // `backendReadData` state=2 path: `failWithReason`, not EOF.
            // 64 bytes covers the IV + a full sealed header, so the opener
            // reaches the GCM open and fails it rather than parking pending.
            conn.write_all(&[0xdeu8; 64]).ok();
            // Keep the conn open so the client reads the garbage.
            std::thread::sleep(std::time::Duration::from_secs(3));
        });
        let backend = mux_backend(port);
        let mut m = backend.mux_session("rst.test", 9).expect("member");
        m.write_all(b"go").unwrap();
        let mut buf = [0u8; 64];
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        loop {
            match m.read(&mut buf) {
                Ok(0) => panic!("a reset session is not a clean EOF"),
                Ok(_) => {}
                Err(_) => break,
            }
            assert!(std::time::Instant::now() < deadline, "reset never surfaced");
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
    }
}

#[cfg(test)]
mod session_interop {
    use super::*;
    use crate::backend::Server;
    use std::io::{Read, Write};

    fn env_addr(name: &str) -> (String, u16) {
        let v = std::env::var(name).unwrap_or_else(|_| panic!("{name} not set"));
        let (h, p) = v.rsplit_once(':').unwrap();
        (h.to_string(), p.parse().unwrap())
    }

    fn node(host: &str, port: u16, version: u8) -> Server {
        Server {
            kind: "Snell".into(),
            host: host.into(),
            port,
            password: "snell-psk".into(),
            version,
            ..Default::default()
        }
    }

    fn node6(host: &str, port: u16, mode: &str) -> Server {
        let mut s = node(host, port, 6);
        s.mode = mode.into();
        s
    }

    fn session_round_trip(version: u8, mux: bool, tls: bool) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        session_round_trip_server(
            Server {
                kind: "Snell".into(),
                host: host.into(),
                port,
                password: "snell-psk".into(),
                version,
                mux,
                tls,
                sni: if tls {
                    "snell-session.test".into()
                } else {
                    String::new()
                },
                hpkp: std::env::var("SHADOWCORE_SNELL_SESSION_CERT")
                    .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
                    .unwrap_or_default(),
                ..Default::default()
            },
            &format!("v{version}"),
        );
    }

    /// One member of a `DLWSnellSession`: the dial writes the cmd-5 head
    /// through the session conn, the status byte and reply come back as
    /// records. The origin marker is the assertion.
    fn session_round_trip_server(n: Server, tag: &str) {
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&n).expect("backend");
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
                        "snell {tag} session tcp: stalled waiting for the origin: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        panic!("snell {tag} session tcp: origin never answered: {got:?}");
    }

    /// v2 is always a `DLWSnellSession`: the SS record stream carries a
    /// cmd-5 self-target anchor, then each member is a sealed cmd-5 head +
    /// status record + payload records + an empty-record FIN.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell2_session_tcp_round_trips_through_the_go_node() {
        session_round_trip(2, false, false);
    }

    /// `reuse=true` on v5: the V45 record layer seals the self-target
    /// anchor and each member's cmd-5 head — here inside pinned-cert TLS.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_reuse_session_tcp_round_trips_over_tls() {
        session_round_trip(5, true, true);
    }

    /// v4 + reuse on plain TCP: the bare record layer session.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell4_reuse_session_tcp_round_trips_through_the_go_node() {
        session_round_trip(4, true, false);
    }

    /// v6 + reuse per mode: shaped is the V60 layer, unshaped is V45 with
    /// pad 0, unsafe-raw is plaintext records — the session dialect is
    /// identical around each.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_shaped_reuse_session_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node6(&host, port, "shaped");
        n.mux = true;
        session_round_trip_server(n, "v6 shaped");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_unshaped_reuse_session_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node6(&host, port, "unshaped");
        n.mux = true;
        session_round_trip_server(n, "v6 unshaped");
    }

    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell6_raw_reuse_session_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let mut n = node6(&host, port, "unsafe-raw");
        n.mux = true;
        session_round_trip_server(n, "v6 unsafe-raw");
    }

    /// The pooled session conn survives a member: `dial` #2 on the same
    /// backend reuses the conn the first member's FIN freed — the Go peer
    /// sees two sequential cmd-5 requests on one socket.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell4_reuse_session_sequential_members_share_one_conn() {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let mut n = node(&host, port, 4);
        n.mux = true;
        let backend = new(&n).expect("backend");
        for member in 0..2 {
            let mut s = backend
                .dial(&format!("{thost}:{tport}"))
                .unwrap_or_else(|e| panic!("member {member} dial: {e}"));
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
                            break;
                        }
                    }
                    Err(e) => {
                        assert!(
                            std::time::Instant::now() < deadline,
                            "member {member}: stalled: {e}"
                        );
                        std::thread::sleep(std::time::Duration::from_millis(5));
                    }
                }
            }
            assert!(
                got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
                "member {member}: origin never answered: {got:?}"
            );
            // The member's drop writes the FIN record; the session slot
            // stays tracked until the peer's FIN lands.
            drop(s);
        }
    }
}
