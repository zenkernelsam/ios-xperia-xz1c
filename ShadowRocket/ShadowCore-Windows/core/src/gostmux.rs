//! `DLWGostSession` — the gost smux-v2 mux dialect, selected by
//! `plugin=gost` on any backend kind and by a mux-enabled Trojan node —
//! `-[DLWServer sessionClass]`'s two Gost arms.
//!
//! Wire contract (evidence: `-_DLWGostSession_*`, `sub_10017B…` crypto,
//! `sub_1000C1C14` address writer):
//!
//! * Frame — `[0x01][cmd][len:2LE][sid:4LE][payload]`. `wrapPayload:` emits
//!   cmd 2; a stream's first write (`number == 0`) prepends a len-0 cmd-0
//!   SYN. `closeStreamWithId:` is a len-0 cmd-1. `isDatagram` is dropped —
//!   datagrams ride the same frame shape.
//! * Inbound dialects — `tcpSocket:didReadData:withTag:`: raw-TCP reads an
//!   8-byte header then its body (a cmd-1 header with a body disconnects
//!   after delivery; no command validation on that path). The decryptor path
//!   (tag 4) and every WS body (tags 9/10) instead feed `parseMuxBuffer:` —
//!   a 9-state per-byte machine where cmd ≥ 5 disconnects the socket and
//!   cmd-1 ends its stream only on a len-0 header. Tag 10 parses then
//!   disconnects the session; tag 11 consumes a ping body and writes a raw
//!   `8A 00` pong.
//! * WS (`usingWS`) — `GET <path>` upgrade with the fixed header set,
//!   llhttp-gated on status 101; bytes after the header terminator are
//!   consumed by the HTTP parser, never the mux one. Writes are
//!   `websocketFrameWithBytes:` masked binaries: `0x82`, `0x80|len` or
//!   `0xFE len:2BE`, then a 4-byte mask — `arc4random_uniform(0xFFFF)` stored
//!   32-bit, i.e. `[lo, hi, 0, 0]` — XORed cyclically over the payload.
//! * TLS (`usingTLS`) — always for a Trojan node; `mwss`/`mtls` routes.
//!   `quic`/`mquic` routes mux over QUIC, which this transport cannot carry
//!   — refused honestly rather than reframed.
//! * Trojan (`usingTrojan`) — after connect, and again after the WS
//!   handshake, `sendTrojanUserHash` writes
//!   `[sha224-hex][\r\n\x7F][03 08 "MUX_CONN" 00 00 \r\n]` through the same
//!   encrypt→WS-wrap pipeline as frames. Each member stream's first payload
//!   is `[0x01|0x03][wa_address_s]` (`wa_address`: SOCKS atyp 1/3/4, port
//!   2-byte BE). A `proto=shadowsocks` node wraps every frame in
//!   `wa_shadowsocks_crypto`: one salt, then AEAD `len‖payload` records —
//!   for non-WS the client salt has one byte mutated to `0x0A`.

use std::collections::{HashMap, HashSet, VecDeque};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex};

use crate::backend::Server;
use crate::cipher::{self, ss, Dispatch};
use crate::io_util::Stream;

// ============================================================================
// Config — `initWithDelegate:server:options:`'s flags, resolved once.
// ============================================================================

/// The route flags `initWithDelegate:` computes from the server.
pub struct Cfg {
    /// `usingTLS` — always for a Trojan node; `mwss`/`mtls` routes.
    pub tls: bool,
    /// `usingWS` — Trojan `obfs=websocket`; `mws`/`mwss` routes.
    pub ws: bool,
    /// `usingTrojan` — the node itself is mux-Trojan.
    pub trojan: bool,
    /// `route=quic`/`mquic` — mux over QUIC, not a socket transport.
    pub quic: bool,
    /// WS GET path — Trojan `server.path` (else `/`); gost
    /// `pluginParam.path` (else `/ws`). A missing leading `/` is restored.
    pub path: String,
    /// WS Host base — Trojan `obfsHost|peer|host`; gost
    /// `pluginParam.peer|host|address`.
    pub ws_host: String,
    /// TLS peer — `tlsPeerWithAllowInsecure:` /
    /// `pluginTLSPeerWithAllowInsecure:`'s resolution.
    pub sni: String,
    /// `allowInsecure` paired with `sni`.
    pub insecure: bool,
    /// `-[DLWRuleManager skipHTTPHostPort]` — the reader's default is true.
    pub skip_port: bool,
    /// `proto=shadowsocks` + `protoParam=cipher:password` — the optional
    /// `wa_shadowsocks_crypto` layer, Trojan-arm only: `(method, password)`.
    pub ss: Option<(String, String)>,
    /// `settings+0x20` — the Trojan user hash (`sha224` hex of `password`).
    pub hash: String,
}

impl Cfg {
    /// `initWithDelegate:`'s two arms, folded to the fields both consume.
    pub fn for_server(srv: &Server) -> Cfg {
        if srv.supports_trojan() {
            let (sni, insecure) = srv.tls_peer();
            // `protoParam` is split at its first `:` or `;`
            // (`rangeOfCharacterFromSet:`); no separator means no crypto.
            let ss = if srv.proto == "shadowsocks" {
                srv.proto_param.find(|c| c == ':' || c == ';').map(|i| {
                    (
                        srv.proto_param[..i].to_string(),
                        srv.proto_param[i + 1..].to_string(),
                    )
                })
            } else {
                None
            };
            let oh = srv.obfs_host();
            let ws_host = if !oh.is_empty() {
                oh
            } else if !srv.peer.is_empty() {
                srv.peer.clone()
            } else {
                srv.host.clone()
            };
            Cfg {
                tls: true,
                ws: srv.obfs == "websocket",
                trojan: true,
                quic: false,
                path: if srv.path.is_empty() {
                    "/".into()
                } else {
                    srv.path.clone()
                },
                ws_host,
                sni,
                insecure,
                skip_port: crate::rules::skip_http_host_port(),
                ss,
                hash: crate::backend::trojan::password_hash(&srv.password),
            }
        } else {
            let route = srv.plugin_param_get("route").unwrap_or_default();
            let get = |k: &str| srv.plugin_param_get(k).filter(|s| !s.is_empty());
            // `peer`/`host`/`address` in order; none set → `v9`, the
            // connect address (server host).
            let ws_host = get("peer")
                .or_else(|| get("host"))
                .or_else(|| get("address"))
                .unwrap_or_else(|| srv.host.clone());
            // `backendPluginTlsSettings` → `pluginTLSPeerWithAllowInsecure:`.
            let (sni, insecure) = srv.plugin_tls_peer();
            Cfg {
                tls: route == "mwss" || route == "mtls",
                ws: route == "mws" || route == "mwss",
                trojan: false,
                quic: route == "quic" || route == "mquic",
                path: get("path").unwrap_or_else(|| "/ws".into()),
                sni,
                ws_host,
                insecure,
                skip_port: crate::rules::skip_http_host_port(),
                ss: None,
                hash: String::new(),
            }
        }
    }
}

// ============================================================================
// Frame codec — `wrapPayload:` / `closeStreamWithId:` / `websocketFrameWithBytes:`.
// ============================================================================

/// `wrapPayload:isDatagram:streamId:number:` — `number == 0` prepends the
/// len-0 cmd-0 SYN frame ahead of the cmd-2 data frame. `isDatagram` is
/// dropped on this path in the binary too. The length is taken as a u16
/// *before* the copy — a >64 KiB write loses its tail on the wire just
/// like `v19 = (unsigned __int16)length` truncates it there.
fn wrap(sid: u32, first: bool, payload: &[u8]) -> Vec<u8> {
    let n = payload.len() as u16;
    let mut out = Vec::with_capacity(16 + n as usize);
    if first {
        out.extend_from_slice(&[0x01, 0x00, 0x00, 0x00]);
        out.extend_from_slice(&sid.to_le_bytes());
    }
    out.extend_from_slice(&[0x01, 0x02]);
    out.extend_from_slice(&n.to_le_bytes());
    out.extend_from_slice(&sid.to_le_bytes());
    out.extend_from_slice(&payload[..n as usize]);
    out
}

/// `closeStreamWithId:` — `unk_10055FA8F` (`01 01 00 00`) + sid LE.
fn close_frame(sid: u32) -> Vec<u8> {
    let mut out = Vec::with_capacity(8);
    out.extend_from_slice(&[0x01, 0x01, 0x00, 0x00]);
    out.extend_from_slice(&sid.to_le_bytes());
    out
}

/// `websocketFrameWithBytes:` — `0x82` + masked length + a 4-byte mask built
/// from `arc4random_uniform(0xFFFF)` stored 32-bit (so `[lo, hi, 0, 0]`),
/// payload XORed cyclically. The 2-byte length arm truncates >64K bodies the
/// same `STRH` way the binary does.
fn ws_frame(payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(8 + payload.len());
    out.push(0x82);
    if payload.len() <= 0x7d {
        out.push(0x80 | payload.len() as u8);
    } else {
        out.push(0xfe);
        out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    }
    let mut m = [0u8; 2];
    let _ = getrandom::fill(&mut m);
    let mask = [m[0], m[1], 0, 0];
    out.extend_from_slice(&mask);
    for (i, b) in payload.iter().enumerate() {
        out.push(b ^ mask[i & 3]);
    }
    out
}

// ============================================================================
// `wa_shadowsocks_crypto` — `sub_10017B274`/`17B63C`/`17B7B0` over the shared
// `cipher::ss` record layer.
// ============================================================================

/// The encrypting half — `sub_10017B63C`: the salt once, then
/// `enc(len:2BE‖tag)‖enc(payload‖tag)` records chunked at the SS bound.
struct SsEnc {
    sealer: ss::Sealer,
    sent: bool,
}

/// The decrypting half — `sub_10017B7B0`: wire accumulates until the peer
/// salt arrives, then whole records decrypt into mux plaintext.
struct SsDec {
    master: Vec<u8>,
    method: String,
    salt_len: usize,
    key_len: usize,
    wire: Vec<u8>,
    opener: Option<ss::Opener>,
    awaiting: Option<usize>,
}

/// `sub_10017AC88` + `sub_10017B274` — build both directions from
/// `cipher:password`. `!ws` mutates one salt byte to `0x0A`
/// (`initWithDelegate:`'s non-WS arm).
fn ss_layer(method: &str, password: &str, ws: bool) -> Result<(SsEnc, SsDec), String> {
    let key_len = cipher::key_len_for(method)
        .ok_or_else(|| format!("gost: {method:?} is not an AEAD cipher SS crypto speaks"))?;
    let master = ss::evp_bytes_to_key(password.as_bytes(), key_len);
    let mut salt = vec![0u8; key_len];
    let _ = getrandom::fill(&mut salt);
    if !ws {
        let mut i = [0u8; 1];
        let _ = getrandom::fill(&mut i);
        salt[(i[0] as usize) % key_len] = 0x0A;
    }
    let subkey = ss::subkey(&master, &salt, key_len)?;
    let sealer = ss::Sealer::new(Dispatch::by_name(method, &subkey)?, salt);
    Ok((
        SsEnc {
            sealer,
            sent: false,
        },
        SsDec {
            master,
            method: method.to_string(),
            salt_len: key_len,
            key_len,
            wire: Vec::new(),
            opener: None,
            awaiting: None,
        },
    ))
}

impl SsEnc {
    fn seal(&mut self, plain: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::with_capacity(plain.len() + 40);
        if !self.sent {
            self.sent = true;
            out.extend_from_slice(self.sealer.salt());
        }
        for chunk in plain.chunks(ss::MAX_CHUNK) {
            self.sealer.seal_record_into(chunk, &mut out)?;
        }
        Ok(out)
    }
}

impl SsDec {
    /// Feed ciphertext; decrypted mux bytes are appended to `out`.
    fn feed(&mut self, data: &[u8], out: &mut Vec<u8>) -> Result<(), String> {
        self.wire.extend_from_slice(data);
        loop {
            if self.opener.is_none() {
                if self.wire.len() < self.salt_len {
                    break;
                }
                let salt: Vec<u8> = self.wire.drain(..self.salt_len).collect();
                let subkey = ss::subkey(&self.master, &salt, self.key_len)?;
                self.opener = Some(ss::Opener::new(Dispatch::by_name(&self.method, &subkey)?));
            }
            let opener = self.opener.as_mut().unwrap();
            match self.awaiting {
                Some(n) => {
                    let need = opener.payload_record_len(n);
                    if self.wire.len() < need {
                        break;
                    }
                    let rec: Vec<u8> = self.wire.drain(..need).collect();
                    out.extend_from_slice(&opener.payload(&rec)?);
                    self.awaiting = None;
                }
                None => {
                    let need = opener.length_record_len();
                    if self.wire.len() < need {
                        break;
                    }
                    let rec: Vec<u8> = self.wire.drain(..need).collect();
                    match opener.payload_len(&rec)? {
                        ss::Record::Eof => return Err("gost: SS crypto layer reported EOF".into()),
                        ss::Record::Payload(n) => self.awaiting = Some(n),
                    }
                }
            }
        }
        Ok(())
    }
}

// ============================================================================
// `parseMuxBuffer:` — the 9-state per-byte smux-v2 reader.
// ============================================================================

enum MuxEvent {
    Data(u32, Vec<u8>),
    Fin(u32),
    /// cmd ≥ 5 — the binary disconnects the socket.
    Kill,
}

struct MuxParse {
    state: u8,
    cmd: u8,
    len: u16,
    sid: u32,
    /// Raw-TCP tag-path semantics: a cmd-1 frame carrying a payload still
    /// disconnects after delivery. `parseMuxBuffer:` proper never does —
    /// the WS/decryptor paths set this false.
    fin_after_payload: bool,
    /// `parseMuxBuffer:` rejects cmd ≥ 5; the raw-tag path never validates.
    validate: bool,
}

impl MuxParse {
    fn new(fin_after_payload: bool, validate: bool) -> MuxParse {
        MuxParse {
            state: 0,
            cmd: 0,
            len: 0,
            sid: 0,
            fin_after_payload,
            validate,
        }
    }

    fn feed(&mut self, data: &[u8], emit: &mut impl FnMut(MuxEvent)) {
        let mut i = 0;
        while i < data.len() {
            match self.state {
                // Byte 0 = version; read and dropped either way.
                0 => {
                    self.cmd = 0;
                    self.sid = 0;
                    self.state = 1;
                    i += 1;
                }
                1 => {
                    self.cmd = data[i];
                    i += 1;
                    if self.validate && self.cmd >= 5 {
                        emit(MuxEvent::Kill);
                        return;
                    }
                    self.state = 2;
                }
                2 => {
                    self.len = data[i] as u16;
                    self.state = 3;
                    i += 1;
                }
                3 => {
                    self.len |= (data[i] as u16) << 8;
                    self.state = 4;
                    i += 1;
                }
                4..=7 => {
                    self.sid |= (data[i] as u32) << ((self.state - 4) * 8);
                    i += 1;
                    if self.state == 7 {
                        self.state = if self.len != 0 { 8 } else { 0 };
                        if self.len == 0 && self.cmd == 1 {
                            emit(MuxEvent::Fin(self.sid));
                        }
                    } else {
                        self.state += 1;
                    }
                }
                _ => {
                    let take = (self.len as usize).min(data.len() - i);
                    if take > 0 {
                        emit(MuxEvent::Data(self.sid, data[i..i + take].to_vec()));
                    }
                    i += take;
                    self.len -= take as u16;
                    if self.len == 0 {
                        self.state = 0;
                        if self.cmd == 1 && self.fin_after_payload {
                            emit(MuxEvent::Fin(self.sid));
                        }
                    } else {
                        break;
                    }
                }
            }
        }
    }
}

// ============================================================================
// WS demux — `didReadData` tags 6/7/9/10/11.
// ============================================================================

enum WsEv {
    /// A body to run through the mux parser (decrypt first when armed).
    Body(Vec<u8>),
    /// tag 10's arm: parse the body, then disconnect the session.
    Last(Vec<u8>),
    /// A ping completed — answer `8A 00` raw.
    Ping,
    /// `b0 & 7 == 0` — the close-opcode arm disconnects.
    Kill,
}

#[derive(Clone, Copy)]
enum WsSt {
    /// tag 6: accumulate the 2-byte frame header.
    Hdr,
    /// tag 7: 2-byte extended length → a tag-9 body.
    Ext,
    /// tag 8: 2-byte extended length → a tag-10 (final) body.
    ExtLast,
    /// tags 9/10/11: accumulate `n` body bytes.
    Body { n: usize, ping: bool, last: bool },
}

/// The tag-6 machine. `b0 & 0xF == 9` pings read `b1&0x7F` bytes literally —
/// the ext-len arm is not offered to them — then pong. Any other `b0 & 7
/// != 0` frame: `126` reads a 2-byte ext len (tag 9 body); a nonzero literal
/// is the body len; `127` is a literal 127 (no 8-byte arm exists); `0`
/// re-arms the header read.
struct WsIn {
    st: WsSt,
    hdr: Vec<u8>,
    body: Vec<u8>,
}

impl WsIn {
    fn new() -> WsIn {
        WsIn {
            st: WsSt::Hdr,
            hdr: Vec::with_capacity(2),
            body: Vec::new(),
        }
    }

    fn feed(&mut self, b: u8) -> Option<WsEv> {
        match self.st {
            WsSt::Hdr => {
                self.hdr.push(b);
                if self.hdr.len() == 2 {
                    let b0 = self.hdr[0];
                    let l = (self.hdr[1] & 0x7f) as usize;
                    self.hdr.clear();
                    if b0 & 7 == 0 {
                        return Some(WsEv::Kill);
                    }
                    if b0 & 0x0f == 9 {
                        if l == 0 {
                            return Some(WsEv::Ping);
                        }
                        self.body.clear();
                        self.st = WsSt::Body {
                            n: l,
                            ping: true,
                            last: false,
                        };
                    } else if l == 126 {
                        self.st = WsSt::Ext;
                    } else if l == 0 {
                        self.st = WsSt::Hdr;
                    } else {
                        self.body.clear();
                        self.st = WsSt::Body {
                            n: l,
                            ping: false,
                            last: false,
                        };
                    }
                }
                None
            }
            WsSt::Ext | WsSt::ExtLast => {
                let last = matches!(self.st, WsSt::ExtLast);
                self.hdr.push(b);
                if self.hdr.len() == 2 {
                    let n = u16::from_be_bytes([self.hdr[0], self.hdr[1]]) as usize;
                    self.hdr.clear();
                    self.body.clear();
                    self.st = WsSt::Hdr;
                    // tag 10's arm disconnects even on a 0-length body; the
                    // tag-9 arm treats it as a parse no-op and re-arms.
                    if n == 0 {
                        if last {
                            return Some(WsEv::Last(Vec::new()));
                        }
                    } else {
                        self.st = WsSt::Body {
                            n,
                            ping: false,
                            last,
                        };
                    }
                }
                None
            }
            WsSt::Body { n, ping, last } => {
                self.body.push(b);
                if self.body.len() == n {
                    self.st = WsSt::Hdr;
                    let body = std::mem::take(&mut self.body);
                    if ping {
                        return Some(WsEv::Ping);
                    }
                    return Some(if last {
                        WsEv::Last(body)
                    } else {
                        WsEv::Body(body)
                    });
                }
                None
            }
        }
    }
}

// ============================================================================
// Handshake — `didConnectToHost:`'s GET + `sendTrojanUserHash`.
// ============================================================================

/// The WS upgrade request — `didConnectToHost:`'s format string verbatim.
/// `skipHTTPHostPort` elides the port entirely; otherwise 443-on-TLS /
/// 80-on-plain elide too (`isSecure` ⇒ 443).
fn ws_request(cfg: &Cfg, srv: &Server) -> String {
    let mut path = cfg.path.clone();
    if !path.starts_with('/') {
        path = format!("/{path}");
    }
    let default_port = if cfg.tls { 443 } else { 80 };
    let host = if cfg.skip_port || srv.port == default_port {
        cfg.ws_host.clone()
    } else {
        format!("{}:{}", cfg.ws_host, srv.port)
    };
    let mut key = [0u8; 16];
    let _ = getrandom::fill(&mut key);
    let key = crate::ssr::base64_encode(&key);
    format!(
        "GET {path} HTTP/1.1\r\nHost: {host}\r\nUser-Agent: Mozilla/5.0\r\n\
         Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\
         Connection: Upgrade\r\nUpgrade: websocket\r\n\r\n"
    )
}

/// `sendTrojanUserHash` — `[hash][\r\n\x7F]` + `unk_10055FA94`
/// (`03 08 "MUX_CONN" 00 00 0D 0A` — a SOCKS-3 CONNECT to MUX_CONN:0).
fn trojan_head(cfg: &Cfg) -> Vec<u8> {
    let mut out = Vec::with_capacity(cfg.hash.len() + 17);
    out.extend_from_slice(cfg.hash.as_bytes());
    out.extend_from_slice(b"\r\n\x7f");
    out.extend_from_slice(b"\x03\x08MUX_CONN\x00\x00\x0d\x0a");
    out
}

/// Read the WS upgrade response — tag 5's `readDataWithTimeout` chunks,
/// llhttp-gated on status 101. Bytes past the header terminator are
/// llhttp-consumed in the binary too — never mux frames.
fn ws_handshake(io: &mut Box<dyn Stream>, cfg: &Cfg, srv: &Server) -> io::Result<()> {
    let req = ws_request(cfg, srv);
    io.write_all(req.as_bytes())?;
    let mut buf = Vec::with_capacity(1024);
    let mut tmp = [0u8; 2048];
    loop {
        if buf.len() > 0x1000 {
            return Err(invalid(
                "gost: websocket handshake response oversized".into(),
            ));
        }
        match io.read(&mut tmp) {
            Ok(0) => return Err(invalid("gost: websocket handshake EOF".into())),
            Ok(n) => {
                buf.extend_from_slice(&tmp[..n]);
                if let Some(pos) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                    let head = String::from_utf8_lossy(&buf[..pos]);
                    let code = head
                        .split_whitespace()
                        .nth(1)
                        .and_then(|s| s.parse::<u16>().ok())
                        .unwrap_or(0);
                    if code == 101 {
                        return Ok(());
                    }
                    return Err(invalid(format!(
                        "gost: websocket handshake status {code}, want 101"
                    )));
                }
            }
            Err(e) => return Err(e),
        }
    }
}

// ============================================================================
// Session — one transport conn, streams = smux-v2 frames.
// ============================================================================

struct Core {
    state: Mutex<State>,
    avail: Condvar,
    wr: Mutex<WriteCore>,
    next_sid: Mutex<u32>,
    ws: bool,
}

struct State {
    queues: HashMap<u32, VecDeque<u8>>,
    wakes: HashMap<u32, std::net::UdpSocket>,
    ended: HashSet<u32>,
    dead: Option<String>,
    idle_since: Option<std::time::Instant>,
    reuse_times: u64,
}

struct WriteCore {
    io: Box<dyn Stream>,
    dead: bool,
    enc: Option<SsEnc>,
}

/// A `DLWGostSession`: one transport conn carrying smux-v2 frames.
pub struct Session {
    core: Arc<Core>,
}

/// Which inbound dialect the pump runs.
enum Rd {
    /// tags 1/2/3 — the 8-byte-header raw path.
    Raw(MuxParse),
    /// tag 4 — decrypt then `parseMuxBuffer:`.
    Dec { dec: SsDec, parse: MuxParse },
    /// tags 6+ — WS demux; bodies optionally decrypt then parse.
    Ws {
        wsin: WsIn,
        dec: Option<SsDec>,
        parse: MuxParse,
    },
}

/// `muxSession:didReadData:withStreamId:` — queue bytes for a live member;
/// an id nobody opened is dropped, same as the manager's lookup.
fn deliver(st: &mut State, sid: u32, payload: &[u8]) {
    if let Some(q) = st.queues.get_mut(&sid) {
        q.extend(payload);
        if let Some(w) = st.wakes.get(&sid) {
            let _ = w.send(&[1]);
        }
    }
}

/// `muxSession:didDisconnectWithStreamId:` — mark the member ended; whatever
/// was already queued still drains before the reader sees EOF.
fn fin_stream(st: &mut State, sid: u32) {
    st.ended.insert(sid);
    if let Some(w) = st.wakes.get(&sid) {
        let _ = w.send(&[1]);
    }
}

fn die(core: &Core, reason: String) {
    let mut st = core.state.lock().unwrap();
    st.dead = Some(reason);
    core.avail.notify_all();
}

/// The tag-11 pong — `unk_10055FAA3` (`8A 00`) written raw.
fn write_pong(core: &Core) {
    let mut wr = core.wr.lock().unwrap();
    if !wr.dead && wr.io.write_all(&[0x8a, 0x00]).is_err() {
        wr.dead = true;
    }
}

fn pump(mut io: Box<dyn Stream>, core: Arc<Core>, mut rd: Rd) {
    let mut tmp = [0u8; 16 * 1024];
    let mut plain = Vec::new();
    loop {
        if core.state.lock().unwrap().dead.is_some() {
            return;
        }
        let n = match io.read(&mut tmp) {
            Ok(0) => {
                die(&core, "gost session EOF".into());
                return;
            }
            Ok(n) => n,
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                if let Some(sock) = io.poll_socket() {
                    let mut fds = [crate::poller::PollFd::new(sock, crate::poller::POLLIN)];
                    let _ = crate::poller::poll(&mut fds, 5000);
                } else {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                continue;
            }
            Err(e) => {
                die(&core, e.to_string());
                return;
            }
        };
        let mut st = core.state.lock().unwrap();
        let mut kill = false;
        let mut emit = |ev: MuxEvent, st: &mut State| match ev {
            MuxEvent::Data(sid, b) => deliver(st, sid, &b),
            MuxEvent::Fin(sid) => fin_stream(st, sid),
            MuxEvent::Kill => {
                st.dead = Some("gost session: invalid mux command".into());
                kill = true;
            }
        };
        match &mut rd {
            Rd::Raw(parse) => parse.feed(&tmp[..n], &mut |ev| emit(ev, &mut st)),
            Rd::Dec { dec, parse } => match dec.feed(&tmp[..n], &mut plain) {
                Ok(()) => {
                    let p = std::mem::take(&mut plain);
                    parse.feed(&p, &mut |ev| emit(ev, &mut st));
                    plain = p;
                    plain.clear();
                }
                Err(e) => {
                    st.dead = Some(e);
                }
            },
            Rd::Ws { wsin, dec, parse } => {
                for &b in &tmp[..n] {
                    let Some(ev) = wsin.feed(b) else { continue };
                    let last = matches!(ev, WsEv::Last(_));
                    match ev {
                        WsEv::Ping => write_pong(&core),
                        WsEv::Kill => {
                            st.dead = Some("gost session: websocket close".into());
                            break;
                        }
                        WsEv::Body(body) | WsEv::Last(body) => {
                            let fed = match dec.as_mut() {
                                Some(d) => match d.feed(&body, &mut plain) {
                                    Ok(()) => {
                                        let p = std::mem::take(&mut plain);
                                        parse.feed(&p, &mut |e| emit(e, &mut st));
                                        plain = p;
                                        plain.clear();
                                        true
                                    }
                                    Err(e) => {
                                        st.dead = Some(e);
                                        false
                                    }
                                },
                                None => {
                                    parse.feed(&body, &mut |e| emit(e, &mut st));
                                    true
                                }
                            };
                            if last && fed {
                                st.dead = Some("gost session: final websocket frame".into());
                            }
                            if st.dead.is_some() {
                                break;
                            }
                        }
                    }
                }
            }
        }
        core.avail.notify_all();
        drop(st);
        if kill {
            return;
        }
    }
}

impl Session {
    /// `sessionWithServer:` — TCP connect, the TLS/WS/Trojan handshake
    /// chain `didConnectToHost:` runs, then the mux reader starts.
    pub fn connect(srv: &Server) -> io::Result<Arc<Session>> {
        let cfg = Cfg::for_server(srv);
        if cfg.quic {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                "gost: route=quic muxes over QUIC, not a socket transport",
            ));
        }
        let addr = crate::dns_tunnel::resolve_dial(&srv.dial_host(), srv.final_port())?
            .into_iter()
            .next()
            .ok_or_else(|| invalid(format!("{}:{} resolves to nothing", srv.host, srv.port)))?;
        let tcp = TcpStream::connect_timeout(&addr, std::time::Duration::from_secs(5))?;
        let mut io = srv.shadow_tls_over(tcp)?;
        // `usingTLS` → `startTLS` runs before any session bytes; the chain
        // socket's `isSecure` is what the WS Host rule reads.
        if cfg.tls {
            let roots = Arc::new(crate::tls::public_roots());
            io = Box::new(crate::tls::connect_over_resolved(
                io,
                &cfg.sni,
                &srv.host,
                roots,
                &srv.alpns(),
                cfg.insecure,
                &srv.fragment_cfg(),
                srv.pin_sha256(),
                srv.client_auth(),
            )?);
        }
        // `usingWS` → the upgrade runs, llhttp-gated on 101; on success the
        // Trojan head follows inside the established channel.
        if cfg.ws {
            ws_handshake(&mut io, &cfg, srv)?;
        }
        // `settings` non-null + `proto=shadowsocks` → the crypto context.
        let (mut enc, dec) = match &cfg.ss {
            Some((m, p)) => {
                let (e, d) = ss_layer(m, p, cfg.ws).map_err(invalid)?;
                (Some(e), Some(d))
            }
            None => (None, None),
        };
        // `sendTrojanUserHash` — through encrypt + WS-wrap like any write.
        if cfg.trojan {
            let mut head = trojan_head(&cfg);
            if let Some(e) = enc.as_mut() {
                head = e.seal(&head).map_err(invalid)?;
            }
            if cfg.ws {
                head = ws_frame(&head);
            }
            io.write_all(&head)?;
        }
        let rd = if cfg.ws {
            Rd::Ws {
                wsin: WsIn::new(),
                dec,
                parse: MuxParse::new(false, true),
            }
        } else if let Some(d) = dec {
            Rd::Dec {
                dec: d,
                parse: MuxParse::new(false, true),
            }
        } else {
            Rd::Raw(MuxParse::new(true, false))
        };
        let rd_io = io.dup()?;
        let sess = Arc::new(Session {
            core: Arc::new(Core {
                state: Mutex::new(State {
                    queues: HashMap::new(),
                    wakes: HashMap::new(),
                    ended: HashSet::new(),
                    dead: None,
                    // `idleSince` stays 0 until the first emptied session.
                    idle_since: None,
                    reuse_times: 0,
                }),
                avail: Condvar::new(),
                wr: Mutex::new(WriteCore {
                    io,
                    dead: false,
                    enc,
                }),
                next_sid: Mutex::new(1),
                ws: cfg.ws,
            }),
        });
        let pump_core = sess.core.clone();
        std::thread::Builder::new()
            .name("gost-pump".into())
            .spawn(move || pump(rd_io, pump_core, rd))?;
        Ok(sess)
    }

    pub fn usable(&self) -> bool {
        let st = self.core.state.lock().unwrap();
        let wr = self.core.wr.lock().unwrap();
        st.dead.is_none() && !wr.dead
    }

    /// `DLWMuxManager nextStreamId` — per-session u32 ids starting at 1.
    fn alloc_sid(&self) -> u32 {
        let mut n = self.core.next_sid.lock().unwrap();
        let st = self.core.state.lock().unwrap();
        loop {
            let sid = *n;
            *n = n.wrapping_add(1);
            if sid == 0 || st.queues.contains_key(&sid) {
                continue;
            }
            return sid;
        }
    }

    /// `addStream:` — register a member stream; it exists by virtue of its
    /// first frame's SYN, no separate New message.
    pub fn open(self: &Arc<Self>) -> io::Result<GostStream> {
        let sid = self.alloc_sid();
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
        {
            let mut st = self.core.state.lock().unwrap();
            st.queues.insert(sid, VecDeque::new());
            st.wakes.insert(sid, wake_wr);
            st.idle_since = None;
            st.reuse_times = st.reuse_times.saturating_add(1);
        }
        Ok(GostStream {
            shared: Arc::new(StreamShared {
                sess: self.clone(),
                sid,
                ended: AtomicBool::new(false),
                wrote: AtomicBool::new(false),
                nb: AtomicBool::new(false),
            }),
            wake_rd,
        })
    }

    /// `writePayload:number:` — wrap → encrypt → WS-wrap → write.
    fn write_frame(&self, sid: u32, first: bool, payload: &[u8]) -> io::Result<()> {
        let mut wr = self.core.wr.lock().unwrap();
        if wr.dead {
            return Err(broken("gost session closed"));
        }
        let mut out = wrap(sid, first, payload);
        if let Some(enc) = wr.enc.as_mut() {
            out = enc.seal(&out).map_err(invalid)?;
        }
        if self.core.ws {
            out = ws_frame(&out);
        }
        match wr.io.write_all(&out) {
            Ok(()) => {
                self.core.state.lock().unwrap().idle_since = None;
                Ok(())
            }
            Err(e) => {
                wr.dead = true;
                Err(e)
            }
        }
    }

    /// `closeStreamWithId:` — the cmd-1 len-0 frame, same transform pipeline.
    fn close_stream(&self, sid: u32) {
        let mut wr = self.core.wr.lock().unwrap();
        if wr.dead {
            return;
        }
        let mut out = close_frame(sid);
        if let Some(enc) = wr.enc.as_mut() {
            match enc.seal(&out) {
                Ok(v) => out = v,
                Err(_) => return,
            }
        }
        if self.core.ws {
            out = ws_frame(&out);
        }
        if wr.io.write_all(&out).is_err() {
            wr.dead = true;
        }
    }

    fn end_stream(&self, sid: u32) {
        let mut st = self.core.state.lock().unwrap();
        st.queues.remove(&sid);
        st.ended.remove(&sid);
        st.wakes.remove(&sid);
        if st.queues.is_empty() {
            st.idle_since = Some(std::time::Instant::now());
        }
        self.core.avail.notify_all();
    }

    /// `total` — live stream count.
    pub fn stream_count(&self) -> usize {
        self.core.state.lock().unwrap().queues.len()
    }

    /// `isFull` — `total > 7` live streams.
    pub fn is_full(&self) -> bool {
        self.stream_count() > 7
    }

    /// `isSessionTimeout` — `lastActive` idle past `streamTimeout`.
    pub fn idle_expired(&self, timeout: std::time::Duration) -> bool {
        match self.core.state.lock().unwrap().idle_since {
            Some(t) => t.elapsed() >= timeout,
            None => false,
        }
    }
}

struct StreamShared {
    sess: Arc<Session>,
    sid: u32,
    ended: AtomicBool,
    /// `number == 0` — the first write still owes its SYN prefix.
    wrote: AtomicBool,
    nb: AtomicBool,
}

impl Drop for StreamShared {
    fn drop(&mut self) {
        if !self.ended.swap(true, Ordering::SeqCst) {
            self.sess.close_stream(self.sid);
        }
        self.sess.end_stream(self.sid);
    }
}

/// `DLWMuxConnection` over a gost stream.
pub struct GostStream {
    shared: Arc<StreamShared>,
    wake_rd: std::net::UdpSocket,
}

impl GostStream {
    fn drain_wake(&self) {
        let mut sink = [0u8; 512];
        while self.wake_rd.recv(&mut sink).is_ok() {}
    }
}

impl Read for GostStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let sh = &self.shared;
        let mut st = sh.sess.core.state.lock().unwrap();
        loop {
            if let Some(q) = st.queues.get_mut(&sh.sid) {
                let n = q.len().min(buf.len());
                for (i, b) in q.drain(..n).enumerate() {
                    buf[i] = b;
                }
                if n > 0 {
                    if q.is_empty() {
                        self.drain_wake();
                    }
                    sh.sess.core.avail.notify_all();
                    return Ok(n);
                }
            }
            if st.ended.contains(&sh.sid) || !st.queues.contains_key(&sh.sid) {
                self.drain_wake();
                return Ok(0);
            }
            if let Some(reason) = &st.dead {
                let reason = reason.clone();
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if sh.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = sh.sess.core.avail.wait(st).unwrap();
        }
    }
}

impl Write for GostStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let sh = &self.shared;
        if sh.ended.load(Ordering::SeqCst) {
            return Err(broken("gost stream ended"));
        }
        let first = !sh.wrote.swap(true, Ordering::SeqCst);
        sh.sess.write_frame(sh.sid, first, buf)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

impl Stream for GostStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(GostStream {
            shared: self.shared.clone(),
            wake_rd: self.wake_rd.try_clone()?,
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let sh = &self.shared;
        if !sh.ended.swap(true, Ordering::SeqCst) {
            sh.sess.close_stream(sh.sid);
        }
        Ok(())
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.shared.nb.store(on, Ordering::SeqCst);
        Ok(())
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
    }
}

fn broken(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, msg.to_string())
}

fn invalid(msg: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn srv_json(kind: &str, plugin_param: serde_json::Value) -> Server {
        let mut srv = Server::default();
        srv.kind = kind.into();
        srv.host = "203.0.113.9".into();
        srv.port = 443;
        srv.plugin_param = plugin_param.to_string();
        srv
    }

    /// `wrapPayload:` — `number == 0` prefixes a len-0 cmd-0 SYN, then the
    /// cmd-2 data frame; both little-endian.
    #[test]
    fn wrap_first_write_carries_syn() {
        let got = wrap(0x01020304, true, b"ab");
        assert_eq!(
            got,
            vec![
                0x01, 0x00, 0x00, 0x00, 0x04, 0x03, 0x02, 0x01, // SYN
                0x01, 0x02, 0x02, 0x00, 0x04, 0x03, 0x02, 0x01, b'a', b'b',
            ]
        );
    }

    #[test]
    fn wrap_later_writes_have_no_syn() {
        let got = wrap(9, false, b"x");
        assert_eq!(got, vec![0x01, 0x02, 0x01, 0x00, 9, 0, 0, 0, b'x']);
    }

    /// `closeStreamWithId:` — `01 01 00 00` + sid LE.
    #[test]
    fn close_frame_is_cmd1_len0() {
        assert_eq!(
            close_frame(0xdeadbeef),
            vec![0x01, 0x01, 0x00, 0x00, 0xef, 0xbe, 0xad, 0xde]
        );
    }

    /// `websocketFrameWithBytes:` — masked binary; mask is `[lo, hi, 0, 0]`.
    #[test]
    fn ws_frame_shape() {
        let f = ws_frame(b"hello");
        assert_eq!(f[0], 0x82);
        assert_eq!(f[1], 0x80 | 5);
        let mask = [f[2], f[3], f[4], f[5]];
        assert_eq!(mask[2..], [0, 0]);
        for (i, b) in b"hello".iter().enumerate() {
            assert_eq!(f[6 + i], b ^ mask[i & 3]);
        }
    }

    /// `parseMuxBuffer:` — a SYN (cmd 0) then a data frame, fed byte-wise.
    #[test]
    fn parse_syn_and_data() {
        let mut p = MuxParse::new(false, true);
        let mut evs = Vec::new();
        let wire = [
            0x01, 0x00, 0x00, 0x00, 0x2a, 0, 0, 0, // SYN sid 42
            0x01, 0x02, 0x03, 0x00, 0x2a, 0, 0, 0, b'x', b'y', b'z',
        ];
        for i in 0..wire.len() {
            p.feed(&wire[i..i + 1], &mut |e| evs.push(e));
        }
        // State 8 delivers per feed chunk — the queue reassembles.
        let body: Vec<u8> = evs
            .iter()
            .flat_map(|e| match e {
                MuxEvent::Data(sid, b) => {
                    assert_eq!(*sid, 42);
                    b.clone()
                }
                _ => panic!("expected data"),
            })
            .collect();
        assert_eq!(body, b"xyz");
    }

    /// cmd 1 with a len-0 header ends the stream; with a payload the parser
    /// delivers the bytes but does NOT end it (`parseMuxBuffer:` semantics).
    #[test]
    fn parse_fin_semantics() {
        let mut p = MuxParse::new(false, true);
        let mut evs = Vec::new();
        // len-0 cmd-1 on sid 7
        p.feed(&[1, 1, 0, 0, 7, 0, 0, 0], &mut |e| evs.push(e));
        assert!(matches!(evs[0], MuxEvent::Fin(7)));
        // cmd-1 with payload: data only, no fin.
        evs.clear();
        p.feed(&[1, 1, 2, 0, 7, 0, 0, 0, b'h', b'i'], &mut |e| evs.push(e));
        assert_eq!(evs.len(), 1);
        assert!(matches!(&evs[0], MuxEvent::Data(7, b) if b == b"hi"));
        // Raw-tag semantics DO fin after the payload.
        let mut raw = MuxParse::new(true, false);
        let mut evs2 = Vec::new();
        raw.feed(&[1, 1, 2, 0, 7, 0, 0, 0, b'h', b'i'], &mut |e| evs2.push(e));
        assert!(matches!(evs2[0], MuxEvent::Data(7, _)));
        assert!(matches!(evs2[1], MuxEvent::Fin(7)));
    }

    /// `parseMuxBuffer:` kills on cmd ≥ 5; the raw path does not validate.
    #[test]
    fn parse_cmd_ge5_kills() {
        let mut p = MuxParse::new(false, true);
        let mut evs = Vec::new();
        p.feed(&[1, 7, 0, 0, 1, 0, 0, 0], &mut |e| evs.push(e));
        assert!(matches!(evs[0], MuxEvent::Kill));
        let mut raw = MuxParse::new(true, false);
        let mut evs2 = Vec::new();
        raw.feed(&[1, 7, 0, 0, 1, 0, 0, 0], &mut |e| evs2.push(e));
        assert!(evs2.is_empty());
    }

    /// Fragmented frame: header split across feeds, payload across feeds.
    #[test]
    fn parse_fragmented() {
        let mut p = MuxParse::new(false, true);
        let mut evs = Vec::new();
        p.feed(&[1, 2, 5, 0, 3, 0], &mut |e| evs.push(e));
        p.feed(&[0, 0, b'a'], &mut |e| evs.push(e));
        p.feed(&[b'b', b'c', b'd', b'e'], &mut |e| evs.push(e));
        let body: Vec<u8> = evs
            .iter()
            .flat_map(|e| match e {
                MuxEvent::Data(sid, b) => {
                    assert_eq!(*sid, 3);
                    b.clone()
                }
                _ => panic!("expected data"),
            })
            .collect();
        assert_eq!(body, b"abcde");
    }

    /// WS demux — binary body, ext-len body, ping, close.
    #[test]
    fn ws_demux_events() {
        let mut w = WsIn::new();
        // binary len 3
        let mut evs = Vec::new();
        for b in [0x82, 0x03, 1, 2, 3] {
            if let Some(e) = w.feed(b) {
                evs.push(e);
            }
        }
        assert!(matches!(&evs[0], WsEv::Body(b) if b == &[1, 2, 3]));
        // ext-len 2
        evs.clear();
        for b in [0x82, 126, 0, 2, 9, 9] {
            if let Some(e) = w.feed(b) {
                evs.push(e);
            }
        }
        assert!(matches!(&evs[0], WsEv::Body(b) if b == &[9, 9]));
        // ping with 2B body → Ping event
        evs.clear();
        for b in [0x89, 0x02, 0xAA, 0xBB] {
            if let Some(e) = w.feed(b) {
                evs.push(e);
            }
        }
        assert!(matches!(evs[0], WsEv::Ping));
        // close opcode → Kill
        evs.clear();
        if let Some(e) = w.feed(0x88) {
            evs.push(e);
        }
        if let Some(e) = w.feed(0x00) {
            evs.push(e);
        }
        assert!(matches!(evs[0], WsEv::Kill));
    }

    /// `sendTrojanUserHash` — the literal head bytes.
    #[test]
    fn trojan_head_bytes() {
        let cfg = Cfg {
            tls: true,
            ws: false,
            trojan: true,
            quic: false,
            path: "/".into(),
            ws_host: String::new(),
            sni: String::new(),
            insecure: false,
            skip_port: true,
            ss: None,
            hash: "aabbcc".into(),
        };
        let h = trojan_head(&cfg);
        assert_eq!(
            h,
            b"aabbcc\r\n\x7f\x03\x08MUX_CONN\x00\x00\x0d\x0a".to_vec()
        );
    }

    /// `Cfg::for_server` — route arms.
    #[test]
    fn cfg_route_arms() {
        let trojan = srv_json("Trojan", serde_json::json!({}));
        let mut t = trojan.clone();
        t.mux = true;
        t.password = "pw".into();
        t.proto = "shadowsocks".into();
        t.proto_param = "aes-256-gcm:s3cret".into();
        t.obfs = "websocket".into();
        let c = Cfg::for_server(&t);
        assert!(c.trojan && c.tls && c.ws && !c.quic);
        assert_eq!(c.ss, Some(("aes-256-gcm".into(), "s3cret".into())));
        assert_eq!(c.hash, crate::backend::trojan::password_hash("pw"));
        let g = srv_json(
            "Shadowsocks",
            serde_json::json!({"route": "mwss", "path": "t/1", "peer": "cdn.example"}),
        );
        let mut g = g;
        g.plugin = "gost".into();
        let c = Cfg::for_server(&g);
        assert!(c.tls && c.ws && !c.trojan);
        assert_eq!(c.path, "t/1");
        assert_eq!(c.ws_host, "cdn.example");
        // mwss with no path defaults to /ws.
        let g2 = srv_json("Shadowsocks", serde_json::json!({"route": "mws"}));
        let mut g2 = g2;
        g2.plugin = "gost".into();
        let c2 = Cfg::for_server(&g2);
        assert!(c2.ws && !c2.tls);
        assert_eq!(c2.path, "/ws");
    }

    /// The SS crypto layer round-trips through both directions and the
    /// salt-mutation arm keeps the subkey consistent.
    #[test]
    fn ss_layer_roundtrip() {
        let (mut enc, mut dec) = ss_layer("aes-128-gcm", "pw", false).unwrap();
        let wire = enc.seal(&wrap(1, true, b"ping")).unwrap();
        let mut out = Vec::new();
        dec.feed(&wire[..5], &mut out).unwrap();
        dec.feed(&wire[5..], &mut out).unwrap();
        assert_eq!(out, wrap(1, true, b"ping"));
        // A second write carries no salt.
        let wire2 = enc.seal(&wrap(1, false, b"x")).unwrap();
        assert!(!wire2.starts_with(enc.sealer.salt()));
        let mut out2 = Vec::new();
        dec.feed(&wire2, &mut out2).unwrap();
        assert_eq!(out2, wrap(1, false, b"x"));
    }

    /// `v19 = (unsigned __int16)length` — a >64 KiB payload truncates the
    /// field *and* the copied body; the wire never sees the tail.
    #[test]
    fn wrap_truncates_over_64k() {
        let payload = vec![0xABu8; 0x1_0005];
        let got = wrap(7, false, &payload);
        let n = (0x1_0005usize & 0xFFFF) as usize; // u16 truncation → 5
        assert_eq!(&got[..4], &[0x01, 0x02, n as u8, (n >> 8) as u8]);
        assert_eq!(&got[4..8], &7u32.to_le_bytes());
        assert_eq!(got.len(), 8 + n);
        assert!(got[8..].iter().all(|&b| b == 0xAB));
    }

    /// `didConnectToHost:`'s non-trojan host chain — `peer`/`host`/
    /// `address` pluginParam keys in order, else the connect address.
    #[test]
    fn ws_host_falls_back_to_connect_address() {
        let mut g = srv_json("Shadowsocks", serde_json::json!({"route": "mws"}));
        g.plugin = "gost".into();
        let c = Cfg::for_server(&g);
        assert_eq!(c.ws_host, "203.0.113.9");
        assert_eq!(c.sni, "203.0.113.9");
        // `address` participates when peer/host are absent.
        let mut g2 = srv_json(
            "Shadowsocks",
            serde_json::json!({
                "route": "mws", "address": "alt.example"
            }),
        );
        g2.plugin = "gost".into();
        let c2 = Cfg::for_server(&g2);
        assert_eq!(c2.ws_host, "alt.example");
    }

    /// `pluginTLSPeerWithAllowInsecure:` — the `www.example.com` sentinel
    /// on a Vmess h2/grpc node falls through to `address`.
    #[test]
    fn plugin_tls_peer_sentinel() {
        let mut v = srv_json(
            "Vmess",
            serde_json::json!({
                "host": "www.example.com", "address": "real.example"
            }),
        );
        v.obfs = "h2".into();
        let (peer, _) = v.plugin_tls_peer();
        assert_eq!(peer, "real.example");
        // peer wins outright when set.
        let mut v2 = srv_json(
            "Vmess",
            serde_json::json!({
                "peer": "sni.example", "host": "www.example.com",
                "address": "real.example"
            }),
        );
        v2.obfs = "h2".into();
        assert_eq!(v2.plugin_tls_peer().0, "sni.example");
    }

    /// Tag 8's arm (never initiated upstream, kept for parity): a 0-length
    /// tag-10 body still disconnects.
    #[test]
    fn ws_ext_last_empty_disconnects() {
        let mut w = WsIn::new();
        w.st = WsSt::ExtLast;
        assert!(w.feed(0).is_none());
        assert!(matches!(w.feed(0), Some(WsEv::Last(b)) if b.is_empty()));
    }
}
