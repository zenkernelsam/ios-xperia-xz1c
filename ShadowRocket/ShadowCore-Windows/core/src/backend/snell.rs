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
use crate::io_util::{Stream, TcpStreamBox};
use crate::snell;
use crate::tls;
use std::io::{self, Read, Write};
use std::net::{TcpStream, ToSocketAddrs, UdpSocket};
use std::sync::{Arc, Mutex};

struct Snell {
    /// The full node — `httpRequstWrap`/`randomHost` need the obfs knobs
    /// (path, headers, random_hosts, peer), not just the dial fields.
    srv: Server,
    host: String,
    port: u16,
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
    tls: Option<(String, String)>,
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Snell needs a host and a port".into());
    }
    if srv.password.is_empty() {
        return Err("Snell needs a psk (password field)".into());
    }
    let version = if srv.version == 0 { 1 } else { srv.version };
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
        "" | "wss" | "ssl" | "http" | "tls" | "quic" => {}
        _ => {
            return Err(format!(
                "snell obfs {:?} is not one of the names its table knows \
                 (http, tls, wss, ssl, quic)",
                srv.obfs
            ));
        }
    }
    // `obfs=quic` carries TLS inside the QUIC transport (`backendTlsSettings`
    // feeds `DLWQuicSocket` directly) — the selfTLS wrap does not apply and a
    // pinned cert is not required there.
    let tls = if wants_tls && srv.obfs != "quic" {
        if srv.cert.is_empty() {
            return Err("snell tls session needs a pinned certificate (cert=)".into());
        }
        Some((
            if srv.sni.is_empty() {
                srv.host.clone()
            } else {
                srv.sni.clone()
            },
            srv.cert.clone(),
        ))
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
        version,
        psk: srv.password.clone(),
        method,
        udp_mode: srv.udp,
        v6mode,
        mux: srv.mux,
        tls,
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
        let t = TcpStream::connect((self.host.as_str(), self.port))?;
        t.set_nodelay(true).ok();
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
        if self.srv.obfs == "quic" {
            return self.quic_transport();
        }
        let tcp = self.tcp()?;
        Ok(match &self.tls {
            Some((sni, cert)) => {
                let roots = std::sync::Arc::new(tls::pinned_roots(cert)?);
                Box::new(tls::connect(tcp, sni, roots)?)
            }
            None => Box::new(TcpStreamBox(tcp)),
        })
    }

    /// `-[DLWQuicSocket setupQuicConnection]`: QUIC v1 over UDP to the node,
    /// one bidirectional stream carrying the snell bytes unchanged. The TLS
    /// settings come from `backendTlsSettings` — `sni` (else the server
    /// host) as the peer name, the pinned certificate or `allow_insecure`
    /// for verification, and `alpns` else the `hq-29`/`h2` defaults.
    fn quic_transport(&self) -> io::Result<Box<dyn Stream>> {
        let remote = (self.host.as_str(), self.port)
            .to_socket_addrs()?
            .next()
            .ok_or_else(|| {
                io::Error::new(
                    io::ErrorKind::NotFound,
                    format!("snell: cannot resolve {}:{}", self.host, self.port),
                )
            })?;
        let mut cfg = if self.srv.allow_insecure {
            tls::insecure_config()
        } else {
            let roots = if self.srv.cert.is_empty() {
                rustls::RootCertStore::from_iter(webpki_roots::TLS_SERVER_ROOTS.iter().cloned())
            } else {
                tls::pinned_roots(&self.srv.cert)?
            };
            rustls::ClientConfig::builder()
                .with_root_certificates(roots)
                .with_no_client_auth()
        };
        cfg.alpn_protocols = if self.srv.alpn.is_empty() {
            vec![b"hq-29".to_vec(), b"h2".to_vec()]
        } else {
            self.srv
                .alpn
                .split(',')
                .map(|s| s.trim().as_bytes().to_vec())
                .collect()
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
            crate::quic::transport_config(self.srv.keepalive, &self.srv.proto),
        )?))
    }

    /// The transport the record/handshake layers sit on. selfTLS
    /// (`server.tls`, or `obfs=wss|ssl` per `supportsSelfTLS`) is the
    /// socket layer — real TLS on the TCP before any write flag applies —
    /// and LABEL_29 then wraps the writes: `obfs=http`→flag 4 (`HttpWrap`;
    /// Snell is not the VMess class, so the response accepts only
    /// 101/200), `obfs=tls`→flag 8 (`TlsObfs` over `randomHost`).
    fn obfs_transport(&self) -> io::Result<Box<dyn Stream>> {
        let mut io = self.base_transport()?;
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
    fn dial13(&self, head: &[u8]) -> io::Result<Box<dyn Stream>> {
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
            self.obfs_transport()?,
            super::ss::Params {
                master: ss::evp_bytes_to_key(self.psk.as_bytes(), key_len),
                method: self.method.clone(),
                key_len,
                salt_len: key_len,
                cap: ss::MAX_CHUNK,
                read_cap: ss::MAX_CHUNK,
                subkey: super::ss::Subkey::Ss,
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
        self.base_transport()
    }

    /// The session connect (`cmd 5`): the handshake is plaintext inside the
    /// transport, the one-byte status reply still applies, then the stream
    /// passes through untouched — the session's crypto lives in TLS, not
    /// the record layer.
    fn dial_session(&self, head: &[u8]) -> io::Result<SnellSession> {
        let mut s = self.transport()?;
        s.write_all(head)?;
        Ok(SnellSession::new(s))
    }

    /// The v4/v5 connect: seal the handshake into the first records, blocking
    /// until it is on the wire like every other backend's dial.
    fn dial45(&self, head: &[u8]) -> io::Result<Snell45> {
        self.dial45_with(
            head,
            snell::RecSealer::V45(snell::V45Sealer::client(self.psk.as_bytes())?),
            snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
        )
    }

    /// The v6 `shaped` connect: the seeded-distribution record layer —
    /// prefix/pad sizes, IV scatter and pad↔payload mixing all psk-derived.
    fn dial60(&self, head: &[u8]) -> io::Result<Snell45> {
        self.dial45_with(
            head,
            snell::RecSealer::V60(snell::V60Sealer::client(self.psk.as_bytes())?),
            snell::RecOpener::V60(snell::V60Opener::client(self.psk.as_bytes())?),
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
    ) -> io::Result<Snell45> {
        let io = self.obfs_transport()?;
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
    fn dial6(&self, head: &[u8]) -> io::Result<Snell6> {
        let s = Snell6::new(self.obfs_transport()?);
        let mut head_wire = Vec::new();
        snell::seal_v6_raw(&mut head_wire, head, false)?;
        s.tcp.lock().expect("transport").write_all(&head_wire)?;
        Ok(s)
    }
}

impl Backend for Snell {
    fn name(&self) -> &str {
        "Snell"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidInput, "want host:port"))?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;
        let host = host.trim_matches(|c| c == '[' || c == ']');
        let head = snell::handshake(self.connect_command(), host, port)?;
        if self.uses_session_crypto() {
            return Ok(Box::new(self.dial_session(&head)?));
        }
        if self.version <= 3 {
            self.dial13(&head)
        } else if self.version == 6 {
            match self.v6mode {
                0 => Ok(Box::new(self.dial60(&head)?)),
                1 => Ok(Box::new(self.dial45_with(
                    &head,
                    snell::RecSealer::V45(snell::V45Sealer::client_unpadded(self.psk.as_bytes())?),
                    snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
                )?)),
                _ => Ok(Box::new(self.dial6(&head)?)),
            }
        } else {
            // Snell45 consumes the status byte itself on the read side; the
            // Snell13 wrapper only belongs on the Shadowsocks inner stream.
            Ok(Box::new(self.dial45(&head)?))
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
                self.host.as_str(),
                self.port,
                &self.psk,
                host,
                port,
            )?));
        }
        let addr = snell::udp_addr(host, port, atyp)?;
        let head = snell::handshake_udp();
        if self.version <= 3 {
            let inner = self.dial13(&head)?;
            Ok(Box::new(Snell13Udp {
                inner,
                addr,
                pending: std::collections::VecDeque::new(),
            }))
        } else if self.version == 6 {
            match self.v6mode {
                0 | 1 => {
                    let s = if self.v6mode == 0 {
                        self.dial60(&head)?
                    } else {
                        self.dial45_with(
                            &head,
                            snell::RecSealer::V45(snell::V45Sealer::client_unpadded(
                                self.psk.as_bytes(),
                            )?),
                            snell::RecOpener::V45(snell::V45Opener::client(self.psk.as_bytes())),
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
                    let s = self.dial6(&head)?;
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
            let s = self.dial45(&head)?;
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
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.shutdown_write()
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
        write_pending(&mut **io, &mut w.out, &mut w.out_off)
    }
}

impl Stream for Snell45 {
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
        let addr = (srv_host, srv_port)
            .to_socket_addrs()?
            .next()
            .ok_or_else(|| {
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
        write_pending(
            &mut **self.tcp.lock().expect("transport"),
            &mut w.out,
            &mut w.out_off,
        )
    }
}

impl Stream for Snell6 {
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
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("session").s.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.inner.lock().expect("session").s.wants_write()
    }
}

#[cfg(test)]
mod tests {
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
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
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
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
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
            s.cert = "cert.der".into(); // selfTLS needs the pinned cert
            new(&s).unwrap_or_else(|e| panic!("obfs={name:?} should build: {e}"));
        }
        // `quic` is `isSingleQuic` — a transport, not a wrap; its TLS lives
        // in QUIC itself so no pinned cert is demanded at build.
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
        n.cert = std::env::var("SHADOWCORE_SNELL_SESSION_CERT").unwrap_or_default();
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
        n.cert = std::env::var("SHADOWCORE_SNELL_SESSION_CERT").unwrap_or_default();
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
            let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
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
        n.cert = std::env::var("SHADOWCORE_SNELL_SESSION_CERT").unwrap_or_default();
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
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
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
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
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
        Snell {
            // `supports_mux` reads the server's own fields — the node a real
            // config parse produces, not a bare default.
            srv: Server {
                kind: "Snell".into(),
                version,
                mux,
                ..Server::default()
            },
            host: "n.test".into(),
            port: 1,
            version,
            psk: "k".into(),
            method: "aes-256-gcm".into(),
            udp_mode: 0,
            v6mode: 0,
            mux,
            tls: None,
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
        Snell {
            srv: Server {
                kind: "Snell".into(),
                obfs: obfs.into(),
                version: v,
                mux,
                ..Default::default()
            },
            host: "127.0.0.1".into(),
            port: sport,
            version: v,
            psk: "snell-psk".into(),
            method: "aes-256-gcm".into(),
            udp_mode: udp,
            v6mode: 0,
            mux,
            tls: None,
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
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(2);
        let n = loop {
            match ch.recv(&mut buf) {
                Ok(n) => break n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "reply never arrived");
                    std::thread::yield_now();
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

    fn session_round_trip(version: u8, mux: bool, tls: bool) {
        let (host, port) = env_addr("SHADOWCORE_SNELL_INTEROP");
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&Server {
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
            cert: std::env::var("SHADOWCORE_SNELL_SESSION_CERT").unwrap_or_default(),
            ..Default::default()
        })
        .expect("backend");
        let mut s = backend.dial(&format!("{thost}:{tport}")).expect("dial");
        s.write_all(b"GET / HTTP/1.0\r\nHost: x\r\n\r\n")
            .expect("request");
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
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
                        "snell v{version} session tcp: stalled waiting for the origin: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        panic!("snell v{version} session tcp: origin never answered: {got:?}");
    }

    /// v2 is always a session stream: plaintext `01 00 05` + status + raw
    /// bytes on a plain TCP socket — the version with no record crypto.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell2_session_tcp_round_trips_through_the_go_node() {
        session_round_trip(2, false, false);
    }

    /// `reuse=true` on v5: the same cmd-5 plaintext stream, inside pinned-cert
    /// TLS — the session transport is what carries the confidentiality.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn snell5_reuse_session_tcp_round_trips_over_tls() {
        session_round_trip(5, true, true);
    }
}
