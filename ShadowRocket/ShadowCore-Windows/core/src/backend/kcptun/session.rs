//! `DLWKcpSession` — the kcptun dialect: UDP ↔ crypt/FEC ↔ IKCP ↔ snappy ↔
//! smux. Timing contract from `kcpUpdate` (0x10016f0b0):
//!
//!   `ikcp_update(now)` → `peeksize >= 1 → kcpReceive` →
//!   `now > lastActive + 5000` → close ("kcp connection timeout") →
//!   `noops > maxNoops` → close ("kcp auto expire error") →
//!   `now > lastActive + keepalive` → `kcpNoop` →
//!   reschedule at `ikcp_check(now)` (10ms floor).
//!
//! Wire layout (post-IKCP, per the `ikcp output` cb at 0x10016c204):
//!   non-AEAD:  `[nonce16 ‖ crc32 ‖ fec-hdr?8 ‖ kcp]` — whole buffer CFB'd;
//!              crc32 covers `fec-hdr‖kcp` (bytes 20+).
//!   AEAD:      `[nonce12 ‖ AEAD(fec-hdr? ‖ kcp) ‖ tag16]` — no crc.
//!   none/nil:  `[nonce16 ‖ crc32 ‖ fec-hdr?8 ‖ kcp]` — same header,
//!              unencrypted (setupKcp: noceSize=16, overheadSize=20).
//!
//! `ikcp_setmtu` receives the raw configured mtu — overhead rides on top.

use std::collections::HashMap;
use std::io;
use std::net::UdpSocket;
use std::sync::{Arc, Mutex};
use std::time::Instant;

use super::crypt::{block_with_cryptor, derive_key, fill_rand, Crypt};
use super::fec::{FecDecoder, FecEncoder, FEC_HEADER_SIZE_PLUS2};
use super::ikcp::Kcp;
use super::smux::{
    self, frame, MuxParser, ParseError, SmuxStream, CMD_FIN, CMD_NOP, CMD_PSH, CMD_SYN, CMD_UPD,
};
use super::snappy_::{SnappyReader, SnappyWriter};
use super::Cfg;

pub(crate) struct Session {
    pub(crate) inner: Arc<Mutex<Inner>>,
}

pub(crate) struct Inner {
    udp: UdpSocket,
    cfg: Cfg,
    since: Instant,
    kcp: Kcp,
    crypt: Option<Box<dyn Crypt>>,
    /// crypt header bytes before the payload (nonce + crc / nonce / 0).
    hdr_off: usize,
    fec_enc: Option<FecEncoder>,
    fec_dec: Option<FecDecoder>,
    snappy_w: Option<SnappyWriter>,
    snappy_r: Option<SnappyReader>,
    parser: MuxParser,
    streams: HashMap<u32, SmuxStream>,
    /// Open handles per sid — `dup` shares the smux stream, so FIN only
    /// goes out when the last `KcptunStream` drops.
    handles: HashMap<u32, usize>,
    next_sid: u32,
    last_active: u32,
    noops: u32,
    max_noops: u32,
    keepalive_ms: u32,
    /// Socket send backlog — `output` queues on EAGAIN like the binary's
    /// `pendingPackets` list.
    tx_queue: std::collections::VecDeque<Vec<u8>>,
    /// app bytes waiting for kcp send-window (`queueStreamIds`/`maybeDequeue`).
    dead: Option<String>,
    recvbuf: Vec<u8>,
    /// `KCPTUN_DUMP` traced at init — per-packet env lookups are too hot.
    dump: bool,
}

impl Inner {
    fn now(&self) -> u32 {
        self.since.elapsed().as_millis() as u32
    }
}

/// `-[DLWKcpSession connect]` — socket create + KCP setup + timers.
pub(crate) fn connect(addr: std::net::SocketAddr, cfg: Cfg) -> io::Result<Session> {
    let bind = if addr.is_ipv4() {
        std::net::SocketAddr::from(([0, 0, 0, 0], 0))
    } else {
        std::net::SocketAddr::from(([0u16; 8], 0))
    };
    let udp = UdpSocket::bind(bind)?;
    udp.connect(addr)?;
    crate::poller::udp_no_connreset(&udp);
    udp.set_nonblocking(true)?;
    if let Some(sb) = cfg.sockbuf.filter(|v| *v > 0) {
        // setsockopt SO_RCVBUF/SNDBUF — the binary applies `sockbuf` to both.
        let raw = udp.try_clone()?;
        setsock_buf(&raw, sb);
    }

    let key = derive_key(cfg.key.as_bytes());
    let crypt = block_with_cryptor(&cfg.crypt, &key);

    // headerSize = nonce(+crc) + (fec? 8) — ikcp mtu gets the remainder.
    let fec_on = cfg.datashard >= 1 && cfg.parityshard >= 1;
    let mut hdr_off = match crypt.as_ref() {
        None => 0,
        Some(c) if c.is_aead() => c.nonce_size(),
        Some(c) => c.nonce_size() + 4,
    };
    let mut fec_enc = None;
    let mut fec_dec = None;
    if fec_on {
        fec_enc = FecEncoder::new(cfg.datashard as usize, cfg.parityshard as usize);
        fec_dec = FecDecoder::new(cfg.datashard as usize, cfg.parityshard as usize);
        hdr_off += FEC_HEADER_SIZE_PLUS2;
    }

    // `setupKcp` calls `ikcp_setmtu(mtu)` with the raw configured mtu — the
    // crypt/FEC overhead rides on top (it does NOT subtract headerSize).
    let mut kcp = Kcp::new(getrandom::u32().unwrap_or(0x5f3759df));
    if cfg.mtu > 0 {
        kcp.setmtu(cfg.mtu as i32);
    }
    kcp.stream = true;
    // `setupKcp`'s mode map. `custom` reads the config raw except that a
    // zero interval/resend is first rewritten to 50/2 — the binary clamps
    // the *value* (`if (!interval) setInterval(50)`), so an explicit 0
    // gets the default too. nodelay/nocongestion pass through unclamped.
    let (nodelay, interval, resend, nc) = match cfg.mode.as_str() {
        "fast" => (0, 30, 2, 1),
        "fast2" => (1, 20, 2, 1),
        "fast3" => (1, 10, 2, 1),
        "custom" => (
            cfg.nodelay.unwrap_or(0),
            match cfg.interval {
                Some(0) | None => 50,
                Some(v) => v,
            },
            match cfg.resend {
                Some(0) | None => 2,
                Some(v) => v,
            },
            cfg.nocongestion.unwrap_or(0),
        ),
        _ => (0, 40, 2, 1), // "normal" / unknown
    };
    kcp.nodelay(nodelay, interval, resend, nc);
    if cfg.sndwnd >= 1 && cfg.rcvwnd >= 1 {
        kcp.wndsize(cfg.sndwnd, cfg.rcvwnd);
    }
    let keepalive_ms = if cfg.keepalive < 1 {
        10000
    } else {
        1000 * cfg.keepalive
    };
    let max_noops = if cfg.autoexpire >= 1 {
        let ms = 1000 * cfg.autoexpire;
        if ms <= keepalive_ms {
            0
        } else {
            ms / keepalive_ms
        }
    } else {
        0
    };

    let inner = Arc::new(Mutex::new(Inner {
        recvbuf: vec![0u8; 1500],
        udp,
        cfg: cfg.clone(),
        since: Instant::now(),
        kcp,
        crypt,
        hdr_off,
        fec_enc,
        fec_dec,
        snappy_w: if cfg.nocomp {
            None
        } else {
            Some(SnappyWriter::new())
        },
        snappy_r: if cfg.nocomp {
            None
        } else {
            Some(SnappyReader::new())
        },
        parser: MuxParser::default(),
        streams: HashMap::new(),
        handles: HashMap::new(),
        next_sid: 1,
        last_active: 0,
        noops: 0,
        max_noops,
        keepalive_ms,
        tx_queue: std::collections::VecDeque::new(),
        dead: None,
        dump: std::env::var_os("KCPTUN_DUMP").is_some(),
    }));
    {
        let mut g = inner.lock().unwrap();
        g.last_active = g.now();
        g.kcp.update(0);
    }
    Ok(Session { inner })
}

/// setsockopt on the dup'd fd (SO_SNDBUF/SO_RCVBUF).
#[cfg(windows)]
fn setsock_buf(udp: &UdpSocket, sz: i32) {
    use std::os::windows::io::AsRawSocket;
    use windows_sys::Win32::Networking::WinSock::{setsockopt, SOL_SOCKET, SO_RCVBUF, SO_SNDBUF};
    let fd = udp.as_raw_socket() as usize;
    for opt in [SO_SNDBUF, SO_RCVBUF] {
        unsafe {
            setsockopt(fd, SOL_SOCKET, opt, &sz as *const i32 as *const u8, 4);
        }
    }
}

/// setsockopt on the dup'd fd (SO_SNDBUF/SO_RCVBUF).
#[cfg(unix)]
fn setsock_buf(udp: &UdpSocket, sz: i32) {
    use std::os::unix::io::AsRawFd;
    let fd = udp.as_raw_fd();
    for opt in [libc::SO_SNDBUF, libc::SO_RCVBUF] {
        unsafe {
            libc::setsockopt(
                fd,
                libc::SOL_SOCKET,
                opt,
                &sz as *const i32 as *const libc::c_void,
                4,
            );
        }
    }
}

#[cfg(not(any(windows, unix)))]
fn setsock_buf(_udp: &UdpSocket, _sz: i32) {}

impl Inner {
    /// The `ikcp output` cb — wrap one KCP segment in crypt+FEC and hand to
    /// UDP (or the EAGAIN queue).
    fn send_kcp_packet(&mut self, payload: &[u8]) {
        let fec_on = self.fec_enc.is_some();
        let crypt_hdr = self.hdr_off - if fec_on { FEC_HEADER_SIZE_PLUS2 } else { 0 };
        let mut buf = vec![0u8; self.hdr_off + payload.len()];
        buf[self.hdr_off..].copy_from_slice(payload);
        if fec_on {
            // the u16 at `hdr_off - 2` is the shard length = 2 + payload.
            let l = (payload.len() + 2) as u16;
            buf[self.hdr_off - 2..self.hdr_off].copy_from_slice(&l.to_le_bytes());
            let parities = {
                let enc = self.fec_enc.as_mut().unwrap();
                enc.encode(&mut buf[crypt_hdr..])
            };
            self.crypt_send(buf);
            for p in parities {
                // parity packets carry the same leading crypt-header slot —
                // the nonce(+crc) write must not clobber seqid/type.
                let mut pb = Vec::with_capacity(crypt_hdr + p.len());
                pb.resize(crypt_hdr, 0);
                pb.extend_from_slice(&p);
                self.crypt_send(pb);
            }
            return;
        }
        self.crypt_send(buf);
    }

    /// Crypt-wrap `buf` (which already has `crypt_hdr` leading bytes reserved
    /// for the nonce(+crc) slot) and hand to the socket.
    fn crypt_send(&mut self, mut buf: Vec<u8>) {
        match self.crypt.as_ref() {
            None => self.socket_send(buf),
            Some(c) if c.is_aead() => {
                let ns = c.nonce_size();
                fill_rand(&mut buf[..ns]);
                // seal in place: plaintext = buf[ns..], tag appended.
                let mut out = vec![0u8; buf.len() + c.tag_size()];
                c.encrypt(&mut out, &buf);
                self.socket_send(out);
            }
            Some(c) => {
                let ns = c.nonce_size();
                if ns > 0 {
                    fill_rand(&mut buf[..ns]);
                }
                // crc32 covers `fec-hdr‖kcp` — everything after `nonce‖crc`.
                let crc = crc32fast::hash(&buf[ns + 4..]);
                buf[ns..ns + 4].copy_from_slice(&crc.to_le_bytes());
                let src = buf.clone();
                c.encrypt(&mut buf, &src);
                self.socket_send(buf);
            }
        }
    }

    /// Non-blocking send with EAGAIN queue — `-[DLWKcpSession kcpOutput]`'s
    /// `pendingPackets` behavior.
    fn socket_send(&mut self, buf: Vec<u8>) {
        if self.dump {
            eprintln!(
                "kcptun-tx {}b {:02x?}",
                buf.len(),
                &buf[..buf.len().min(40)]
            );
        }
        if !self.tx_queue.is_empty() {
            self.tx_queue.push_back(buf);
            return;
        }
        match self.udp.send(&buf) {
            Ok(_) => {}
            Err(e) if e.kind() == io::ErrorKind::WouldBlock || e.raw_os_error() == Some(10035) => {
                self.tx_queue.push_back(buf);
            }
            Err(e) => {
                self.dead = Some(format!("kcp output send error: {e}"));
            }
        }
    }

    /// Drain the EAGAIN queue while the socket accepts.
    fn flush_tx(&mut self) {
        while let Some(pkt) = self.tx_queue.front() {
            match self.udp.send(pkt) {
                Ok(_) => {
                    self.tx_queue.pop_front();
                }
                Err(e)
                    if e.kind() == io::ErrorKind::WouldBlock || e.raw_os_error() == Some(10035) =>
                {
                    break;
                }
                Err(e) => {
                    self.dead = Some(format!("kcp output send error: {e}"));
                    self.tx_queue.clear();
                    break;
                }
            }
        }
    }

    /// `update:length:` — one UDP datagram → decrypt → crc → FEC →
    /// `ikcp_input`.
    fn input_packet(&mut self, pkt: &[u8]) {
        let plain: Vec<u8> = match self.crypt.as_ref() {
            None => pkt.to_vec(),
            Some(c) if c.is_aead() => {
                let mut out = vec![0u8; pkt.len().saturating_sub(c.tag_size())];
                if c.decrypt(&mut out, pkt).is_err() {
                    return; // bad tag — drop
                }
                out
            }
            Some(c) => {
                let mut out = vec![0u8; pkt.len()];
                if c.decrypt(&mut out, pkt).is_err() {
                    return;
                }
                let ns = c.nonce_size();
                if out.len() < ns + 4 {
                    return;
                }
                let stored = u32::from_le_bytes(out[ns..ns + 4].try_into().unwrap());
                if crc32fast::hash(&out[ns + 4..]) != stored {
                    return; // crc mismatch — drop
                }
                out
            }
        };
        let off = match self.crypt.as_ref() {
            None => 0,
            // AEAD decrypt output is pure plaintext — the nonce was the
            // open parameter, not a payload prefix.
            Some(c) if c.is_aead() => 0,
            Some(c) => c.nonce_size() + 4,
        };
        if plain.len() < off {
            return;
        }
        let body = &plain[off..];
        let now64 = self.since.elapsed().as_millis() as u64;
        if self.fec_dec.is_some() {
            // a FEC packet: feed the decoder; recovered bodies = `[len‖kcp]`.
            let recovered = self.fec_dec.as_mut().unwrap().input(body, now64);
            // data-type packets also carry their own kcp payload. The binary
            // feeds the whole body remainder (`bodyLen-2` bytes from `body+2`)
            // to `kcpInput` without consulting the len field.
            if body.len() >= FEC_HEADER_SIZE_PLUS2 {
                let flag = u16::from_le_bytes(body[4..6].try_into().unwrap());
                if flag == super::fec::FEC_TYPE_DATA {
                    let _ = self.kcp.input(&body[FEC_HEADER_SIZE_PLUS2..]);
                }
            }
            // recovered bodies: the binary gates on `bodyLen >= 3`,
            // `lenField >= 2`, `bodyLen >= lenField`, then feeds `len-2`.
            for b in recovered {
                if b.len() >= 3 {
                    let l = u16::from_le_bytes(b[0..2].try_into().unwrap()) as usize;
                    if l >= 2 && b.len() >= l {
                        let _ = self.kcp.input(&b[2..l]);
                    }
                }
            }
        } else {
            let _ = self.kcp.input(body);
        }
    }

    /// `kcpReceive` — drain `ikcp_recv` → snappy → `parseMuxBuffer`.
    fn kcp_receive(&mut self) {
        loop {
            let mut msg = Vec::new();
            let n = self.kcp.recv(&mut msg, 1 << 20);
            if n <= 0 {
                break;
            }
            let decoded = if let Some(r) = self.snappy_r.as_mut() {
                let mut out = Vec::new();
                if r.input(&msg, &mut out).is_err() {
                    self.dead = Some("snappy stream decode error".into());
                    return;
                }
                out
            } else {
                msg
            };
            match self.parser.feed(&decoded) {
                Ok(frames) => self.dispatch_frames(frames),
                Err(ParseError::BadVersion) | Err(ParseError::BadCommand) => {
                    self.dead = Some("smux protocol error".into());
                    return;
                }
            }
        }
    }

    /// `parseMuxBuffer:` + the trailing `kcpConsume` check. Data bytes are
    /// booked as they arrive (`numRead`/`increment`), and at most ONE UPD
    /// is emitted per buffer — for the LAST stream that carried data,
    /// exactly like the binary's single `streamId` ivar.
    fn dispatch_frames(&mut self, frames: Vec<smux::Frame>) {
        let mut last_data_sid = None;
        for f in frames {
            match f {
                smux::Frame::Fin { sid } => {
                    if let Some(s) = self.streams.get_mut(&sid) {
                        s.fin = true;
                    }
                }
                smux::Frame::Psh { sid, data } => {
                    if let Some(s) = self.streams.get_mut(&sid) {
                        s.rx.extend(data.iter().copied());
                        if self.cfg.smuxver == 2 {
                            s.note_arrival(data.len());
                            last_data_sid = Some(sid);
                        }
                    }
                }
                smux::Frame::Upd {
                    sid,
                    consumed,
                    window,
                } => {
                    // v1 has no `streams` dict at all — the binary's nil
                    // lookup silently ignores a stray UPD; so do we.
                    if self.cfg.smuxver == 2 {
                        if let Some(s) = self.streams.get_mut(&sid) {
                            s.update(consumed, window);
                        }
                    }
                }
            }
        }
        if let Some(sid) = last_data_sid {
            let consumed = match self.streams.get(&sid) {
                Some(s) if s.upd_due() => s.num_read,
                _ => return,
            };
            let mut payload = [0u8; 8];
            payload[..4].copy_from_slice(&consumed.to_le_bytes());
            payload[4..].copy_from_slice(&smux::SMUX_UPD_WINDOW.to_le_bytes());
            if let Some(s) = self.streams.get_mut(&sid) {
                s.incr = 0;
            }
            self.send_frame(CMD_UPD, sid, &payload);
        }
    }

    /// Emit one smux control frame (through snappy → ikcp).
    fn send_frame(&mut self, cmd: u8, sid: u32, payload: &[u8]) {
        let mut raw = Vec::with_capacity(8 + payload.len());
        frame(self.cfg.smuxver, cmd, sid, payload, &mut raw);
        let buf = if let Some(w) = self.snappy_w.as_mut() {
            let mut out = Vec::new();
            w.write(&raw, &mut out);
            out
        } else {
            raw
        };
        self.kcp.send(&buf);
        self.kcp.update(self.now());
        self.drain_kcp_output();
    }

    /// Every packet `flush` produced → `send_kcp_packet` (crypt+fec).
    fn drain_kcp_output(&mut self) {
        for pkt in self.kcp.take_output() {
            self.send_kcp_packet(&pkt);
        }
    }

    /// `kcpNoop` — an 8-byte NOP frame `[ver][3][0,0][sid=0]`.
    fn kcp_noop(&mut self) {
        self.send_frame(CMD_NOP, 0, &[]);
        self.noops += 1;
    }

    /// `kcpUpdate` — the timer body.
    pub(crate) fn kcp_update(&mut self) {
        if self.dead.is_some() {
            return;
        }
        let now = self.now();
        self.kcp.update(now);
        self.drain_kcp_output();
        if self.kcp.peeksize() >= 1 {
            self.kcp_receive();
        }
        if now.wrapping_sub(self.last_active) > 5000 {
            self.dead = Some("kcp connection timeout".into());
            self.dump_dead("timeout");
            return;
        }
        if self.noops > self.max_noops {
            self.dead = Some("kcp auto expire error".into());
            self.dump_dead("autoexpire");
            return;
        }
        if now > self.keepalive_ms + self.last_active {
            self.kcp_noop();
        }
        self.flush_tx();
        self.retry_pending_writes();
    }

    /// `ikcp_check` → the next wake deadline (millis since start).
    pub(crate) fn next_update_ms(&self) -> u32 {
        self.kcp.check(self.now())
    }

    /// `-[DLWKcpSession doReceive]` — drain the UDP socket.
    fn socket_recv(&mut self) {
        loop {
            match self.udp.recv(&mut self.recvbuf) {
                Ok(0) => break,
                Ok(n) => {
                    self.last_active = self.now();
                    self.noops = 0;
                    let pkt = self.recvbuf[..n].to_vec();
                    if self.dump {
                        eprintln!("kcptun-rx {}b", n);
                    }
                    self.input_packet(&pkt);
                }
                Err(e)
                    if e.kind() == io::ErrorKind::WouldBlock || e.raw_os_error() == Some(10035) =>
                {
                    break;
                }
                Err(_) => break,
            }
        }
    }

    /// One event-loop step — recv + update + emit.
    pub(crate) fn pump(&mut self) {
        self.socket_recv();
        self.kcp_update();
    }

    #[allow(dead_code)]
    fn dump_dead(&self, why: &'static str) {
        if self.dump {
            let txq: usize = self.streams.values().map(|s| s.tx.len()).sum();
            eprintln!(
                "kcptun-dead {why}; waitsnd={} snd_wnd={} rmt={} txq={txq}",
                self.kcp.waitsnd_pub(),
                self.kcp.snd_wnd,
                self.kcp.rmt_wnd_pub()
            );
        }
    }

    /// `removeStream` — entries fully closed both ways with drained rx go.
    fn gc_streams(&mut self) {
        self.streams
            .retain(|_, s| !(s.closed && s.fin && s.rx.is_empty()));
    }

    /// `-[DLWMuxConnection openStream]` → SYN + `streams` insert.
    /// `DLWMuxManager.nextStreamId` — starts 1, wraps the u16 domain.
    pub(crate) fn open_stream(&mut self) -> io::Result<u32> {
        self.gc_streams();
        if let Some(d) = &self.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, d.clone()));
        }
        if self.next_sid > 0xFFFF {
            self.dead = Some("kcp session goaway".into());
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "kcp session goaway",
            ));
        }
        let sid = self.next_sid;
        self.next_sid += 1;
        self.send_frame(CMD_SYN, sid, &[]);
        self.streams.insert(sid, SmuxStream::new(sid));
        self.handles.insert(sid, 1);
        Ok(sid)
    }

    /// `writePayload:streamId:` — queue + emit PSH frames under the v2
    /// window (v1 sends everything). Returns committed bytes.
    pub(crate) fn write_payload(&mut self, sid: u32, data: &[u8]) -> io::Result<usize> {
        if let Some(d) = &self.dead {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, d.clone()));
        }
        let v2 = self.cfg.smuxver == 2;
        let Some(s) = self.streams.get_mut(&sid) else {
            return Err(io::Error::new(io::ErrorKind::BrokenPipe, "kcp stream gone"));
        };
        s.tx.extend(data.iter().copied());
        self.flush_stream_tx(sid);
        if !v2 {
            // everything was emitted.
            return Ok(data.len());
        }
        Ok(data.len()) // committed to tx queue — window drives the wire
    }

    /// `doWriteData` — emit queued PSH chunks. `hasSendSpace` is
    /// re-evaluated per emitted chunk — the binary's write-source path
    /// re-enters `doWriteData` per packet, and a packet ≈ one chunk. This
    /// keeps `waitsnd` bounded near the window so control frames (cmdUPD)
    /// are never trapped behind megabytes of queued data (the stall that
    /// livelocked the smux-v2 echo: peer wnd=0 → nothing moves → timeout).
    /// Inside the gate a call drains bounded by `v10 = peerWindow -
    /// inflight` computed ONCE per call (the binary never refreshes it).
    fn flush_stream_tx(&mut self, sid: u32) -> usize {
        let v2 = self.cfg.smuxver == 2;
        let chunk_max = if self.cfg.nocomp { 0x8000 } else { 32752 };
        let v10 = if v2 {
            let Some(s) = self.streams.get(&sid) else {
                return 0;
            };
            if (s.num_written.wrapping_sub(s.peer_consumed) as i32) < 0 {
                self.dead = Some("peer consumed more than sent".into());
                self.dump_dead("peer-consumed");
                return 0;
            }
            let w = s.send_window() as usize;
            if w == 0 {
                return 0;
            }
            w
        } else {
            usize::MAX
        };
        let mut sent = 0usize;
        loop {
            if !self.kcp.has_send_space() {
                if self.dump && sent == 0 {
                    eprintln!(
                        "kcptun-gate closed: waitsnd={} snd_wnd={} rmt_wnd={}",
                        self.kcp.waitsnd_pub(),
                        self.kcp.snd_wnd,
                        self.kcp.rmt_wnd_pub()
                    );
                }
                return sent;
            }
            let (take, advance) = {
                let Some(s) = self.streams.get_mut(&sid) else {
                    return sent;
                };
                if s.tx.is_empty() {
                    return sent;
                }
                let n = s.tx.len().min(chunk_max).min(v10);
                let chunk: Vec<u8> = s.tx.drain(..n).collect();
                (chunk, n as u32)
            };
            self.send_frame(CMD_PSH, sid, &take);
            sent += take.len();
            if let Some(s) = self.streams.get_mut(&sid) {
                s.num_written = s.num_written.wrapping_add(advance);
            }
        }
    }

    /// `kcpFlush`→`hasSendSpace`→`resumeWriteSource`→`doWriteData`: after
    /// a flush, retry stream queues deferred while the window was full.
    /// A stream whose smux window is shut emits 0 — stop when a full pass
    /// makes no progress (a spin here starves the whole session lock).
    fn retry_pending_writes(&mut self) {
        while self.kcp.has_send_space() {
            let sids: Vec<u32> = self
                .streams
                .iter()
                .filter(|(_, s)| !s.tx.is_empty())
                .map(|(k, _)| *k)
                .collect();
            if sids.is_empty() {
                return;
            }
            let mut progressed = false;
            for sid in sids {
                if !self.kcp.has_send_space() {
                    return;
                }
                if self.flush_stream_tx(sid) > 0 {
                    progressed = true;
                }
            }
            if !progressed {
                return;
            }
        }
    }

    /// A caller read drained `n` bytes from `streams[sid].rx`. The binary
    /// books v2 flow-control at parse time, not here — this only reaps
    /// dead streams.
    fn note_stream_read(&mut self, sid: u32, n: usize) {
        let _ = (sid, n);
        self.gc_streams();
    }

    /// `closeStream` → FIN.
    fn close_stream(&mut self, sid: u32) {
        if let Some(s) = self.streams.get_mut(&sid) {
            if !s.closed {
                s.closed = true;
                self.send_frame(CMD_FIN, sid, &[]);
            }
        }
    }

    /// A `dup`'d `KcptunStream` shares the smux stream — FIN waits for the
    /// last handle (the binary's ARC-retained `DLWMuxConnection`).
    pub(crate) fn dup_handle(&mut self, sid: u32) {
        *self.handles.entry(sid).or_insert(0) += 1;
    }

    /// One handle dropped — FIN only when the count hits zero.
    pub(crate) fn release_handle(&mut self, sid: u32) {
        match self.handles.get_mut(&sid) {
            Some(n) => {
                *n -= 1;
                if *n == 0 {
                    self.handles.remove(&sid);
                    self.close_stream(sid);
                }
            }
            None => self.close_stream(sid),
        }
    }

    /// `shutdownWrite` — explicit FIN regardless of outstanding handles.
    pub(crate) fn close_now(&mut self, sid: u32) {
        self.handles.remove(&sid);
        self.close_stream(sid);
    }
}

/// Whether the session group can take another dial (`isFull` contract:
/// `reuseTimes > max || total > 7` — `total` = live streams here).
pub(crate) fn session_full(sess: &Session) -> bool {
    let g = sess.inner.lock().unwrap();
    g.streams.len() > 7 || g.dead.is_some()
}

/// `DLWMuxSessionGroup`'s pool surface (`sessionForConnection:`).
impl Session {
    /// Live and not terminally broken.
    pub(crate) fn usable(&self) -> bool {
        !self.inner.lock().unwrap().is_dead()
    }
    /// `total` — streams the manager still tracks.
    pub(crate) fn stream_count(&self) -> usize {
        self.inner.lock().unwrap().streams.len()
    }
    /// `idleExpired:` — nothing received for `idle`.
    pub(crate) fn idle_expired(&self, idle: std::time::Duration) -> bool {
        let g = self.inner.lock().unwrap();
        (g.now().wrapping_sub(g.last_active) as u64) > idle.as_millis() as u64
    }
    pub(crate) fn is_full(&self) -> bool {
        session_full(self)
    }
}

// ── facade for `KcptunStream`/`dial` (the `DLWMuxConnection` member API) ───

impl Inner {
    pub(crate) fn now_pub(&self) -> u32 {
        self.now()
    }
    pub(crate) fn is_dead(&self) -> bool {
        self.dead.is_some()
    }
    pub(crate) fn dead_pub(&self) -> Option<String> {
        self.dead.clone()
    }
    pub(crate) fn udp_pub(&self) -> &UdpSocket {
        &self.udp
    }
    pub(crate) fn dup_udp(&self) -> io::Result<UdpSocket> {
        self.udp.try_clone()
    }
    pub(crate) fn stream_mut(&mut self, sid: u32) -> Option<&mut SmuxStream> {
        self.streams.get_mut(&sid)
    }
    pub(crate) fn stream_fin(&self, sid: u32) -> bool {
        self.streams.get(&sid).map(|s| s.fin).unwrap_or(true)
    }
    pub(crate) fn note_stream_read_pub(&mut self, sid: u32, n: usize) {
        self.note_stream_read(sid, n)
    }
}

/// `kcpBytesAvailable` for tests.
#[cfg(test)]
impl Inner {
    pub(crate) fn kcp_peek(&self) -> i32 {
        self.kcp.peeksize()
    }
}
