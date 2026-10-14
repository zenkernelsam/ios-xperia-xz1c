//! `DLWSudokuBackend` clone — KIP handshake over AEAD records over the
//! Sudoku puzzle-table obfuscation, optional HTTP-mask transport, optional
//! native mux session and UoT datagrams.
//!
//! Wire layering: `app → [mux frames] → KIP intent → record → obfs → [mask]`.
//! The handshake rides `ed=` inside the WebSocket upgrade for mask mode 1.

mod client;
pub(crate) mod config;
pub(crate) mod crypto;
pub(crate) mod gorand;
pub(crate) mod httpmask;
pub(crate) mod kip;
pub(crate) mod mux;
pub(crate) mod obfs;
pub(crate) mod record;
mod rng_cooked;

pub use client::Client;
pub use config::Cfg;

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::socks;

/// The session's `closeWithReason:` vocabulary — `NSError` domain
/// `DLWSudokuSessionError`, code 1, with these `localizedDescription`s.
fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}
use obfs::Obfs;
use record::Method;
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

/// One `createSudokuSettings` variant: a custom-table pick plus the
/// direction tables and hint already resolved.
struct Variant {
    custom: Option<String>,
    up: Arc<obfs::Table>,
    down: Arc<obfs::Table>,
    hint: u32,
    hint_flag: bool,
}

pub struct SudokuBackend {
    cfg: Cfg,
    variants: Vec<Variant>,
    method: Method,
    seed: String,
    /// `socket_kind != Plain` — a mux-typed socket bypasses the chain
    /// proxy in `connectToAddress:server:`.
    chain_exempt: bool,
    /// `plugin=shadow-tls` — the mimic handshake wraps the node socket
    /// before the sudoku stage (`supportsPluginForward`).
    stls: Option<crate::shadowtls::ShadowTlsCfg>,
}

/// `-[DLWServer sudoku_config]` validity gate + `createSudokuSettings`.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    let cfg = Cfg::parse(srv)?;
    let method = match cfg.method {
        config::METHOD_NONE => Method::None,
        config::METHOD_AES128 => Method::Aes128Gcm,
        _ => Method::Chacha20Poly1305,
    };
    // settings `var0`: the trimmed aead seed — tables, PSK, mask auth and the
    // table hint all derive from it; the raw password only feeds user_hash.
    let seed = crypto::aead_seed(&cfg.seed);
    let canon = crypto::canonical_mode(&cfg.table_mode);
    let mut variants = Vec::with_capacity(cfg.custom_tables.len().max(1));
    if cfg.custom_tables.is_empty() {
        let (up, down) = obfs::build_tables(&seed, canon, None)?;
        variants.push(Variant {
            custom: None,
            up,
            down,
            hint: 0,
            hint_flag: false,
        });
    } else {
        for c in &cfg.custom_tables {
            let (up, down) = obfs::build_tables(&seed, canon, Some(c))?;
            variants.push(Variant {
                custom: Some(c.clone()),
                up,
                down,
                hint: 0,
                hint_flag: false,
            });
        }
    }
    let hint_flag = variants.len() > 1;
    for v in &mut variants {
        v.hint_flag = hint_flag;
        if hint_flag {
            v.hint = crypto::table_hint(&seed, canon, v.custom.as_deref());
        }
    }
    Ok(Box::new(SudokuBackend {
        cfg,
        variants,
        method,
        seed,
        chain_exempt: srv.socket_kind(false) != crate::backend::SocketKind::Plain,
        stls: srv.shadow_tls_cfg(),
    }))
}

impl SudokuBackend {
    /// `sub_1000EB1B8` — the wrapper's uniform variant pick.
    fn pick(&self) -> &Variant {
        &self.variants[(crate::ssr::rand() as usize) % self.variants.len()]
    }

    fn make_client(&self) -> Client {
        let v = self.pick();
        let up = Obfs::new(
            v.up.clone(),
            self.cfg.pad_min as u32,
            self.cfg.pad_max as u32,
        )
        .expect("obfs up");
        let down = Obfs::new(
            v.down.clone(),
            self.cfg.pad_min as u32,
            self.cfg.pad_max as u32,
        )
        .expect("obfs down");
        let mut c = Client::new(
            self.seed.clone(),
            self.cfg.seed.clone(),
            self.method,
            self.cfg.features,
            self.cfg.packed_downlink,
            up,
            down,
            v.hint,
            v.hint_flag,
        );
        if let Some(mask) = &self.cfg.httpmask {
            c.set_mask(
                mask,
                self.seed.clone(),
                &self.cfg.server_host,
                self.cfg.server_port,
            );
        }
        c
    }

    fn connect(&self) -> io::Result<Box<dyn Stream>> {
        let tcp = crate::chain_proxy::connect_gated(
            self.cfg.dial.host(),
            self.cfg.dial.port(),
            self.chain_exempt,
        )?;
        match &self.stls {
            Some(cfg) if cfg.version == 2 || cfg.version == 3 => {
                Ok(Box::new(crate::shadowtls::connect(tcp, cfg)?))
            }
            Some(cfg) => Ok(Box::new(crate::tls::connect_over_resolved(
                Box::new(TcpStreamBox::new(tcp)),
                &cfg.peer,
                &cfg.peer,
                std::sync::Arc::new(crate::tls::public_roots()),
                &cfg.alpn,
                cfg.allow_insecure,
                &crate::fragment::FragCfg::default(),
                None,
                None,
            )?)),
            None => Ok(Box::new(TcpStreamBox::new(tcp))),
        }
    }

    /// `backendConnectWithHost` → `setupClient` → `backendHandshake`.
    fn handshake(
        &self,
        sock: &mut dyn Stream,
        client: &mut Client,
        intent: u8,
        target: &[u8],
        mux_sid: Option<(u32, &[u8])>,
    ) -> io::Result<()> {
        sock.set_read_timeout(Some(Duration::from_secs(15))).ok();
        // `tcpSocket:didConnectToHost:` — a handshake that cannot start is
        // `closeWithReason:@"sudoku handshake start failed"`; an empty one is
        // `writeProxyWithData:`'s `"sudoku backend produced empty handshake"`.
        let hello = client
            .send_hello()
            .map_err(|_| invalid("sudoku handshake start failed"))?;
        if hello.is_empty() {
            return Err(invalid("sudoku backend produced empty handshake"));
        }
        sock.write_all(&hello)?;
        let mut buf = [0u8; 65536];
        let deadline = Instant::now() + Duration::from_secs(15);
        while !client.established() {
            if Instant::now() > deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "sudoku: handshake timeout",
                ));
            }
            let n = sock.read(&mut buf)?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "sudoku: eof mid-handshake",
                ));
            }
            // `backendReadData` state bit 2 → `closeWithReason:`'s decode
            // failure vocabulary.
            let (_plain, extra) = client
                .feed(&buf[..n])
                .map_err(|_| invalid("sudoku backend decode failed"))?;
            if !extra.is_empty() {
                sock.write_all(&extra)?;
            }
        }
        // `backendHandshake` false with `backendHasFailed` → "sudoku StartMux
        // failed" — the intent write is that handshake step.
        let wire = client
            .send_intent(intent, target)
            .map_err(|_| invalid("sudoku StartMux failed"))?;
        if !wire.is_empty() {
            sock.write_all(&wire)?;
        }
        if let Some((sid, open_payload)) = mux_sid {
            // `sendNativeMuxTarget` — the raw target becomes the Open frame.
            let open = client.send_mux_frame(mux::FTYPE_OPEN, sid, open_payload)?;
            if !open.is_empty() {
                sock.write_all(&open)?;
            }
        }
        // Steady-state reads carry -1 — the timeout armed above is a
        // handshake gate only; `continueRead` never bounds a read.
        sock.set_read_timeout(None).ok();
        Ok(())
    }
}

/// `DLWSudokuSession`'s keepalive: `startKeepaliveTimer` arms a 15 s
/// adaptive timer once `handshaked` flips, and `writeMuxPlaintext`
/// re-arms it on every write — so the empty `data@sid0` frame
/// (`sub_100115EA4`) only fires after a 15 s write silence. The thread
/// dies with the session (the `Weak` upgrade fails) or when the session
/// goes dead/fin — `performInvalidate`'s `stop` equivalent.
fn spawn_mux_keepalive(inner: &Arc<Mutex<Inner>>) {
    let weak = Arc::downgrade(inner);
    std::thread::spawn(move || loop {
        std::thread::sleep(Duration::from_secs(15));
        let Some(arc) = weak.upgrade() else { break };
        let mut i = match arc.lock() {
            Ok(g) => g,
            Err(_) => break,
        };
        if i.dead.is_some() || i.peer_fin {
            break;
        }
        if i.last_write.elapsed() < Duration::from_secs(15) {
            continue;
        }
        match i.client.send_mux_frame(mux::FTYPE_DATA, 0, &[]) {
            Ok(wire) if !wire.is_empty() => {
                i.tx.extend(wire.iter().copied());
                if let Err(e) = i.flush() {
                    i.dead = Some(format!("sudoku: keepalive write: {e}"));
                    break;
                }
            }
            // Encode failure is `closeWithReason:@"encode sudoku mux
            // keepalive failed"`, not a skipped tick.
            _ => {
                i.dead = Some("encode sudoku mux keepalive failed".into());
                break;
            }
        }
    });
}

impl Backend for SudokuBackend {
    fn name(&self) -> &str {
        "sudoku"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let addr = socks::encode_addr(target)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, format!("sudoku: {e}")))?;
        let mut sock = self.connect()?;
        let mut client = self.make_client();
        if client.failed() {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "sudoku: bad mask config",
            ));
        }
        if self.cfg.native_mux {
            self.handshake(
                &mut *sock,
                &mut client,
                kip::KIP_START_MUX,
                &[],
                Some((1, &addr)),
            )?;
            let inner = Arc::new(Mutex::new(Inner::mux(sock, client, 1)));
            // `setHandshaked:` → `startKeepaliveTimer` — armed only after
            // the session handshake completes.
            spawn_mux_keepalive(&inner);
            Ok(Box::new(SudokuStream { inner }))
        } else {
            self.handshake(&mut *sock, &mut client, kip::KIP_OPEN_TCP, &addr, None)?;
            Ok(Box::new(SudokuStream {
                inner: Arc::new(Mutex::new(Inner::tcp(sock, client))),
            }))
        }
    }

    fn udp_capable(&self) -> bool {
        // `usesMuxAdapter` is false for datagrams — UoT rides its own session.
        true
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        let addr = socks::encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, format!("sudoku: {e}")))?;
        let mut sock = self.connect()?;
        let mut client = self.make_client();
        if client.failed() {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "sudoku: bad mask config",
            ));
        }
        // UoT intent carries no target — destinations ride each datagram.
        self.handshake(&mut *sock, &mut client, kip::KIP_START_UOT, &[], None)?;
        Ok(Box::new(SudokuUdp {
            inner: Arc::new(Mutex::new(Inner::uot(sock, client, addr))),
        }))
    }
}

enum Kind {
    /// `effectiveMode` 0 — plaintext relay after OpenTCP.
    Tcp,
    /// Native mux adapter — `DLWSudokuSession` with one opened stream.
    Mux { sid: u32, peer_eof: bool },
    /// `effectiveMode` 2 — UoT datagrams; `addr` is the fixed destination.
    Uot {
        addr: Vec<u8>,
        packets: VecDeque<Vec<u8>>,
    },
}

struct Inner {
    sock: Box<dyn Stream>,
    client: Client,
    kind: Kind,
    /// Decrypted app plaintext awaiting `read` (post-mux for the mux kind).
    rx: VecDeque<u8>,
    /// Wire bytes waiting for the socket (pongs, closes).
    tx: VecDeque<u8>,
    /// Coded-but-undelivered plaintext buffer — mux frames and UoT
    /// datagrams both span record boundaries.
    parse_buf: Vec<u8>,
    dead: Option<String>,
    peer_fin: bool,
    /// `writeMuxPlaintext`'s `startAfterAdaptive:` reset — every wire write
    /// postpones the 15 s keepalive.
    last_write: Instant,
}

impl Inner {
    fn tcp(sock: Box<dyn Stream>, client: Client) -> Inner {
        Inner {
            sock,
            client,
            kind: Kind::Tcp,
            rx: VecDeque::new(),
            tx: VecDeque::new(),
            parse_buf: Vec::new(),
            dead: None,
            peer_fin: false,
            last_write: Instant::now(),
        }
    }
    fn mux(sock: Box<dyn Stream>, client: Client, sid: u32) -> Inner {
        Inner {
            sock,
            client,
            kind: Kind::Mux {
                sid,
                peer_eof: false,
            },
            rx: VecDeque::new(),
            tx: VecDeque::new(),
            parse_buf: Vec::new(),
            dead: None,
            peer_fin: false,
            last_write: Instant::now(),
        }
    }
    fn uot(sock: Box<dyn Stream>, client: Client, addr: Vec<u8>) -> Inner {
        Inner {
            sock,
            client,
            kind: Kind::Uot {
                addr,
                packets: VecDeque::new(),
            },
            rx: VecDeque::new(),
            tx: VecDeque::new(),
            parse_buf: Vec::new(),
            dead: None,
            peer_fin: false,
            last_write: Instant::now(),
        }
    }

    fn flush(&mut self) -> io::Result<()> {
        while !self.tx.is_empty() {
            let n = self.sock.write(&self.tx.make_contiguous())?;
            if n == 0 {
                return Err(io::Error::new(
                    io::ErrorKind::WriteZero,
                    "sudoku: write zero",
                ));
            }
            self.tx.drain(..n);
            // `writeMuxPlaintext` re-arms the adaptive keepalive on every
            // wire write — this is that timestamp.
            self.last_write = Instant::now();
        }
        Ok(())
    }

    /// `parseMuxData` — split decrypted plaintext into mux frames; data for
    /// our sid lands in `rx`, inbound opens get the binary's reset+close.
    fn mux_dispatch(&mut self, plain: &[u8]) -> io::Result<()> {
        let Kind::Mux { sid, .. } = &self.kind else {
            unreachable!()
        };
        let sid = *sid;
        self.parse_buf.extend_from_slice(plain);
        let mut at = 0usize;
        loop {
            let f = match mux::read_frame(&self.parse_buf[at..]) {
                Ok(Some(f)) => f,
                Ok(None) => break,
                Err(()) => {
                    // `read_frame`'s -1 arm → `closeWithReason:` at the
                    // header, payload never waited on.
                    self.dead = Some("invalid sudoku mux frame".into());
                    return Err(invalid("invalid sudoku mux frame"));
                }
            };
            at += f.consumed;
            match f.ftype {
                mux::FTYPE_OPEN => {
                    // Server tried to open — `resetUnexpectedStream`. An
                    // encode failure there is a session kill in the binary,
                    // not a skipped reply.
                    match self
                        .client
                        .send_mux_frame(mux::FTYPE_RESET, f.sid, b"unexpected open")
                    {
                        Ok(reset) => self.tx.extend(reset.iter().copied()),
                        Err(_) => {
                            self.dead = Some("encode sudoku mux reset failed".into());
                            return Err(invalid("encode sudoku mux reset failed"));
                        }
                    }
                    match self.client.send_mux_frame(mux::FTYPE_CLOSE, f.sid, &[]) {
                        Ok(close) => self.tx.extend(close.iter().copied()),
                        Err(_) => {
                            self.dead = Some("encode sudoku mux close failed".into());
                            return Err(invalid("encode sudoku mux close failed"));
                        }
                    }
                }
                mux::FTYPE_DATA => {
                    if f.sid == sid {
                        self.rx.extend(f.payload.iter().copied());
                    }
                }
                mux::FTYPE_CLOSE => {
                    if f.sid == sid {
                        if let Kind::Mux { peer_eof, .. } = &mut self.kind {
                            *peer_eof = true;
                        }
                    }
                }
                mux::FTYPE_RESET => {
                    if f.sid == sid {
                        self.dead = Some("sudoku: stream reset".into());
                    }
                }
                _ => unreachable!("read_frame only emits types 1..=4"),
            }
        }
        self.parse_buf.drain(..at);
        Ok(())
    }

    /// `backendReadData` — socket → mask unwrap → obfs → record → KIP/app.
    fn pump(&mut self) -> io::Result<()> {
        if self.peer_fin {
            return Ok(());
        }
        let mut buf = [0u8; 65536];
        let n = self.sock.read(&mut buf)?;
        if n == 0 {
            self.peer_fin = true;
            return Ok(());
        }
        let (plain, extra) = self.client.feed(&buf[..n]).map_err(|_| {
            // `didReadData` state bit 2 → `closeWithReason:`.
            self.dead = Some("sudoku backend decode failed".into());
            invalid("sudoku backend decode failed")
        })?;
        self.tx.extend(extra.iter().copied());
        match &mut self.kind {
            Kind::Tcp => self.rx.extend(plain.iter().copied()),
            Kind::Mux { .. } => self.mux_dispatch(&plain)?,
            Kind::Uot { packets, .. } => {
                // `wa_sudoku_read_uot_datagram` reads from the persistent
                // stream — a datagram may span records (the Go peer writes
                // header/addr/payload as three writes). The -1 arm (alen==0,
                // non-std atyp, address not filling `alen`) is a session
                // kill via `parseUoTBytes` → `closeWithReason:`.
                self.parse_buf.extend_from_slice(&plain);
                let mut at = 0usize;
                loop {
                    match mux::read_uot(&self.parse_buf[at..]) {
                        Ok(Some((_a, p, used))) => {
                            packets.push_back(p.to_vec());
                            at += used;
                        }
                        Ok(None) => break,
                        Err(()) => {
                            self.dead = Some("invalid sudoku uot datagram".into());
                            return Err(invalid("invalid sudoku uot datagram"));
                        }
                    }
                }
                self.parse_buf.drain(..at);
            }
        }
        self.flush()
    }

    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        loop {
            if !self.rx.is_empty() {
                let n = self.rx.len().min(buf.len());
                for (i, b) in self.rx.drain(..n).enumerate() {
                    buf[i] = b;
                }
                return Ok(n);
            }
            if let Some(e) = &self.dead {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
            }
            let peer_eof = matches!(self.kind, Kind::Mux { peer_eof: true, .. });
            if self.peer_fin || peer_eof {
                return Ok(0);
            }
            // WouldBlock (nonblocking socket) escapes via `?`; blocking mode
            // re-pumps when a pump produced only control frames.
            self.pump()?;
        }
    }

    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        if let Some(e) = &self.dead {
            return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
        }
        let wire = match &mut self.kind {
            Kind::Tcp => self.client.encrypt(buf)?,
            Kind::Mux { sid, .. } => self.client.send_mux_data(*sid, buf)?,
            Kind::Uot { addr, .. } => {
                let d = mux::write_uot(addr, buf).ok_or_else(|| {
                    io::Error::new(io::ErrorKind::InvalidInput, "sudoku: uot too big")
                })?;
                self.client.encrypt(&d)?
            }
        };
        self.tx.extend(wire.iter().copied());
        self.flush()?;
        Ok(buf.len())
    }

    fn close_write(&mut self) -> io::Result<()> {
        match &mut self.kind {
            Kind::Mux { sid, .. } => {
                // `closeStreamWithId:isDatagram:` — a failed close-frame
                // encode is `closeWithReason:`, not a skipped write.
                match self.client.send_mux_frame(mux::FTYPE_CLOSE, *sid, &[]) {
                    Ok(w) => self.tx.extend(w.iter().copied()),
                    Err(_) => {
                        self.dead = Some("encode sudoku mux close failed".into());
                        return Err(invalid("encode sudoku mux close failed"));
                    }
                }
                self.flush()
            }
            _ => self.sock.shutdown_write(),
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.sock.poll_socket()
    }
}

/// `Stream` over one sudoku session (OpenTCP or a single native-mux stream).
struct SudokuStream {
    inner: Arc<Mutex<Inner>>,
}

impl Read for SudokuStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.inner.lock().expect("sudoku session").read(buf)
    }
}

impl Write for SudokuStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.lock().expect("sudoku session").write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.inner.lock().expect("sudoku session").flush()
    }
}

impl Stream for SudokuStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SudokuStream {
            inner: Arc::clone(&self.inner),
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.lock().expect("sudoku session").close_write()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        let i = self.inner.lock().expect("sudoku session");
        i.sock.set_nonblocking(on)
    }
    fn shareable_across_threads(&self) -> bool {
        false
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let s = self.inner.lock().expect("sudoku session");
        s.sock.poll_events(readable, writable || !s.tx.is_empty())
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let s = self.inner.lock().expect("sudoku session");
        s.sock
            .poll_stream_set(out, readable, writable || !s.tx.is_empty())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("sudoku session").poll_socket()
    }
    fn wants_write(&self) -> bool {
        !self.inner.lock().expect("sudoku session").tx.is_empty()
    }
}

impl Drop for SudokuStream {
    fn drop(&mut self) {
        if Arc::strong_count(&self.inner) == 1 {
            if let Ok(mut i) = self.inner.lock() {
                let _ = i.close_write();
            }
        }
    }
}

/// `dial_udp` channel — UoT datagrams to the fixed destination.
struct SudokuUdp {
    inner: Arc<Mutex<Inner>>,
}

impl Datagrams for SudokuUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut i = self.inner.lock().expect("sudoku udp");
        i.write(data).map(|_| ())
    }
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut i = self.inner.lock().expect("sudoku udp");
        loop {
            {
                let Kind::Uot { packets, .. } = &mut i.kind else {
                    unreachable!()
                };
                if let Some(p) = packets.pop_front() {
                    let n = p.len().min(buf.len());
                    buf[..n].copy_from_slice(&p[..n]);
                    return Ok(n);
                }
            }
            if let Some(e) = &i.dead {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e.clone()));
            }
            if i.peer_fin {
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    "sudoku: closed",
                ));
            }
            // WouldBlock escapes via `?`; otherwise loop for the next packet.
            i.pump()?;
        }
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("sudoku udp").poll_socket()
    }
    fn wants_write(&self) -> bool {
        !self.inner.lock().expect("sudoku udp").tx.is_empty()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn registry_builds() {
        let mut s = Server::default();
        s.kind = "Sudoku".into();
        s.password = "secret".into();
        s.host = "127.0.0.1".into();
        s.port = 443;
        let b = new(&s).expect("build");
        assert_eq!(b.name(), "sudoku");
    }

    #[test]
    fn bad_method_rejected() {
        let mut s = Server::default();
        s.password = "x".into();
        s.method = "bogus".into();
        assert!(new(&s).is_err());
    }
}

// ---------------------------------------------------------------------------
// Independent interop — the official SUDOKU-ASCII/sudoku Go server
// (scripts/interop/main.go -sudoku / -sudoku-mux). Nothing shares our code.
// ---------------------------------------------------------------------------
#[cfg(test)]
mod interop {
    use super::{new, Server};
    use crate::backend::Backend;
    use sha2::Digest;
    use std::io::{self, Read, Write};
    use std::time::{Duration, Instant};

    fn env(k: &str, def: &str) -> String {
        std::env::var(k).unwrap_or_else(|_| def.into())
    }

    fn backend() -> Box<dyn Backend> {
        let ep = std::env::var("SHADOWCORE_SUDOKU_ENDPOINT")
            .expect("set SHADOWCORE_SUDOKU_ENDPOINT=host:port (interop.sh does)");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.password = env("SHADOWCORE_SUDOKU_KEY", "sudoku-interop-key");
        s.method = env("SHADOWCORE_SUDOKU_METHOD", "");
        // "none" disables the mask on our side; "httpmask" enables it.
        s.obfs = env("SHADOWCORE_SUDOKU_OBFS", "none");
        s.obfs_param = format!("{{\"options\":{}}}", env("SHADOWCORE_SUDOKU_OPTS", "{}"));
        s.mux = env("SHADOWCORE_SUDOKU_MUX", "0") == "1";
        new(&s).expect("build sudoku backend")
    }

    fn target() -> String {
        std::env::var("SHADOWCORE_SUDOKU_TARGET").expect("set SHADOWCORE_SUDOKU_TARGET=host:port")
    }

    /// Read an HTTP/1.1 response to stream end (requests carry
    /// `Connection: close`). The engine fails the transport on a ws close
    /// frame (`sudokuState |= 0x10`), so an error after the body also ends
    /// the read — the assertions on the received bytes still prove the
    /// transfer was complete and uncorrupted.
    fn read_to_eof<S: Read>(mut s: S) -> Vec<u8> {
        let deadline = Instant::now() + crate::testscale::dur_secs(120 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 65536];
        loop {
            if Instant::now() > deadline {
                panic!("timed out with {} bytes", got.len());
            }
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => continue,
                Err(e) if e.kind() == io::ErrorKind::TimedOut => continue,
                Err(_) => break,
            }
        }
        got
    }

    fn http_get<S: Read + Write>(mut s: S, path: &str) -> Vec<u8> {
        write!(
            s,
            "GET {path} HTTP/1.1\r\nHost: t\r\nConnection: close\r\n\r\n"
        )
        .expect("write request");
        s.flush().expect("flush");
        let raw = read_to_eof(&mut s);
        let i = raw
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .expect("header terminator");
        raw[i + 4..].to_vec()
    }

    fn http_post<S: Read + Write>(mut s: S, path: &str, body: &[u8]) -> Vec<u8> {
        write!(
            s,
            "POST {path} HTTP/1.1\r\nHost: t\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
            body.len()
        )
        .expect("write head");
        s.write_all(body).expect("write body");
        s.flush().expect("flush");
        let raw = read_to_eof(&mut s);
        let i = raw
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .expect("header terminator");
        raw[i + 4..].to_vec()
    }

    /// Dial + GET with retry. The ws mask has an inherent race: the peer's
    /// close frame can coalesce into the same segment as tail data, and the
    /// engine discards that call's decoded payload (`v28 = 0` in
    /// decodeWebSocketFramesAppendingTo). `expect_len` retries the whole
    /// exchange so the assertion still proves an uncorrupted transfer.
    fn get_retry(path: &str, expect_len: Option<usize>) -> Vec<u8> {
        for attempt in 0..3 {
            let b = backend();
            let s = b.dial(&target()).expect("dial through tunnel");
            let body = http_get(s, path);
            if expect_len.map_or(true, |n| body.len() == n) {
                return body;
            }
            assert!(attempt < 2, "body length {} after retries", body.len());
        }
        unreachable!()
    }

    /// Marker fetch: the tunnel, the Go peer's KIP/record/obfs decode, the
    /// target dial and both stream directions all have to work for the body
    /// to come back.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn tcp_reaches_origin_through_official_peer() {
        let body = get_retry("/", Some(21));
        assert_eq!(body, b"SHADOWCORE-ORIGIN-OK\n", "got {body:?}");
    }

    /// Bulk downlink: 4 MiB of position-dependent ramp, verified byte for
    /// byte — catches any record/obfs/mask framing drift under chunking.
    /// Under the ws mask the peer's close frame coalesces with the final
    /// TCP window and the engine drops that call's decoded payload
    /// (`v28 = 0` on opcode 8), so the tail is short by an in-flight
    /// window. Assert the delivered prefix is byte-exact and the drop is
    /// bounded, which still proves transport integrity.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn tcp_ramp_integrity_through_official_peer() {
        let n = 4usize << 20;
        let ws = env("SHADOWCORE_SUDOKU_OPTS", "").contains("\"ws\"");
        let body = get_retry(&format!("/big?n={n}"), None);
        let min = if ws { n - (1 << 20) } else { n };
        assert!(body.len() >= min, "ramp dropped {} bytes", n - body.len());
        assert!(body.len() <= n, "ramp over-delivered: {}", body.len());
        for (i, &c) in body.iter().enumerate() {
            assert_eq!(c, (i % 251) as u8, "ramp diverged at byte {i}");
        }
    }

    /// Bulk uplink: the Go peer hashes what *it* decoded, so the digest in
    /// the response is independent proof of our uplink byte-exactness.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn tcp_upload_digest_through_official_peer() {
        let n = 300usize << 10;
        let mut payload = vec![0u8; n];
        for (i, c) in payload.iter_mut().enumerate() {
            *c = ((i * 31 + 7) % 251) as u8;
        }
        let hex: String = sha2::Sha256::digest(&payload)
            .iter()
            .map(|b| format!("{b:02x}"))
            .collect();
        let want = format!("UPLOAD-SHA256:{hex} {n}\n");
        // Same close-frame race as `get_retry` — retry the whole POST.
        let mut body = Vec::new();
        for attempt in 0..3 {
            let b = backend();
            let s = b.dial(&target()).expect("dial through tunnel");
            body = http_post(s, "/upload", &payload);
            if body == want.as_bytes() {
                break;
            }
            assert!(attempt < 2, "upload digest mismatch after retries");
        }
        assert_eq!(
            body,
            want.as_bytes(),
            "got {:?}",
            String::from_utf8_lossy(&body)
        );
    }

    /// UoT: intent 0x12 then per-datagram SOCKS-addressed payloads; the Go
    /// peer dials each datagram's UDP destination itself.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn udp_uot_echo_through_official_peer() {
        let ep = std::env::var("SHADOWCORE_SUDOKU_UDP_TARGET")
            .expect("set SHADOWCORE_SUDOKU_UDP_TARGET=host:port");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let marker = b"SUDOKU-UOT-MARKER-0123456789";
        for attempt in 0..3 {
            let b = backend();
            let mut d = b
                .dial_udp(host, port.parse().expect("port"), 1, false)
                .expect("dial_udp through tunnel");
            d.send(marker).expect("send datagram");
            let deadline = Instant::now() + crate::testscale::dur_secs(15 as u64);
            let mut buf = [0u8; 2048];
            while Instant::now() < deadline {
                match d.recv(&mut buf) {
                    Ok(n) => {
                        assert_eq!(&buf[..n], marker, "echo mismatch");
                        return;
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                    Err(_) => break, // ws close may eat the tail datagram
                }
                std::thread::sleep(Duration::from_millis(5));
            }
            assert!(attempt < 2, "uot echo never arrived");
        }
    }

    /// Negative: a wrong key must not complete the handshake — the peer
    /// drops the connection, which `dial` has to surface as an error rather
    /// than a usable stream.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn wrong_key_rejected_by_official_peer() {
        let ep = env("SHADOWCORE_SUDOKU_ENDPOINT", "");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.password = "definitely-the-wrong-key".to_string();
        s.method = env("SHADOWCORE_SUDOKU_METHOD", "");
        s.obfs = env("SHADOWCORE_SUDOKU_OBFS", "none");
        s.obfs_param = format!("{{\"options\":{}}}", env("SHADOWCORE_SUDOKU_OPTS", "{}"));
        s.mux = env("SHADOWCORE_SUDOKU_MUX", "0") == "1";
        let b = new(&s).expect("build sudoku backend");
        match b.dial(&target()) {
            Err(e) => {
                /* expected: handshake rejected */
                let _ = e;
            }
            Ok(mut s) => {
                // The tunnel may open lazily; a subsequent exchange must
                // still fail rather than return origin bytes.
                write!(s, "GET / HTTP/1.1\r\nHost: t\r\nConnection: close\r\n\r\n")
                    .and_then(|_| s.flush())
                    .expect("write on wrong-key stream");
                let mut buf = [0u8; 64];
                let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
                loop {
                    match s.read(&mut buf) {
                        Ok(0) => break, // clean EOF: peer dropped us
                        Ok(n) => panic!("wrong key produced {n} bytes"),
                        Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                            if Instant::now() > deadline {
                                panic!("wrong key stream stayed open")
                            }
                            std::thread::sleep(Duration::from_millis(5));
                        }
                        Err(_) => break, // error: rejection surfaced
                    }
                }
            }
        }
    }

    /// Throughput/latency probe: 15 MiB ramp through the official peer,
    /// byte-verified (the origin's /big caps n at 24 bits). Prints MB/s,
    /// dial time and TTFB. The ws close-eats-tail quirk applies to the
    /// drop bound only, never to content.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn perf_ramp_through_official_peer() {
        let n = 15usize << 20;
        let b = backend();
        let t0 = Instant::now();
        let mut s = b.dial(&target()).expect("dial through tunnel");
        let dial_ms = t0.elapsed().as_secs_f64() * 1000.0;
        write!(
            s,
            "GET /big?n={n} HTTP/1.1\r\nHost: t\r\nConnection: close\r\n\r\n"
        )
        .expect("write");
        s.flush().expect("flush");
        let deadline = Instant::now() + crate::testscale::dur_secs(300 as u64);
        let mut got = Vec::with_capacity(n + 4096);
        let mut ttfb = None;
        let mut buf = [0u8; 65536];
        while Instant::now() < deadline {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    if ttfb.is_none() {
                        ttfb = Some(t0.elapsed());
                    }
                    got.extend_from_slice(&buf[..n]);
                }
                Err(ref e)
                    if e.kind() == io::ErrorKind::WouldBlock
                        || e.kind() == io::ErrorKind::TimedOut =>
                {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(_) => break, // ws close ends the stream (engine-faithful)
            }
        }
        let secs = t0.elapsed().as_secs_f64();
        let body_at = got
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .map(|i| i + 4)
            .expect("header terminator");
        let body = &got[body_at..];
        let ws = env("SHADOWCORE_SUDOKU_OPTS", "").contains("\"ws\"");
        let min = if ws { n - (1 << 20) } else { n };
        let ok = body.iter().enumerate().all(|(i, b)| *b == (i % 251) as u8);
        eprintln!(
            "sudoku perf: {} bytes body in {:.2}s = {:.2} MB/s, dial={:.1}ms, ttfb={:?}, ramp_ok={}",
            body.len(),
            secs,
            body.len() as f64 / secs / 1e6,
            dial_ms,
            ttfb,
            ok
        );
        assert!(body.len() >= min, "ramp dropped {} bytes", n - body.len());
        assert!(ok, "ramp content mismatch");
    }

    /// Native mux: START_MUX intent then Open/Data/Close frames; the Go peer
    /// decodes each Open's target itself. Two sequential dials cover the
    /// session setup twice.
    #[test]
    #[ignore = "needs the official Go peer: scripts/interop.sh"]
    fn mux_streams_reach_origin_through_official_peer() {
        for leg in ["a", "b"] {
            let want = format!("MARK-sudoku-mux-{leg}-SHADOWCORE-OK\n");
            let body = get_retry(&format!("/mark/sudoku-mux-{leg}"), Some(want.len()));
            assert_eq!(body, want.as_bytes(), "leg {leg} got {body:?}");
        }
    }
}
