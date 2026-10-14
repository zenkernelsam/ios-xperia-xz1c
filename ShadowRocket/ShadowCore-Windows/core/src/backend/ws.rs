//! `DLWWSBackend` clone — a real RFC 6455 client WebSocket layer over a
//! `Stream`, the transport `obfs=websocket` selects on Trojan, VMess, VLESS
//! and Shadowsocks nodes (flag 2 in `backendConnectWithHost`).
//!
//! Unlike Brook's fake `httpRequstWrap` prefix, this layer frames every
//! payload: the client writes masked binary frames (`websocketBinaryFrame:`)
//! and the read side runs the strict byte-state machine in `sub_1000A9B04` —
//! RSV rejection, opcode validation, minimal-length enforcement, control
//! frames ≤125, in-place unmasking with payload compaction, ping → pong,
//! close → closed. `websocketClose`/`websocketPing`/`websocketPong` ride
//! `websocketWriteMessageType:code:`.

use super::obfs;
use super::Server;
use crate::io_util::Stream;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

/// `+[NSURLSession browserUserAgent]` — the dynamic iOS Safari UA the
/// handshake emits when the headers dict carries no User-Agent. The original
/// builds it from the device OS version (major clamped at 18.7); a Windows
/// clone fixes the same post-clamp shape.
const BROWSER_UA: &str = "Mozilla/5.0 (iPhone; CPU iPhone OS 18_7 like Mac OS X) \
                         AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.7 \
                         Mobile/15E148 Safari/604.1";

/// `ws_earlyData`/`ws_pluginEarlyData` — the object that owns the request
/// path and the early-data channel (`via`): 0 none, 1 = appended to the path
/// (`GET <path><data>`), 2 = a header (`<name>` or `Sec-WebSocket-Protocol`).
pub(crate) struct EarlyData {
    pub path: String,
    pub via: u8,
    pub name: String,
    /// `ed=N` — how many bytes of already-queued payload the head may carry.
    /// The dial-time queue is empty in this engine's ordering, so the value
    /// only documents the configured cap; the head itself is never capped.
    pub length: usize,
    /// Already-encoded data (VMess base64urls its first request bytes).
    pub data: String,
}

/// `-[DLWServer parseEarlyDataPath:]` — scan the configured path for the
/// first `ed=` token preceded by `?`, `#` or `&`:
///
///   `?ed=N`/`&ed=N`   → via=2 (header), `#ed=N` → via=1 (append to path)
///   `ed=N,Name`       → `Name` replaces `Sec-WebSocket-Protocol` (via 2)
///
/// The token (and its separator when nothing follows it) is stripped from
/// the request path; a non-`/` path is prefixed with `/`; empty → `/`.
pub(crate) fn parse_early_data_path(path: &str) -> EarlyData {
    let mut early = EarlyData {
        path: String::new(),
        via: 0,
        name: String::new(),
        length: 0,
        data: String::new(),
    };
    if path.is_empty() {
        early.path = "/".into();
        return early;
    }
    let mut s = if path.starts_with('/') {
        path.to_string()
    } else {
        format!("/{path}")
    };
    let bytes = s.as_bytes();
    let mut i = 0;
    while i + 3 <= bytes.len() {
        if &bytes[i..i + 3] != b"ed=" {
            i += 1;
            continue;
        }
        // The token only counts when a separator directly precedes it.
        if i == 0 || !matches!(bytes[i - 1], b'?' | b'#' | b'&') {
            i += 3;
            continue;
        }
        let sep = bytes[i - 1];
        early.via = if sep == b'#' { 1 } else { 2 };
        let j = i + 3;
        let end = bytes[j..]
            .iter()
            .position(|&b| b == b'&')
            .map(|p| j + p)
            .unwrap_or(bytes.len());
        let token = &s[j..end];
        let len_part = match token.split_once(',') {
            Some((n, name)) => {
                early.name = name.to_string();
                n
            }
            None => token,
        };
        early.length = int_value(len_part);
        // `?`/`#` stay when more query follows; otherwise the separator goes
        // with the token.
        if matches!(sep, b'?' | b'#') && end < bytes.len() {
            s.replace_range(i..end + 1, "");
        } else {
            s.replace_range(i - 1..end, "");
        }
        break;
    }
    early.path = if s.is_empty() { "/".into() } else { s };
    early
}

/// NSString `intValue`: leading whitespace, an optional sign, then the
/// longest digit prefix. No digits → 0.
fn int_value(s: &str) -> usize {
    let s = s.trim_start();
    let (neg, digits) = match s.strip_prefix('-') {
        Some(rest) => (true, rest),
        None => (false, s.strip_prefix('+').unwrap_or(s)),
    };
    let digits: String = digits.chars().take_while(|c| c.is_ascii_digit()).collect();
    let v = digits.parse::<i64>().unwrap_or(0);
    if neg || v < 0 {
        0
    } else {
        v as usize
    }
}

/// Everything `websocketWriteHandshakeWithString:` needs from the server.
pub(crate) struct Cfg {
    /// `randomHost` result — already resolved (randomHosts → peer → host).
    pub host: String,
    pub port: u16,
    /// `usingTLS || supportsBackendTLS` — only used for the Host
    /// port-elision rule's 443-vs-80 default.
    pub tls: bool,
    /// `skipHTTPHostPort` rule manager flag.
    pub skip_port: bool,
    /// obfsParams `headers` dict, in config order.
    pub headers: Vec<(String, String)>,
    /// The early-data object; its `path` is the GET request path.
    pub early: EarlyData,
}

impl Cfg {
    /// Server-driven defaults: `ws_earlyData` comes from `srv.path` through
    /// the `ed=` parser; host/port rules from the node. `skip_port` reads
    /// `[DLWRuleManager shared]` — `skip-http-host-port`, default true.
    pub(crate) fn for_server(srv: &Server, tls: bool) -> Cfg {
        Cfg {
            host: obfs::random_host(srv),
            port: srv.port,
            tls: tls || srv.supports_backend_tls(),
            skip_port: crate::rules::skip_http_host_port(),
            headers: obfs::headers(srv),
            early: parse_early_data_path(&srv.path),
        }
    }

    /// The `asPlugin=YES` arm — `pluginParam` supplies every field: `host`
    /// (empty → `cloudfront.com`), `headers`, and `path` through the same
    /// `ed=` parser as `ws_pluginEarlyData`.
    pub(crate) fn for_plugin(srv: &Server, tls: bool) -> Cfg {
        let host = srv
            .plugin_param_get("host")
            .filter(|h| !h.is_empty())
            .unwrap_or_else(|| "cloudfront.com".into());
        let headers = srv
            .plugin_param_map("headers")
            .map(|m| {
                m.iter()
                    .filter_map(|(k, v)| v.as_str().map(|s| (k.clone(), s.to_string())))
                    .collect()
            })
            .unwrap_or_default();
        Cfg {
            host,
            port: srv.port,
            tls: tls || srv.supports_backend_tls(),
            skip_port: crate::rules::skip_http_host_port(),
            headers,
            early: parse_early_data_path(&srv.plugin_param_get("path").unwrap_or_default()),
        }
    }
}

/// The handshake request — byte-for-byte `websocketWriteHandshakeWithString:`.
fn request(cfg: &Cfg, arg: Option<&str>) -> Vec<u8> {
    let mut out = String::with_capacity(512);
    let path = &cfg.early.path;
    match (arg, cfg.early.via) {
        (Some(data), 1) => {
            out.push_str(&format!("GET {path}{data} HTTP/1.1\r\n"));
        }
        _ => out.push_str(&format!("GET {path} HTTP/1.1\r\n")),
    }
    // Host: IPv6 literals get brackets; the port appends unless the rule
    // manager suppresses it or it is the default for the transport.
    let mut host = cfg.host.clone();
    if host.contains(':') && !host.starts_with('[') {
        host = format!("[{host}]");
    }
    if !cfg.skip_port && cfg.port != if cfg.tls { 443 } else { 80 } {
        host = format!("{host}:{}", cfg.port);
    }
    out.push_str(&format!("Host: {host}\r\n"));

    // The headers dict; whether it already carried a User-Agent decides the
    // browserUserAgent append (the block's v44[3] flag).
    let mut ua_seen = false;
    for (k, v) in &cfg.headers {
        if k.eq_ignore_ascii_case("user-agent") {
            ua_seen = true;
        }
        out.push_str(&format!("{k}: {v}\r\n"));
    }
    if !ua_seen {
        out.push_str(&format!("User-Agent: {BROWSER_UA}\r\n"));
    }
    out.push_str("Connection: Upgrade\r\n");
    if let (Some(data), 2) = (arg, cfg.early.via) {
        if cfg.early.name.is_empty() {
            out.push_str(&format!("Sec-WebSocket-Protocol: {data}\r\n"));
        } else {
            out.push_str(&format!("{}: {data}\r\n", cfg.early.name));
        }
    }
    let mut key = [0u8; 16];
    let _ = getrandom::fill(&mut key);
    out.push_str(&format!(
        "Sec-WebSocket-Key: {}\r\n",
        obfs::base64_encode(&key)
    ));
    out.push_str("Sec-WebSocket-Version: 13\r\nUpgrade: websocket\r\n\r\n");
    out.into_bytes()
}

/// One masked client frame — `websocketBinaryFrame:` with a caller-set
/// opcode. Every frame is FIN|opcode, masked with 4 fresh random bytes.
fn frame(opcode: u8, payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(payload.len() + 14);
    out.push(0x80 | opcode);
    match payload.len() {
        n if n <= 125 => out.push(0x80 | n as u8),
        n if n <= 0xFFFF => {
            out.push(0xFE);
            out.extend_from_slice(&(n as u16).to_be_bytes());
        }
        n => {
            out.push(0xFF);
            out.extend_from_slice(&(n as u64).to_be_bytes());
        }
    }
    let mut mask = [0u8; 4];
    let _ = getrandom::fill(&mut mask);
    out.extend_from_slice(&mask);
    out.extend(payload.iter().enumerate().map(|(i, b)| b ^ mask[i & 3]));
    out
}

/// `websocketWriteMessageType:code:` — a control frame. Ping/pong carry no
/// payload; close carries the 2-byte code, masked like data.
fn control_frame(opcode: u8, code: u16) -> Vec<u8> {
    let mut out = Vec::with_capacity(8);
    out.push(0x80 | opcode);
    let mut mask = [0u8; 4];
    let _ = getrandom::fill(&mut mask);
    if opcode == 8 {
        out.push(0x82);
        out.extend_from_slice(&mask);
        let c = code.to_be_bytes();
        out.push(c[0] ^ mask[0]);
        out.push(c[1] ^ mask[1]);
    } else {
        out.push(0x80);
        out.extend_from_slice(&mask);
    }
    out
}

// --- the read state machine (`sub_1000A9B04`) ------------------------------
// ctx+15 in the original packs: bits 8-13 = state, bit 3 = masked,
// bit 2 = control, bit 1 = last-frame FIN, bit 0 = fragment in progress;
// bits 4-5 = mask index, bits 6-7 = close-code index.

const ST_OP: u8 = 0;
const ST_LEN7: u8 = 1;
const ST_EXT2_A: u8 = 2;
const ST_EXT2_B: u8 = 3;
const ST_EXT8_FIRST: u8 = 4;
const ST_EXT8_LAST: u8 = 11;
const ST_MASK_FIRST: u8 = 12;
const ST_MASK_LAST: u8 = 15;
const ST_PAYLOAD: u8 = 16;

#[derive(Debug)]
enum WsErr {
    /// -1: any RSV bit set.
    Rsv,
    /// -2: reserved opcode (3-7, 11-15).
    Opcode,
    /// -3: continuation with no fragmented message open.
    StrayContinuation,
    /// -4: control frame payload over 125.
    ControlTooBig,
    /// -5: non-minimal length encoding.
    NonMinimal,
    /// -6: fragmented control frame.
    FragmentedControl,
}

/// The frame parser's persistent state (one `self->ws` context).
struct Parse {
    state: u8,
    frag: bool,
    fin: bool,
    control: bool,
    masked: bool,
    len: u64,
    mask: [u8; 4],
    mi: u8,
    ci: u8,
    opcode: u8,
    close_code: u16,
    closed: bool,
}

impl Parse {
    fn new() -> Parse {
        Parse {
            state: ST_OP,
            frag: false,
            fin: false,
            control: false,
            masked: false,
            len: 0,
            mask: [0; 4],
            mi: 0,
            ci: 0,
            opcode: 0,
            close_code: 0,
            closed: false,
        }
    }

    /// Feed wire bytes. Unmasked application payload appends to `plain`;
    /// the ping opcode is reported so the caller can queue a pong.
    /// Returns `(consumed, ping_seen)`.
    fn feed(&mut self, wire: &[u8], plain: &mut Vec<u8>) -> Result<(usize, bool), WsErr> {
        let mut i = 0usize;
        let mut ping = false;
        while i < wire.len() {
            let b = wire[i];
            match self.state {
                ST_OP => {
                    self.opcode = b & 0x0F;
                    self.len = 0;
                    if b & 0x70 != 0 {
                        return Err(WsErr::Rsv);
                    }
                    self.fin = b & 0x80 != 0;
                    let op = self.opcode;
                    if op == 0 {
                        // Continuation: the original checks the stored
                        // fragment flag and PRESERVES it (a FIN continuation
                        // leaves the flag set — mirrored quirk).
                        if !self.frag {
                            return Err(WsErr::StrayContinuation);
                        }
                        self.control = false;
                    } else if op < 8 {
                        if op > 2 {
                            return Err(WsErr::Opcode);
                        }
                        self.frag = !self.fin;
                        self.control = false;
                    } else {
                        if !(8..=10).contains(&op) {
                            return Err(WsErr::Opcode);
                        }
                        if !self.fin {
                            return Err(WsErr::FragmentedControl);
                        }
                        self.control = true;
                        if op == 8 {
                            self.close_code = 1005;
                        }
                    }
                    self.ci = 0;
                    self.state = ST_LEN7;
                }
                ST_LEN7 => {
                    let len7 = (b & 0x7F) as u64;
                    self.masked = b & 0x80 != 0;
                    if self.control {
                        if len7 > 125 {
                            return Err(WsErr::ControlTooBig);
                        }
                        self.len = len7;
                        self.state = if self.masked {
                            ST_MASK_FIRST
                        } else {
                            ST_PAYLOAD
                        };
                    } else if len7 <= 125 {
                        self.len = len7;
                        self.state = if self.masked {
                            ST_MASK_FIRST
                        } else {
                            ST_PAYLOAD
                        };
                    } else {
                        self.state = if len7 == 126 {
                            ST_EXT2_A
                        } else {
                            ST_EXT8_FIRST
                        };
                    }
                    if self.state == ST_PAYLOAD && self.len == 0 {
                        self.finish_frame(&mut ping);
                    }
                }
                ST_EXT2_A => {
                    self.len = (b as u64) << 8;
                    self.state = ST_EXT2_B;
                }
                ST_EXT2_B => {
                    self.len |= b as u64;
                    if self.len < 126 {
                        return Err(WsErr::NonMinimal);
                    }
                    self.state = if self.masked {
                        ST_MASK_FIRST
                    } else {
                        ST_PAYLOAD
                    };
                    if self.state == ST_PAYLOAD && self.len == 0 {
                        self.finish_frame(&mut ping);
                    }
                }
                ST_EXT8_FIRST..=ST_EXT8_LAST => {
                    // u64 big-endian, one byte per state (states 4..11).
                    let shift = 8 * (ST_EXT8_LAST - self.state);
                    if self.state == ST_EXT8_LAST {
                        // The original checks the high 56 bits BEFORE OR-ing
                        // the final byte: they must be nonzero (≥0x10000).
                        if self.len < 0x10000 {
                            return Err(WsErr::NonMinimal);
                        }
                    }
                    self.len |= (b as u64) << shift;
                    if self.state == ST_EXT8_LAST {
                        self.state = if self.masked {
                            ST_MASK_FIRST
                        } else {
                            ST_PAYLOAD
                        };
                        if self.state == ST_PAYLOAD && self.len == 0 {
                            self.finish_frame(&mut ping);
                        }
                    } else {
                        self.state += 1;
                    }
                }
                ST_MASK_FIRST..=ST_MASK_LAST => {
                    self.mask[(self.state - ST_MASK_FIRST) as usize] = b;
                    self.mi = 0;
                    if self.state == ST_MASK_LAST {
                        self.state = ST_PAYLOAD;
                        if self.len == 0 {
                            self.finish_frame(&mut ping);
                        }
                    } else {
                        self.state += 1;
                    }
                }
                ST_PAYLOAD => {
                    let take = (wire.len() - i).min(self.len as usize);
                    let chunk = &wire[i..i + take];
                    if self.control {
                        if self.opcode == 8 {
                            // Accumulate the 2-byte close code, big-endian.
                            for &c in chunk {
                                let byte = if self.masked {
                                    let m = self.mask[self.mi as usize];
                                    self.mi = (self.mi + 1) & 3;
                                    c ^ m
                                } else {
                                    c
                                };
                                if self.ci < 2 {
                                    self.close_code = if self.ci == 0 {
                                        (byte as u16) << 8
                                    } else {
                                        self.close_code | byte as u16
                                    };
                                    self.ci += 1;
                                }
                            }
                        } else {
                            // Ping/pong payload: unmask in place, discard.
                            if self.masked {
                                for _ in chunk {
                                    self.mi = (self.mi + 1) & 3;
                                }
                            }
                        }
                    } else {
                        for &c in chunk {
                            let byte = if self.masked {
                                let m = self.mask[self.mi as usize];
                                self.mi = (self.mi + 1) & 3;
                                c ^ m
                            } else {
                                c
                            };
                            plain.push(byte);
                        }
                    }
                    i += take;
                    self.len -= take as u64;
                    if self.len == 0 {
                        self.finish_frame(&mut ping);
                    }
                    continue;
                }
                _ => unreachable!("state is bounded by construction"),
            }
            i += 1;
        }
        Ok((i, ping))
    }

    /// One frame finished: advance to the next opcode byte, surface the
    /// ping/close semantics (`websocketParse`'s opcode switch).
    fn finish_frame(&mut self, ping: &mut bool) {
        match self.opcode {
            8 => self.closed = true,
            9 => *ping = true,
            _ => {}
        }
        self.state = ST_OP;
        self.control = false;
        self.masked = false;
    }
}

/// A framed `Stream`: handshake in `over`, then `Read`/`Write` in binary
/// frames. The transport is mutex-guarded exactly like `RecordStream`'s —
/// `Stream`'s `&self` methods (dup/shutdown/nonblocking) share it.
pub(crate) struct WsStream {
    io: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<WsWrite>>,
    r: Arc<Mutex<WsRead>>,
}

struct WsWrite {
    out: Vec<u8>,
    out_off: usize,
    close_sent: bool,
}

struct WsRead {
    wire: Vec<u8>,
    wire_off: usize,
    plain: Vec<u8>,
    poff: usize,
    parse: Parse,
    errored: bool,
}

fn invalid(e: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e.into())
}

fn write_pending(
    io: &mut (impl Write + ?Sized),
    out: &mut Vec<u8>,
    off: &mut usize,
) -> io::Result<()> {
    while *off < out.len() {
        match io.write(&out[*off..]) {
            Ok(0) => {
                return Err(io::Error::new(
                    io::ErrorKind::WriteZero,
                    "zero-length write",
                ))
            }
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                if *off > 0 {
                    out.drain(..*off);
                    *off = 0;
                }
                return Err(io::ErrorKind::WouldBlock.into());
            }
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

impl WsStream {
    /// `initWithBackend:` + `backendHandshake`: write the upgrade request on
    /// the bare transport, parse the response until headers complete, and
    /// keep whatever followed as the first frame bytes.
    pub(crate) fn over(
        io: Box<dyn Stream>,
        cfg: &Cfg,
        early_arg: Option<&str>,
    ) -> io::Result<WsStream> {
        let mut io = io;
        io.write_all(&request(cfg, early_arg))?;
        io.flush()?;
        let mut buf = Vec::with_capacity(1024);
        let mut tmp = [0u8; 8192];
        loop {
            // `headerReceived` fires on llhttp's headers-complete — any
            // well-formed response passes (the accept-any path).
            match obfs::response_parse(&buf, true) {
                obfs::Response::Done { consumed } => {
                    buf.drain(..consumed);
                    break;
                }
                obfs::Response::Reject => {
                    return Err(invalid("websocket: malformed http response"));
                }
                obfs::Response::Need => {}
            }
            if buf.len() >= 65536 {
                return Err(invalid("websocket: response headers too long"));
            }
            match io.read(&mut tmp) {
                Ok(0) => {
                    return Err(invalid("websocket: closed inside the handshake"));
                }
                Ok(n) => buf.extend_from_slice(&tmp[..n]),
                Err(e) => return Err(e),
            }
        }
        Ok(WsStream {
            io: Arc::new(Mutex::new(io)),
            w: Arc::new(Mutex::new(WsWrite {
                out: Vec::new(),
                out_off: 0,
                close_sent: false,
            })),
            r: Arc::new(Mutex::new(WsRead {
                wire: buf,
                wire_off: 0,
                plain: Vec::new(),
                poff: 0,
                parse: Parse::new(),
                errored: false,
            })),
        })
    }

    /// `websocketPing` — a len-0 ping control frame.
    pub(crate) fn ping(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WsWrite = &mut guard;
        let mut io = self.io.lock().expect("transport");
        w.out.extend_from_slice(&control_frame(9, 0));
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        io.flush()
    }

    /// `websocketClose` — the 1000 close frame, once.
    fn send_close(w: &mut WsWrite, io: &mut (impl Write + ?Sized)) -> io::Result<()> {
        if !w.close_sent {
            w.out.extend_from_slice(&control_frame(8, 1000));
            w.close_sent = true;
        }
        write_pending(io, &mut w.out, &mut w.out_off)
    }

    fn parse_wire(r: &mut WsRead, w: &mut WsWrite) -> io::Result<()> {
        let consumed_wire = r.wire.len() - r.wire_off;
        let mut ping = false;
        let res = {
            let wire = &r.wire[r.wire_off..];
            match r.parse.feed(wire, &mut r.plain) {
                Ok((used, p)) => {
                    ping = p;
                    Ok(used)
                }
                Err(e) => Err(e),
            }
        };
        match res {
            Ok(used) => {
                r.wire_off += used;
                if r.wire_off > 0 {
                    r.wire.drain(..r.wire_off);
                    r.wire_off = 0;
                }
                if ping {
                    // `websocketPong` — a len-0 pong, queued behind writes.
                    w.out.extend_from_slice(&control_frame(10, 0));
                }
                let _ = consumed_wire;
                Ok(())
            }
            Err(e) => {
                r.errored = true;
                Err(invalid(format!("websocket: frame parse error {e:?}")))
            }
        }
    }
}

impl Read for WsStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut rguard = self.r.lock().expect("read side");
        let r: &mut WsRead = &mut rguard;
        let mut wguard = self.w.lock().expect("write side");
        let w: &mut WsWrite = &mut wguard;
        let mut io = self.io.lock().expect("transport");
        loop {
            if r.poff < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.poff);
                out[..n].copy_from_slice(&r.plain[r.poff..r.poff + n]);
                r.poff += n;
                if r.poff == r.plain.len() {
                    r.plain.clear();
                    r.poff = 0;
                }
                return Ok(n);
            }
            if r.errored {
                return Err(invalid("websocket: stream is errored"));
            }
            if r.wire_off < r.wire.len() {
                WsStream::parse_wire(&mut *r, &mut *w)?;
                // A queued pong flushes best-effort like a data write.
                if !w.out.is_empty() {
                    let _ = write_pending(&mut **io, &mut w.out, &mut w.out_off);
                }
                continue;
            }
            if r.parse.closed {
                return Ok(0);
            }
            let mut tmp = [0u8; 8192];
            match io.read(&mut tmp) {
                Ok(0) => return Ok(0),
                Ok(n) => {
                    r.wire.extend_from_slice(&tmp[..n]);
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for WsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WsWrite = &mut guard;
        let mut io = self.io.lock().expect("transport");
        if !w.out.is_empty() {
            write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        // `backendWriteBytes` — one write becomes one binary frame.
        w.out.extend_from_slice(&frame(2, buf));
        match write_pending(&mut **io, &mut w.out, &mut w.out_off) {
            // This frame already owns the caller's bytes. WouldBlock keeps
            // its tail queued; reporting it to the caller would re-encode
            // the same payload as a second frame on retry.
            Ok(()) => Ok(buf.len()),
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => Ok(buf.len()),
            Err(e) => Err(e),
        }
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WsWrite = &mut guard;
        let mut io = self.io.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)
    }
}

impl Stream for WsStream {
    // This facade shares one I/O lock across both directions.
    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(WsStream {
            io: Arc::clone(&self.io),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.lock().expect("transport").set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.io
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
        self.io
            .lock()
            .expect("transport")
            .poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.lock().expect("transport").poll_socket()
    }

    fn wants_write(&self) -> bool {
        let queued = match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        };
        queued || self.io.lock().expect("transport").wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut guard = self
            .w
            .lock()
            .map_err(|_| io::Error::other("ws write side poisoned"))?;
        let w: &mut WsWrite = &mut guard;
        let mut io = self.io.lock().expect("transport");
        // `websocketClose` sends the 1000 close frame only when the handshake
        // completed and no close was seen — mirrored here by construction.
        if !self.r.lock().expect("read side").parse.closed {
            WsStream::send_close(&mut *w, &mut **io)?;
        }
        if !w.out.is_empty() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        io.shutdown_write()
    }
}

/// `+[DLWChainBackend websocketChainWithBackend:usingTLS:]`'s forward leg —
/// a `DLWWSBackend` as `commonInit` leaves it (`asPlugin=YES`): TCP to the
/// node, a TLS stage beneath the WebSocket when `usingTLS`, then the
/// plugin-sourced upgrade handshake. The returned stream is the framed
/// transport the chain's inner backend runs its own handshake over.
///
/// The binary's forward-proxy arm nests `Chain{TLS, WS}` under the outer
/// chain instead; both produce the same wire order — `connect_gated` walks
/// the forward hop inside the TCP connect either way. The one observable
/// difference is whose `backendTlsSettings` arms TLS: the nested
/// `DLWTLSBackend` resolves the *server's* `tls_peer`, while the direct
/// `DLWWSBackend` arm asks for `backendPluginTlsSettings` — mirrored by the
/// `srv.forward` switch below.
pub(crate) struct WsPluginBackend {
    /// `finalHost:finalPort` — the node address the forward leg dials.
    dial: super::DialAddr,
    /// `usingTLS` — arms `backendPluginTlsSettings` on the socket.
    tls: bool,
    sni: String,
    allow_insecure: bool,
    cfg: Cfg,
    /// `socket_kind != Plain` — mux/L3 nodes bypass the global chain proxy.
    exempt: bool,
    frag: crate::fragment::FragCfg,
    pin: Option<[u8; 32]>,
    client: Option<crate::tls::ClientAuth>,
    /// `-[DLWServer alpns]` — the TLS leg's ALPN list (empty → no ext).
    alpn: Vec<Vec<u8>>,
}

impl WsPluginBackend {
    pub(crate) fn new(srv: &Server, tls: bool) -> Self {
        let (sni, allow_insecure) = if srv.forward {
            srv.tls_peer()
        } else {
            srv.plugin_tls_peer()
        };
        WsPluginBackend {
            dial: srv.dial_addr(),
            tls,
            sni,
            allow_insecure,
            cfg: Cfg::for_plugin(srv, tls),
            exempt: srv.socket_kind(false) != super::SocketKind::Plain,
            frag: srv.fragment_cfg(),
            pin: srv.pin_sha256(),
            client: srv.client_auth(),
            alpn: srv.alpns(),
        }
    }

    /// `startTLS:` on the socket with `tlsSettingsWithPeer:…plugin:YES` —
    /// the resolved peer, `server.alpns` verbatim (empty drops the key —
    /// this backend's obfs is never `websocket`), pin and client cert from
    /// the server, session reuse on.
    fn tls_leg(&self, io: Box<dyn Stream>) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(crate::tls::connect_over_resolved(
            io,
            &self.sni,
            self.dial.host(),
            Arc::new(crate::tls::public_roots()),
            &self.alpn,
            self.allow_insecure,
            &self.frag,
            self.pin,
            self.client.clone(),
        )?))
    }

    /// TLS (when armed) then the upgrade handshake over the transport.
    fn ws_leg(&self, io: Box<dyn Stream>) -> io::Result<Box<dyn Stream>> {
        let io = if self.tls { self.tls_leg(io)? } else { io };
        Ok(Box::new(WsStream::over(io, &self.cfg, None)?))
    }
}

impl super::Backend for WsPluginBackend {
    fn name(&self) -> &str {
        "WS"
    }

    /// The forward hop's dial — the arg is the exit-node `host:port`, which
    /// this backend already knows; it opens the node socket itself.
    fn dial(&self, _target: &str) -> io::Result<Box<dyn Stream>> {
        let tcp =
            crate::chain_proxy::connect_gated(self.dial.host(), self.dial.port(), self.exempt)?;
        self.ws_leg(Box::new(crate::io_util::TcpStreamBox::new(tcp)))
    }

    /// A chained transport under the WS leg — TLS terminates the node over
    /// it first when `usingTLS`, exactly the `initWithBackend:usingTLS:`
    /// socket arming.
    fn dial_over(&self, transport: Box<dyn Stream>, _target: &str) -> io::Result<Box<dyn Stream>> {
        self.ws_leg(transport)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn partial_frame_write_accepts_payload_once_and_keeps_its_tail() {
        use std::sync::atomic::{AtomicBool, Ordering};
        struct Choked {
            wire: Arc<Mutex<Vec<u8>>>,
            blocked: Arc<AtomicBool>,
            first: bool,
        }
        impl Read for Choked {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for Choked {
            fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
                let n = if self.first {
                    self.first = false;
                    buf.len().min(3)
                } else if self.blocked.load(Ordering::Acquire) {
                    return Err(io::ErrorKind::WouldBlock.into());
                } else {
                    buf.len()
                };
                self.wire.lock().unwrap().extend_from_slice(&buf[..n]);
                Ok(n)
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for Choked {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
        }
        let wire = Arc::new(Mutex::new(Vec::new()));
        let blocked = Arc::new(AtomicBool::new(true));
        let mut stream = WsStream {
            io: Arc::new(Mutex::new(Box::new(Choked {
                wire: wire.clone(),
                blocked: blocked.clone(),
                first: true,
            }))),
            w: Arc::new(Mutex::new(WsWrite {
                out: Vec::new(),
                out_off: 0,
                close_sent: false,
            })),
            r: Arc::new(Mutex::new(WsRead {
                wire: Vec::new(),
                wire_off: 0,
                plain: Vec::new(),
                poff: 0,
                parse: Parse::new(),
                errored: false,
            })),
        };
        let payload: Vec<u8> = (0..4096).map(|i| (i * 31) as u8).collect();
        assert_eq!(stream.write(&payload).unwrap(), payload.len());
        assert!(stream.wants_write());
        assert_eq!(
            stream.write(b"tail").unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        blocked.store(false, Ordering::Release);
        stream.flush().unwrap();
        assert!(!stream.wants_write());
        assert_eq!(stream.write(b"tail").unwrap(), 4);
        stream.flush().unwrap();
        let wire = wire.lock().unwrap();
        // Independent RFC6455 decoding: one extended-length masked frame,
        // followed by one short frame. No retried/duplicated payload appears.
        assert_eq!(&wire[..2], &[0x82, 0xfe]);
        let n = u16::from_be_bytes([wire[2], wire[3]]) as usize;
        assert_eq!(n, payload.len());
        let decoded: Vec<u8> = wire[8..8 + n]
            .iter()
            .enumerate()
            .map(|(i, b)| b ^ wire[4 + i % 4])
            .collect();
        assert_eq!(decoded, payload);
        let second = &wire[8 + n..];
        assert_eq!(&second[..2], &[0x82, 0x84]);
        assert_eq!(second.len(), 10);
        let decoded: Vec<u8> = second[6..]
            .iter()
            .enumerate()
            .map(|(i, b)| b ^ second[2 + i % 4])
            .collect();
        assert_eq!(decoded, b"tail");
    }
    use std::net::TcpListener;
    use std::thread;

    /// `websocketBinaryFrame:` — FIN|opcode 2, masked, minimal length form.
    #[test]
    fn binary_frame_is_masked_with_minimal_length() {
        let f = frame(2, b"hi");
        assert_eq!(f[0], 0x82);
        assert_eq!(f[1] & 0x80, 0x80);
        assert_eq!(f[1] & 0x7F, 2);
        let mask = &f[2..6];
        assert_eq!(f[6], b'h' ^ mask[0]);
        assert_eq!(f[7], b'i' ^ mask[1]);
        assert_eq!(f.len(), 8);

        // 126 boundary → u16 ext; 65536 → u64 ext.
        let f = frame(2, &vec![0u8; 126]);
        assert_eq!(f[1], 0xFE);
        assert_eq!(u16::from_be_bytes([f[2], f[3]]), 126);
        assert_eq!(f.len(), 4 + 4 + 126);
        let f = frame(2, &vec![0u8; 0x10000]);
        assert_eq!(f[1], 0xFF);
        assert_eq!(u64::from_be_bytes(f[2..10].try_into().unwrap()), 0x10000);
        assert_eq!(f.len(), 10 + 4 + 0x10000);
    }

    /// `websocketWriteMessageType:code:` — ping/pong len-0, close carries the
    /// masked 2-byte code.
    #[test]
    fn control_frames_match_the_author_shape() {
        let f = control_frame(9, 0);
        assert_eq!(f[0], 0x89);
        assert_eq!(f[1], 0x80);
        assert_eq!(f.len(), 6);
        let f = control_frame(8, 1000);
        assert_eq!(f[0], 0x88);
        assert_eq!(f[1], 0x82);
        assert_eq!(f.len(), 8);
        let mask = &f[2..6];
        let code = u16::from_be_bytes([f[6] ^ mask[0], f[7] ^ mask[1]]);
        assert_eq!(code, 1000);
    }

    /// The strict parser: every documented rejection plus fragmentation,
    /// masking, and the close-code extraction.
    #[test]
    fn parse_state_machine_holds_the_contract() {
        let mut p = Parse::new();
        let mut plain = Vec::new();
        // Unmasked text frame "hi".
        let (n, ping) = p.feed(&[0x81, 2, b'h', b'i'], &mut plain).unwrap();
        assert_eq!((n, ping), (4, false));
        assert_eq!(plain, b"hi");

        // Masked binary frame split across feeds.
        let mut p = Parse::new();
        let mut plain = Vec::new();
        let wire = [
            0x82,
            0x83,
            0xAA,
            0xBB,
            0xCC,
            0xDD,
            b'a' ^ 0xAA,
            b'b' ^ 0xBB,
            b'c' ^ 0xCC,
        ];
        let (n, _) = p.feed(&wire[..4], &mut plain).unwrap();
        assert_eq!(n, 4);
        assert!(plain.is_empty());
        let (n, _) = p.feed(&wire[4..], &mut plain).unwrap();
        assert_eq!(n, 5);
        assert_eq!(plain, b"abc");

        // Two frames in one feed; ping flags the auto-pong.
        let mut p = Parse::new();
        let mut plain = Vec::new();
        let (n, ping) = p.feed(&[0x89, 0x00, 0x82, 0x01, b'z'], &mut plain).unwrap();
        assert_eq!((n, ping), (5, true));
        assert_eq!(plain, b"z");

        // Close frame with an explicit code → closed + code kept.
        let mut p = Parse::new();
        let mut plain = Vec::new();
        p.feed(&[0x88, 0x02, 0x03, 0xE8], &mut plain).unwrap();
        assert!(p.closed);
        assert_eq!(p.close_code, 1000);

        // Fragmented message: 0x01 + 0x80 continuation.
        let mut p = Parse::new();
        let mut plain = Vec::new();
        p.feed(&[0x01, 0x02, b'a', b'b'], &mut plain).unwrap();
        assert!(p.frag);
        p.feed(&[0x80, 0x02, b'c', b'd'], &mut plain).unwrap();
        assert_eq!(plain, b"abcd");

        // Rejections, in the author's order.
        for (wire, want) in [
            (&[0xC2u8, 0x00][..], "Rsv"),             // RSV1 set
            (&[0x83, 0x00][..], "Opcode"),            // opcode 3
            (&[0x8B, 0x00][..], "Opcode"),            // opcode 11
            (&[0x08, 0x00][..], "FragmentedControl"), // fragmented close
            (&[0x80, 0x00][..], "StrayContinuation"), // continuation cold
            (&[0x88, 0x7E][..], "ControlTooBig"),     // control len 126
            // 16-bit ext len that fits in 7 bits → non-minimal.
            (&[0x82, 0x7E, 0x00, 0x7D][..], "NonMinimal"),
            // 64-bit ext len with zero high bytes → non-minimal.
            (
                &[0x82, 0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF][..],
                "NonMinimal",
            ),
        ] {
            let mut p = Parse::new();
            let mut plain = Vec::new();
            let err = format!("{:?}", p.feed(wire, &mut plain).err().unwrap());
            assert_eq!(err, want, "wire {wire:?}");
        }
    }

    /// The handshake request: path, Host rules, upgrade block order, and the
    /// browserUserAgent fallback — `websocketWriteHandshakeWithString:`.
    #[test]
    fn handshake_request_matches_the_author_layout() {
        let mut cfg = Cfg {
            host: "cdn.test".into(),
            port: 443,
            tls: true,
            skip_port: false,
            headers: vec![("X-A".into(), "1".into())],
            early: EarlyData {
                path: "/chat".into(),
                via: 0,
                name: String::new(),
                length: 0,
                data: String::new(),
            },
        };
        let got = String::from_utf8(request(&cfg, None)).unwrap();
        assert!(
            got.starts_with("GET /chat HTTP/1.1\r\nHost: cdn.test\r\n"),
            "{got}"
        );
        assert!(got.contains("X-A: 1\r\n"), "{got}");
        assert!(
            got.contains("User-Agent: Mozilla/5.0 (iPhone; CPU iPhone OS"),
            "{got}"
        );
        let order = [
            "User-Agent:",
            "Connection: Upgrade",
            "Sec-WebSocket-Key:",
            "Sec-WebSocket-Version: 13",
            "Upgrade: websocket",
        ];
        let mut at = 0;
        for needle in order {
            let pos = got
                .find(needle)
                .unwrap_or_else(|| panic!("{needle} missing: {got}"));
            assert!(pos > at, "{needle} out of order: {got}");
            at = pos;
        }
        // A dict UA suppresses the fallback; port appends off-default.
        cfg.headers.push(("User-Agent".into(), "mine".into()));
        cfg.port = 8443;
        let got = String::from_utf8(request(&cfg, None)).unwrap();
        assert!(got.contains("User-Agent: mine\r\n"), "{got}");
        assert!(!got.contains("Mozilla/5.0"), "{got}");
        assert!(got.contains("Host: cdn.test:8443\r\n"), "{got}");
        // Early data via modes.
        cfg.early.via = 1;
        cfg.early.data = "dGVzdA".into();
        let got = String::from_utf8(request(&cfg, Some("dGVzdA"))).unwrap();
        assert!(got.starts_with("GET /chatdGVzdA HTTP/1.1\r\n"), "{got}");
        cfg.early.via = 2;
        let got = String::from_utf8(request(&cfg, Some("dGVzdA"))).unwrap();
        assert!(got.contains("Sec-WebSocket-Protocol: dGVzdA\r\n"), "{got}");
        assert!(got.starts_with("GET /chat HTTP/1.1\r\n"), "{got}");
        cfg.early.name = "X-Ed".into();
        let got = String::from_utf8(request(&cfg, Some("dGVzdA"))).unwrap();
        assert!(got.contains("X-Ed: dGVzdA\r\n"), "{got}");
        assert!(!got.contains("Sec-WebSocket-Protocol"), "{got}");
    }

    /// A live loopback: the upgrade handshake, then masked client frames out
    /// and unmasked server frames in — the whole `DLWWSBackend` data path.
    #[test]
    fn loopback_round_trips_through_frames() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let server = thread::spawn(move || {
            let (mut c, _) = listener.accept().unwrap();
            let mut req = Vec::new();
            let mut tmp = [0u8; 1024];
            while !req.windows(4).any(|w| w == b"\r\n\r\n") {
                let n = c.read(&mut tmp).unwrap();
                req.extend_from_slice(&tmp[..n]);
            }
            let req_str = String::from_utf8_lossy(&req);
            assert!(req_str.starts_with("GET / HTTP/1.1\r\n"), "{req_str}");
            assert!(req_str.contains("Upgrade: websocket\r\n"), "{req_str}");
            c.write_all(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n")
                .unwrap();
            // One masked client frame must arrive; echo it back unmasked.
            let mut hdr = [0u8; 2];
            std::io::Read::read_exact(&mut c, &mut hdr).unwrap();
            assert_eq!(hdr[0], 0x82, "binary+FIN");
            assert_eq!(hdr[1] & 0x80, 0x80, "client frames are masked");
            let len = (hdr[1] & 0x7F) as usize;
            let mut mask = [0u8; 4];
            std::io::Read::read_exact(&mut c, &mut mask).unwrap();
            let mut pay = vec![0u8; len];
            std::io::Read::read_exact(&mut c, &mut pay).unwrap();
            for (i, b) in pay.iter_mut().enumerate() {
                *b ^= mask[i & 3];
            }
            assert_eq!(&pay, b"hello-ws");
            // Reply: unmasked binary frame + a close after it.
            let mut out = vec![0x82, len as u8];
            out.extend_from_slice(&pay);
            c.write_all(&out).unwrap();
            c.write_all(&[0x88, 0x02, 0x03, 0xE8]).unwrap();
        });

        let tcp = std::net::TcpStream::connect(("127.0.0.1", port)).unwrap();
        let mut ws = WsStream::over(
            Box::new(crate::io_util::TcpStreamBox::new(tcp)),
            &Cfg {
                host: "127.0.0.1".into(),
                port,
                tls: false,
                skip_port: false,
                headers: vec![],
                early: EarlyData {
                    path: "/".into(),
                    via: 0,
                    name: String::new(),
                    length: 0,
                    data: String::new(),
                },
            },
            None,
        )
        .expect("handshake");
        ws.write_all(b"hello-ws").unwrap();
        ws.flush().unwrap();
        let mut buf = [0u8; 64];
        let n = ws.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"hello-ws");
        // The close frame ends the stream.
        assert_eq!(ws.read(&mut buf).unwrap(), 0);
        server.join().unwrap();
    }

    /// `websocketWriteHandshakeWithString:` picks the 443 default when
    /// `usingTLS || supportsBackendTLS` — a backend-TLS type (Trojan) with
    /// `tls` unset still lands on the TLS default, a plain SS node does not.
    #[test]
    fn host_port_default_reads_supports_backend_tls() {
        let mut srv = Server::default();
        srv.kind = "Trojan".into();
        srv.host = "cdn.test".into();
        assert!(Cfg::for_server(&srv, false).tls);
        srv.kind = "SS".into();
        assert!(!Cfg::for_server(&srv, false).tls);
    }

    /// `parseEarlyDataPath:` — the `ed=` token matrix: separator picks the
    /// channel, `,Name` overrides the header, the token leaves the path.
    #[test]
    fn early_data_path_parses_the_author_grammar() {
        let e = parse_early_data_path("/ws?ed=2048");
        assert_eq!(
            (e.path.as_str(), e.via, e.length, e.name.as_str()),
            ("/ws", 2, 2048, "")
        );

        let e = parse_early_data_path("/ws?ed=100,x-early");
        assert_eq!(
            (e.path.as_str(), e.via, e.length, e.name.as_str()),
            ("/ws", 2, 100, "x-early")
        );

        // `#` selects the path-append channel.
        let e = parse_early_data_path("/ws#ed=77");
        assert_eq!((e.path.as_str(), e.via, e.length), ("/ws", 1, 77));

        // The `&` channel mid-query: token leaves, other params survive.
        let e = parse_early_data_path("/p?a=1&ed=5&b=2");
        assert_eq!((e.path.as_str(), e.via, e.length), ("/p?a=1&b=2", 2, 5));

        // `?`/`#` stay when a further param follows.
        let e = parse_early_data_path("/p?ed=5&b=2");
        assert_eq!((e.path.as_str(), e.via, e.length), ("/p?b=2", 2, 5));

        // `ed=` without a separator is path text, not a token.
        let e = parse_early_data_path("/xed=5");
        assert_eq!((e.path.as_str(), e.via), ("/xed=5", 0));

        // A non-`/` path gets prefixed before parsing; empty becomes `/`.
        let e = parse_early_data_path("abc");
        assert_eq!((e.path.as_str(), e.via), ("/abc", 0));
        assert_eq!(parse_early_data_path("").path, "/");

        // `ed=` mid-query at the end: separator leaves with the token.
        let e = parse_early_data_path("/p?a=1&ed=9");
        assert_eq!((e.path.as_str(), e.via, e.length), ("/p?a=1", 2, 9));

        // NSString intValue: a non-numeric token is 0, sign/digit rules hold.
        let e = parse_early_data_path("/w?ed=abc");
        assert_eq!(e.length, 0);
        let e = parse_early_data_path("/w?ed=-5");
        assert_eq!(e.length, 0);
        let e = parse_early_data_path("/w?ed=+12x");
        assert_eq!(e.length, 12);
    }

    /// `Cfg::for_plugin` — the `asPlugin` arm sources host, headers and the
    /// early-data path from `pluginParam`, defaulting the host to
    /// `cloudfront.com` and skipping the Host port per the rule default.
    #[test]
    fn plugin_cfg_reads_pluginparam_not_obfs() {
        let mut srv = Server {
            host: "node.test".into(),
            port: 8443,
            obfs_param: r#"{"host":"obfs.test","headers":{"X-Obfs":"no"}}"#.into(),
            path: "/obfs".into(),
            ..Server::default()
        };
        // Empty pluginParam → cloudfront default, bare host despite :8443.
        let cfg = Cfg::for_plugin(&srv, false);
        let got = String::from_utf8(request(&cfg, None)).unwrap();
        assert!(got.contains("Host: cloudfront.com\r\n"), "{got}");
        assert!(got.starts_with("GET / HTTP/1.1\r\n"), "{got}");

        srv.plugin_param = r#"{"host":"cdn.gost.test","path":"/ws?ed=2048",
            "headers":{"X-Plugin":"yes"}}"#
            .replace('\n', "")
            .replace("    ", "");
        let cfg = Cfg::for_plugin(&srv, true);
        assert_eq!(cfg.host, "cdn.gost.test");
        assert_eq!(cfg.early.path, "/ws");
        assert_eq!(cfg.early.via, 2);
        assert_eq!(cfg.early.length, 2048);
        assert_eq!(cfg.headers, vec![("X-Plugin".into(), "yes".into())]);
        assert!(cfg.skip_port);
        let got = String::from_utf8(request(&cfg, None)).unwrap();
        assert!(got.starts_with("GET /ws HTTP/1.1\r\n"), "{got}");
        assert!(got.contains("Host: cdn.gost.test\r\n"), "{got}");
        assert!(got.contains("X-Plugin: yes\r\n"), "{got}");
    }

    /// `WsPluginBackend::dial_over` — TCP (from a forward hop) → the plugin
    /// upgrade → framed transport, the `websocketChainWithBackend` order.
    #[test]
    fn plugin_backend_dial_over_handshakes_and_frames() {
        use super::super::Backend;
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let server = thread::spawn(move || {
            let (mut c, _) = listener.accept().unwrap();
            let mut req = Vec::new();
            let mut tmp = [0u8; 1024];
            while !req.windows(4).any(|w| w == b"\r\n\r\n") {
                let n = c.read(&mut tmp).unwrap();
                req.extend_from_slice(&tmp[..n]);
            }
            let req_str = String::from_utf8_lossy(&req);
            // Plugin-mode request: pluginParam host + path + headers.
            assert!(req_str.starts_with("GET /gost HTTP/1.1\r\n"), "{req_str}");
            assert!(req_str.contains("Host: cdn.plugin.test\r\n"), "{req_str}");
            assert!(req_str.contains("X-Plugin: yes\r\n"), "{req_str}");
            assert!(req_str.contains("Upgrade: websocket\r\n"), "{req_str}");
            c.write_all(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n")
                .unwrap();
            // One masked binary frame out, echo unmasked back.
            let mut hdr = [0u8; 2];
            std::io::Read::read_exact(&mut c, &mut hdr).unwrap();
            assert_eq!(hdr[0], 0x82);
            assert_eq!(hdr[1] & 0x80, 0x80);
            let len = (hdr[1] & 0x7F) as usize;
            let mut mask = [0u8; 4];
            std::io::Read::read_exact(&mut c, &mut mask).unwrap();
            let mut pay = vec![0u8; len];
            std::io::Read::read_exact(&mut c, &mut pay).unwrap();
            for (i, b) in pay.iter_mut().enumerate() {
                *b ^= mask[i & 3];
            }
            assert_eq!(&pay, b"probe");
            c.write_all(&[0x82, len as u8]).unwrap();
            c.write_all(&pay).unwrap();
        });

        let srv = Server {
            host: "node.test".into(),
            port,
            plugin: "gost".into(),
            plugin_param: r#"{"route":"ws","host":"cdn.plugin.test",
                "path":"/gost","headers":{"X-Plugin":"yes"}}"#
                .replace('\n', "")
                .replace("    ", ""),
            ..Server::default()
        };
        let b = WsPluginBackend::new(&srv, false);
        let tcp = std::net::TcpStream::connect(("127.0.0.1", port)).unwrap();
        let mut io = b
            .dial_over(Box::new(crate::io_util::TcpStreamBox::new(tcp)), "a:1")
            .expect("plugin ws handshake");
        io.write_all(b"probe").unwrap();
        io.flush().unwrap();
        let mut buf = [0u8; 32];
        let n = io.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"probe");
        server.join().unwrap();
    }
}
