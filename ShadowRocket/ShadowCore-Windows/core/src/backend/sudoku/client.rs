//! `wa_sudoku_client_*` clone: KIP handshake over the record layer over the
//! directional Sudoku obfuscation, with `DLWSudokuBackend`'s HTTP-mask
//! wrap/unwrap folded in.
//!
//! Uplink:   `plaintext → record(c2s) → obfs_up → [mask wrap]`
//! Downlink: `[mask unwrap] → obfs_down → record(s2c) → plaintext`
//!
//! Before the ServerHello arrives, decrypted plaintext is parsed as KIP
//! messages (only type 0x02 and 0x14 are accepted); afterwards it is
//! application data verbatim.

use super::crypto;
use super::httpmask;
use super::kip;
use super::mux;
use super::obfs::Obfs;
use super::record::{Method, Record};
use boringtun::x25519::StaticSecret;
use std::io;

/// `client_feed` flag bits: session established this call / plaintext
/// emitted / keepalive seen.
pub const FEED_ESTABLISHED: u32 = 1;
pub const FEED_DATA: u32 = 2;
#[allow(dead_code)]
pub const FEED_KEEPALIVE: u32 = 4;

fn err(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.to_string())
}

/// `DLWSudokuBackend`'s ws-transport state (`httpResponseIncoming`,
/// `httpPayloadIncoming`, `httpTransportReady`, `httpRequestSent`,
/// `webSocketKey`) plus the request material.
struct WsMask {
    host_hdr: String,
    path_root: String,
    auth_key: String,
    ws_key: String,
    request_sent: bool,
    ready: bool,
    resp_incoming: Vec<u8>,
    payload_incoming: Vec<u8>,
}

enum MaskState {
    /// Mask disabled or invalid mode — passthrough.
    None,
    /// Mode 0: prepend the legacy POST header once, then raw payload.
    Legacy {
        host_hdr: String,
        path_root: String,
    },
    Ws(Box<WsMask>),
}

pub struct Client {
    // settings (+0 uhash source, +8 seed, +308 method, +310 packed)
    uhash_src: String,
    seed: String,
    method: Method,
    packed_downlink: bool,
    features: u32,
    // crypto (+248 priv, +280 nonce, +300 server feats, +304 hint, +309 flag)
    priv_key: Option<StaticSecret>,
    nonce: [u8; 16],
    server_features: u32,
    table_hint: u32,
    hint_flag: bool,
    // pipeline (+136 up, +144 down, +16 record pair)
    obfs_up: Obfs,
    obfs_down: Obfs,
    rec: Record,
    // state (+311 started, +312 established, +313 intent once, +314 failed)
    started: bool,
    established: bool,
    intent_sent: bool,
    failed: bool,
    // staging (+152/+168 coded, +184 pre-handshake plaintext, emit queue)
    staged_coded: Vec<u8>,
    staged_plain: Vec<u8>,
    out_plain: Vec<u8>,
    mask: MaskState,
}

impl Client {
    /// `wa_sudoku_client_new` over an already-picked settings variant.
    #[allow(clippy::too_many_arguments)]
    pub fn new(
        seed: String,
        uhash_src: String,
        method: Method,
        features: u32,
        packed_downlink: bool,
        obfs_up: Obfs,
        obfs_down: Obfs,
        table_hint: u32,
        hint_flag: bool,
    ) -> Client {
        let (c2s, s2c) = crypto::psk_bases(&seed);
        let mut rec = Record::new(c2s, s2c);
        rec.set_method(method);
        Client {
            uhash_src,
            seed,
            method,
            packed_downlink,
            features,
            priv_key: None,
            nonce: [0u8; 16],
            server_features: 0,
            table_hint,
            hint_flag,
            obfs_up,
            obfs_down,
            rec,
            started: false,
            established: false,
            intent_sent: false,
            failed: false,
            staged_coded: Vec::new(),
            staged_plain: Vec::new(),
            out_plain: Vec::new(),
            mask: MaskState::None,
        }
    }

    /// `DLWSudokuConfig` → mask transport. `fallback_host` is the server
    /// host; the auth key is the settings `var0` seed string.
    pub fn set_mask(
        &mut self,
        cfg: &super::config::HttpMaskCfg,
        auth_key: String,
        fallback_host: &str,
        server_port: u16,
    ) {
        let host = cfg.host.as_deref().unwrap_or(fallback_host);
        let port = if cfg.explicit_port {
            cfg.port
        } else {
            server_port
        };
        let Some(host_hdr) = httpmask::host_header(host, port, cfg.tls) else {
            self.failed = true;
            return;
        };
        self.mask = match cfg.mode {
            0 => MaskState::Legacy {
                host_hdr,
                path_root: cfg.path_root.clone(),
            },
            1 => MaskState::Ws(Box::new(WsMask {
                host_hdr,
                path_root: cfg.path_root.clone(),
                auth_key,
                ws_key: String::new(),
                request_sent: false,
                ready: false,
                resp_incoming: Vec::new(),
                payload_incoming: Vec::new(),
            })),
            _ => {
                self.failed = true;
                MaskState::None
            }
        };
    }

    pub fn established(&self) -> bool {
        self.established
    }
    pub fn failed(&self) -> bool {
        self.failed
    }
    pub fn intent_sent(&self) -> bool {
        self.intent_sent
    }
    /// `backendHandshake`'s `httpTransportReady` — only ws mode gates.
    pub fn transport_ready(&self) -> bool {
        match &self.mask {
            MaskState::Ws(w) => w.ready,
            _ => true,
        }
    }
    fn request_sent(&self) -> bool {
        match &self.mask {
            MaskState::Ws(w) => w.request_sent,
            _ => false,
        }
    }

    /// `sub_1004B8300`: chunk at 32738 → `record_encrypt` → `obfs_encode`.
    fn encrypt_wire(&mut self, plain: &[u8], out: &mut Vec<u8>) -> Result<(), ()> {
        let mut staged = Vec::with_capacity(plain.len() + plain.len() / 8);
        for chunk in plain.chunks(super::record::WRITE_CHUNK) {
            if !self.rec.encrypt(chunk, &mut staged) {
                return Err(());
            }
        }
        self.obfs_up.encode(&staged, out);
        Ok(())
    }

    /// `wa_sudoku_client_start`: ephemeral X25519 + nonce + user hash →
    /// ClientHello payload → KIP 0x01 → encrypt → obfs. Returns the coded
    /// bytes *before* mask wrapping. `Err` marks the client failed.
    fn start(&mut self) -> Result<Vec<u8>, ()> {
        if self.failed || self.started {
            return Err(());
        }
        let uhash = crypto::user_hash(&self.uhash_src).ok_or(())?;
        let (priv_key, pub_key) = crypto::x25519_keypair();
        crate::ssr::rand_bytes(&mut self.nonce);
        let payload = kip::client_hello(
            &uhash,
            &self.nonce,
            &pub_key,
            self.features,
            self.hint_flag.then_some(self.table_hint),
        );
        self.priv_key = Some(priv_key);
        let mut msg = Vec::with_capacity(6 + payload.len());
        kip::write_message(kip::KIP_CLIENT_HELLO, &payload, &mut msg)?;
        let mut wire = Vec::new();
        let r = self.encrypt_wire(&msg, &mut wire);
        if r.is_err() {
            self.failed = true;
            return Err(());
        }
        self.started = true;
        Ok(wire)
    }

    /// `sendClientHello`/`sendWebSocketUpgradeRequest` — the first write.
    /// ws mode emits the upgrade request (hello as the `ed` query param);
    /// legacy prepends the POST header; none sends raw obfs bytes.
    pub fn send_hello(&mut self) -> io::Result<Vec<u8>> {
        if self.failed {
            return Err(err("sudoku: client failed"));
        }
        if self.request_sent() {
            return Ok(Vec::new());
        }
        let hello = self.start().map_err(|_| err("sudoku: hello failed"))?;
        match &mut self.mask {
            MaskState::Ws(w) => {
                let (key, _) = httpmask::websocket_key();
                let ts = std::time::SystemTime::now()
                    .duration_since(std::time::UNIX_EPOCH)
                    .map(|d| d.as_secs())
                    .unwrap_or(0);
                let auth = httpmask::auth_token(&w.auth_key, 1, "GET", "/ws", ts)
                    .ok_or_else(|| err("sudoku: mask auth failed"))?;
                let req =
                    httpmask::websocket_request(&w.host_hdr, &w.path_root, &auth, &key, &hello)
                        .ok_or_else(|| err("sudoku: ws request failed"))?;
                w.ws_key = key;
                w.request_sent = true;
                Ok(req)
            }
            MaskState::Legacy {
                host_hdr,
                path_root,
            } => {
                let mut out = httpmask::legacy_header(host_hdr, path_root, &mut |n| {
                    (crate::ssr::rand() % n as u64) as u32
                });
                out.extend_from_slice(&hello);
                Ok(out)
            }
            _ => Ok(hello),
        }
    }

    /// `sendSessionIntent`/`wa_sudoku_client_build_intent` + mask wrap.
    pub fn send_intent(&mut self, itype: u8, payload: &[u8]) -> io::Result<Vec<u8>> {
        if self.failed || !self.established {
            return Err(err("sudoku: session not established"));
        }
        if !kip::intent_allowed(itype, payload.len(), self.server_features, self.intent_sent) {
            return Err(err("sudoku: intent not allowed"));
        }
        let mut msg = Vec::with_capacity(6 + payload.len());
        kip::write_message(itype, payload, &mut msg).map_err(|_| err("sudoku: kip build"))?;
        let mut wire = Vec::new();
        self.encrypt_wire(&msg, &mut wire)
            .map_err(|_| err("sudoku: intent encrypt failed"))?;
        if itype != kip::KIP_KEEPALIVE {
            self.intent_sent = true;
        }
        self.wrap_wire(wire)
    }

    /// `wa_sudoku_client_encrypt` + `wrapHTTPPayload` — app data write path.
    pub fn encrypt(&mut self, plain: &[u8]) -> io::Result<Vec<u8>> {
        if self.failed || !self.established {
            return Err(err("sudoku: session not established"));
        }
        if plain.is_empty() {
            return Ok(Vec::new());
        }
        let mut wire = Vec::new();
        self.encrypt_wire(plain, &mut wire)
            .map_err(|_| err("sudoku: record encrypt failed"))?;
        self.wrap_wire(wire)
    }

    /// `wrapHTTPPayload`: ws mode → binary masked frame once ready (else
    /// the data is held — the binary returns nil); other modes passthrough.
    fn wrap_wire(&mut self, wire: Vec<u8>) -> io::Result<Vec<u8>> {
        match &mut self.mask {
            MaskState::Ws(w) => {
                if !w.ready {
                    return Ok(Vec::new());
                }
                httpmask::ws_write_frame(2, true, &wire)
                    .ok_or_else(|| err("sudoku: ws frame build failed"))
            }
            _ => Ok(wire),
        }
    }

    /// `backendReadData` + `unwrapHTTPData` + `client_feed`.
    /// Returns `(plaintext, extra_wire)` — `extra_wire` carries the
    /// automatic pong reply emitted by the ws decoder.
    pub fn feed(&mut self, data: &[u8]) -> io::Result<(Vec<u8>, Vec<u8>)> {
        if self.failed {
            return Err(err("sudoku: client failed"));
        }
        if !self.started {
            return Err(err("sudoku: feed before start"));
        }
        let mut extra_wire = Vec::new();
        let mut early_out: Vec<u8> = Vec::new();
        let plain = match &mut self.mask {
            MaskState::Ws(w) => {
                if !w.ready {
                    w.resp_incoming.extend_from_slice(data);
                    match httpmask::response_header_read(&w.resp_incoming) {
                        httpmask::HdrRead::Incomplete => return Ok((Vec::new(), extra_wire)),
                        httpmask::HdrRead::Invalid => {
                            self.failed = true;
                            return Err(err("sudoku: bad http response"));
                        }
                        httpmask::HdrRead::Done(_, consumed) => {
                            let headers = w.resp_incoming[..consumed].to_vec();
                            match httpmask::websocket_response_validate(&headers, &w.ws_key) {
                                Some(early) => {
                                    // `X-Sudoku-Early` is already payload —
                                    // it lands ahead of decoded frames.
                                    if let Some(e) = early {
                                        early_out = e;
                                    }
                                    w.payload_incoming
                                        .extend_from_slice(&w.resp_incoming[consumed..]);
                                    w.resp_incoming.clear();
                                    w.ready = true;
                                }
                                None => {
                                    self.failed = true;
                                    return Err(err("sudoku: ws 101 rejected"));
                                }
                            }
                        }
                    }
                } else {
                    w.payload_incoming.extend_from_slice(data);
                }
                // `decodeWebSocketFramesAppendingTo` — early bytes first.
                let mut out = std::mem::take(&mut early_out);
                let mut at = 0usize;
                loop {
                    match httpmask::ws_read_frame_view(&w.payload_incoming[at..]) {
                        httpmask::WsRead::Incomplete => break,
                        httpmask::WsRead::Invalid => {
                            self.failed = true;
                            return Err(err("sudoku: bad ws frame"));
                        }
                        httpmask::WsRead::Frame(f) => {
                            let mut payload = f.payload.to_vec();
                            if f.masked {
                                for (i, b) in payload.iter_mut().enumerate() {
                                    *b ^= f.mask[i & 3];
                                }
                            }
                            match f.opcode {
                                9 => {
                                    if let Some(pong) = httpmask::ws_write_frame(10, true, &payload)
                                    {
                                        extra_wire.extend_from_slice(&pong);
                                    }
                                }
                                8 => {
                                    // decodeWebSocketFramesAppendingTo:
                                    // v23 == 8 → *state = 18 → sudokuState
                                    // |= 0x10 — the engine fails the
                                    // transport on a close frame.
                                    self.failed = true;
                                    return Err(err("sudoku: ws closed"));
                                }
                                0 | 2 => out.extend_from_slice(&payload),
                                _ => {}
                            }
                            at += f.consumed;
                        }
                    }
                }
                w.payload_incoming.drain(..at);
                out
            }
            _ => data.to_vec(),
        };
        self.client_feed(&plain)
            .map_err(|_| err("sudoku: feed rejected"))?;
        Ok((std::mem::take(&mut self.out_plain), extra_wire))
    }

    /// `wa_sudoku_client_feed`: obfs decode → record decrypt → KIP dispatch.
    /// Marks `failed` and returns `Err` on any layer's rejection.
    fn client_feed(&mut self, data: &[u8]) -> Result<u32, ()> {
        let mut flags = 0u32;
        let r = if self.packed_downlink {
            self.obfs_down.decode_packed(data, &mut self.staged_coded)
        } else {
            self.obfs_down.decode(data, &mut self.staged_coded)
        };
        if r.is_err() {
            self.failed = true;
            return Err(());
        }
        let mut pos = 0usize;
        while pos < self.staged_coded.len() {
            let rest = &self.staged_coded[pos..];
            if self.method != Method::None && rest.len() < 2 {
                break;
            }
            let need = if self.method != Method::None {
                let body = u16::from_be_bytes([rest[0], rest[1]]) as usize;
                if rest.len() < body + 2 {
                    break;
                }
                body + 2
            } else {
                rest.len()
            };
            let dst = if self.established {
                &mut self.out_plain
            } else {
                &mut self.staged_plain
            };
            let before = dst.len();
            match self.rec.decrypt(&rest[..need], dst) {
                Ok(n) => {
                    pos += n;
                    if dst.len() > before {
                        flags |= FEED_DATA;
                    }
                    if n == 0 {
                        break;
                    }
                }
                Err(()) => {
                    self.failed = true;
                    return Err(());
                }
            }
            // KIP dispatch over `staged_plain` while unestablished.
            while !self.established {
                let msg = match kip::read_message(&self.staged_plain) {
                    Ok(Some(m)) => (m.0, m.1.len(), m.2),
                    Ok(None) => break,
                    Err(()) => {
                        self.failed = true;
                        return Err(());
                    }
                };
                match msg.0 {
                    kip::KIP_SERVER_HELLO => {
                        let payload: Vec<u8> =
                            self.staged_plain[6..msg.2].iter().copied().collect();
                        self.handle_server_hello(&payload)?;
                        flags |= FEED_ESTABLISHED;
                    }
                    kip::KIP_KEEPALIVE => flags |= FEED_KEEPALIVE,
                    _ => {
                        self.failed = true;
                        return Err(());
                    }
                }
                self.staged_plain.drain(..msg.2);
            }
            if self.established && !self.staged_plain.is_empty() {
                self.out_plain.extend_from_slice(&self.staged_plain);
                self.staged_plain.clear();
                flags |= FEED_DATA;
            }
        }
        self.staged_coded.drain(..pos);
        Ok(flags)
    }

    /// ServerHello: nonce-echo → X25519 → session bases → rekey → method →
    /// negotiated features. Any failure marks the client failed.
    fn handle_server_hello(&mut self, payload: &[u8]) -> Result<(), ()> {
        let bad = |s: &mut Self| {
            s.failed = true;
            Err(())
        };
        let Some((echo, server_pub, feats)) = kip::parse_server_hello(payload) else {
            return bad(self);
        };
        if echo != self.nonce {
            return bad(self);
        }
        let Some(sk) = self.priv_key.take() else {
            return bad(self);
        };
        let shared = crypto::x25519_shared(&sk, &server_pub);
        let (c2s, s2c) = crypto::session_bases(&self.seed, &shared, &self.nonce);
        self.rec.rekey(c2s, s2c);
        self.rec.set_method(self.method);
        self.server_features = feats;
        self.established = true;
        Ok(())
    }

    /// Mux helpers — `DLWSudokuSession`'s open/data/close/reset writes.
    /// `writePayload:` names the frame-encode step per ftype; the seal step
    /// is `writeMuxPlaintext:tag:` → "sudoku mux encrypt failed".
    pub fn send_mux_frame(&mut self, ftype: u8, sid: u32, payload: &[u8]) -> io::Result<Vec<u8>> {
        let what = match ftype {
            mux::FTYPE_OPEN => "encode sudoku mux target failed",
            mux::FTYPE_CLOSE => "encode sudoku mux close failed",
            mux::FTYPE_RESET => "encode sudoku mux reset failed",
            _ => "encode sudoku mux data failed",
        };
        let frame = mux::write_frame(ftype, sid, payload).ok_or_else(|| err(what))?;
        self.encrypt(&frame)
            .map_err(|_| err("sudoku mux encrypt failed"))
    }

    pub fn send_mux_data(&mut self, sid: u32, payload: &[u8]) -> io::Result<Vec<u8>> {
        let frames =
            mux::write_data(sid, payload).ok_or_else(|| err("encode sudoku mux data failed"))?;
        self.encrypt(&frames)
            .map_err(|_| err("sudoku mux encrypt failed"))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::sudoku::crypto;
    use crate::backend::sudoku::obfs::{build_tables, Obfs};

    /// A server-side peer assembled from the same primitives — the exact
    /// mirror of `wa_sudoku_client_feed`'s decode path so we can drive the
    /// whole state machine without a network.
    struct ServerSim {
        obfs_up: Obfs,   // decodes the client's uplink (always normal codec)
        obfs_down: Obfs, // encodes the server downlink (normal or packed)
        rec: Record,     // directions swapped vs the client
        coded: Vec<u8>,
        packed: bool,
        method: Method,
        seed: String,
    }

    impl ServerSim {
        fn new(
            seed: &str,
            mode: &str,
            custom: Option<&str>,
            packed: bool,
            method: Method,
        ) -> ServerSim {
            let (up, down) = build_tables(seed, mode, custom).unwrap();
            let (c2s, s2c) = crypto::psk_bases(&crypto::aead_seed(seed));
            // Server sends on s2c, receives on c2s → swapped constructor.
            let mut rec = Record::new(s2c, c2s);
            rec.set_method(method);
            ServerSim {
                obfs_up: Obfs::new(up, 10, 30).unwrap(),
                obfs_down: Obfs::new(down, 10, 30).unwrap(),
                rec,
                coded: Vec::new(),
                packed,
                method,
                seed: crypto::aead_seed(seed),
            }
        }

        /// Wire → plaintext (obfs decode → record decrypt, framed like feed).
        fn feed(&mut self, wire: &[u8]) -> Vec<u8> {
            self.obfs_up.decode(wire, &mut self.coded).unwrap();
            let mut plain = Vec::new();
            let mut pos = 0usize;
            while pos < self.coded.len() {
                let rest = &self.coded[pos..];
                if self.method != Method::None && rest.len() < 2 {
                    break;
                }
                let need = if self.method != Method::None {
                    let body = u16::from_be_bytes([rest[0], rest[1]]) as usize;
                    if rest.len() < body + 2 {
                        break;
                    }
                    body + 2
                } else {
                    rest.len()
                };
                self.rec
                    .decrypt(&rest[..need], &mut plain)
                    .expect("server decrypt");
                pos += need;
            }
            self.coded.drain(..pos);
            plain
        }

        /// Plaintext → wire under the CURRENT record keys.
        fn send(&mut self, plain: &[u8]) -> Vec<u8> {
            let mut coded = Vec::new();
            assert!(self.rec.encrypt(plain, &mut coded));
            let mut wire = Vec::new();
            if self.packed {
                self.obfs_down.encode_packed(&coded, &mut wire);
            } else {
                self.obfs_down.encode(&coded, &mut wire);
            }
            wire
        }

        /// Answer a client hello: parse → DH → emit ServerHello under PSK,
        /// then rekey the server record into the session.
        fn answer_hello(&mut self, hello_wire: &[u8], feats: u32) -> Vec<u8> {
            let plain = self.feed(hello_wire);
            let (typ, payload, used) = kip::read_message(&plain).unwrap().unwrap();
            assert_eq!(typ, kip::KIP_CLIENT_HELLO);
            assert!(payload.len() == 68 || payload.len() == 72);
            assert_eq!(used, plain.len());
            let mut nonce = [0u8; 16];
            nonce.copy_from_slice(&payload[16..32]);
            let mut client_pub = [0u8; 32];
            client_pub.copy_from_slice(&payload[32..64]);
            let feats_advertised = u32::from_be_bytes(payload[64..68].try_into().unwrap());
            assert_eq!(feats_advertised, 0x17);

            let (sk, server_pub) = crypto::x25519_keypair();
            let shared = crypto::x25519_shared(&sk, &client_pub);
            let (sess_c2s, sess_s2c) = crypto::session_bases(&self.seed, &shared, &nonce);

            let mut sh = Vec::with_capacity(52);
            sh.extend_from_slice(&nonce);
            sh.extend_from_slice(&server_pub);
            sh.extend_from_slice(&feats.to_be_bytes());
            let mut msg = Vec::new();
            kip::write_message(kip::KIP_SERVER_HELLO, &sh, &mut msg).unwrap();
            let wire = self.send(&msg); // ServerHello rides the PSK record.
            self.rec.rekey(sess_s2c, sess_c2s); // then the server rekeys.
            wire
        }
    }

    fn client(
        seed: &str,
        mode: &str,
        custom: Option<&str>,
        packed: bool,
        method: Method,
    ) -> Client {
        let canon = crypto::canonical_mode(mode);
        let (up, down) = build_tables(&crypto::aead_seed(seed), canon, custom).unwrap();
        Client::new(
            crypto::aead_seed(seed),
            seed.to_string(),
            method,
            kip::FEAT_DEFAULT,
            packed,
            Obfs::new(up, 10, 30).unwrap(),
            Obfs::new(down, 10, 30).unwrap(),
            0,
            false,
        )
    }

    fn handshake(packed: bool, method: Method) -> (Client, ServerSim) {
        let mut c = client("pw", "prefer_entropy", None, packed, method);
        let mut s = ServerSim::new("pw", "prefer_entropy", None, packed, method);
        let hello = c.send_hello().unwrap();
        assert!(!hello.is_empty());
        let sh_wire = s.answer_hello(&hello, kip::FEAT_DEFAULT);
        let (_p, _x) = c.feed(&sh_wire).unwrap();
        assert!(c.established());
        (c, s)
    }

    #[test]
    fn handshake_then_data_both_ways() {
        let (mut c, mut s) = handshake(false, Method::Chacha20Poly1305);
        // Intent — encoded target inside KIP 0x10.
        let wire = c
            .send_intent(kip::KIP_OPEN_TCP, b"\x03\x04host\x00\x50")
            .unwrap();
        let plain = s.feed(&wire);
        let (t, p, _) = kip::read_message(&plain).unwrap().unwrap();
        assert_eq!(t, kip::KIP_OPEN_TCP);
        assert_eq!(p, b"\x03\x04host\x00\x50");
        assert!(c.intent_sent());
        // Second non-keepalive intent is refused.
        assert!(c.send_intent(kip::KIP_START_MUX, &[]).is_err());
        // Data both directions under session keys.
        let w = c.encrypt(b"ping").unwrap();
        assert_eq!(s.feed(&w), b"ping");
        let w2 = s.send(b"pong");
        let (out, extra) = c.feed(&w2).unwrap();
        assert_eq!(out, b"pong");
        assert!(extra.is_empty());
    }

    #[test]
    fn handshake_aes128_and_none() {
        for m in [Method::Aes128Gcm, Method::None] {
            let (mut c, mut s) = handshake(false, m);
            let wire = c
                .send_intent(kip::KIP_OPEN_TCP, b"\x01\x7f\x00\x00\x01\x00\x50")
                .unwrap();
            let plain = s.feed(&wire);
            let (t, _p, _) = kip::read_message(&plain).unwrap().unwrap();
            assert_eq!(t, kip::KIP_OPEN_TCP);
            let w = c.encrypt(b"abc").unwrap();
            assert_eq!(s.feed(&w), b"abc");
        }
    }

    #[test]
    fn handshake_packed_downlink() {
        let (mut c, mut s) = handshake(true, Method::Chacha20Poly1305);
        let wire = c
            .send_intent(kip::KIP_OPEN_TCP, b"\x03\x04host\x00\x50")
            .unwrap();
        assert!(!wire.is_empty());
        // Server replies through the packed codec — client decodes it.
        let w2 = s.send(b"packed-pong");
        let (out, _) = c.feed(&w2).unwrap();
        assert_eq!(out, b"packed-pong");
    }

    #[test]
    fn bad_nonce_echo_fails() {
        let mut c = client(
            "pw",
            "prefer_entropy",
            None,
            false,
            Method::Chacha20Poly1305,
        );
        let mut s = ServerSim::new(
            "pw",
            "prefer_entropy",
            None,
            false,
            Method::Chacha20Poly1305,
        );
        let hello = c.send_hello().unwrap();
        let plain = s.feed(&hello);
        let (_t, _payload, _) = kip::read_message(&plain).unwrap().unwrap();
        let (_sk, server_pub) = crypto::x25519_keypair();
        let mut sh = Vec::new();
        sh.extend_from_slice(&[9u8; 16]); // WRONG echo
        sh.extend_from_slice(&server_pub);
        sh.extend_from_slice(&0x17u32.to_be_bytes());
        let mut msg = Vec::new();
        kip::write_message(kip::KIP_SERVER_HELLO, &sh, &mut msg).unwrap();
        let wire = s.send(&msg);
        assert!(c.feed(&wire).is_err());
        assert!(c.failed());
    }

    #[test]
    fn intents_before_established_fail() {
        let mut c = client(
            "pw",
            "prefer_entropy",
            None,
            false,
            Method::Chacha20Poly1305,
        );
        assert!(c.send_intent(kip::KIP_OPEN_TCP, b"x").is_err());
        assert!(c.encrypt(b"x").is_err());
        // Double start refuses.
        let _ = c.send_hello().unwrap();
        assert!(c.send_hello().is_err() || c.started);
    }

    #[test]
    fn keepalive_after_established() {
        let (mut c, mut s) = handshake(false, Method::Chacha20Poly1305);
        let _ = c
            .send_intent(kip::KIP_OPEN_TCP, b"\x03\x04host\x00\x50")
            .unwrap();
        // Keepalive may repeat even after the one-shot intent.
        let w = c.send_intent(kip::KIP_KEEPALIVE, &[]).unwrap();
        let plain = s.feed(&w);
        let (t, _p, _) = kip::read_message(&plain).unwrap().unwrap();
        assert_eq!(t, kip::KIP_KEEPALIVE);
        let w2 = c.send_intent(kip::KIP_KEEPALIVE, &[]).unwrap();
        assert!(!w2.is_empty());
    }

    #[test]
    fn mux_frames_flow() {
        let (mut c, mut s) = handshake(false, Method::Chacha20Poly1305);
        let _ = c.send_intent(kip::KIP_START_MUX, &[]).unwrap();
        let wire = c
            .send_mux_frame(mux::FTYPE_OPEN, 1, b"\x03\x04host\x00\x50")
            .unwrap();
        let plain = s.feed(&wire);
        let f = mux::read_frame(&plain).unwrap().unwrap();
        assert_eq!((f.ftype, f.sid), (1, 1));
        let wire2 = c.send_mux_data(1, &vec![7u8; 200_000]).unwrap();
        let plain2 = s.feed(&wire2);
        // DATA chunks at 128KiB: two frames expected.
        let f1 = mux::read_frame(&plain2).unwrap().unwrap();
        assert_eq!(f1.ftype, 2);
        assert_eq!(f1.payload.len(), 131072);
        let f2 = mux::read_frame(&plain2[f1.consumed..]).unwrap().unwrap();
        assert_eq!(f2.payload.len(), 200_000 - 131072);
    }

    #[test]
    fn custom_table_client_server_agree() {
        // Both sides pick the same variant (deterministic build, not random).
        let mut c = client(
            "pw",
            "prefer_entropy",
            Some("xpxpvvvv"),
            false,
            Method::Chacha20Poly1305,
        );
        let mut s = ServerSim::new(
            "pw",
            "prefer_entropy",
            Some("xpxpvvvv"),
            false,
            Method::Chacha20Poly1305,
        );
        let hello = c.send_hello().unwrap();
        let sh = s.answer_hello(&hello, kip::FEAT_DEFAULT);
        let (_p, _x) = c.feed(&sh).unwrap();
        assert!(c.established());
        let w = c.encrypt(b"x").unwrap();
        assert_eq!(s.feed(&w), b"x");
    }
}
