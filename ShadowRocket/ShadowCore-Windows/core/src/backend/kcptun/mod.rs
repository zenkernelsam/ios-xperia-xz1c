//! `plugin=kcptun` — `DLWKcpSession` + `DLWMuxSession`/`DLWMuxConnection`
//! ported from the binary (corpus + live IDA). Stack:
//!
//! ```text
//!   SS record bytes → smux stream (sid)
//!     → smux frames → snappy (when !nocomp) → ikcp stream-mode
//!     → [nonce ‖ crc32 ‖ fec-hdr? ‖ kcp] crypt → FEC RS → UDP
//! ```
//!
//! `DLWKcpConfig` defaults are binary-verified; `configWithDictionary:` is
//! KVC (`setValue:forKey:` over recognized property names).

mod crypt;
mod fec;
mod ikcp;
mod session;
mod smux;
mod snappy_;

#[allow(unused_imports)]
pub(crate) use session::{session_full, Session};

use std::io::{self, Read, Write};
use std::net::UdpSocket;
use std::sync::{Arc, Mutex};

use crate::io_util::Stream;
use crate::poller::{poll, socket, PollFd, POLLIN};

/// `DLWKcpConfig` — `init` defaults plus `configWithDictionary:`'s key list.
#[derive(Clone, Debug)]
pub struct Cfg {
    pub crypt: String,    // "aes"
    pub key: String,      // "it's a secrect"
    pub mode: String,     // "fast"
    pub mtu: i32,         // 1350
    pub sndwnd: i32,      // 1024
    pub rcvwnd: i32,      // 1024
    pub datashard: i32,   // 10
    pub parityshard: i32, // 3
    pub dscp: i32,        // 0
    pub keepalive: u32,   // 10 (seconds; ≥5 forced)
    pub autoexpire: u32,  // 0
    pub nocomp: bool,     // 1 (no compression)
    pub smuxver: u8,      // 1
    /// `custom`-mode knobs (KVC keys nodelay/interval/resend/nocongestion).
    pub nodelay: Option<i32>,
    pub interval: Option<i32>,
    pub resend: Option<i32>,
    pub nocongestion: Option<i32>,
    pub sockbuf: Option<i32>,
    pub acknodelay: Option<bool>,
}

impl Default for Cfg {
    fn default() -> Cfg {
        Cfg {
            crypt: "aes".into(),
            key: "it's a secrect".into(),
            mode: "fast".into(),
            mtu: 1350,
            sndwnd: 1024,
            rcvwnd: 1024,
            datashard: 10,
            parityshard: 3,
            dscp: 0,
            keepalive: 10,
            autoexpire: 0,
            nocomp: true,
            smuxver: 1,
            nodelay: None,
            interval: None,
            resend: None,
            nocongestion: None,
            sockbuf: None,
            acknodelay: None,
        }
    }
}

/// `configWithDictionary:` — every recognized key maps to a property; the
/// value comes out of `pluginParam` as JSON.
impl Cfg {
    pub fn from_plugin_params(params: &serde_json::Map<String, serde_json::Value>) -> Cfg {
        let mut c = Cfg::default();
        let get_i = |k: &str| -> Option<i64> {
            params.get(k).and_then(|v| match v {
                serde_json::Value::Number(n) => n.as_i64(),
                serde_json::Value::String(s) => s.parse().ok(),
                serde_json::Value::Bool(b) => Some(*b as i64),
                _ => None,
            })
        };
        let get_s = |k: &str| -> Option<String> {
            params.get(k).and_then(|v| match v {
                serde_json::Value::String(s) => Some(s.clone()),
                serde_json::Value::Number(n) => Some(n.to_string()),
                serde_json::Value::Bool(b) => Some(b.to_string()),
                _ => None,
            })
        };
        if let Some(v) = get_s("crypt") {
            c.crypt = v;
        }
        if let Some(v) = get_s("key") {
            c.key = v;
        }
        if let Some(v) = get_s("mode") {
            c.mode = v;
        }
        if let Some(v) = get_i("mtu") {
            c.mtu = v as i32;
        }
        if let Some(v) = get_i("sndwnd") {
            c.sndwnd = v as i32;
        }
        if let Some(v) = get_i("rcvwnd") {
            c.rcvwnd = v as i32;
        }
        if let Some(v) = get_i("datashard") {
            c.datashard = v as i32;
        }
        if let Some(v) = get_i("parityshard") {
            c.parityshard = v as i32;
        }
        if let Some(v) = get_i("dscp") {
            c.dscp = v as i32;
        }
        if let Some(v) = get_i("keepalive") {
            c.keepalive = v.max(0) as u32;
        }
        if let Some(v) = get_i("autoexpire") {
            c.autoexpire = v.max(0) as u32;
        }
        if let Some(v) = get_i("nocomp") {
            c.nocomp = v != 0;
        }
        if let Some(v) = get_i("smuxver") {
            c.smuxver = v as u8;
        }
        if let Some(v) = get_i("nodelay") {
            c.nodelay = Some(v as i32);
        }
        if let Some(v) = get_i("interval") {
            c.interval = Some(v as i32);
        }
        if let Some(v) = get_i("resend") {
            c.resend = Some(v as i32);
        }
        if let Some(v) = get_i("nocongestion") {
            c.nocongestion = Some(v as i32);
        }
        if let Some(v) = get_i("sockbuf") {
            c.sockbuf = Some(v as i32);
        }
        if let Some(v) = get_i("acknodelay") {
            c.acknodelay = Some(v != 0);
        }
        // `configWithDictionary:`'s final pass: empty strings reset to the
        // defaults (mode→fast, crypt→aes, key→"it's a secrect"), keepalive
        // clamps to ≥5, smuxver only survives as 2.
        if c.mode.is_empty() {
            c.mode = "fast".into();
        }
        if c.crypt.is_empty() {
            c.crypt = "aes".into();
        }
        if c.key.is_empty() {
            c.key = "it's a secrect".into();
        }
        if c.keepalive < 5 {
            c.keepalive = 5;
        }
        c.smuxver = if c.smuxver == 2 { 2 } else { 1 };
        c
    }
}

/// Open a smux stream on `sess`.
pub(crate) fn open(sess: &Session) -> io::Result<KcptunStream> {
    let sid = sess.inner.lock().unwrap().open_stream()?;
    Ok(KcptunStream {
        inner: sess.inner.clone(),
        sid,
    })
}

/// `connect:` — build the session (UDP + IKCP + crypt/FEC/snappy) and spawn
/// the `kcpUpdate` ticker. The session pool holds this; `open` adds streams.
pub(crate) fn connect(addr: std::net::SocketAddr, cfg: Cfg) -> io::Result<Session> {
    let sess = session::connect(addr, cfg)?;
    let udp_poll = sess.inner.lock().unwrap().dup_udp()?;
    spawn_tick(&sess, udp_poll);
    Ok(sess)
}

/// `connect:` then `openStream` — sid 1 on a fresh session.
#[allow(dead_code)]
pub(crate) fn dial(addr: std::net::SocketAddr, cfg: Cfg) -> io::Result<KcptunStream> {
    let sess = connect(addr, cfg)?;
    open(&sess)
}

/// The `flushTimer`/`readSource` thread — poll the socket with the next
/// `ikcp_check` deadline as timeout (10ms floor when due), matching
/// `kcpUpdate`'s `startAt:` reschedule.
fn spawn_tick(sess: &Session, udp: UdpSocket) {
    let weak = Arc::downgrade(&sess.inner);
    std::thread::Builder::new()
        .name("kcptun-tick".into())
        .spawn(move || {
            let sock = socket(&udp);
            while let Some(inner) = weak.upgrade() {
                let wait = {
                    let g = inner.lock().expect("kcp sess");
                    if g.is_dead() {
                        return;
                    }
                    let now = g.now_pub();
                    let nxt = g.next_update_ms();
                    nxt.wrapping_sub(now) as i32
                };
                let wait = wait.clamp(0, 10000).max(0);
                let mut fds = [PollFd::new(sock, POLLIN)];
                let _ = poll(&mut fds, wait.max(1));
                let mut g = inner.lock().expect("kcp sess");
                if g.is_dead() {
                    return;
                }
                g.pump();
            }
        })
        .ok();
}

/// `DLWMuxConnection` — one smux stream over the shared session.
pub struct KcptunStream {
    inner: Arc<Mutex<session::Inner>>,
    sid: u32,
}

impl KcptunStream {
    fn lock(&self) -> std::sync::MutexGuard<'_, session::Inner> {
        self.inner.lock().expect("kcp sess")
    }
}

impl Read for KcptunStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.lock();
        loop {
            // drain the smux stream's decoded queue.
            let n = {
                let s = g.stream_mut(self.sid);
                match s {
                    Some(st) if !st.rx.is_empty() => {
                        let take = buf.len().min(st.rx.len());
                        for i in 0..take {
                            buf[i] = st.rx.pop_front().unwrap();
                        }
                        take
                    }
                    _ => 0,
                }
            };
            if n > 0 {
                g.note_stream_read_pub(self.sid, n);
                return Ok(n);
            }
            if g.stream_fin(self.sid) {
                return Ok(0);
            }
            if let Some(d) = g.dead_pub() {
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, d));
            }
            // one pump for luck, then report WouldBlock.
            g.pump();
            let s = g.stream_mut(self.sid);
            match s {
                Some(st) if !st.rx.is_empty() => continue,
                _ => {
                    return Err(io::Error::new(
                        io::ErrorKind::WouldBlock,
                        "kcp stream empty",
                    ))
                }
            }
        }
    }
}

impl Write for KcptunStream {
    fn write(&mut self, data: &[u8]) -> io::Result<usize> {
        let mut g = self.lock();
        g.write_payload(self.sid, data)
    }
    fn flush(&mut self) -> io::Result<()> {
        let mut g = self.lock();
        g.kcp_update();
        Ok(())
    }
}

impl Stream for KcptunStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        self.lock().dup_handle(self.sid);
        Ok(Box::new(KcptunStream {
            inner: self.inner.clone(),
            sid: self.sid,
        }))
    }
    /// FIN on the smux stream — `-[DLWMuxConnection closeStream]`.
    fn shutdown_write(&self) -> io::Result<()> {
        let mut g = self.lock();
        g.close_now(self.sid);
        Ok(())
    }
    fn set_nonblocking(&self, _on: bool) -> io::Result<()> {
        Ok(())
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        let g = self.lock();
        Some(socket(g.udp_pub()))
    }
}

impl Drop for KcptunStream {
    fn drop(&mut self) {
        if let Ok(mut g) = self.inner.lock() {
            g.release_handle(self.sid);
        }
    }
}

// ── tests ────────────────────────────────────────────────────────────────
#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn cfg_defaults_match_binary() {
        let c = Cfg::default();
        assert_eq!(c.crypt, "aes");
        assert_eq!(c.key, "it's a secrect");
        assert_eq!(c.mode, "fast");
        assert_eq!(c.mtu, 1350);
        assert_eq!(c.sndwnd, 1024);
        assert_eq!(c.rcvwnd, 1024);
        assert_eq!(c.datashard, 10);
        assert_eq!(c.parityshard, 3);
        assert_eq!(c.keepalive, 10);
        assert!(c.nocomp);
        assert_eq!(c.smuxver, 1);
    }

    #[test]
    fn cfg_kvc_parses_plugin_param() {
        let m = serde_json::json!({
            "crypt": "salsa20", "key": "k", "mode": "fast2",
            "mtu": 1200, "smuxver": 2, "keepalive": 1, "nocomp": 0
        });
        let c = Cfg::from_plugin_params(m.as_object().unwrap());
        assert_eq!(c.crypt, "salsa20");
        assert_eq!(c.mode, "fast2");
        assert_eq!(c.mtu, 1200);
        assert_eq!(c.smuxver, 2);
        assert_eq!(c.keepalive, 5); // binary clamps keepalive ≥ 5
        assert!(!c.nocomp);
    }

    #[test]
    fn cfg_empty_strings_reset_to_defaults() {
        // `configWithDictionary:` resets zero-length mode/crypt/key.
        let m = serde_json::json!({"mode": "", "crypt": "", "key": ""});
        let c = Cfg::from_plugin_params(m.as_object().unwrap());
        assert_eq!(c.mode, "fast");
        assert_eq!(c.crypt, "aes");
        assert_eq!(c.key, "it's a secrect");
    }

    #[test]
    fn ikcp_stream_send_recv() {
        let mut a = ikcp::Kcp::new(0x11223344);
        let mut b = ikcp::Kcp::new(0x11223344);
        a.stream = true;
        b.stream = true;
        a.setmtu(1400);
        b.setmtu(1400);
        a.nodelay(1, 10, 2, 1);
        b.nodelay(1, 10, 2, 1);
        let payload: Vec<u8> = (0..9000u32).map(|i| (i % 251) as u8).collect();
        a.send(&payload);
        let mut now = 0u32;
        let mut got = Vec::new();
        while got.len() < payload.len() {
            now += 5;
            a.update(now);
            for p in a.take_output() {
                b.input(&p);
            }
            b.update(now);
            for p in b.take_output() {
                a.input(&p);
            }
            let mut out = Vec::new();
            let n = b.recv(&mut out, 1 << 20);
            if n > 0 {
                got.extend_from_slice(&out);
            }
        }
        assert_eq!(got, payload);
    }

    /// Golden bytes: `aeadCrypt.Seal` over `nonce12‖pt` — verified against
    /// kcp-go v5.6.72 `NewAESGCMCrypt(pbkdf2("it's a secrect","kcp-go",4096,32))`.
    #[test]
    fn aead_wire_matches_kcp_go() {
        let key = crypt::derive_key(b"it's a secrect");
        let c = crypt::block_with_cryptor("aes-256gcm", &key).unwrap();
        let mut buf = Vec::new();
        buf.extend_from_slice(&[1u8; 12]);
        buf.extend_from_slice(b"hello kcp-go");
        let mut enc = vec![0u8; buf.len() + c.tag_size()];
        c.encrypt(&mut enc, &buf);
        let hex: String = enc.iter().map(|b| format!("{b:02x}")).collect();
        assert_eq!(
            hex,
            "0101010101010101010101019862a0ddbf6f217c3c9df91b7e39a4e39a5eca0573b5f733128532e7"
        );
    }

    #[test]
    fn crypt_roundtrips() {
        let key = crypt::derive_key(b"test-key");
        for name in [
            "aes",
            "aes-128",
            "aes-192",
            "aes-256",
            "aes-128gcm",
            "aes-192gcm",
            "aes-256gcm",
            "salsa20",
            "twofish",
            "3des",
            "blowfish",
            "cast5",
            "xtea",
            "tea",
            "xor",
            "none",
        ] {
            let c = crypt::block_with_cryptor(name, &key).unwrap_or_else(|| panic!("crypt {name}"));
            let src: Vec<u8> = (0..200u32).map(|i| (i * 7 % 256) as u8).collect();
            let n = c.nonce_size();
            let tag = c.tag_size();
            let mut plain = vec![0u8; src.len()];
            plain[..n].copy_from_slice(&src[..n.min(src.len())]);
            // build: [nonce][crc?][payload] like the wire builder
            let mut buf = vec![0u8; n + 4 + src.len()];
            for (i, b) in buf[..n].iter_mut().enumerate() {
                *b = i as u8;
            }
            buf[n + 4..].copy_from_slice(&src);
            let mut enc = vec![0u8; buf.len() + tag];
            c.encrypt(&mut enc, &buf);
            let mut dec = vec![0u8; enc.len() - tag];
            c.decrypt(&mut dec, &enc).expect("decrypt");
            // AEAD strips the nonce — the plain output starts at src[n..].
            let want = if c.is_aead() { &buf[n..] } else { &buf[..] };
            assert_eq!(&dec[..want.len()], want, "crypt {name} roundtrip");
        }
    }

    #[test]
    fn fec_recovers_lost_shard() {
        let mut enc = fec::FecEncoder::new(4, 2).unwrap();
        let mut dec = fec::FecDecoder::new(4, 2).unwrap();
        let payloads: Vec<Vec<u8>> = (0..4).map(|i| vec![i as u8; 200 + i as usize]).collect();
        let mut wire: Vec<Vec<u8>> = Vec::new();
        for p in &payloads {
            let mut pkt = vec![0u8; 8 + p.len()];
            pkt[6..8].copy_from_slice(&((p.len() + 2) as u16).to_le_bytes());
            pkt[8..].copy_from_slice(p);
            wire.push(pkt.clone());
            let ps = enc.encode(&mut pkt);
            wire.pop();
            wire.push(pkt);
            wire.extend(ps);
        }
        // drop the 2nd data shard; deliver the rest.
        let mut recovered = Vec::new();
        for (i, p) in wire.iter().enumerate() {
            if i == 1 {
                continue;
            }
            recovered.extend(dec.input(p, 1000));
        }
        // parity arrival should have recovered the lost data body [len‖payload].
        let want = {
            let mut w = vec![0u8; 2 + payloads[1].len()];
            w[0..2].copy_from_slice(&((payloads[1].len() + 2) as u16).to_le_bytes());
            w[2..].copy_from_slice(&payloads[1]);
            w.resize(wire[0].len() - 6, 0); // padded to group maxSize
            w
        };
        assert!(
            recovered.iter().any(|b| b[..want.len()] == want[..]),
            "lost shard recovered: {recovered:?}"
        );
    }

    #[test]
    fn snappy_roundtrip() {
        let mut w = snappy_::SnappyWriter::new();
        let mut out = Vec::new();
        let data: Vec<u8> = (0..200_000u32).map(|i| (i % 97) as u8).collect();
        w.write(&data, &mut out);
        let mut r = snappy_::SnappyReader::new();
        let mut dec = Vec::new();
        r.input(&out, &mut dec).expect("decode");
        assert_eq!(dec, data);
    }

    #[test]
    fn smux_frame_parse() {
        let mut out = Vec::new();
        smux::frame(2, smux::CMD_PSH, 7, b"hello", &mut out);
        smux::frame(2, smux::CMD_NOP, 0, &[], &mut out);
        let mut p = smux::MuxParser::default();
        let frames = p.feed(&out[..5]).unwrap();
        assert!(frames.is_empty());
        let frames = p.feed(&out[5..]).unwrap();
        // `parseMuxBuffer:` — empty NOP delivers nothing; the PSH payload
        // arrives as one data frame.
        assert_eq!(frames.len(), 1);
        match &frames[0] {
            smux::Frame::Psh { sid, data } => {
                assert_eq!(*sid, 7);
                assert_eq!(data, b"hello");
            }
            _ => panic!("expected Psh"),
        }
    }

    /// `parseMuxBuffer:` accepts any version byte < 3 regardless of the
    /// negotiated session version, rejects >= 3; a FIN carrying a payload
    /// delivers data (only len==0 disconnects); UPD is read from the
    /// payload start even when `len` lies.
    #[test]
    fn smux_binary_parser_quirks() {
        let mut p = smux::MuxParser::default();
        // version 0 frame inside what a v2 session would parse — accepted.
        let mut out = Vec::new();
        smux::frame(0, smux::CMD_PSH, 9, b"x", &mut out);
        // a SYN-shaped frame (cmd0) carrying bytes → delivered as data.
        smux::frame(2, smux::CMD_SYN, 9, b"syn-data", &mut out);
        // FIN with payload → data, NOT a disconnect.
        smux::frame(2, smux::CMD_FIN, 9, b"fin-data", &mut out);
        // zero-length FIN → disconnect.
        smux::frame(2, smux::CMD_FIN, 9, &[], &mut out);
        let frames = p.feed(&out).unwrap();
        assert_eq!(frames.len(), 4);
        assert!(matches!(&frames[3], smux::Frame::Fin { sid: 9 }));
        // version 3 → protocol error.
        let mut p2 = smux::MuxParser::default();
        let mut bad = Vec::new();
        smux::frame(3, smux::CMD_PSH, 1, b"x", &mut bad);
        assert!(p2.feed(&bad).is_err());
    }

    /// `-[DLWMuxSession isFull]` = `reuseTimes > maxReuseTimes ||
    /// total > 7`; `_maxReuseTimes` inits to `u64::MAX`
    /// (`xmmword_10055F460`) so only `total > 7` fires; `total` =
    /// streamIds + queueStreamIds ≈ the live `streams` map. `open`
    /// just queues a SYN, so a silent dummy UDP peer suffices.
    #[test]
    fn session_full_at_total_gt_7() {
        let dummy = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
        let sess = connect(dummy.local_addr().unwrap(), Cfg::default()).unwrap();
        let mut held = Vec::new();
        for _ in 0..7 {
            held.push(open(&sess).unwrap());
        }
        assert!(!sess.is_full());
        held.push(open(&sess).unwrap());
        assert!(sess.is_full());
        drop(held);
    }

    // ── independent peer legs (kcp-go + smux; see core/scripts/interop) ──

    /// The `pluginParam` JSON → `Cfg`, then a stream round-trip against the
    /// Go peer's echo (`-kcptun` mode): write, read back identical bytes.
    fn peer_cfg() -> (std::net::SocketAddr, Cfg) {
        let addr = std::env::var("SHADOWCORE_KCPTUN_INTEROP")
            .expect("set SHADOWCORE_KCPTUN_INTEROP=host:port");
        let params = std::env::var("SHADOWCORE_KCPTUN_PARAMS").unwrap_or_else(|_| "{}".into());
        let cfg = serde_json::from_str::<serde_json::Value>(&params)
            .ok()
            .and_then(|v| v.as_object().cloned())
            .map(|m| Cfg::from_plugin_params(&m))
            .unwrap_or_default();
        (addr.parse().expect("host:port"), cfg)
    }

    /// Echo a payload through a `Stream`, WouldBlock-parked by poll_socket.
    /// `prefix` is byte count the peer echoes that is not payload (the SS
    /// request head rides first on a backend leg).
    fn echo_through(s: &mut dyn crate::io_util::Stream, prefix: usize, payload: &[u8]) {
        use std::io::ErrorKind;
        let mut off = 0;
        while off < payload.len() {
            match s.write(&payload[off..]) {
                Ok(0) => panic!("kcp write made no progress"),
                Ok(n) => off += n,
                Err(e) if e.kind() == ErrorKind::WouldBlock => {
                    let fd = s.poll_socket().expect("poll socket");
                    crate::poller::poll(&mut [PollFd::new(fd, POLLIN)], 200).ok();
                }
                Err(e) => panic!("kcp write: {e:?}"),
            }
        }
        s.flush().expect("flush");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let want = prefix + payload.len();
        let mut got = Vec::new();
        while got.len() < want {
            let mut buf = vec![0u8; 32 * 1024];
            match s.read(&mut buf) {
                Ok(0) => panic!("kcp stream eof at {} of {}", got.len(), want),
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "peer stalled; {} of {} bytes back",
                        got.len(),
                        want
                    );
                    let fd = s.poll_socket().expect("poll socket");
                    crate::poller::poll(&mut [PollFd::new(fd, POLLIN)], 200).ok();
                }
                Err(e) => panic!("kcp read: {e:?}"),
            }
        }
        assert_eq!(&got[prefix..], payload);
    }

    /// `plugin=kcptun` — the whole `DLWKcpSession` stack against the Go peer
    /// (kcp.ListenWithOptions + smux.Server echo): crypt+FEC+snappy+smux+ikcp.
    #[test]
    #[ignore = "needs a kcp-go peer: run scripts/interop.sh"]
    fn kcptun_stream_echoes_through_peer() {
        let (addr, cfg) = peer_cfg();
        let sess = connect(addr, cfg).expect("connect");
        let mut s = open(&sess).expect("open stream");
        let payload: Vec<u8> = (0..200_000u32).map(|i| (i * 13 % 251) as u8).collect();
        echo_through(&mut s, 0, &payload);
    }

    /// The `DLWChainSocket` arm end-to-end: SS record layer over the smux
    /// stream — `backend.dial` must route `plugin=kcptun` through the pool.
    #[test]
    #[ignore = "needs a kcp-go peer: run scripts/interop.sh"]
    fn ss_over_kcptun_reaches_through_peer() {
        let (addr, cfg) = peer_cfg();
        let mut srv = crate::backend::Server::default();
        srv.kind = "Shadowsocks".into();
        srv.host = addr.ip().to_string();
        srv.port = addr.port();
        srv.password = "interop-ss".into();
        srv.method = "aes-256-gcm".into();
        srv.plugin = "kcptun".into();
        srv.plugin_param = serde_json::json!({
            "crypt": cfg.crypt, "key": cfg.key, "mode": cfg.mode,
            "mtu": cfg.mtu, "sndwnd": cfg.sndwnd, "rcvwnd": cfg.rcvwnd,
            "datashard": cfg.datashard, "parityshard": cfg.parityshard,
            "nocomp": cfg.nocomp as i32, "smuxver": cfg.smuxver as i32,
        })
        .to_string();
        let backend = crate::backend::ss::new(&srv).expect("backend");
        let mut conn = backend.dial("127.0.0.1:9").expect("dial");
        // The peer echoes the request head too: 1+4+2 bytes for IPv4.
        let head = crate::socks::encode_addr("127.0.0.1:9").unwrap().len();
        let payload: Vec<u8> = (0..120_000u32).map(|i| (i * 7 % 241) as u8).collect();
        echo_through(&mut *conn, head, &payload);
    }

    /// Throughput leg — 8 MiB echo through the Go peer, timed. Writes in
    /// 64 KiB chunks on a writer thread (backpressure via `hasSendSpace`
    /// kicks in once `waitsnd` fills — the path a single-shot write
    /// bypasses) while the reader counts the echo.
    #[test]
    #[ignore = "needs a kcp-go peer: run scripts/interop.sh"]
    fn kcptun_loopback_perf_through_peer() {
        use std::io::ErrorKind;
        let (addr, cfg) = peer_cfg();
        let sess = connect(addr, cfg).expect("connect");
        let mut s = open(&sess).expect("open stream");
        let total = std::env::var("KCPTUN_PERF_MIB")
            .ok()
            .and_then(|v| v.parse::<u32>().ok())
            .map(|m| m as usize * 1024 * 1024)
            .unwrap_or(8 * 1024 * 1024);
        let payload: Vec<u8> = (0..total as u32).map(|i| (i * 31 % 251) as u8).collect();
        let t0 = std::time::Instant::now();

        let mut w = s.dup().expect("dup writer");
        let wdata = payload.clone();
        let writer = std::thread::spawn(move || {
            for chunk in wdata.chunks(64 * 1024) {
                let mut off = 0;
                while off < chunk.len() {
                    match w.write(&chunk[off..]) {
                        Ok(0) => panic!("no write progress"),
                        Ok(n) => off += n,
                        Err(e) if e.kind() == ErrorKind::WouldBlock => {}
                        Err(e) => panic!("write: {e:?}"),
                    }
                }
                w.flush().ok();
            }
        });

        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(120 as u64);
        let mut got = Vec::new();
        while got.len() < payload.len() {
            let mut buf = vec![0u8; 64 * 1024];
            match s.read(&mut buf) {
                Ok(0) => panic!("kcp stream eof at {} bytes", got.len()),
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "peer stalled; {} of {} bytes back",
                        got.len(),
                        payload.len()
                    );
                    if let Some(fd) = s.poll_socket() {
                        crate::poller::poll(&mut [PollFd::new(fd, POLLIN)], 100).ok();
                    }
                }
                Err(e) => panic!("read: {e:?}"),
            }
        }
        writer.join().expect("writer");
        assert_eq!(got, payload);
        let el = t0.elapsed().as_secs_f64();
        eprintln!(
            "kcptun loopback: {:.2} MiB in {el:.2}s ({:.2} MiB/s)",
            payload.len() as f64 / 1048576.0,
            payload.len() as f64 / 1048576.0 / el
        );
    }
}
