//! The session core — a nonblocking clone of `ssh_session_*` +
//! `DLWSSHSession`. One TCP connection carries N `direct-tcpip` channels
//! (`max_channels = 16`, window `0x200000`, max-packet `0x8000` — the values
//! `ssh_session_new` installs).
//!
//! Phases mirror the C state machine: banner → KEXINIT → KEXDH_INIT →
//! NEWKEYS → service → userauth → open. All I/O goes through `pump`, which
//! fills the input buffer, peels complete packets, and flushes output —
//! `sub_100405C78`'s preserve-partial-read behaviour.

use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::sync::atomic::{AtomicU16, Ordering};
use std::time::{Duration, Instant};

use super::cipher::Dir;
use super::kex::{self, Algos, HashId, Kex};
use super::udpgw;
use super::wire::{bad, dead, R, W};
use num_bigint::BigUint;

const MAX_PACKET: usize = 0x8000;
const WINDOW: u32 = 0x200000;
const MAX_CHANNELS: usize = 16;

/// connId allocator — the binary's `unk_100801868` global counter.
static CONNID: AtomicU16 = AtomicU16::new(0);
pub(crate) fn next_connid() -> u16 {
    CONNID.fetch_add(1, Ordering::Relaxed) + 1
}

#[derive(PartialEq, Clone, Copy, Debug)]
pub(crate) enum Phase {
    Banner,
    KexInit,
    KexReply,
    NewKeys,
    ServiceAccept,
    Auth,
    Open,
    Dead,
}

pub(crate) struct Channel {
    /// The server's channel id (from open-confirmation).
    remote: u32,
    /// Bytes the server may still send us before it must wait for an adjust.
    rx_free: u32,
    /// Bytes we may still send before the server's window stops us.
    tx_free: u32,
    /// Server's max packet for this channel.
    tx_max: usize,
    /// Received payload queue.
    rxq: VecDeque<u8>,
    /// Outgoing payload queue (open pending or window-blocked).
    txq: VecDeque<u8>,
    /// Adjustments owed to the server (the binary's marked-for-adjust counter).
    pending_adjust: u32,
    eof: bool,
    eof_sent: bool,
    closed: bool,
    close_sent: bool,
    open_err: Option<String>,
    opened: bool,
}

impl Channel {
    fn new() -> Self {
        Channel {
            remote: 0,
            rx_free: WINDOW,
            tx_free: 0,
            tx_max: 0,
            rxq: VecDeque::new(),
            txq: VecDeque::new(),
            pending_adjust: 0,
            eof: false,
            eof_sent: false,
            closed: false,
            close_sent: false,
            open_err: None,
            opened: false,
        }
    }
}

pub(crate) struct Session {
    sock: Box<dyn crate::io_util::Stream>,
    /// Undecrypted wire bytes.
    rbuf: Vec<u8>,
    /// `packet_len` result: (total wire bytes, decrypted head for open()).
    probe: Option<(usize, Option<Vec<u8>>)>,
    wbuf: VecDeque<u8>,
    /// Banner bytes from the peer (lines before "SSH-" are skipped, verbatim
    /// like the C reader which scans for the prefix).
    banner_rx: Vec<u8>,
    peer_banner: Vec<u8>,
    phase: Phase,
    send_dir: Dir,
    recv_dir: Dir,
    /// Inbound keys computed at KEX reply; installed when the server's
    /// NEWKEYS lands (it is the last cleartext packet on the wire).
    recv_pending: Option<Dir>,
    /// Our KEXINIT payload — goes into the exchange hash as I_C.
    kexinit: Vec<u8>,
    algos: Option<Algos>,
    kex_pending: Option<(Kex, Vec<u8>)>,
    /// Server's KEXINIT payload — I_S for the exchange hash.
    peer_kexinit: Vec<u8>,
    session_id: Vec<u8>,
    hpkp: String,
    user: String,
    password: Vec<u8>,
    key: Option<super::keys::PrivKey>,
    /// Which credential was last offered: 0 none, 1 password, 2 pubkey.
    last_auth: u8,
    channels: HashMap<u32, Channel>,
    next_chan: u32,
    error: Option<io::Error>,
    keepalive: Duration,
    keepalive_reply: bool,
    last_sent: Instant,
    /// bytes still owed on the partially written banner/kexinit head.
    head_off: usize,
}

impl Session {
    pub fn new(
        sock: Box<dyn crate::io_util::Stream>,
        user: String,
        password: Vec<u8>,
        key: Option<super::keys::PrivKey>,
        hpkp: String,
        keepalive_secs: u64,
    ) -> Session {
        // The binary's rule: nonzero config clamps to [5, 60]; zero means 30.
        let ka = if keepalive_secs == 0 {
            Duration::from_secs(300) // timer fires at 10*interval(30)
        } else {
            Duration::from_secs(keepalive_secs.clamp(5, 60) * 10)
        };
        Session {
            sock,
            rbuf: Vec::with_capacity(0x10000),
            probe: None,
            wbuf: VecDeque::new(),
            banner_rx: Vec::new(),
            peer_banner: Vec::new(),
            phase: Phase::Banner,
            send_dir: Dir::clear(),
            recv_dir: Dir::clear(),
            recv_pending: None,
            kexinit: kex::kexinit_payload(),
            algos: None,
            kex_pending: None,
            peer_kexinit: Vec::new(),
            session_id: Vec::new(),
            hpkp,
            user,
            password,
            key,
            last_auth: 0,
            channels: HashMap::new(),
            next_chan: 0,
            error: None,
            keepalive: ka,
            keepalive_reply: true,
            last_sent: Instant::now(),
            head_off: 0,
        }
    }

    fn fail(&mut self, e: io::Error) -> io::Error {
        self.phase = Phase::Dead;
        let err = io::Error::new(e.kind(), format!("ssh: {e}"));
        self.error = Some(io::Error::new(e.kind(), format!("ssh: {e}")));
        err
    }

    /// Protocol-layer error naming: `libssh_pump_session` kills
    /// `handshake %s` while the session is still opening,
    /// `libssh_do_user_auth` kills `userauth error => %s` in the auth
    /// phase, and post-OPEN packet faults surface like `libssh_do_read`
    /// → `transport read error`. `ConnectionAborted` errors already
    /// carry a session-kill literal and pass through.
    fn proto_err(&mut self, e: io::Error) -> io::Error {
        if e.kind() == io::ErrorKind::ConnectionAborted {
            return e;
        }
        let m = e.to_string();
        let m = m.strip_prefix("ssh: ").unwrap_or(&m);
        let msg = match self.phase {
            Phase::Auth => format!("userauth error => {m}"),
            Phase::Open | Phase::Dead => "transport read error".to_string(),
            _ => format!("handshake {m}"),
        };
        self.fail(io::Error::new(e.kind(), msg))
    }

    pub fn error(&self) -> Option<io::Error> {
        self.error
            .as_ref()
            .map(|e| io::Error::new(e.kind(), e.to_string()))
    }

    /// Queue one sealed packet (payload including the message byte).
    fn send(&mut self, payload: &[u8]) -> io::Result<()> {
        let mut out = Vec::new();
        self.send_dir.seal(payload, &mut out)?;
        self.wbuf.extend(out);
        Ok(())
    }

    /// `sub_100405C78` — read what's available into `rbuf`; `WouldBlock` is
    /// not an error. Then peel complete packets.
    fn pump(&mut self) -> io::Result<()> {
        // flush output first (the C loop writes whenever the socket drains)
        while !self.wbuf.is_empty() {
            match self.sock.write(self.wbuf.make_contiguous()) {
                Ok(0) => break,
                Ok(n) => {
                    self.last_sent = Instant::now();
                    self.wbuf.drain(..n);
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => return Err(self.fail(e)),
            }
        }
        let mut tmp = [0u8; 0x10000];
        loop {
            match self.sock.read(&mut tmp) {
                Ok(0) => return Err(self.fail(dead("eof"))),
                Ok(n) => self.rbuf.extend_from_slice(&tmp[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                // `libssh_do_read` — a transport-level read failure is
                // `closeWithReason:@"transport read error"`.
                Err(_) => return Err(self.fail(dead("transport read error"))),
            }
        }
        self.drive()
    }

    /// State-machine progress on whatever is buffered.
    fn drive(&mut self) -> io::Result<()> {
        if self.phase == Phase::Banner {
            // Send our banner + KEXINIT once (head_off tracks progress).
            let head = [kex::BANNER.to_vec(), {
                let mut out = Vec::new();
                let _ = Dir::clear().seal(&self.kexinit, &mut out);
                out
            }]
            .concat();
            while self.head_off < head.len() {
                match self.sock.write(&head[self.head_off..]) {
                    Ok(0) => break,
                    Ok(n) => self.head_off += n,
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(e) => return Err(self.fail(e)),
                }
            }
            // Socket bytes land in rbuf; the banner scan works on banner_rx.
            let inb: Vec<u8> = self.rbuf.drain(..).collect();
            self.banner_rx.extend(inb);
            while let Some(pos) = self.banner_rx.iter().position(|&b| b == b'\n') {
                let line: Vec<u8> = self.banner_rx.drain(..=pos).collect();
                let line = &line[..line.len() - 1];
                let line = if line.last() == Some(&b'\r') {
                    &line[..line.len() - 1]
                } else {
                    line
                };
                if line.starts_with(b"SSH-") {
                    self.peer_banner = line.to_vec();
                    self.phase = Phase::KexInit;
                    self.send_dir.seq += 1; // KEXINIT consumed seq 0
                    break;
                }
            }
            // Whatever follows the banner line is encrypted-stream bytes.
            if self.phase != Phase::Banner && !self.banner_rx.is_empty() {
                let rest: Vec<u8> = self.banner_rx.drain(..).collect();
                self.rbuf.splice(0..0, rest);
            }
            return Ok(());
        }
        self.drain_packets()
    }

    /// Consume complete packets from `rbuf`.
    fn drain_packets(&mut self) -> io::Result<()> {
        loop {
            if self.probe.is_none() {
                let need = self.recv_dir.probe_len();
                if self.rbuf.len() < need {
                    return Ok(());
                }
                let (total, head) = self
                    .recv_dir
                    .packet_len(&self.rbuf)
                    .map_err(|e| self.proto_err(e))?;
                if total < 12 || total > 0x40000 {
                    return Err(self.proto_err(bad("packet length out of range")));
                }
                self.probe = Some((total, head));
            }
            let (total, head) = self.probe.clone().unwrap();
            if self.rbuf.len() < total {
                return Ok(());
            }
            let wire: Vec<u8> = self.rbuf.drain(..total).collect();
            self.probe = None;
            let payload = self
                .recv_dir
                .open(&wire, head)
                .map_err(|e| self.proto_err(e))?;
            self.dispatch(&payload).map_err(|e| self.proto_err(e))?;
            if self.phase == Phase::Dead {
                return Err(self.error().unwrap_or_else(|| dead("dead")));
            }
        }
    }

    fn dispatch(&mut self, p: &[u8]) -> io::Result<()> {
        let mut r = R::new(p);
        let msg = r.u8().ok_or_else(|| bad("empty packet"))?;
        match self.phase {
            Phase::KexInit => {
                if msg == 20 {
                    let peer = kex::parse_kexinit(p)?;
                    self.peer_kexinit = peer.raw.clone();
                    let algos = kex::negotiate(&peer)?;
                    let is_dh = algos.kex.starts_with("diffie");
                    let (kx, e) = kex::kex_new(algos.kex)?;
                    // SSH_MSG_KEXDH_INIT / KEX_ECDH_INIT = msg 30
                    let mut w = W::new();
                    w.u8(30);
                    kex::kex_e_field(&mut w, &e, is_dh);
                    self.send(&w.0)?;
                    self.kex_pending = Some((kx, e));
                    self.algos = Some(algos);
                    self.phase = Phase::KexReply;
                } else if msg != 2 && msg != 3 && msg != 4 {
                    return Err(bad("expected KEXINIT"));
                }
            }
            Phase::KexReply => {
                if msg == 31 {
                    self.kex_reply(&mut r)?;
                } else if msg == 20 || msg == 2 || msg == 3 || msg == 4 {
                    // stray KEXINIT/debug/ignore — tolerated pre-NEWKEYS
                } else {
                    return Err(bad("expected KEX reply"));
                }
            }
            Phase::NewKeys => {
                if msg == 21 {
                    // Server's NEWKEYS — inbound keys activate now. The
                    // NEWKEYS packet itself consumed a seq under the old
                    // direction; carry it over for non-strict KEX.
                    if let Some(mut d) = self.recv_pending.take() {
                        let strict = self.algos.as_ref().map(|a| a.strict).unwrap_or(false);
                        if !strict {
                            d.seq = self.recv_dir.seq;
                        }
                        self.recv_dir = d;
                    }
                    let mut w = W::new();
                    w.u8(5).str(b"ssh-userauth"); // SERVICE_REQUEST
                    self.send(&w.0)?;
                    self.phase = Phase::ServiceAccept;
                } else if msg == 2 || msg == 3 || msg == 4 {
                    // ignore debug/unimplemented/ignore packets
                } else {
                    return Err(bad("expected NEWKEYS"));
                }
            }
            Phase::ServiceAccept => {
                if msg == 6 {
                    self.send_auth()?;
                    self.phase = Phase::Auth;
                } else {
                    return Err(bad("expected SERVICE_ACCEPT"));
                }
            }
            Phase::Auth => match msg {
                52 => {
                    self.phase = Phase::Open; // USERAUTH_SUCCESS
                }
                51 => {
                    // FAILURE — try the other credential once, else fail.
                    if self.last_auth == 2 && !self.password.is_empty() {
                        self.send_auth_password()?;
                    } else if self.last_auth == 1 && self.key.is_some() {
                        self.send_auth_pubkey()?;
                    } else {
                        return Err(dead("userauth error => authentication failed"));
                    }
                }
                53 => {} // banner
                60 => {
                    // PK_OK — we send signed requests, so nothing to do.
                }
                _ => return Err(bad("unexpected auth reply")),
            },
            Phase::Open | Phase::Dead => return self.dispatch_open(msg, &mut r),
            _ => {}
        }
        Ok(())
    }

    /// Exchange-hash input + signature check + key install (msg 31).
    fn kex_reply(&mut self, r: &mut R) -> io::Result<()> {
        let hostkey_blob = r.str().ok_or_else(|| bad("K_S"))?.to_vec();
        let algos = self.algos.as_ref().ok_or_else(|| bad("no algos"))?;
        let is_dh = algos.kex.starts_with("diffie");
        let f_bytes: Vec<u8>;
        let f = if is_dh {
            f_bytes = r.mpint().ok_or_else(|| bad("dh f"))?.to_bytes_be();
            f_bytes.as_slice()
        } else {
            r.str().ok_or_else(|| bad("ecdh f"))?
        };
        let sig = r.str().ok_or_else(|| bad("sig"))?.to_vec();

        let (kx, e) = self.kex_pending.take().ok_or_else(|| bad("no kex"))?;
        let k = kex::kex_finish(kx, f)?;

        // H = hash( V_C ‖ V_S ‖ I_C ‖ I_S ‖ K_S ‖ e ‖ f ‖ K )
        let mut hw = W::new();
        hw.str(kex::BANNER.trim_ascii_end())
            .str(&self.peer_banner)
            .str(&self.kexinit)
            .str(&self.peer_kexinit)
            .str(&hostkey_blob);
        if is_dh {
            hw.mpint(&BigUint::from_bytes_be(&e))
                .mpint(&BigUint::from_bytes_be(f));
        } else {
            hw.str(&e).str(f);
        }
        hw.mpint(&k);
        let hash_id = algos.hash_id();
        let h = match hash_id {
            HashId::Sha1 => sha1::Sha1::digest(&hw.0).to_vec(),
            HashId::Sha256 => sha2::Sha256::digest(&hw.0).to_vec(),
            HashId::Sha384 => sha2::Sha384::digest(&hw.0).to_vec(),
            HashId::Sha512 => sha2::Sha512::digest(&hw.0).to_vec(),
        };

        // Host-key verification: parse the blob, verify the signature over H,
        // then apply the hpkp pin check (the binary's ≥33/32-byte rule).
        let (_alg, hk) = super::keys::parse_hostkey_blob(&hostkey_blob)?;
        if !super::keys::verify_signature("", &hk, &h, &sig) {
            return Err(dead("hostkey signature invalid"));
        }
        let fp = super::keys::hostkey_fingerprint(&hostkey_blob);
        if !super::keys::check_hpkp(&self.hpkp, &fp) {
            return Err(dead("hostkey pin mismatch"));
        }

        if self.session_id.is_empty() {
            self.session_id = h.clone();
        }
        let session_id = self.session_id.clone();
        let (out_dir, in_dir) = kex::install_keys(
            &k,
            &h,
            &session_id,
            self.algos.as_ref().unwrap(),
            self.send_dir.seq,
            self.recv_dir.seq,
        )?;
        // NEWKEYS itself goes out under the OLD cipher — the new keys take
        // effect on the following packet. Non-strict KEX continues the
        // sequence numbers, so the live seq carries across the swap (the
        // NEWKEYS just consumed one); strict reset both to 0 already.
        let strict = self.algos.as_ref().map(|a| a.strict).unwrap_or(false);
        let mut w = W::new();
        w.u8(21);
        self.send(&w.0)?;
        let mut out_dir = out_dir;
        let mut in_dir = in_dir;
        if !strict {
            out_dir.seq = self.send_dir.seq;
            in_dir.seq = self.recv_dir.seq;
        }
        self.send_dir = out_dir;
        self.recv_pending = Some(in_dir);
        self.phase = Phase::NewKeys;
        Ok(())
    }

    /// First offer the key if one is configured (the binary's identity-first
    /// order), else the password.
    fn send_auth(&mut self) -> io::Result<()> {
        if self.key.is_some() {
            self.send_auth_pubkey()
        } else {
            self.send_auth_password()
        }
    }

    fn send_auth_password(&mut self) -> io::Result<()> {
        self.last_auth = 1;
        let mut w = W::new();
        w.u8(50) // USERAUTH_REQUEST
            .str(self.user.as_bytes())
            .str(b"ssh-connection")
            .str(b"password")
            .u8(0)
            .str(&self.password);
        self.send(&w.0)
    }

    fn send_auth_pubkey(&mut self) -> io::Result<()> {
        self.last_auth = 2;
        let key = self.key.as_ref().ok_or_else(|| bad("no key"))?;
        let blob = key.blob();
        let mut w = W::new();
        w.u8(50)
            .str(self.user.as_bytes())
            .str(b"ssh-connection")
            .str(b"publickey")
            .u8(1)
            .str(key.sig_alg().as_bytes())
            .str(&blob);
        // signature input: string(session_id) ‖ request
        let mut sw = W::new();
        sw.str(&self.session_id).raw(&w.0);
        let sig = key.sign(&sw.0)?;
        w.str(&sig);
        self.send(&w.0)
    }

    // -- steady state ---------------------------------------------------------

    fn dispatch_open(&mut self, msg: u8, r: &mut R) -> io::Result<()> {
        match msg {
            1 => return Err(dead("server disconnect")),
            2 | 3 | 4 | 20 | 21 => {}
            80 => {
                // GLOBAL_REQUEST — refuse politely if reply wanted.
                let name = r.str().map(|s| s.to_vec());
                let want = r.u8().unwrap_or(0);
                let _ = name;
                if want != 0 {
                    let mut w = W::new();
                    w.u8(82);
                    self.send(&w.0)?;
                }
            }
            90 => {
                // CHANNEL_OPEN — the vendored client accepts none.
                let _ty = r.str();
                let sender = r.u32().unwrap_or(0);
                let mut w = W::new();
                w.u8(92) // OPEN_FAILURE
                    .u32(sender)
                    .u32(1) // administratively prohibited
                    .str(b"")
                    .str(b"");
                self.send(&w.0)?;
            }
            91 => {
                let local = r.u32().ok_or_else(|| bad("open conf"))?;
                let remote = r.u32().ok_or_else(|| bad("open conf"))?;
                let win = r.u32().unwrap_or(WINDOW);
                let max = r.u32().unwrap_or(MAX_PACKET as u32);
                if let Some(c) = self.channels.get_mut(&local) {
                    c.remote = remote;
                    c.tx_free = win;
                    c.tx_max = max as usize;
                    c.opened = true;
                }
                self.flush_channel(local)?;
            }
            92 => {
                let local = r.u32().ok_or_else(|| bad("open fail"))?;
                let code = r.u32().unwrap_or(0);
                let desc = r.str().map(|s| String::from_utf8_lossy(s).to_string());
                if let Some(c) = self.channels.get_mut(&local) {
                    c.open_err = Some(format!("open failed {code}: {}", desc.unwrap_or_default()));
                }
            }
            93 => {
                let local = r.u32().ok_or_else(|| bad("winadj"))?;
                let amt = r.u32().unwrap_or(0);
                if let Some(c) = self.channels.get_mut(&local) {
                    c.tx_free = c.tx_free.saturating_add(amt);
                }
                self.flush_channel(local)?;
            }
            94 | 95 => {
                let local = r.u32().ok_or_else(|| bad("data"))?;
                let _ext = if msg == 95 { r.u32() } else { None };
                let data = r.str().ok_or_else(|| bad("data"))?.to_vec();
                if let Some(c) = self.channels.get_mut(&local) {
                    let n = data.len() as u32;
                    c.rxq.extend(data);
                    c.rx_free = c.rx_free.saturating_sub(n);
                    c.pending_adjust += n;
                    // `sub_100407380`: mark for adjust when buffered ≥3 packets
                    // or the window shrank past half.
                    if c.pending_adjust > 3 * MAX_PACKET as u32 || c.rx_free < WINDOW / 2 {
                        let adj = c.pending_adjust;
                        c.pending_adjust = 0;
                        c.rx_free = c.rx_free.saturating_add(adj);
                        let mut w = W::new();
                        w.u8(93).u32(c.remote).u32(adj);
                        self.send(&w.0)?;
                    }
                }
            }
            96 => {
                if let Some(c) = self.channels.get_mut(&r.u32().ok_or_else(|| bad("eof"))?) {
                    c.eof = true;
                }
            }
            97 => {
                let local = r.u32().ok_or_else(|| bad("close"))?;
                if let Some(c) = self.channels.get_mut(&local) {
                    c.closed = true;
                    if !c.close_sent {
                        c.close_sent = true;
                        let mut w = W::new();
                        w.u8(97).u32(c.remote);
                        self.send(&w.0)?;
                    }
                }
            }
            _ => {}
        }
        Ok(())
    }

    /// Push queued channel payload through the window (post-open or
    /// post-adjust). Mirrors `ssh_channel_write`'s window accounting.
    fn flush_channel(&mut self, id: u32) -> io::Result<()> {
        loop {
            let (remote, n) = {
                let c = match self.channels.get(&id) {
                    Some(c) => c,
                    None => return Ok(()),
                };
                if !c.opened || c.tx_free == 0 || c.txq.is_empty() {
                    return Ok(());
                }
                let n = (c.txq.len() as u32).min(c.tx_free).min(c.tx_max as u32);
                (c.remote, n as usize)
            };
            let chunk: Vec<u8> = {
                let c = self.channels.get_mut(&id).unwrap();
                c.tx_free -= n as u32;
                c.txq.drain(..n).collect()
            };
            let mut w = W::new();
            w.u8(94).u32(remote).str(&chunk);
            self.send(&w.0)?;
        }
    }

    // -- public channel API used by the stream wrappers ------------------------

    /// `ssh_channel_direct_tcpip_build_open_request` + `send_open_channel`.
    /// `doWriteData` names: a destination that cannot be encoded is
    /// "invalid tcpip channel destination"; a build/send failure is
    /// "tcpip channel open error".
    pub fn open_direct_tcpip(&mut self, host: &str, port: u16) -> io::Result<u32> {
        if host.is_empty() || port == 0 {
            return Err(dead("invalid tcpip channel destination"));
        }
        if self.channels.len() >= MAX_CHANNELS {
            return Err(dead("tcpip channel open error"));
        }
        let id = self.next_chan;
        self.next_chan += 1;
        let mut w = W::new();
        w.u8(90) // CHANNEL_OPEN
            .str(b"direct-tcpip")
            .u32(id)
            .u32(WINDOW)
            .u32(MAX_PACKET as u32)
            .str(host.as_bytes())
            .u32(port as u32)
            .str(b"127.0.0.1") // originator — the binary hardcodes this
            .u32(0);
        self.send(&w.0)
            .map_err(|_| dead("tcpip channel open error"))?;
        self.channels.insert(id, Channel::new());
        Ok(id)
    }

    /// Queue payload on an open channel; returns queued length.
    /// `doWriteData` — a failed `ssh_channel_write` is "tcpip channel
    /// write error".
    pub fn chan_write(&mut self, id: u32, data: &[u8]) -> io::Result<()> {
        if let Some(e) = self.error() {
            return Err(e);
        }
        let c = self
            .channels
            .get_mut(&id)
            .ok_or_else(|| dead("tcpip channel write error"))?;
        if let Some(e) = &c.open_err {
            return Err(dead(e));
        }
        if c.eof_sent || c.close_sent {
            return Err(dead("tcpip channel write error"));
        }
        c.txq.extend(data.iter().copied());
        self.flush_channel(id)
    }

    /// Drain received payload. `None` = would-block.
    pub fn chan_read(&mut self, id: u32, buf: &mut [u8]) -> io::Result<usize> {
        if let Some(e) = self.error() {
            return Err(e);
        }
        let c = self.channels.get_mut(&id).ok_or_else(|| dead("gone"))?;
        if let Some(e) = &c.open_err {
            return Err(dead(e));
        }
        if c.rxq.is_empty() {
            if c.eof || c.closed {
                return Ok(0);
            }
            return Err(io::Error::new(io::ErrorKind::WouldBlock, "ssh: no data"));
        }
        let n = buf.len().min(c.rxq.len());
        for (i, b) in c.rxq.drain(..n).enumerate() {
            buf[i] = b;
        }
        Ok(n)
    }

    pub fn chan_eof(&mut self, id: u32) -> io::Result<()> {
        let c = self.channels.get_mut(&id).ok_or_else(|| dead("gone"))?;
        if !c.eof_sent && c.opened {
            c.eof_sent = true;
            let remote = c.remote;
            let mut w = W::new();
            w.u8(96).u32(remote);
            self.send(&w.0)
        } else {
            Ok(())
        }
    }

    pub fn chan_close(&mut self, id: u32) -> io::Result<()> {
        if let Some(c) = self.channels.get_mut(&id) {
            if !c.close_sent && c.opened {
                c.close_sent = true;
                let remote = c.remote;
                let mut w = W::new();
                w.u8(97).u32(remote);
                self.send(&w.0)?;
            }
            self.channels.remove(&id);
        }
        Ok(())
    }

    /// Is the channel open yet (open-confirmation arrived)?
    pub fn chan_opened(&self, id: u32) -> io::Result<bool> {
        if let Some(e) = self.error() {
            return Err(e);
        }
        let c = self.channels.get(&id).ok_or_else(|| dead("gone"))?;
        if let Some(e) = &c.open_err {
            return Err(dead(e));
        }
        Ok(c.opened)
    }

    pub fn is_open(&self) -> bool {
        self.phase == Phase::Open
    }

    /// The shared transport's raw handle — every channel's `poll_socket`.
    pub fn raw_socket(&self) -> crate::poller::Socket {
        self.sock.poll_socket().unwrap_or(usize::MAX as _)
    }

    /// `ssh_session_wants_write` — output pending, or any channel has queued
    /// data the window is holding back, or a keepalive is due.
    pub fn wants_write(&self) -> bool {
        if !self.wbuf.is_empty() {
            return true;
        }
        if self.channels.values().any(|c| !c.txq.is_empty()) {
            return true;
        }
        self.last_sent.elapsed() >= self.keepalive
    }

    /// Emit the keepalive global request when due (`keepalive@openssh.com`,
    /// `want_reply` from config — the binary sends `keepalive_send`).
    fn maybe_keepalive(&mut self) -> io::Result<()> {
        if self.phase != Phase::Open || self.last_sent.elapsed() < self.keepalive {
            return Ok(());
        }
        let mut w = W::new();
        w.u8(80)
            .str(b"keepalive@openssh.com")
            .u8(self.keepalive_reply as u8);
        self.send(&w.0)?;
        self.last_sent = Instant::now();
        Ok(())
    }

    /// One nonblocking poll step — the core of every Stream op.
    pub fn poll(&mut self) -> io::Result<()> {
        if self.phase == Phase::Dead {
            return Err(self.error().unwrap_or_else(|| dead("dead")));
        }
        self.pump()?;
        self.maybe_keepalive()
    }

    /// Blocking handshake for `dial` — spin-pump with a deadline, like the
    /// existing backends' connect paths (gost/mieru pattern).
    pub fn handshake(&mut self, timeout: Duration) -> io::Result<()> {
        let deadline = Instant::now() + timeout;
        loop {
            self.poll()?;
            if self.phase == Phase::Open {
                return Ok(());
            }
            if Instant::now() > deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "ssh: handshake timeout",
                ));
            }
            std::thread::sleep(Duration::from_millis(2));
        }
    }

    /// Wait until a channel is open or errors — used right after dial.
    pub fn wait_channel(&mut self, id: u32, timeout: Duration) -> io::Result<()> {
        let deadline = Instant::now() + timeout;
        loop {
            self.poll()?;
            match self.chan_opened(id) {
                Ok(true) => return Ok(()),
                Ok(false) => {}
                Err(e) => return Err(e),
            }
            if Instant::now() > deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "ssh: channel timeout",
                ));
            }
            std::thread::sleep(Duration::from_millis(2));
        }
    }

    /// Raw channel write for the udpgw path — already-framed bytes.
    pub fn chan_write_raw(&mut self, id: u32, data: &[u8]) -> io::Result<()> {
        self.chan_write(id, data)
    }

    /// udpgw dialect plumbing: parse channel payload into datagrams.
    pub fn chan_read_udp(
        &mut self,
        id: u32,
        parser: &mut udpgw::GwParser,
    ) -> io::Result<VecDeque<Vec<u8>>> {
        let mut got = VecDeque::new();
        let mut buf = [0u8; 0x8000];
        loop {
            match self.chan_read(id, &mut buf) {
                Ok(0) => break,
                Ok(n) => parser.feed(&buf[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => return Err(e),
            }
        }
        while let Some(p) = parser.next_packet() {
            got.push_back(p);
        }
        Ok(got)
    }
}

use sha2::Digest;
