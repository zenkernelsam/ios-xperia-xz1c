//! `DLWXHTTPSession` + `DLWXHTTP1Socket` — the HTTP/1 XHTTP transport
//! `obfs=xhttp` routes to (`-[DLWServer sessionClass]` →
//! `classRef_DLWXHTTPSession`). One `Xhttp1Socket` per member connection:
//! a TCP/TLS upload conn plus (except `stream-one`) a second download
//! conn. The member speaks its own protocol as opaque payload — for
//! VMess/VLESS the whole per-conn head and body ride inside sequenced
//! requests or the chunked stream, exactly like the h2 mux members.
//!
//! Wire contract recovered from the binary (see
//! `core/artifacts/xhttp_h1_contract.md` for the full evidence chain):
//!
//!   - `DLWXHTTPConfig initWithServer:` (0x10014534c): host =
//!     `obfsHost|peer|host`, httpVersion from TLS+ALPN+rawPublicKey, mode
//!     0/1/2 = packet-up/stream-up/stream-one (mode 0 forces
//!     `noGRPCHeader`).
//!   - `requestWithMethod:sessionId:sequence:body:grpcHeader:`
//!     (0x100034790): path copy → `applyMeta` (obfs-mode placement
//!     dispatch, else `/`-separated path append) → configured `query`
//!     merge → `applyUplinkPayload` (packet-up only; body/header/cookie)
//!     → `applyPadding` (default `Referer: https://host/path?x_padding=…`)
//!     → `accept-encoding: identity`, browser UA, grpc content-type.
//!   - `http1HeaderDataForRequest:` (0x100034e50): `{M} {path} HTTP/1.1`,
//!     `Host`, `Content-Length`?, `Transfer-Encoding: chunked`?,
//!     `Connection`?, headers, CRLF.
//!   - `DLWXHTTP1Socket start` (0x1000c7484): upload conn (5s) + download
//!     conn (5s, `downloadAddress|session.address`); stream-one writes the
//!     chunked POST header on upload, other modes GET on download
//!     (`Host: downloadAuthority`, `Connection: close`); handshake fires
//!     when both conns are up (stream-one: the single conn).
//!   - Writes are paced at `scMinPostsIntervalMs` (default 30) via a
//!     queue + timer (`writeData:` 0x1000c8b0c / `maybeDequeueWrite`
//!     0x1000c870c); packet-up splits bodies at `scMaxEachPostBytes`.
//!   - Inbound: llhttp response parse on the download conn (the upload
//!     conn's POST responses are drained and discarded); body bytes go to
//!     the member; parse failure → `closeWithReason "http response parse
//!     error"` killing the session.
//!   - Disconnect: download conn death → member disconnect; upload conn
//!     death only detaches upload (stream-one: any conn death kills the
//!     member).

pub(crate) mod send;

use crate::backend::Server;
use crate::io_util::{Stream, TcpStreamBox};
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex};
use std::time::{Duration, Instant};

/// `+[NSURLSession browserUserAgent]` — the same string `h2mux` sends.
const USER_AGENT: &str = "Mozilla/5.0 (iPhone; CPU iPhone OS 18_7_0 like Mac OS X) \
     AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.7 Mobile/15E148 Safari/604.1";

/// XHTTP directly inherits `DLWMuxSession`'s unlimited reuse default:
/// the first u64 at 0x10055f460 is UINT64_MAX (init 0x1000bb694).
/// XHTTP init 0x10005bd88 does not apply the ordinary HTTP class's
/// `arc4random_uniform(16) + 16` override.
const MAX_REUSE_TIMES: u64 = u64::MAX;
/// The adjacent u64 at 0x10055f468; `resumeIdleTimer` uses seconds.
const IDLE_TIMEOUT: Duration = Duration::from_secs(10);

/// `-[DLWChainSocket connectToAddress:server:withTimeout:error:]` —
/// `withTimeout:5.0` in `start`.
const CONNECT_TIMEOUT: Duration = Duration::from_secs(5);

/// `readDataWithTimeout:…maxLength:4096` — the socket read window.
const READ_BUF: usize = 4096;

// ---------------------------------------------------------------------------
// `DLWXHTTPRangeConfig` — `[from, to]` inclusive; `rand` samples uniformly.
// ---------------------------------------------------------------------------

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub(crate) struct RangeCfg {
    from: u32,
    to: u32,
}

impl RangeCfg {
    pub(crate) fn upper_bound(&self) -> u32 {
        self.from.max(self.to)
    }
    const fn new(from: u32, to: u32) -> Self {
        // `rangeWithFrom:to:` swaps a reversed pair (0x100144c5c).
        if from <= to {
            RangeCfg { from, to }
        } else {
            RangeCfg { from: to, to: from }
        }
    }

    /// `-[DLWXHTTPRangeConfig rand]` — `from + arc4random_uniform(to-from+1)`.
    pub(crate) fn rand(&self) -> u32 {
        let span = self.to - self.from;
        if span == 0 {
            return self.from;
        }
        self.from + getrandom::u32().unwrap_or(0) % (span + 1)
    }

    /// `rangeWithValue:defaultFrom:to:` (0x100144cb4): a number → [n,n];
    /// `"a-b"` → [a,b]; `"n"` → [n,n]; anything else → the default range.
    fn parse(v: Option<&serde_json::Value>, dflt: RangeCfg) -> RangeCfg {
        match v {
            Some(serde_json::Value::Number(n)) => n
                .as_u64()
                .map(|x| {
                    RangeCfg::new(x.min(u32::MAX as u64) as u32, x.min(u32::MAX as u64) as u32)
                })
                .unwrap_or(dflt),
            Some(serde_json::Value::String(s)) => {
                let s = s.trim();
                if s.is_empty() {
                    return dflt;
                }
                let parts: Vec<&str> = s.split('-').collect();
                if parts.len() == 2 {
                    let a = parts[0].trim().parse::<i64>().unwrap_or(0).max(0) as u32;
                    let b = parts[1].trim().parse::<i64>().unwrap_or(0).max(0) as u32;
                    RangeCfg::new(a, b)
                } else {
                    let n = s.parse::<i64>().unwrap_or(0).max(0) as u32;
                    RangeCfg::new(n, n)
                }
            }
            _ => dflt,
        }
    }
}

// ---------------------------------------------------------------------------
// `DLWXHTTPXmuxConfig` — per-socket transport reuse limits (h2/h3 sockets
// sample them; h1 sockets sample `scMinPostsIntervalMs` only).
// ---------------------------------------------------------------------------

#[derive(Clone, Debug)]
pub(crate) struct XmuxCfg {
    pub max_concurrency: RangeCfg,
    pub max_connections: RangeCfg,
    pub c_max_reuse_times: RangeCfg,
    pub h_max_request_times: RangeCfg,
    pub h_max_reusable_secs: RangeCfg,
    pub h_keep_alive_period: u64,
}

impl Default for XmuxCfg {
    /// `init` (0x100144f8c).
    fn default() -> Self {
        XmuxCfg {
            max_concurrency: RangeCfg::new(16, 32),
            max_connections: RangeCfg::new(0, 0),
            c_max_reuse_times: RangeCfg::new(0, 0),
            h_max_request_times: RangeCfg::new(600, 900),
            h_max_reusable_secs: RangeCfg::new(1800, 3000),
            h_keep_alive_period: 45,
        }
    }
}

// ---------------------------------------------------------------------------
// `DLWXHTTPConfig`
// ---------------------------------------------------------------------------

/// `mode` values — `isPacketUp`/`isStreamUp`/`isStreamOne` (0x1001479ac…).
pub(crate) const MODE_PACKET_UP: u8 = 0;
pub(crate) const MODE_STREAM_UP: u8 = 1;
pub(crate) const MODE_STREAM_ONE: u8 = 2;

/// The config object — `init` defaults plus `initWithServer:`'s
/// host/version/mode derivation and the `parseOptions`/`parseHeaders`/
/// `parsePath` normalization.
#[derive(Clone, Debug)]
pub(crate) struct XhttpConfig {
    pub host: String,
    pub port: u16,
    pub http_version: u8,
    pub mode: u8,
    pub mode_string: String,

    pub x_padding_bytes: RangeCfg,
    pub x_padding_obfs_mode: bool,
    pub x_padding_key: String,
    pub x_padding_header: String,
    pub x_padding_placement: String,
    pub x_padding_method: String,

    pub uplink_http_method: String,
    pub session_placement: String,
    pub session_key: String,
    pub session_table: String,
    pub session_length: RangeCfg,
    pub seq_placement: String,
    pub seq_key: String,

    pub uplink_data_placement: String,
    pub uplink_data_key: String,
    pub uplink_chunk_size: RangeCfg,

    pub no_grpc_header: bool,
    pub sc_max_each_post_bytes: RangeCfg,
    pub sc_min_posts_interval_ms: RangeCfg,
    pub xmux: XmuxCfg,

    pub download_target_host: String,
    pub download_target_port: u16,
    pub download_server_name: String,
    pub download_http_host: String,

    pub headers: Vec<(Vec<u8>, Vec<u8>)>,
    pub has_user_agent: bool,
    pub path: String,
    pub query: String,
}

impl XhttpConfig {
    /// `-[DLWXHTTPConfig init]` (0x100145148).
    fn defaults() -> Self {
        XhttpConfig {
            host: String::new(),
            port: 0,
            http_version: 1,
            mode: MODE_PACKET_UP,
            mode_string: "packet-up".into(),
            x_padding_bytes: RangeCfg::new(100, 1000),
            x_padding_obfs_mode: false,
            x_padding_key: "x_padding".into(),
            x_padding_header: "X-Padding".into(),
            x_padding_placement: "queryInHeader".into(),
            x_padding_method: "repeat-x".into(),
            uplink_http_method: "POST".into(),
            session_placement: "path".into(),
            session_key: String::new(),
            session_table: String::new(),
            session_length: RangeCfg::new(16, 32),
            seq_placement: "path".into(),
            seq_key: String::new(),
            uplink_data_placement: "auto".into(),
            // init leaves this empty — `parseOptions`'s tail fills it:
            // `x_data` for cookie placement, `X-Data` otherwise.
            uplink_data_key: String::new(),
            uplink_chunk_size: RangeCfg::new(0, 0),
            no_grpc_header: false,
            sc_max_each_post_bytes: RangeCfg::new(1_000_000, 1_000_000),
            sc_min_posts_interval_ms: RangeCfg::new(30, 30),
            xmux: XmuxCfg::default(),
            download_target_host: String::new(),
            download_target_port: 0,
            download_server_name: String::new(),
            download_http_host: String::new(),
            headers: Vec::new(),
            has_user_agent: false,
            path: "/".into(),
            query: String::new(),
        }
    }

    /// `initWithServer:` (0x10014534c) — the `Server` fields stand in for
    /// `DLWServer` (`obfs_param` JSON carries `options`/`headers`/`host`
    /// like `DLWServerObfsParameters`).
    pub fn from_server(srv: &Server) -> io::Result<XhttpConfig> {
        let mut c = XhttpConfig::defaults();
        let obfs_host = obfs_param_get(srv, "host");
        c.host = if !obfs_host.is_empty() {
            obfs_host
        } else if !srv.peer.is_empty() {
            srv.peer.clone()
        } else {
            srv.host.clone()
        };
        c.port = srv.port;

        // `initWithServer:` httpVersion (0x10014534c:63-85): `tls` gates
        // the whole arm; inside it `alpns.count != 1 || alpns[0]=="h2"` →
        // 2, then `rawPublicKey.length != 0` → 2, `alpns[0]=="h3"` → 3,
        // else 1. The list is the `alpns` accessor (charset split), and
        // `rawPublicKey` is the decoded `publicKey` field — any non-empty
        // decode counts, not just a 32-byte REALITY key.
        let alpns = srv.alpns();
        let first = alpns.first().map(|a| a.as_slice());
        let raw_key = !raw_public_key(srv).is_empty();
        c.http_version = if srv.tls {
            if alpns.len() != 1 || first == Some(b"h2") {
                2
            } else if raw_key {
                2
            } else if first == Some(b"h3") {
                3
            } else {
                1
            }
        } else {
            1
        };

        // `-[DLWServer upgrade]`: when `mode` is empty and `reserved` holds
        // a mode string (`stream-one`/`stream-up`/`packet-up`) it is moved to
        // `mode`. A non-mode `reserved` just falls through to the default arm
        // either way, so reading it here is equivalent to the mutation.
        let mode_key = if srv.mode.is_empty() {
            srv.reserved.as_str()
        } else {
            srv.mode.as_str()
        };
        c.mode = match mode_key {
            "stream-one" => MODE_STREAM_ONE,
            "stream-up" => MODE_STREAM_UP,
            "packet-up" => MODE_PACKET_UP,
            _ => {
                if raw_key {
                    MODE_STREAM_UP
                } else {
                    MODE_PACKET_UP
                }
            }
        };
        c.mode_string = match c.mode {
            MODE_STREAM_ONE => "stream-one".into(),
            MODE_STREAM_UP => "stream-up".into(),
            _ => "packet-up".into(),
        };
        if c.mode == MODE_PACKET_UP {
            c.no_grpc_header = true;
        }
        if let Some(opts) = obfs_param_map(srv, "options") {
            c.parse_options(&opts);
        }
        if let Some(hdrs) = obfs_param_map(srv, "headers") {
            c.parse_headers(&hdrs);
        }
        c.parse_path(&srv.path);
        Ok(c)
    }

    pub fn is_packet_up(&self) -> bool {
        self.mode == MODE_PACKET_UP
    }
    pub fn is_stream_up(&self) -> bool {
        self.mode == MODE_STREAM_UP
    }
    pub fn is_stream_one(&self) -> bool {
        self.mode == MODE_STREAM_ONE
    }

    /// `parseOptions:` (0x100146130) — per-key parsers plus the
    /// normalization tail.
    fn parse_options(&mut self, o: &serde_json::Map<String, serde_json::Value>) {
        let enum_set = |k: &str, allowed: &[&str], cur: &str| -> String {
            match o.get(k).and_then(|v| v.as_str()) {
                Some(s) if allowed.contains(&s) => s.to_string(),
                _ => cur.to_string(),
            }
        };
        let str_val = |k: &str, cur: &str| -> String {
            o.get(k)
                .and_then(|v| v.as_str().map(str::to_string))
                .unwrap_or_else(|| cur.to_string())
        };
        let bool_val = |k: &str, cur: bool| -> bool {
            match o.get(k) {
                Some(serde_json::Value::Bool(b)) => *b,
                Some(serde_json::Value::Number(n)) => n.as_i64().unwrap_or(0) != 0,
                Some(serde_json::Value::String(s)) => {
                    matches!(s.as_str(), "1" | "true" | "TRUE" | "yes" | "YES")
                }
                _ => cur,
            }
        };
        let int_val = |k: &str, cur: u64| -> u64 {
            match o.get(k) {
                Some(serde_json::Value::Number(n)) => n.as_i64().unwrap_or(0).max(0) as u64,
                Some(serde_json::Value::String(s)) => {
                    s.trim().parse::<i64>().unwrap_or(0).max(0) as u64
                }
                _ => cur,
            }
        };

        self.x_padding_bytes = RangeCfg::parse(o.get("xPaddingBytes"), self.x_padding_bytes);
        // `if from == 0 || to == 0 → restore default` — the init-time
        // guard in parseOptions (LABEL_8 reads the *previous* range when
        // the parsed one degenerates to zeros... the binary re-sets a
        // fresh range(from,to) only when both ends are non-zero).
        if self.x_padding_bytes.from == 0 || self.x_padding_bytes.to == 0 {
            self.x_padding_bytes = RangeCfg::new(100, 1000);
        }
        self.x_padding_obfs_mode = bool_val("xPaddingObfsMode", self.x_padding_obfs_mode);
        self.x_padding_key = str_val("xPaddingKey", &self.x_padding_key);
        self.x_padding_header = str_val("xPaddingHeader", &self.x_padding_header);
        self.x_padding_placement = enum_set(
            "xPaddingPlacement",
            &["cookie", "header", "query", "queryInHeader"],
            &self.x_padding_placement,
        );
        self.x_padding_method = enum_set(
            "xPaddingMethod",
            &["repeat-x", "tokenish"],
            &self.x_padding_method,
        );
        let m = str_val("uplinkHTTPMethod", &self.uplink_http_method);
        if m != self.uplink_http_method {
            self.uplink_http_method = m.to_uppercase();
        }
        self.session_placement = enum_set(
            "sessionPlacement",
            &["path", "cookie", "header", "query"],
            &self.session_placement,
        );
        self.session_key = str_val("sessionKey", &self.session_key);
        self.session_table = str_val("sessionTable", &self.session_table);
        self.session_length = RangeCfg::parse(o.get("sessionLength"), self.session_length);
        self.seq_placement = enum_set(
            "seqPlacement",
            &["path", "cookie", "header", "query"],
            &self.seq_placement,
        );
        self.seq_key = str_val("seqKey", &self.seq_key);
        self.uplink_data_placement = enum_set(
            "uplinkDataPlacement",
            &["auto", "body", "cookie", "header"],
            &self.uplink_data_placement,
        );
        self.uplink_data_key = str_val("uplinkDataKey", &self.uplink_data_key);
        self.uplink_chunk_size = RangeCfg::parse(o.get("uplinkChunkSize"), self.uplink_chunk_size);
        self.no_grpc_header = bool_val("noGRPCHeader", self.no_grpc_header);
        self.sc_max_each_post_bytes =
            RangeCfg::parse(o.get("scMaxEachPostBytes"), self.sc_max_each_post_bytes);
        self.sc_min_posts_interval_ms =
            RangeCfg::parse(o.get("scMinPostsIntervalMs"), self.sc_min_posts_interval_ms);
        self.xmux.max_concurrency =
            RangeCfg::parse(o.get("maxConcurrency"), self.xmux.max_concurrency);
        self.xmux.max_connections =
            RangeCfg::parse(o.get("maxConnections"), self.xmux.max_connections);
        self.xmux.c_max_reuse_times =
            RangeCfg::parse(o.get("cMaxReuseTimes"), self.xmux.c_max_reuse_times);
        self.xmux.h_max_request_times =
            RangeCfg::parse(o.get("hMaxRequestTimes"), self.xmux.h_max_request_times);
        self.xmux.h_max_reusable_secs =
            RangeCfg::parse(o.get("hMaxReusableSecs"), self.xmux.h_max_reusable_secs);
        self.xmux.h_keep_alive_period = int_val("hKeepAlivePeriod", self.xmux.h_keep_alive_period);

        if self.mode != MODE_STREAM_ONE {
            self.download_target_host = str_val("downloadTargetHost", &self.download_target_host);
            let p = int_val("downloadTargetPort", 0);
            self.download_target_port = if (1..=0xFFFF).contains(&p) {
                p as u16
            } else {
                0
            };
            self.download_server_name = str_val("downloadServerName", &self.download_server_name);
            self.download_http_host = str_val("downloadHTTPHost", &self.download_http_host);
        }

        // Normalization tail.
        if self.mode != MODE_PACKET_UP
            && matches!(self.uplink_data_placement.as_str(), "cookie" | "header")
        {
            self.uplink_data_placement = "auto".into();
        }
        if self.session_placement != "path" && self.session_key.is_empty() {
            self.session_key = if self.session_placement == "header" {
                "X-Session".into()
            } else {
                "x_session".into()
            };
        }
        if self.seq_placement != "path" && self.seq_key.is_empty() {
            self.seq_key = if self.seq_placement == "header" {
                "X-Seq".into()
            } else {
                "x_seq".into()
            };
        }
        if self.uplink_data_placement != "body" && self.uplink_data_key.is_empty() {
            self.uplink_data_key = if self.uplink_data_placement == "cookie" {
                "x_data".into()
            } else {
                "X-Data".into()
            };
        }
    }

    /// `parseHeaders:` (0x1001474a0) — reserved names skipped, surviving
    /// pairs kept in document order; any surviving non-`user-agent` name
    /// flips `hasUserAgent` (the binary's own gate).
    fn parse_headers(&mut self, h: &serde_json::Map<String, serde_json::Value>) {
        const RESERVED: [&str; 4] = ["accept-encoding", "referer", "host", "content-length"];
        let mut out = Vec::new();
        for (name, v) in h {
            let Some(value) = v.as_str() else { continue };
            if name.is_empty() || name.starts_with(':') {
                continue;
            }
            let lower = name.to_lowercase();
            if RESERVED.contains(&lower.as_str()) {
                continue;
            }
            if lower != "user-agent" {
                self.has_user_agent = true;
            }
            let stored = if self.http_version >= 2 {
                lower
            } else {
                name.clone()
            };
            out.push((stored.into_bytes(), value.as_bytes().to_vec()));
        }
        self.headers = out;
    }

    /// `parsePath:` (0x1001477c4) — split at the first `?` (query keeps
    /// the `?`), `/`-prefix the path, and `/`-suffix it when session or
    /// seq placement is `path`.
    fn parse_path(&mut self, raw: &str) {
        let (path, query) = match raw.find('?') {
            Some(i) => (&raw[..i], &raw[i..]),
            None => (raw, ""),
        };
        let mut path = path.to_string();
        if path.is_empty() || !path.starts_with('/') {
            path.insert(0, '/');
        }
        if (self.session_placement == "path" || self.seq_placement == "path")
            && !path.ends_with('/')
        {
            path.push('/');
        }
        self.path = path;
        self.query = query.to_string();
    }

    /// `-[DLWXHTTPConfig authority]` (0x1001479cc) — IPv6 hosts are
    /// bracketed and carry `:port` unless 0/443; other hosts pass through.
    pub fn authority(&self) -> String {
        if self.host.contains(':') && !self.host.contains('.') {
            if self.port != 0 && self.port != 443 {
                format!("[{}]:{}", self.host, self.port)
            } else {
                format!("[{}]", self.host)
            }
        } else {
            self.host.clone()
        }
    }

    /// `downloadAuthority` (0x10014745c) — `downloadHTTPHost` wins.
    pub fn download_authority(&self) -> String {
        if !self.download_http_host.is_empty() {
            self.download_http_host.clone()
        } else {
            self.authority()
        }
    }

    /// `hasDownloadEndpoint` (0x100147408) — any `download*` knob set.
    pub fn has_download_endpoint(&self) -> bool {
        !self.download_target_host.is_empty()
            || self.download_target_port != 0
            || !self.download_server_name.is_empty()
            || !self.download_http_host.is_empty()
    }

    /// `isSafeSessionTable:` (0x100145b44) — every byte must be an
    /// RFC3986 unreserved character `[0-9A-Za-z._~-]` (multibyte UTF-8
    /// fails the byte-vs-char length check first).
    fn is_safe_session_table(t: &str) -> bool {
        !t.is_empty()
            && t.bytes()
                .all(|b| b.is_ascii_alphanumeric() || matches!(b, b'.' | b'_' | b'~' | b'-'))
    }

    /// `predefinedSessionTableForName:` — the dispatch_once dict at
    /// 0x100145A14.
    fn predefined_session_table(name: &str) -> Option<&'static str> {
        Some(match name {
            "ALPHABET" => "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
            "Alphabet" => "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",
            "BASE36" => "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ",
            "Base62" => "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",
            "HEX" => "0123456789ABCDEF",
            "alphabet" => "abcdefghijklmnopqrstuvwxyz",
            "base36" => "0123456789abcdefghijklmnopqrstuvwxyz",
            "hex" => "0123456789abcdef",
            "number" => "0123456789",
            _ => return None,
        })
    }

    /// `normalizedSessionTable` (0x100145d1c): empty/uuid pass through;
    /// named or literal tables must be safe AND have room —
    /// `Σ_{k=from..to} len^k >= 2147483650` (0x100145c08).
    fn normalized_session_table(&self) -> String {
        if self.session_table.is_empty() {
            return String::new();
        }
        if self.session_table == "uuid" {
            return "uuid".into();
        }
        let t = Self::predefined_session_table(&self.session_table)
            .map(str::to_string)
            .unwrap_or_else(|| self.session_table.clone());
        if !Self::is_safe_session_table(&t)
            || !Self::session_table_has_room(&t, self.session_length)
        {
            return String::new();
        }
        t
    }

    /// `sessionTable:hasEnoughRoomForLength:` — cumulative capacity across
    /// the whole length range must reach 2^31+2 (2147483650).
    fn session_table_has_room(table: &str, len: RangeCfg) -> bool {
        if table.is_empty() || len.from == 0 || len.to == 0 || len.to > 0x400 {
            return false;
        }
        let base = table.len() as f64;
        let (mut pow, mut acc) = (1.0f64, 0.0f64);
        for k in 1..=len.to {
            pow *= base;
            if k >= len.from {
                acc += pow;
                if acc >= 2_147_483_650.0 {
                    return true;
                }
            }
            if pow >= 2_147_483_650.0 {
                pow = 2_147_483_650.0;
            }
        }
        false
    }

    /// `randomHexSessionId` (0x100145e90) — 16 random bytes as 32
    /// lowercase hex chars.
    fn random_hex_session_id() -> String {
        let mut b = [0u8; 16];
        let _ = getrandom::fill(&mut b);
        b.iter().map(|x| format!("{x:02x}")).collect()
    }

    /// `generateSessionId` (0x100145fa4): no table → hex; `uuid` →
    /// uppercase UUID; else `sessionLength.rand` chars sampled from the
    /// table (rand outside 1..=1024 → hex fallback).
    pub fn generate_session_id(&self) -> String {
        let table = self.normalized_session_table();
        if table.is_empty() {
            return Self::random_hex_session_id();
        }
        if table == "uuid" {
            // NSUUID.UUIDString — version-4, uppercase, hyphenated.
            let mut b = [0u8; 16];
            let _ = getrandom::fill(&mut b);
            b[6] = (b[6] & 0x0f) | 0x40;
            b[8] = (b[8] & 0x3f) | 0x80;
            return format!(
                "{:02X}{:02X}{:02X}{:02X}-{:02X}{:02X}-{:02X}{:02X}-{:02X}{:02X}-{:02X}{:02X}{:02X}{:02X}{:02X}{:02X}",
                b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]
            );
        }
        let len = self.session_length.rand();
        if !(1..=1024).contains(&len) {
            return Self::random_hex_session_id();
        }
        let tb = table.as_bytes();
        let mut out = String::with_capacity(len as usize);
        for _ in 0..len {
            let i = getrandom::u32().unwrap_or(0) as usize % tb.len();
            out.push(tb[i] as char);
        }
        if out.is_empty() {
            Self::random_hex_session_id()
        } else {
            out
        }
    }
}

/// One string value out of the `obfs-param` JSON dict — same helper
/// `h2mux` uses for `host`.
fn obfs_param_get(srv: &Server, key: &str) -> String {
    if srv.obfs_param.is_empty() {
        return String::new();
    }
    // `initWithString:obfs:` — a non-`{...}` value IS the host.
    if !srv.obfs_param.starts_with('{') {
        return if key == "host" {
            srv.obfs_param.clone()
        } else {
            String::new()
        };
    }
    serde_json::from_str::<serde_json::Value>(&srv.obfs_param)
        .ok()
        .and_then(|v| v.get(key)?.as_str().map(str::to_string))
        .unwrap_or_default()
}

/// A JSON object inside `obfs-param` (`options`/`headers`), tolerating
/// the legacy flat form where the whole dict is the headers map
/// (`treatsLegacyDictionaryAsHeadersForObfs:` covers `xhttp`).
fn obfs_param_map(srv: &Server, key: &str) -> Option<serde_json::Map<String, serde_json::Value>> {
    if srv.obfs_param.is_empty() {
        return None;
    }
    let v = serde_json::from_str::<serde_json::Value>(&srv.obfs_param).ok()?;
    let obj = v.as_object()?;
    if let Some(m) = obj.get(key).and_then(|x| x.as_object()) {
        return Some(m.clone());
    }
    if key == "headers" && !obj.contains_key("options") && !obj.contains_key("headers") {
        // Legacy flat dict → headers.
        return Some(obj.clone());
    }
    None
}

// ---------------------------------------------------------------------------
// Request construction — `-[DLWXHTTPSocket requestWithMethod:…]` helpers.
// ---------------------------------------------------------------------------

/// `DLWXHTTPRequest` — path + ordered header pairs + body storage.
pub(crate) struct XhttpRequest {
    pub path: String,
    pub headers: Vec<(Vec<u8>, Vec<u8>)>,
    pub body: Option<Vec<u8>>,
}

/// `urlEncodedString:` (0x100032fd4) — `stringByAddingPercentEncoding-
/// WithAllowedCharacters:` with `URLQueryAllowedCharacterSet` minus
/// `?&=#+;` (the dispatch_once at 0x100033058). RFC3986-query-safe bytes
/// pass through, everything else is percent-encoded uppercase.
fn url_encode(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for b in s.bytes() {
        if b.is_ascii_alphanumeric()
            || matches!(
                b,
                b'-' | b'.'
                    | b'_'
                    | b'~'
                    | b'!'
                    | b'$'
                    | b'\''
                    | b'('
                    | b')'
                    | b'*'
                    | b','
                    | b':'
                    | b'@'
                    | b'/'
            )
        {
            out.push(b as char);
        } else {
            out.push_str(&format!("%{b:02X}"));
        }
    }
    out
}

/// `base64RawURLEncodedStringWithData:` (0x100033d90) — standard base64
/// with `+→-`, `/→_`, `=` stripped.
fn base64_raw_url(data: &[u8]) -> String {
    crate::ssr::base64_encode(data)
        .replace('+', "-")
        .replace('/', "_")
        .replace('=', "")
}

/// `paddingValueWithLength:` (0x1000335c4) — `tokenish` samples random
/// bytes folded into the `[0-9A-Za-z]`-class charset; `repeat-x` is
/// `'x' * n`.
fn padding_value(cfg: &XhttpConfig, n: u32) -> String {
    if n == 0 {
        return String::new();
    }
    if cfg.x_padding_method == "tokenish" {
        // The binary maps each random byte through a 62-entry charset
        // (`a0123456789abcd_4`) with the `byte % 62` fold.
        const CHARSET: &[u8; 62] =
            b"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        let mut b = vec![0u8; n as usize];
        let _ = getrandom::fill(&mut b);
        b.iter()
            .map(|&x| CHARSET[(x % 62) as usize] as char)
            .collect()
    } else {
        "x".repeat(n as usize)
    }
}

/// `addQueryItemWithName:value:toPath:` (0x1000330c8) — `?`/`&` +
/// `enc(name)=enc(value)`; empty name or value is a no-op.
fn add_query_item(path: &mut String, name: &str, value: &str) {
    if name.is_empty() || value.is_empty() {
        return;
    }
    path.push(if path.contains('?') { '&' } else { '?' });
    path.push_str(&url_encode(name));
    path.push('=');
    path.push_str(&url_encode(value));
}

/// `headerWithName:value:` (0x1000331e0) + `addHeaderWithName:…`
/// (0x10003331c): both sides must be non-empty; names lowercase on
/// httpVersion >= 2.
fn add_header(headers: &mut Vec<(Vec<u8>, Vec<u8>)>, http_version: u8, name: &str, value: &str) {
    if name.is_empty() || value.is_empty() {
        return;
    }
    let name = if http_version >= 2 {
        name.to_lowercase()
    } else {
        name.to_string()
    };
    headers.push((name.into_bytes(), value.as_bytes().to_vec()));
}

/// `addCookieWithName:value:toHeaders:` (0x100033408) — `Cookie: k=v`.
fn add_cookie(headers: &mut Vec<(Vec<u8>, Vec<u8>)>, http_version: u8, name: &str, value: &str) {
    if name.is_empty() || value.is_empty() {
        return;
    }
    add_header(headers, http_version, "Cookie", &format!("{name}={value}"));
}

/// `rawURLWithPath:` (0x1000334d8) — `https://{authority|host}{path}`.
fn raw_url(cfg: &XhttpConfig, path: &str) -> String {
    let authority = cfg.authority();
    let host = if authority.is_empty() {
        &cfg.host
    } else {
        &authority
    };
    format!("https://{host}{path}")
}

/// `uplinkChunkSizeForPlacement:remaining:` (0x100033e7c) — chunk
/// `uplinkChunkSize.rand`, falling back to the placement-specific
/// default; min 64, capped at `remaining`.
fn uplink_chunk_size(cfg: &XhttpConfig, placement: &str, remaining: usize) -> usize {
    let mut n = cfg.uplink_chunk_size.rand();
    if n == 0 {
        n = match placement {
            "cookie" => 2048 + getrandom::u32().unwrap_or(0) % 0x401,
            "header" => 3000 + getrandom::u32().unwrap_or(0) % 0x3e9,
            _ => cfg.sc_max_each_post_bytes.rand(),
        };
    }
    let n = (n.max(64) as usize).min(remaining);
    n
}

/// `applyMetaWithSessionId:sequence:toPath:headers:` (0x100033998):
/// obfs-mode placement dispatch, plain path-append otherwise.
fn apply_meta(
    cfg: &XhttpConfig,
    session_id: Option<&str>,
    sequence: Option<&str>,
    path: &mut String,
    headers: &mut Vec<(Vec<u8>, Vec<u8>)>,
) {
    fn place(
        cfg: &XhttpConfig,
        placement: &str,
        key: &str,
        value: &str,
        path: &mut String,
        headers: &mut Vec<(Vec<u8>, Vec<u8>)>,
    ) {
        match placement {
            "query" => add_query_item(path, key, value),
            "header" => add_header(headers, cfg.http_version, key, value),
            "cookie" => add_cookie(headers, cfg.http_version, key, value),
            _ => {
                if !path.ends_with('/') {
                    path.push('/');
                }
                path.push_str(value);
            }
        }
    }
    if cfg.x_padding_obfs_mode {
        if let Some(sid) = session_id.filter(|s| !s.is_empty()) {
            let placement = if cfg.session_placement.is_empty() {
                "path"
            } else {
                cfg.session_placement.as_str()
            };
            let key = if cfg.session_key.is_empty() {
                "x_session"
            } else {
                cfg.session_key.as_str()
            };
            place(cfg, placement, key, sid, path, headers);
        }
        if let Some(seq) = sequence.filter(|s| !s.is_empty()) {
            let placement = if cfg.seq_placement.is_empty() {
                "path"
            } else {
                cfg.seq_placement.as_str()
            };
            let key = if cfg.seq_key.is_empty() {
                "x_seq"
            } else {
                cfg.seq_key.as_str()
            };
            place(cfg, placement, key, seq, path, headers);
        }
    } else {
        if let Some(sid) = session_id.filter(|s| !s.is_empty()) {
            if !path.ends_with('/') {
                path.push('/');
            }
            path.push_str(sid);
        }
        if let Some(seq) = sequence.filter(|s| !s.is_empty()) {
            if !path.ends_with('/') {
                path.push('/');
            }
            path.push_str(seq);
        }
    }
}

/// `applyUplinkPayload:headers:path:bodyStorage:` (0x100033f9c) —
/// packet-up only; `auto`→`body`; header/cookie move the
/// base64url-nopad body into chunked metadata and clear the body.
fn apply_uplink_payload(
    cfg: &XhttpConfig,
    body: Option<Vec<u8>>,
    headers: &mut Vec<(Vec<u8>, Vec<u8>)>,
) -> Option<Vec<u8>> {
    let body = body?;
    if body.is_empty() || !cfg.is_packet_up() {
        return Some(body);
    }
    let mut placement = if cfg.uplink_data_placement.is_empty() {
        "auto".to_string()
    } else {
        cfg.uplink_data_placement.clone()
    };
    if placement == "auto" {
        placement = "body".into();
    }
    if placement == "body" {
        return Some(body);
    }
    let encoded = base64_raw_url(&body);
    let key = if cfg.uplink_data_key.is_empty() {
        "X-Data"
    } else {
        cfg.uplink_data_key.as_str()
    };
    if !encoded.is_empty() {
        let (mut off, mut idx) = (0usize, 0u64);
        while off < encoded.len() {
            let n = uplink_chunk_size(cfg, &placement, encoded.len() - off);
            let chunk = &encoded[off..off + n];
            match placement.as_str() {
                "header" => add_header(headers, cfg.http_version, &format!("{key}-{idx}"), chunk),
                "cookie" => add_cookie(headers, cfg.http_version, &format!("{key}_{idx}"), chunk),
                // Any other placement consumes the chunk without storing
                // it — the binary's fall-through.
                _ => {}
            }
            off += n;
            idx += 1;
        }
    }
    None
}

/// `applyPaddingToPath:headers:` (0x1000336e0) — see the contract doc;
/// default mode pads the `Referer` URL, not the request path.
fn apply_padding(cfg: &XhttpConfig, path: &mut String, headers: &mut Vec<(Vec<u8>, Vec<u8>)>) {
    let pad = padding_value(cfg, cfg.x_padding_bytes.rand());
    if cfg.x_padding_obfs_mode {
        match cfg.x_padding_placement.as_str() {
            "query" => add_query_item(path, &cfg.x_padding_key, &pad),
            "cookie" => add_cookie(headers, cfg.http_version, &cfg.x_padding_key, &pad),
            "header" => add_header(headers, cfg.http_version, &cfg.x_padding_header, &pad),
            _ => {
                let mut url = raw_url(cfg, path);
                add_query_item(&mut url, &cfg.x_padding_key, &pad);
                add_header(headers, cfg.http_version, &cfg.x_padding_header, &url);
            }
        }
    } else {
        let mut url = raw_url(cfg, path);
        add_query_item(&mut url, "x_padding", &pad);
        add_header(headers, cfg.http_version, "Referer", &url);
    }
}

/// `requestWithMethod:sessionId:sequence:body:grpcHeader:` (0x100034790).
pub(crate) fn request_with(
    cfg: &XhttpConfig,
    _method: &str,
    session_id: Option<&str>,
    sequence: Option<&str>,
    body: Option<Vec<u8>>,
    grpc_header: bool,
) -> XhttpRequest {
    let mut path = cfg.path.clone();
    let mut headers = cfg.headers.clone();
    apply_meta(cfg, session_id, sequence, &mut path, &mut headers);
    if !cfg.query.is_empty() {
        if path.contains('?') {
            path.push('&');
            path.push_str(&cfg.query[1..]);
        } else {
            path.push_str(&cfg.query);
        }
    }
    let body = apply_uplink_payload(cfg, body, &mut headers);
    apply_padding(cfg, &mut path, &mut headers);
    add_header(
        &mut headers,
        cfg.http_version,
        "accept-encoding",
        "identity",
    );
    if !cfg.has_user_agent {
        add_header(&mut headers, cfg.http_version, "user-agent", USER_AGENT);
    }
    if grpc_header && !cfg.no_grpc_header {
        add_header(
            &mut headers,
            cfg.http_version,
            "content-type",
            "application/grpc",
        );
    }
    XhttpRequest {
        path,
        headers,
        body,
    }
}

/// `http1HeaderDataForRequest:method:authority:contentLength:chunked:
/// connection:` (0x100034e50).
fn http1_header_data(
    cfg: &XhttpConfig,
    req: &XhttpRequest,
    method: &str,
    authority: Option<&str>,
    content_length: Option<usize>,
    chunked: bool,
    connection: Option<&str>,
) -> Vec<u8> {
    let authority = authority
        .map(str::to_string)
        .unwrap_or_else(|| cfg.authority());
    let mut out = Vec::with_capacity(256);
    out.extend_from_slice(
        format!("{method} {} HTTP/1.1\r\nHost: {authority}\r\n", req.path).as_bytes(),
    );
    if let Some(n) = content_length {
        out.extend_from_slice(format!("Content-Length: {n}\r\n").as_bytes());
    }
    if chunked {
        out.extend_from_slice(b"Transfer-Encoding: chunked\r\n");
    }
    if let Some(c) = connection.filter(|c| !c.is_empty()) {
        out.extend_from_slice(format!("Connection: {c}\r\n").as_bytes());
    }
    for (name, value) in &req.headers {
        out.extend_from_slice(name);
        out.extend_from_slice(b": ");
        out.extend_from_slice(value);
        out.extend_from_slice(b"\r\n");
    }
    out.extend_from_slice(b"\r\n");
    out
}

// ---------------------------------------------------------------------------
// HTTP/1 response reader — llhttp `HTTP_BOTH` (type 2, `llhttp_init` in
// `initWithSession:streamId:`) receives download-conn bytes; `on_body`
// delivers raw body bytes to the member (`parseHTTPBody:` →
// `muxSession:didReadData:`). Any parse failure closes the session with
// "http response parse error".
// ---------------------------------------------------------------------------

#[derive(Debug, PartialEq)]
enum H1Body {
    /// Read until EOF (`Connection: close`, no length).
    TillEof,
    /// `Content-Length` remaining.
    Fixed(u64),
    /// Chunked: `None` = expecting a `<hex>\r\n` size line, `Some(n)` =
    /// n body bytes then a trailing CRLF.
    Chunked(Option<usize>),
    /// Trailer lines after a 0-size chunk, until the empty line.
    Trailers,
}

pub(crate) struct Http1Reader {
    buf: Vec<u8>,
    headers_done: bool,
    body: H1Body,
    /// Output body bytes accumulated since the last drain.
    out: Vec<u8>,
    /// llhttp's terminal state — further bytes are a parse error.
    complete: bool,
}

impl Http1Reader {
    pub fn new() -> Self {
        Http1Reader {
            buf: Vec::new(),
            headers_done: false,
            body: H1Body::TillEof,
            out: Vec::new(),
            complete: false,
        }
    }

    /// Feed wire bytes; returns member-bound body bytes. `Err` is the
    /// "http response parse error" close reason.
    pub fn feed(&mut self, data: &[u8]) -> Result<(), &'static str> {
        if self.complete {
            if !data.is_empty() {
                return Err("http response parse error");
            }
            return Ok(());
        }
        self.buf.extend_from_slice(data);
        if !self.headers_done {
            self.parse_head()?;
        }
        if self.headers_done {
            self.parse_body()?;
        }
        Ok(())
    }

    pub fn take_body(&mut self) -> Vec<u8> {
        std::mem::take(&mut self.out)
    }

    /// Whether `messageComplete` fired (response fully consumed); further
    /// conn bytes are stray.
    pub fn done(&self) -> bool {
        self.complete
    }

    fn parse_head(&mut self) -> Result<(), &'static str> {
        let Some(end) = find_subslice(&self.buf, b"\r\n\r\n") else {
            return Ok(());
        };
        // Split head into lines; first line must be `HTTP/1.x <status>`.
        let head_block = self.buf[..end + 2].to_vec();
        self.buf.drain(..end + 4);
        let text = std::str::from_utf8(&head_block).map_err(|_| "http response parse error")?;
        let mut lines = text.split("\r\n");
        let status = lines.next().ok_or("http response parse error")?;
        if !status.starts_with("HTTP/1.") {
            return Err("http response parse error");
        }
        let code: u32 = status
            .split_whitespace()
            .nth(1)
            .and_then(|s| s.parse().ok())
            .ok_or("http response parse error")?;
        let mut chunked = false;
        let mut content_len: Option<u64> = None;
        for line in lines {
            if line.is_empty() {
                continue;
            }
            let Some((name, value)) = line.split_once(':') else {
                return Err("http response parse error");
            };
            let name = name.trim().to_lowercase();
            let value = value.trim();
            match name.as_str() {
                "transfer-encoding" => {
                    if value.eq_ignore_ascii_case("chunked")
                        || value
                            .to_lowercase()
                            .split(',')
                            .any(|t| t.trim() == "chunked")
                    {
                        chunked = true;
                    }
                }
                "content-length" => {
                    content_len = Some(value.parse().map_err(|_| "http response parse error")?);
                }
                _ => {}
            }
        }
        // llhttp: 1xx/204/304 carry no body.
        self.headers_done = true;
        self.body = if (100..200).contains(&code) || code == 204 || code == 304 {
            self.complete = true;
            H1Body::Fixed(0)
        } else if chunked {
            H1Body::Chunked(None)
        } else if let Some(n) = content_len {
            if n == 0 {
                self.complete = true;
            }
            H1Body::Fixed(n)
        } else {
            H1Body::TillEof
        };
        Ok(())
    }

    fn parse_body(&mut self) -> Result<(), &'static str> {
        loop {
            match self.body {
                H1Body::Fixed(0) => {
                    if !self.complete {
                        self.complete = true;
                    }
                    return Ok(());
                }
                H1Body::Fixed(left) => {
                    if self.buf.is_empty() {
                        return Ok(());
                    }
                    let n = (left as usize).min(self.buf.len());
                    self.out.extend_from_slice(&self.buf[..n]);
                    self.buf.drain(..n);
                    self.body = H1Body::Fixed(left - n as u64);
                }
                H1Body::TillEof => {
                    if self.buf.is_empty() {
                        return Ok(());
                    }
                    self.out.append(&mut self.buf);
                    return Ok(());
                }
                H1Body::Chunked(None) => {
                    let Some(i) = find_subslice(&self.buf, b"\r\n") else {
                        return Ok(());
                    };
                    let line = std::str::from_utf8(&self.buf[..i])
                        .map_err(|_| "http response parse error")?;
                    // `<hex>[;ext]`
                    let size = line
                        .split(';')
                        .next()
                        .and_then(|s| usize::from_str_radix(s.trim(), 16).ok())
                        .ok_or("http response parse error")?;
                    self.buf.drain(..i + 2);
                    if size == 0 {
                        self.body = H1Body::Trailers;
                    } else {
                        // n bytes then CRLF.
                        self.body = H1Body::Chunked(Some(size + 2));
                    }
                }
                H1Body::Chunked(Some(n)) => {
                    if self.buf.len() < n {
                        return Ok(());
                    }
                    // Emit body bytes, then require the CRLF.
                    let payload = &self.buf[..n - 2];
                    self.out.extend_from_slice(payload);
                    if &self.buf[n - 2..n] != b"\r\n" {
                        return Err("http response parse error");
                    }
                    self.buf.drain(..n);
                    self.body = H1Body::Chunked(None);
                }
                H1Body::Trailers => {
                    let Some(end) = find_subslice(&self.buf, b"\r\n") else {
                        return Ok(());
                    };
                    if end == 0 {
                        self.buf.drain(..2);
                        self.complete = true;
                        return Ok(());
                    }
                    self.buf.drain(..end + 2);
                }
            }
        }
    }
}

fn find_subslice(hay: &[u8], needle: &[u8]) -> Option<usize> {
    hay.windows(needle.len()).position(|w| w == needle)
}

// ---------------------------------------------------------------------------
// `DLWXHTTPSession` — the poolable mux session. `total` counts transports
// for H2/H3 and members for H1; `isFull` retains the native >7 gate.
// ---------------------------------------------------------------------------

pub(crate) struct XhttpSession {
    pub(crate) cfg: Arc<XhttpConfig>,
    pub(crate) srv: Server,
    /// Resolved download dial target — `(host, port)` — when the session
    /// needs a distinct download conn (`isDownloadAddressResolved`
    /// semantics; the resolve runs eagerly here, at session connect,
    /// before any member socket exists — same ordering as
    /// `resolveDownloadAddressIfNeeded` gating `addStream:`).
    pub(crate) download_addr: Option<(String, u16)>,
    pub(crate) st: Mutex<SessSt>,
    /// Active pumps avoid another session lock on their data path.
    idle_armed: AtomicBool,
}

/// One member binding — an h1 socket pair or an h2/h3 member stream set.
pub(crate) enum Member {
    H1(Arc<Xhttp1Core>),
    H2(Arc<crate::xhttp2::Xh2Member>),
    H3(Arc<crate::xhttp3::Xh3Member>),
}

pub(crate) struct SessSt {
    /// `map` — member id → member socket/member object.
    pub map: HashMap<u32, Member>,
    /// `lmap` + `queueStreamIds` + the member→socket binding, h2 only.
    pub h2: Option<crate::xhttp2::H2Pool>,
    /// `lmap` + `queueStreamIds` + the member→socket binding, h3 only.
    pub h3: Option<crate::xhttp3::H3Pool>,
    pub next_id: u32,
    pub dead: Option<String>,
    pub idle_since: Option<Instant>,
    pub reuse_times: u64,
    pub max_reuse: u64,
}

impl XhttpSession {
    /// `sessionWithServer:` — config build + download-address resolution.
    pub fn connect(srv: &Server) -> io::Result<Arc<XhttpSession>> {
        let cfg = XhttpConfig::from_server(srv)?;
        if cfg.http_version > 3 {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                format!(
                    "xhttp httpVersion {} resolves to DLWXHTTP{}Socket — \
                     only HTTP/1 + HTTP/2 + HTTP/3 dialects are implemented",
                    cfg.http_version, cfg.http_version
                ),
            ));
        }
        // `resolveDownloadAddressIfNeeded` (0x10005c32c): empty
        // downloadTargetHost → same host, patched port
        // (`downloadAddressFromCurrentAddressWithPort:`); host equal to the
        // session host → reuse; literal/non-literal → direct dial.
        let download_addr = if cfg.is_stream_one()
            || (cfg.download_target_host.is_empty() && cfg.download_target_port == 0)
        {
            None
        } else {
            let host = if cfg.download_target_host.is_empty() {
                srv.host.clone()
            } else {
                cfg.download_target_host.clone()
            };
            let port = if cfg.download_target_port == 0 {
                srv.port
            } else {
                cfg.download_target_port
            };
            Some((host, port))
        };
        Ok(Arc::new(XhttpSession {
            cfg: Arc::new(cfg.clone()),
            srv: srv.clone(),
            download_addr,
            idle_armed: AtomicBool::new(false),
            st: Mutex::new(SessSt {
                map: HashMap::new(),
                h2: (cfg.http_version == 2).then(crate::xhttp2::H2Pool::new),
                h3: (cfg.http_version == 3).then(crate::xhttp3::H3Pool::new),
                next_id: 1,
                dead: None,
                // `idleSince` stays 0 until the first emptied session.
                idle_since: None,
                reuse_times: 0,
                max_reuse: MAX_REUSE_TIMES,
            }),
        }))
    }

    /// `addStream:` → `addResolvedStreamWithId:` — h1 spawns a fresh
    /// `DLWXHTTP1Socket` per member; h2 binds the member to a shared
    /// `DLWXHTTP2Socket` (queueing it until the transport handshakes).
    /// `start` failure disconnects the member before it ever runs.
    pub fn open(self: &Arc<Self>) -> io::Result<Box<dyn Stream>> {
        if self.cfg.http_version == 2 {
            return crate::xhttp2::open_member(self);
        }
        if self.cfg.http_version == 3 {
            return crate::xhttp3::open_member(self);
        }
        let (wake_rd, wake_wr) = crate::mux_cool::wake_pair()?;
        let (kick_rd, kick_wr) = crate::mux_cool::wake_pair()?;
        let core = {
            let mut st = self.st.lock().unwrap();
            if let Some(reason) = &st.dead {
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason.clone()));
            }
            let id = st.next_id;
            st.next_id = st.next_id.wrapping_add(1).max(1);
            st.reuse_times += 1;
            self.mark_active_locked(&mut st);
            let core = Arc::new(Xhttp1Core {
                sess: self.clone(),
                stream_id: id,
                uuid: self.cfg.generate_session_id(),
                seq: Mutex::new(0u32),
                sc_min_ms: self.cfg.sc_min_posts_interval_ms.rand(),
                st: Mutex::new(MemberSt::default()),
                cv: Condvar::new(),
                wake_wr,
                kick_wr,
                closed: AtomicBool::new(false),
                nb: AtomicBool::new(false),
            });
            st.map.insert(id, Member::H1(core.clone()));
            core
        };
        if let Err(e) = xhttp1_start(&core, kick_rd) {
            self.st.lock().unwrap().map.remove(&core.stream_id);
            return Err(e);
        }
        Ok(Box::new(Xhttp1Member { core, wake_rd }))
    }

    /// `closeStreamWithId:` — socket close + map removal.
    pub(crate) fn close_member(&self, id: u32) {
        let (member, sock, sock3) = {
            let mut st = self.st.lock().unwrap();
            let member = st.map.remove(&id);
            let sock = match &member {
                Some(Member::H2(_)) => st.h2.as_mut().and_then(|p| p.sock_of.remove(&id)),
                _ => None,
            };
            let sock3 = match &member {
                Some(Member::H3(_)) => st.h3.as_mut().and_then(|p| p.sock_of.remove(&id)),
                _ => None,
            };
            (member, sock, sock3)
        };
        let removed = member.is_some();
        match member {
            Some(Member::H1(core)) => core.shutdown(),
            Some(Member::H2(m)) => {
                m.mark_closed();
                if let Some(sock) = sock.as_ref() {
                    sock.close_stream(id);
                }
            }
            Some(Member::H3(m)) => {
                m.mark_closed();
                if let Some(sock) = sock3.as_ref() {
                    sock.close_stream(id);
                }
            }
            None => {}
        }
        let mut st = self.st.lock().unwrap();
        let arm = removed && st.map.is_empty() && st.dead.is_none();
        if arm {
            st.idle_since = Some(Instant::now()); // `markSessionIdle`
            self.idle_armed.store(true, Ordering::Release);
        }
        drop(st);
        // Publish the deadline before waking the existing pump. Its prior
        // wait may otherwise last until a much later transport ping.
        if arm {
            if let Some(sock) = sock {
                sock.kick();
            }
            if let Some(sock) = sock3 {
                sock.kick();
            }
        }
    }

    /// `closeWithReason:` → `muxSessionDidDisconnect:` — session kill.
    pub(crate) fn kill(&self, reason: &str) {
        self.close(reason, false);
    }

    /// Called outside socket locks; the empty/deadline test and terminal
    /// publication share the session lock with member admission.
    pub(crate) fn expire_idle(&self) -> bool {
        if !self.idle_armed.load(Ordering::Acquire) {
            return false;
        }
        self.close("xhttp session idle timeout", true)
    }

    fn close(&self, reason: &str, only_if_idle: bool) -> bool {
        let mut st = self.st.lock().unwrap();
        if only_if_idle && !Self::idle_expired_locked(&st, IDLE_TIMEOUT) {
            return false;
        }
        if st.dead.is_none() {
            st.dead = Some(reason.to_string());
        }
        self.idle_armed.store(false, Ordering::Release);
        let mut socks = Vec::new();
        if let Some(p) = st.h2.as_mut() {
            socks.extend(p.sockets.drain(..));
            for (_, s) in p.sock_of.drain() {
                socks.push(s);
            }
            p.queued.clear();
        }
        let mut socks3 = Vec::new();
        if let Some(p) = st.h3.as_mut() {
            socks3.extend(p.sockets.drain(..));
            for (_, s) in p.sock_of.drain() {
                socks3.push(s);
            }
            p.queued.clear();
        }
        let members = std::mem::take(&mut st.map);
        drop(st);
        // Failure callbacks may lock a member/socket. Do not retain the
        // session lock while notifying or dropping those owners.
        for (_, m) in members {
            match m {
                Member::H1(c) => c.fail(reason),
                Member::H2(m) => m.fail(reason),
                Member::H3(m) => m.fail(reason),
            }
        }
        for s in socks {
            s.kill();
        }
        for s in socks3 {
            s.kill();
        }
        true
    }

    pub(crate) fn mark_active_locked(&self, st: &mut SessSt) {
        st.idle_since = None;
        self.idle_armed.store(false, Ordering::Release);
    }

    /// Atomically cancel idle expiry when the backend selects this session,
    /// including the short interval before `open` registers its member.
    pub(crate) fn claim_for_pool(&self, idle: Duration) -> bool {
        let mut st = self.st.lock().unwrap();
        if st.dead.is_some() || Self::idle_expired_locked(&st, idle) || Self::full_locked(&st) {
            return false;
        }
        self.mark_active_locked(&mut st);
        true
    }

    pub(crate) fn idle_poll_timeout(&self, transport_timeout: i32) -> i32 {
        if !self.idle_armed.load(Ordering::Acquire) {
            return transport_timeout;
        }
        let st = self.st.lock().unwrap();
        let Some(since) = st.idle_since.filter(|_| st.map.is_empty()) else {
            return transport_timeout;
        };
        let idle = IDLE_TIMEOUT.saturating_sub(since.elapsed()).as_millis() as i32;
        if transport_timeout < 0 {
            idle
        } else {
            idle.min(transport_timeout)
        }
    }

    /// `socketDidDisconnect`-side bookkeeping — drop a dead transport
    /// from `lmap`; its members were already failed by `kill` (the
    /// binary routes socket death through `muxSessionDidDisconnect:`,
    /// which is the session-level kill).
    pub(crate) fn remove_socket(&self, sock: &crate::xhttp2::Xhttp2Socket) {
        let mut st = self.st.lock().unwrap();
        if let Some(p) = st.h2.as_mut() {
            let want = sock as *const crate::xhttp2::Xhttp2Socket;
            p.sockets.retain(|s| !std::ptr::eq(Arc::as_ptr(s), want));
        }
    }

    /// Same bookkeeping for a dead h3 transport.
    pub(crate) fn remove_socket3(&self, sock: &crate::xhttp3::Xhttp3Socket) {
        let mut st = self.st.lock().unwrap();
        if let Some(p) = st.h3.as_mut() {
            let want = sock as *const crate::xhttp3::Xhttp3Socket;
            p.sockets.retain(|s| !std::ptr::eq(Arc::as_ptr(s), want));
        }
    }

    pub fn usable(&self) -> bool {
        self.st.lock().unwrap().dead.is_none()
    }
    pub fn is_full(&self) -> bool {
        let st = self.st.lock().unwrap();
        Self::full_locked(&st)
    }

    fn full_locked(st: &SessSt) -> bool {
        if st.reuse_times > st.max_reuse {
            return true;
        }
        // `total` — `lmap.count` (transport sockets) for h2/h3,
        // `map.count` (member sockets) for h1.
        let total = if let Some(p) = &st.h2 {
            p.sockets.len()
        } else if let Some(p) = &st.h3 {
            p.sockets.len()
        } else {
            st.map.len()
        };
        total > 7
    }
    pub fn stream_count(&self) -> usize {
        self.st.lock().unwrap().map.len()
    }
    pub fn idle_expired(&self, timeout: Duration) -> bool {
        let st = self.st.lock().unwrap();
        Self::idle_expired_locked(&st, timeout)
    }

    fn idle_expired_locked(st: &SessSt, timeout: Duration) -> bool {
        match st.idle_since {
            Some(t) => st.map.is_empty() && t.elapsed() >= timeout,
            None => false,
        }
    }
}

// ---------------------------------------------------------------------------
// `DLWXHTTP1Socket` — per-member conn pair + parser + paced write queue.
// ---------------------------------------------------------------------------

#[derive(Default)]
struct MemberSt {
    /// Download body bytes for the member to read.
    q: VecDeque<u8>,
    /// Member-visible EOF (download conn died / member closed).
    ended: bool,
    /// Pending POST bodies awaiting the `scMinPostsIntervalMs` pacing
    /// gate (`writeQueue`).
    write_queue: VecDeque<Vec<u8>>,
    /// Serialized bytes committed to the upload conn (`doWriteData`'s
    /// output side).
    out: Vec<u8>,
    /// `lastPostTime`.
    last_post: Option<Instant>,
    /// Upload conn died — writes are silently dropped.
    upload_dead: bool,
    /// Socket teardown requested.
    dead: bool,
    /// Close reason surfaced to readers (session-kill errors).
    err: Option<String>,
}

pub(crate) struct Xhttp1Core {
    sess: Arc<XhttpSession>,
    stream_id: u32,
    /// Per-socket request session id (`generateSessionId`).
    uuid: String,
    seq: Mutex<u32>,
    /// Sampled once per socket (`initWithSession:streamId:`).
    sc_min_ms: u32,
    st: Mutex<MemberSt>,
    cv: Condvar,
    /// Pump → member wake pipe (`wake_wr`; the member polls `wake_rd`).
    wake_wr: std::net::UdpSocket,
    /// Member → pump write kick (`kick_rd` lives inside the pump).
    kick_wr: std::net::UdpSocket,
    closed: AtomicBool,
    nb: AtomicBool,
}

impl Xhttp1Core {
    fn shutdown(&self) {
        self.closed.store(true, Ordering::SeqCst);
        let mut st = self.st.lock().unwrap();
        st.dead = true;
        st.ended = true;
        self.cv.notify_all();
        let _ = self.kick_wr.send(&[0]);
        let _ = self.wake_wr.send(&[0]);
    }

    fn fail(&self, reason: &str) {
        self.closed.store(true, Ordering::SeqCst);
        let mut st = self.st.lock().unwrap();
        st.dead = true;
        st.ended = true;
        st.err = Some(reason.to_string());
        self.cv.notify_all();
        let _ = self.kick_wr.send(&[0]);
        let _ = self.wake_wr.send(&[0]);
    }

    /// `-[DLWXHTTP1Socket writeData:streamId:number:]` — split into packet
    /// bodies, pace through `writeQueue`, kick the pump.
    fn write_data(&self, data: &[u8]) -> io::Result<()> {
        let bodies = packet_bodies(&self.sess.cfg, data);
        let mut st = self.st.lock().unwrap();
        if st.dead {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "xhttp socket closed",
            ));
        }
        if st.upload_dead {
            // `writeData:` on a nil upload is a silent no-op.
            return Ok(());
        }
        for body in bodies {
            let rem = next_scheduled_write_time(st.last_post, self.sc_min_ms);
            if rem > 0 || !st.write_queue.is_empty() {
                st.write_queue.push_back(body);
            } else {
                post_body(&self.sess.cfg, self, &mut st, body);
            }
        }
        drop(st);
        let _ = self.kick_wr.send(&[0]);
        Ok(())
    }

    /// `closeWithStreamId:`.
    fn close(&self) {
        self.sess.close_member(self.stream_id);
    }
}

/// `packetBodiesForData:` (0x100034b24) — packet-up splits at
/// `scMaxEachPostBytes.rand` (a 0 rand = 1e6 fallback); other modes
/// produce a single body; empty data → no packets.
pub(crate) fn packet_bodies(cfg: &XhttpConfig, data: &[u8]) -> Vec<Vec<u8>> {
    if !cfg.is_packet_up() {
        return vec![data.to_vec()];
    }
    if data.is_empty() {
        return Vec::new();
    }
    let max = {
        let n = cfg.sc_max_each_post_bytes.rand();
        if n == 0 {
            1_000_000
        } else {
            n as usize
        }
    };
    if data.len() <= max {
        return vec![data.to_vec()];
    }
    data.chunks(max).map(|c| c.to_vec()).collect()
}

/// `nextScheduledWriteTime` (0x1000355e4) — ms until
/// `lastPost + scMinPostsIntervalMs`; 0 once the window has passed.
fn next_scheduled_write_time(last_post: Option<Instant>, sc_min_ms: u32) -> u32 {
    let Some(last) = last_post else { return 0 };
    let elapsed = last.elapsed().as_millis() as u64;
    if elapsed >= sc_min_ms as u64 {
        0
    } else {
        (sc_min_ms as u64 - elapsed) as u32
    }
}

/// PacketTunnel formats the old sequence, then stores its unsigned 32-bit
/// successor (H2 0x1000c04b4; H3 0x1001c8088). Fresh entries start at zero.
pub(crate) fn take_packet_sequence(sequence: &mut u32) -> u32 {
    let current = *sequence;
    *sequence = sequence.wrapping_add(1);
    current
}

/// `doWriteData:` (0x1000c87bc) — serialize one packet body onto `out`:
/// chunked framing on stream-one, a full sequenced request otherwise
/// (and `lastPostTime` is stamped here, not at enqueue).
fn post_body(cfg: &XhttpConfig, core: &Xhttp1Core, st: &mut MemberSt, body: Vec<u8>) {
    st.last_post = Some(Instant::now());
    if cfg.is_stream_one() {
        st.out
            .extend_from_slice(format!("{:x}\r\n", body.len()).as_bytes());
        st.out.extend_from_slice(&body);
        st.out.extend_from_slice(b"\r\n");
        return;
    }
    let seq = {
        let mut s = core.seq.lock().unwrap();
        take_packet_sequence(&mut s)
    };
    let req = request_with(
        cfg,
        &cfg.uplink_http_method,
        Some(&core.uuid),
        Some(&seq.to_string()),
        Some(body),
        false,
    );
    let body_len = req.body.as_ref().map(|b| b.len()).unwrap_or(0);
    let head = http1_header_data(
        cfg,
        &req,
        &cfg.uplink_http_method,
        None,
        Some(body_len),
        false,
        None,
    );
    st.out.extend_from_slice(&head);
    if let Some(b) = &req.body {
        st.out.extend_from_slice(b);
    }
}

/// `start` (0x1000c7484) — upload conn first, download conn for
/// non-stream-one, both with the 5s timeout; then the handshake write
/// (`didConnectToHost` → `openStreamDownStream`), then the pump.
fn xhttp1_start(core: &Arc<Xhttp1Core>, kick_rd: std::net::UdpSocket) -> io::Result<()> {
    let cfg = core.sess.cfg.clone();
    let srv = &core.sess.srv;
    let mut upload = dial(srv, &srv.host.clone(), srv.port, None)?;
    let mut download = if cfg.is_stream_one() {
        None
    } else {
        let (host, port) = core
            .sess
            .download_addr
            .clone()
            .unwrap_or_else(|| (srv.host.clone(), srv.port));
        Some(dial(srv, &host, port, Some(&cfg.download_server_name))?)
    };
    if cfg.is_stream_one() {
        // `generateChunkHeaderData` — POST, no meta, TE chunked,
        // Connection: close, grpc CT (grpcHeader=1, mode!=0 keeps it).
        let req = request_with(&cfg, "POST", None, None, None, true);
        let head = http1_header_data(&cfg, &req, "POST", None, None, true, Some("close"));
        upload.write_all(&head)?;
        upload.flush()?;
    } else if let Some(dl) = download.as_mut() {
        // `generateHeaderData` — GET, uuid, no seq, `Connection: close`,
        // `Host: downloadAuthority`.
        let req = request_with(&cfg, "GET", Some(&core.uuid), None, None, false);
        let head = http1_header_data(
            &cfg,
            &req,
            "GET",
            Some(&cfg.download_authority()),
            None,
            false,
            Some("close"),
        );
        dl.write_all(&head)?;
        dl.flush()?;
    }
    let c = core.clone();
    std::thread::Builder::new()
        .name("xhttp1-pump".into())
        .spawn(move || pump(upload, download, kick_rd, c))?;
    Ok(())
}

/// `-[DLWServer rawPublicKey]` (0x100068eb8 → `parseRawPublicKey`) —
/// base64url-decoded `publicKey`; an absent string returns nil and an
/// undecodable one collapses to `NSData.data` (length 0).
fn raw_public_key(srv: &Server) -> Vec<u8> {
    if srv.public_key.is_empty() {
        return Vec::new();
    }
    let mut std: String = srv
        .public_key
        .chars()
        .map(|c| match c {
            '-' => '+',
            '_' => '/',
            c => c,
        })
        .collect();
    while std.len() % 4 != 0 {
        std.push('=');
    }
    crate::ssr::base64_decode(&std).unwrap_or_default()
}

/// `tlsSettingsWithPeer:`'s xhttp arm (0x1000ae764:208-252) — on an
/// `obfs=xhttp` node the configured `alpn=` list survives only as a
/// single non-"h2" entry without a 32-byte `rawPublicKey` (REALITY);
/// every other shape — empty, multi-entry, `h2`, or REALITY — is
/// forced to `[h2, http/1.1]` on the wire.
fn xhttp_wire_alpns(srv: &Server) -> Vec<Vec<u8>> {
    // `server.alpns` — the accessor's charset split (`[, \t\n\r]`), so a
    // space-separated `alpn="h2 http/1.1"` counts as two entries and hits
    // the forced pair just like the binary.
    let cfg = srv.alpns();
    // `rawPublicKey.length == 32` names a REALITY x25519 key.
    let key32 = raw_public_key(srv).len() == 32;
    if cfg.len() == 1 && srv.alpn != "h2" && !key32 {
        cfg
    } else {
        vec![b"h2".to_vec(), b"http/1.1".to_vec()]
    }
}

/// `connectToAddress:server:withTimeout:` — TCP(+TLS) connect;
/// `dl_sni` is the download-conn `downloadServerName` override.
pub(crate) fn dial(
    srv: &Server,
    host: &str,
    port: u16,
    dl_sni: Option<&str>,
) -> io::Result<Box<dyn Stream>> {
    let addr = crate::dns_tunnel::resolve_dial(host, port)?
        .into_iter()
        .next()
        .ok_or(io::ErrorKind::NotFound)?;
    let tcp = TcpStream::connect_timeout(&addr, CONNECT_TIMEOUT)?;
    if !srv.tls {
        return Ok(Box::new(TcpStreamBox::new(tcp)));
    }
    let no_sni = matches!(dl_sni, Some(s) if s.eq_ignore_ascii_case("off") || s.eq_ignore_ascii_case("nosni"));
    let sni = if no_sni {
        srv.host.clone()
    } else if let Some(s) = dl_sni.filter(|s| !s.is_empty()) {
        s.to_string()
    } else if !srv.sni.is_empty() {
        srv.sni.clone()
    } else {
        srv.host.clone()
    };
    let roots = Arc::new(crate::tls::public_roots());
    let mut cfg = if srv.allow_insecure {
        crate::tls::insecure_config()
    } else if let Some(pin) = srv.pin_sha256() {
        // `GCDAsyncSocketSSLPinSHA256` — pin-only verify on the download
        // conn as well; every `tls` socket honors `hpkp`.
        rustls::ClientConfig::builder()
            .dangerous()
            .with_custom_certificate_verifier(Arc::new(crate::tls::PinVerify::new(pin)))
            .with_no_client_auth()
    } else {
        rustls::ClientConfig::builder()
            .with_root_certificates(roots)
            .with_no_client_auth()
    };
    // `downloadServerName = off|nosni` — PeerNameOff: verify against the
    // server host but send no SNI extension.
    if no_sni {
        cfg.enable_sni = false;
    }
    cfg.alpn_protocols = xhttp_wire_alpns(srv);
    Ok(Box::new(crate::tls::connect_config(tcp, &sni, cfg)?))
}

// ---------------------------------------------------------------------------
// Pump — the ChainSocket delegate + dispatch timer, one thread per
// member socket. It owns both conns in nonblocking mode: reads feed the
// response parser (download conn, or upload on stream-one), upload-conn
// response bytes on packet/stream-up are drained and discarded, and the
// write path alternates between flushing `out` and pacing `write_queue`.
// ---------------------------------------------------------------------------

fn pump(
    mut upload: Box<dyn Stream>,
    mut download: Option<Box<dyn Stream>>,
    kick_rd: std::net::UdpSocket,
    core: Arc<Xhttp1Core>,
) {
    let _ = upload.set_nonblocking(true);
    if let Some(d) = download.as_mut() {
        let _ = d.set_nonblocking(true);
    }
    let mut parser = Http1Reader::new();
    let mut inflight: Vec<u8> = Vec::new();
    let mut tmp = [0u8; READ_BUF];
    let mut fds = Vec::with_capacity(5);
    loop {
        // `doWriteData`/`maybeDequeueWrite` — drain the paced queue when
        // its window opens, then stage committed bytes.
        {
            let mut st = core.st.lock().unwrap();
            if st.dead {
                core.cv.notify_all();
                return;
            }
            if !st.write_queue.is_empty()
                && next_scheduled_write_time(st.last_post, core.sc_min_ms) == 0
            {
                if let Some(body) = st.write_queue.pop_front() {
                    post_body(&core.sess.cfg, &core, &mut st, body);
                }
            }
            if !st.out.is_empty() {
                inflight.extend(st.out.drain(..));
            }
        }
        if !inflight.is_empty() && !core.st.lock().unwrap().upload_dead {
            match upload.write(&inflight) {
                // `TlsStream` reports a full TLS plaintext queue as
                // `Ok(0)` — retry on the next POLLOUT, not upload death.
                Ok(0) => {}
                Ok(n) => {
                    inflight.drain(..n);
                    continue;
                }
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {}
                Err(_) => {
                    note_upload_dead(&core);
                    inflight.clear();
                }
            }
        } else if inflight.is_empty() && upload.wants_write() {
            // TLS-layer bytes stranded after `inflight` drained — keep
            // pushing until `wants_write` clears.
            let _ = upload.flush();
        }
        // Poll: upload readable always (responses are parsed on
        // stream-one, drained otherwise), download readable when it
        // exists, the write kick, plus the pacing deadline.
        fds.clear();
        if let Err(e) = upload.poll_stream_set(&mut fds, true, !inflight.is_empty()) {
            core.sess.kill(&format!("upload poll: {e}"));
            return;
        }
        let up_end = fds.len();
        if let Some(dl) = download.as_ref() {
            if let Err(e) = dl.poll_stream_set(&mut fds, true, false) {
                core.sess.kill(&format!("download poll: {e}"));
                return;
            }
        }
        let dl_end = fds.len();
        fds.push(crate::poller::PollFd::new(
            crate::poller::socket(&kick_rd),
            crate::poller::POLLIN,
        ));
        let timeout = {
            let st = core.st.lock().unwrap();
            if st.write_queue.is_empty() {
                -1
            } else {
                next_scheduled_write_time(st.last_post, core.sc_min_ms) as i32
            }
        };
        let _ = crate::poller::poll(&mut fds, timeout);
        while kick_rd.recv(&mut tmp).is_ok() {}
        if fds[..up_end]
            .iter()
            .any(|fd| fd.revents & crate::poller::POLLIN != 0)
        {
            // Drain until WouldBlock — TLS keeps decrypted backlog past
            // the point the kernel socket empties.
            loop {
                match upload.read(&mut tmp) {
                    Ok(0) => {
                        note_upload_dead(&core);
                        break;
                    }
                    Ok(n) => {
                        if core.sess.cfg.is_stream_one() {
                            if parser.feed(&tmp[..n]).is_err() {
                                core.sess.kill("http response parse error");
                                return;
                            }
                            deliver(&core, &mut parser);
                        }
                        // packet/stream-up: upload-conn bytes are drained
                        // without parsing (`tcpSocket:didReadData:` skips
                        // llhttp for the upload socket).
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => {
                        note_upload_dead(&core);
                        break;
                    }
                }
            }
        }
        if let Some(dl) = download.as_mut() {
            if fds[up_end..dl_end]
                .iter()
                .any(|fd| fd.revents & crate::poller::POLLIN != 0)
            {
                loop {
                    match dl.read(&mut tmp) {
                        Ok(0) => {
                            // `tcpSocketDidDisconnect:` — download death
                            // is member EOF.
                            member_eof(&core);
                            download = None;
                            break;
                        }
                        Ok(n) => {
                            if parser.feed(&tmp[..n]).is_err() {
                                core.sess.kill("http response parse error");
                                return;
                            }
                            deliver(&core, &mut parser);
                        }
                        Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                        Err(_) => {
                            member_eof(&core);
                            download = None;
                            break;
                        }
                    }
                }
            }
        }
        if core.st.lock().unwrap().dead {
            core.cv.notify_all();
            return;
        }
        if download.is_none() && core.st.lock().unwrap().upload_dead {
            return;
        }
    }
}

/// `parseHTTPBody:` → `muxSession:didReadData:` — push parsed body bytes
/// onto the member queue and wake its read side.
fn deliver(core: &Arc<Xhttp1Core>, parser: &mut Http1Reader) {
    let body = parser.take_body();
    if body.is_empty() {
        return;
    }
    {
        let mut st = core.st.lock().unwrap();
        st.q.extend(body);
    }
    core.cv.notify_all();
    let _ = core.wake_wr.send(&[0]);
}

/// `tcpSocketDidDisconnect:` — the upload conn died. On stream-one the
/// member dies with it; on the split modes upload death just detaches
/// (`writeData:` on the nil socket becomes a silent no-op).
fn note_upload_dead(core: &Arc<Xhttp1Core>) {
    if core.sess.cfg.is_stream_one() {
        member_eof(core);
    } else {
        core.st.lock().unwrap().upload_dead = true;
    }
}

/// `muxSession:didDisconnectWithStreamId:` — download-side EOF.
fn member_eof(core: &Arc<Xhttp1Core>) {
    {
        let mut st = core.st.lock().unwrap();
        st.ended = true;
    }
    core.cv.notify_all();
    let _ = core.wake_wr.send(&[0]);
}

// ---------------------------------------------------------------------------
// `Xhttp1Member` — the member-facing `Stream` half of a `DLWXHTTP1Socket`.
// ---------------------------------------------------------------------------

pub(crate) struct Xhttp1Member {
    core: Arc<Xhttp1Core>,
    wake_rd: std::net::UdpSocket,
}

impl Xhttp1Member {
    /// `wake_rd` bytes accumulate; drain them after state changes like
    /// h2mux's member does.
    fn drain_wake(&self) {
        let mut b = [0u8; 64];
        while self.wake_rd.recv(&mut b).is_ok() {}
    }
}

impl Read for Xhttp1Member {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let core = &self.core;
        let mut st = core.st.lock().unwrap();
        loop {
            let n = st.q.len().min(buf.len());
            if n > 0 {
                for (i, b) in st.q.drain(..n).enumerate() {
                    buf[i] = b;
                }
                self.drain_wake();
                return Ok(n);
            }
            if st.ended {
                self.drain_wake();
                return Ok(0);
            }
            if let Some(reason) = st.err.clone() {
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if let Some(reason) = core.sess.st.lock().unwrap().dead.clone() {
                self.drain_wake();
                return Err(io::Error::new(io::ErrorKind::BrokenPipe, reason));
            }
            if core.nb.load(Ordering::SeqCst) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            st = core.cv.wait(st).unwrap();
        }
    }
}

impl Write for Xhttp1Member {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if self.core.closed.load(Ordering::SeqCst) {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "xhttp stream ended",
            ));
        }
        self.core.write_data(buf)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

impl Stream for Xhttp1Member {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Xhttp1Member {
            core: self.core.clone(),
            wake_rd: self.wake_rd.try_clone()?,
        }))
    }

    /// `closeStreamWithId:` — member close tears the socket pair down.
    fn shutdown_write(&self) -> io::Result<()> {
        self.core.close();
        Ok(())
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.core.nb.store(on, Ordering::SeqCst);
        Ok(())
    }

    fn shareable_across_threads(&self) -> bool {
        true
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.wake_rd))
    }
}

impl Drop for Xhttp1Member {
    fn drop(&mut self) {
        self.core.close();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn srv() -> Server {
        Server {
            kind: "Vmess".into(),
            host: "example.com".into(),
            port: 443,
            obfs: "xhttp".into(),
            ..Server::default()
        }
    }

    fn cfg_with(opts: &str) -> XhttpConfig {
        let mut s = srv();
        s.obfs_param = opts.into();
        XhttpConfig::from_server(&s).unwrap()
    }

    // ---- DLWXHTTPConfig -------------------------------------------------

    /// `-[DLWServer upgrade]` — an xhttp node whose `mode` is empty takes
    /// the mode from `reserved` when it names one; a non-mode `reserved`
    /// (e.g. a fragment spec) still falls through to the default arm.
    #[test]
    fn reserved_names_the_mode_when_mode_is_empty() {
        let mut s = srv();
        s.reserved = "stream-one".into();
        assert!(XhttpConfig::from_server(&s).unwrap().is_stream_one());
        s.reserved = "stream-up".into();
        assert!(XhttpConfig::from_server(&s).unwrap().is_stream_up());
        s.reserved = "1,10-30,0-0,tlshello".into();
        assert!(XhttpConfig::from_server(&s).unwrap().is_packet_up());
        // An explicit `mode` wins over `reserved`.
        s.reserved = "stream-one".into();
        s.mode = "packet-up".into();
        assert!(XhttpConfig::from_server(&s).unwrap().is_packet_up());
    }

    #[test]
    fn defaults_are_packet_up_h1() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        assert!(c.is_packet_up());
        assert_eq!(c.http_version, 1);
        assert_eq!(c.host, "example.com");
        assert_eq!(c.port, 443);
        // packet-up forces noGRPCHeader (initWithServer tail).
        assert!(c.no_grpc_header);
        assert_eq!(c.sc_min_posts_interval_ms, RangeCfg::new(30, 30));
        assert_eq!(c.session_key, "");
        assert_eq!(c.session_placement, "path");
    }

    #[test]
    fn host_chain_prefers_obfs_host_then_peer() {
        let mut s = srv();
        s.obfs_param = r#"{"host":"cdn.example.com"}"#.into();
        s.peer = "peer.example.com".into();
        let c = XhttpConfig::from_server(&s).unwrap();
        assert_eq!(c.host, "cdn.example.com");
        s.obfs_param = String::new();
        let c = XhttpConfig::from_server(&s).unwrap();
        assert_eq!(c.host, "peer.example.com");
        s.peer = String::new();
        let c = XhttpConfig::from_server(&s).unwrap();
        assert_eq!(c.host, "example.com");
    }

    #[test]
    fn mode_selection() {
        for (m, want) in [
            ("stream-one", MODE_STREAM_ONE),
            ("stream-up", MODE_STREAM_UP),
            ("packet-up", MODE_PACKET_UP),
            ("", MODE_PACKET_UP),
            ("garbage", MODE_PACKET_UP),
        ] {
            let mut s = srv();
            s.mode = m.into();
            let c = XhttpConfig::from_server(&s).unwrap();
            assert_eq!(c.mode, want, "mode {m:?}");
            assert_eq!(c.is_stream_one(), want == MODE_STREAM_ONE);
        }
    }

    #[test]
    fn raw_public_key_defaults_stream_up() {
        // `rawPublicKey.length != 0` — the decoded `publicKey` field —
        // picks `stream-up` over the `packet-up` default; "AAAA" decodes
        // to 3 bytes which still counts.
        let mut s = srv();
        s.public_key = "AAAA".into();
        let c = XhttpConfig::from_server(&s).unwrap();
        assert!(c.is_stream_up());
    }

    /// `tlsSettingsWithPeer:`'s xhttp ALPN arm — the configured list
    /// survives only as a single non-"h2" entry without a 32-byte
    /// `rawPublicKey`; everything else is forced to `[h2, http/1.1]`.
    #[test]
    fn xhttp_wire_alpns_follow_the_binary_gate() {
        let h2_pair = || vec![b"h2".to_vec(), b"http/1.1".to_vec()];
        // No alpn → the default pair (xhttp emits h2 ALPN bare).
        let s = srv();
        assert_eq!(xhttp_wire_alpns(&s), h2_pair());
        // A single "h2" entry → still the default pair.
        let mut s = srv();
        s.alpn = "h2".into();
        assert_eq!(xhttp_wire_alpns(&s), h2_pair());
        // A single non-h2 entry, no REALITY key → verbatim.
        let mut s = srv();
        s.alpn = "dot".into();
        assert_eq!(xhttp_wire_alpns(&s), vec![b"dot".to_vec()]);
        // Multi-entry → the default pair regardless of content.
        let mut s = srv();
        s.alpn = "dot,h3".into();
        assert_eq!(xhttp_wire_alpns(&s), h2_pair());
        // A single non-h2 entry with a 32-byte rawPublicKey → default.
        let mut s = srv();
        s.alpn = "dot".into();
        s.public_key = crate::doh::base64url(&[7u8; 32]);
        assert_eq!(xhttp_wire_alpns(&s), h2_pair());
        // ...and a short key does NOT trip the REALITY arm.
        let mut s = srv();
        s.alpn = "dot".into();
        s.public_key = "AAAA".into();
        assert_eq!(xhttp_wire_alpns(&s), vec![b"dot".to_vec()]);
        // The accessor's charset split — `alpn="h2 http/1.1"` parses to
        // two entries, so the forced pair applies.
        let mut s = srv();
        s.alpn = "h2 http/1.1".into();
        assert_eq!(xhttp_wire_alpns(&s), h2_pair());
    }

    #[test]
    fn http_version_gates() {
        let mut s = srv();
        s.tls = true;
        s.alpn = "h2".into();
        assert_eq!(XhttpConfig::from_server(&s).unwrap().http_version, 2);
        s.alpn = "h3".into();
        assert_eq!(XhttpConfig::from_server(&s).unwrap().http_version, 3);
        s.alpn = "h3,h2".into();
        assert_eq!(XhttpConfig::from_server(&s).unwrap().http_version, 2);
        s.alpn = "http/1.1".into();
        assert_eq!(XhttpConfig::from_server(&s).unwrap().http_version, 1);
        s.tls = false;
        s.alpn = "h2".into();
        assert_eq!(XhttpConfig::from_server(&s).unwrap().http_version, 1);
    }

    #[test]
    fn options_normalize() {
        let c = cfg_with(
            r#"{"options":{"uplinkHTTPMethod":"post","sessionPlacement":"header",
                "seqPlacement":"query","uplinkDataPlacement":"cookie"}}"#,
        );
        assert_eq!(c.uplink_http_method, "POST");
        assert_eq!(c.session_key, "X-Session");
        assert_eq!(c.seq_key, "x_seq");
        assert_eq!(c.uplink_data_key, "x_data");
        // packet-up keeps cookie placement.
        assert_eq!(c.uplink_data_placement, "cookie");
    }

    #[test]
    fn stream_mode_forces_uplink_auto() {
        let mut s = srv();
        s.mode = "stream-up".into();
        s.obfs_param = r#"{"options":{"uplinkDataPlacement":"header"}}"#.into();
        let c = XhttpConfig::from_server(&s).unwrap();
        assert_eq!(c.uplink_data_placement, "auto");
        assert!(c.is_stream_up());
    }

    #[test]
    fn range_parse_forms() {
        let c = cfg_with(r#"{"options":{"xPaddingBytes":"30-40"}}"#);
        assert_eq!(c.x_padding_bytes, RangeCfg::new(30, 40));
        let c = cfg_with(r#"{"options":{"xPaddingBytes":77}}"#);
        assert_eq!(c.x_padding_bytes, RangeCfg::new(77, 77));
        // reversed pair is swapped by `rangeWithFrom:to:`.
        assert_eq!(RangeCfg::new(9, 3), RangeCfg::new(3, 9));
    }

    #[test]
    fn session_id_default_hex32() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        let id = c.generate_session_id();
        assert_eq!(id.len(), 32);
        assert!(id
            .bytes()
            .all(|b| b.is_ascii_hexdigit() && !b.is_ascii_uppercase()));
    }

    #[test]
    fn session_id_uuid_shape() {
        let c = cfg_with(r#"{"options":{"sessionTable":"uuid"}}"#);
        let id = c.generate_session_id();
        assert_eq!(id.len(), 36);
        for (i, b) in id.bytes().enumerate() {
            if matches!(i, 8 | 13 | 18 | 23) {
                assert_eq!(b, b'-');
            } else {
                assert!(b.is_ascii_hexdigit() && !b.is_ascii_lowercase());
            }
        }
        // version 4, variant bits
        assert_eq!(id.as_bytes()[14], b'4');
    }

    #[test]
    fn session_id_table_sampling() {
        let c = cfg_with(r#"{"options":{"sessionTable":"hex","sessionLength":"20-20"}}"#);
        for _ in 0..8 {
            let id = c.generate_session_id();
            assert_eq!(id.len(), 20);
            assert!(id.bytes().all(|b| b"0123456789abcdef".contains(&b)));
        }
    }

    #[test]
    fn session_id_unsafe_table_falls_back_to_hex() {
        // '!' is not RFC3986-unreserved → normalized table is empty.
        let c = cfg_with(r#"{"options":{"sessionTable":"ab!cd"}}"#);
        let id = c.generate_session_id();
        assert_eq!(id.len(), 32);
        assert!(id.bytes().all(|b| b.is_ascii_hexdigit()));
    }

    // ---- request construction --------------------------------------------

    fn last_header<'a>(r: &'a XhttpRequest, name: &str) -> Option<&'a [u8]> {
        r.headers
            .iter()
            .rev()
            .find(|(n, _)| n.eq_ignore_ascii_case(name.as_bytes()))
            .map(|(_, v)| v.as_slice())
    }

    #[test]
    fn meta_path_append_nonobfs() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        let r = request_with(&c, "POST", Some("SID"), Some("7"), None, false);
        assert!(r.path.starts_with('/'), "{}", r.path);
        assert!(
            r.path.contains("/SID/7"),
            "path appends sid/seq: {}",
            r.path
        );
    }

    #[test]
    fn meta_query_placement_obfs() {
        let c = cfg_with(
            r#"{"options":{"xPaddingObfsMode":true,"sessionPlacement":"query",
                "seqPlacement":"query"}}"#,
        );
        let r = request_with(&c, "GET", Some("SID"), Some("9"), None, false);
        assert!(r.path.contains("x_session=SID"), "{}", r.path);
        assert!(r.path.contains("x_seq=9"), "{}", r.path);
    }

    #[test]
    fn meta_header_and_cookie_placement() {
        let c = cfg_with(
            r#"{"options":{"xPaddingObfsMode":true,"sessionPlacement":"header",
                "seqPlacement":"cookie"}}"#,
        );
        let r = request_with(&c, "GET", Some("SID"), Some("9"), None, false);
        assert_eq!(last_header(&r, "X-Session"), Some(b"SID".as_slice()));
        assert_eq!(last_header(&r, "Cookie"), Some(b"x_seq=9".as_slice()));
    }

    #[test]
    fn uplink_payload_body_default() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        let r = request_with(
            &c,
            "POST",
            Some("S"),
            Some("0"),
            Some(b"hello".to_vec()),
            false,
        );
        assert_eq!(r.body.as_deref(), Some(b"hello".as_slice()));
    }

    #[test]
    fn uplink_payload_header_chunks() {
        let c = cfg_with(r#"{"options":{"uplinkDataPlacement":"header","uplinkChunkSize":3000}}"#);
        let r = request_with(
            &c,
            "POST",
            Some("S"),
            Some("0"),
            Some(b"hello".to_vec()),
            false,
        );
        assert!(r.body.is_none());
        // "hello" → base64url-nopad "aGVsbG8"
        assert_eq!(last_header(&r, "X-Data-0"), Some(b"aGVsbG8".as_slice()));
    }

    #[test]
    fn uplink_payload_cookie_chunks() {
        let c = cfg_with(r#"{"options":{"uplinkDataPlacement":"cookie"}}"#);
        let r = request_with(
            &c,
            "POST",
            Some("S"),
            Some("0"),
            Some(b"hello".to_vec()),
            false,
        );
        assert!(r.body.is_none());
        assert_eq!(
            last_header(&r, "Cookie"),
            Some(b"x_data_0=aGVsbG8".as_slice())
        );
    }

    #[test]
    fn uplink_payload_stream_mode_untouched() {
        let mut s = srv();
        s.mode = "stream-one".into();
        s.obfs_param = r#"{"options":{"uplinkDataPlacement":"cookie"}}"#.into();
        let c = XhttpConfig::from_server(&s).unwrap();
        let r = request_with(&c, "POST", None, None, Some(b"raw".to_vec()), true);
        assert_eq!(r.body.as_deref(), Some(b"raw".as_slice()));
    }

    #[test]
    fn padding_default_goes_to_referer() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        let r = request_with(&c, "GET", None, None, None, false);
        let referer = last_header(&r, "Referer").expect("Referer header");
        let text = std::str::from_utf8(referer).unwrap();
        assert!(text.starts_with("https://example.com/"), "{text}");
        assert!(text.contains("x_padding="), "{text}");
        let pad = text.split("x_padding=").nth(1).unwrap();
        assert!(pad.len() >= 100 && pad.bytes().all(|b| b == b'x'));
    }

    #[test]
    fn padding_header_placement_obfs() {
        let c = cfg_with(
            r#"{"options":{"xPaddingObfsMode":true,"xPaddingPlacement":"header",
                "xPaddingBytes":50}}"#,
        );
        let r = request_with(&c, "GET", None, None, None, false);
        let pad = last_header(&r, "X-Padding").expect("X-Padding");
        assert_eq!(pad.len(), 50);
        assert!(pad.iter().all(|&b| b == b'x'));
    }

    #[test]
    fn padding_tokenish_charset() {
        let c = cfg_with(r#"{"options":{"xPaddingMethod":"tokenish","xPaddingBytes":64}}"#);
        let r = request_with(&c, "GET", None, None, None, false);
        let referer = last_header(&r, "Referer").unwrap();
        let text = std::str::from_utf8(referer).unwrap();
        let pad = text.split("x_padding=").nth(1).unwrap();
        assert_eq!(pad.len(), 64);
        assert!(pad.bytes().all(|b| b.is_ascii_alphanumeric()));
    }

    #[test]
    fn request_tail_headers() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        let r = request_with(&c, "POST", None, None, None, true);
        assert_eq!(
            last_header(&r, "accept-encoding"),
            Some(b"identity".as_slice())
        );
        assert!(last_header(&r, "user-agent").is_some());
        // packet-up → noGRPCHeader → no grpc content-type.
        assert!(last_header(&r, "content-type").is_none());

        let mut s = srv();
        s.mode = "stream-up".into();
        let c = XhttpConfig::from_server(&s).unwrap();
        let r = request_with(&c, "POST", None, None, None, true);
        assert_eq!(
            last_header(&r, "content-type"),
            Some(b"application/grpc".as_slice())
        );
    }

    #[test]
    fn http1_serialize_order() {
        let c = XhttpConfig::from_server(&srv()).unwrap();
        let req = XhttpRequest {
            path: "/a/b".into(),
            headers: vec![(b"X-One".to_vec(), b"1".to_vec())],
            body: Some(b"xx".to_vec()),
        };
        let wire = http1_header_data(&c, &req, "POST", None, Some(2), true, Some("close"));
        let text = String::from_utf8(wire).unwrap();
        assert_eq!(
            text,
            "POST /a/b HTTP/1.1\r\nHost: example.com\r\nContent-Length: 2\r\n\
             Transfer-Encoding: chunked\r\nConnection: close\r\nX-One: 1\r\n\r\n"
        );
    }

    #[test]
    fn configured_headers_reserved_names_dropped() {
        let c = cfg_with(
            r#"{"headers":{"Host":"evil","Referer":"x","X-Keep":"1","Accept-Encoding":"gzip"}}"#,
        );
        assert_eq!(c.headers.len(), 1);
        assert_eq!(c.headers[0].0, b"X-Keep");
        // a surviving custom header flips hasUserAgent (binary's own gate).
        assert!(c.has_user_agent);
    }

    // ---- HTTP/1 response reader -------------------------------------------

    #[test]
    fn reader_content_length() {
        let mut r = Http1Reader::new();
        r.feed(b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhe")
            .unwrap();
        r.feed(b"llo").unwrap();
        assert_eq!(r.take_body(), b"hello");
        assert!(r.done());
    }

    #[test]
    fn reader_chunked_with_trailers() {
        let mut r = Http1Reader::new();
        r.feed(b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n")
            .unwrap();
        r.feed(b"3\r\nfoo\r\n4;x=1\r\nbar!\r\n0\r\nX-T: z\r\n\r\n")
            .unwrap();
        assert_eq!(r.take_body(), b"foobar!");
        assert!(r.done());
    }

    #[test]
    fn reader_till_eof_accumulates() {
        let mut r = Http1Reader::new();
        r.feed(b"HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nabc")
            .unwrap();
        r.feed(b"def").unwrap();
        assert_eq!(r.take_body(), b"abcdef");
        assert!(!r.done());
    }

    #[test]
    fn reader_status_no_body() {
        for status in [
            b"HTTP/1.1 204 No Content" as &[u8],
            b"HTTP/1.1 304 X",
            b"HTTP/1.1 100 C",
        ] {
            let mut r = Http1Reader::new();
            let mut line = status.to_vec();
            line.extend_from_slice(b"\r\n\r\n");
            r.feed(&line).unwrap();
            assert!(r.done());
        }
    }

    #[test]
    fn reader_parse_errors() {
        let mut r = Http1Reader::new();
        assert_eq!(r.feed(b"GARBAGE\r\n\r\n"), Err("http response parse error"));
        let mut r = Http1Reader::new();
        assert_eq!(
            r.feed(b"HTTP/1.1 200 OK\r\nBad Header Line\r\n\r\n"),
            Err("http response parse error")
        );
        let mut r = Http1Reader::new();
        r.feed(b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n")
            .unwrap_err();
    }

    #[test]
    fn reader_stray_bytes_after_complete() {
        let mut r = Http1Reader::new();
        r.feed(b"HTTP/1.1 204 No Content\r\n\r\n").unwrap();
        assert_eq!(r.feed(b"x"), Err("http response parse error"));
    }

    // ---- packet-up pacing / splitting --------------------------------------

    #[test]
    fn packet_bodies_split_at_sc_max() {
        let c = cfg_with(r#"{"options":{"scMaxEachPostBytes":4}}"#);
        let parts = packet_bodies(&c, b"0123456789");
        assert_eq!(parts.len(), 3);
        assert_eq!(parts[0], b"0123");
        assert_eq!(parts[2], b"89");
    }

    #[test]
    fn packet_bodies_stream_modes_single() {
        let mut s = srv();
        s.mode = "stream-one".into();
        let c = XhttpConfig::from_server(&s).unwrap();
        assert_eq!(packet_bodies(&c, b"0123456789").len(), 1);
        // empty produces no packets in packet-up.
        let c = XhttpConfig::from_server(&srv()).unwrap();
        assert!(packet_bodies(&c, b"").is_empty());
    }

    #[test]
    fn pacing_window() {
        assert_eq!(next_scheduled_write_time(None, 30), 0);
        let fresh = Instant::now();
        let rem = next_scheduled_write_time(Some(fresh), 30);
        assert!(rem > 0 && rem <= 30);
        let stale = Instant::now() - Duration::from_secs(1);
        assert_eq!(next_scheduled_write_time(Some(stale), 30), 0);
    }

    // ---- live member over loopback TCP --------------------------------------

    /// Read until `\r\n\r\n` or timeout — returns head + any buffered tail.
    fn read_head(s: &mut TcpStream) -> Vec<u8> {
        s.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let mut buf = Vec::new();
        let mut tmp = [0u8; 4096];
        while !buf.windows(4).any(|w| w == b"\r\n\r\n") {
            let n = s.read(&mut tmp).unwrap();
            assert!(n > 0, "eof before head");
            buf.extend_from_slice(&tmp[..n]);
        }
        buf
    }

    #[test]
    fn packet_up_member_loopback() {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let mut s = srv();
        s.host = "127.0.0.1".into();
        s.port = port;
        // no pacing in tests — write posts immediately.
        s.obfs_param = r#"{"options":{"scMinPostsIntervalMs":0,"xPaddingBytes":0}}"#.into();
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            // upload conn first, then download (`start` order).
            let (mut up, _) = listener.accept().unwrap();
            let (mut dl, _) = listener.accept().unwrap();
            let get = read_head(&mut dl);
            let text = String::from_utf8_lossy(&get);
            assert!(text.starts_with("GET /"), "{text}");
            assert!(text.contains("Connection: close"), "{text}");
            // read one POST (headers + 4-byte body).
            let post = read_head(&mut up);
            let ptext = String::from_utf8_lossy(&post);
            assert!(ptext.starts_with("POST /"), "{ptext}");
            assert!(ptext.contains("Content-Length: 4"), "{ptext}");
            assert!(post.ends_with(b"PING"), "{ptext}");
            // respond on the download conn.
            dl.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nPONG")
                .unwrap();
            dl.flush().unwrap();
            std::thread::sleep(Duration::from_millis(150));
            (up, dl)
        });

        let mut member = sess.open().unwrap();
        member.write_all(b"PING").unwrap();
        let mut buf = [0u8; 16];
        let n = member.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"PONG");
        let (_up, _dl) = handle.join().unwrap();
        drop(member);
        assert_eq!(sess.stream_count(), 0);
    }

    #[test]
    fn stream_one_member_loopback() {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let mut s = srv();
        s.host = "127.0.0.1".into();
        s.port = port;
        s.mode = "stream-one".into();
        s.obfs_param = r#"{"options":{"scMinPostsIntervalMs":0,"xPaddingBytes":0}}"#.into();
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            let (mut conn, _) = listener.accept().unwrap();
            let head = read_head(&mut conn);
            let text = String::from_utf8_lossy(&head);
            assert!(text.starts_with("POST "), "{text}");
            assert!(text.contains("Transfer-Encoding: chunked"), "{text}");
            // read one chunk: "4\r\nPING\r\n" — `read_head` may already have
            // swallowed it into `head`'s tail when head+chunk coalesce.
            conn.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
                .unwrap();
            let split = head
                .windows(4)
                .position(|w| w == b"\r\n\r\n")
                .map(|p| p + 4)
                .unwrap_or(head.len());
            let mut got = head[split..].to_vec();
            let mut tmp = [0u8; 256];
            while !got.ends_with(b"PING\r\n") && got.len() < 64 {
                let n = conn.read(&mut tmp).unwrap();
                assert!(n > 0);
                got.extend_from_slice(&tmp[..n]);
            }
            assert!(got.windows(4).any(|w| w == b"PING"), "{got:?}");
            conn.write_all(
                b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n4\r\nPONG\r\n0\r\n\r\n",
            )
            .unwrap();
            conn.flush().unwrap();
            conn
        });

        let mut member = sess.open().unwrap();
        member.write_all(b"PING").unwrap();
        let mut buf = [0u8; 16];
        let n = member.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"PONG");
        let _conn = handle.join().unwrap();
    }

    #[test]
    fn session_pool_lifecycle() {
        let mut s = srv();
        s.host = "127.0.0.1".into();
        s.port = 1; // nothing listens — connect fails, but pool rules hold.
        let sess = XhttpSession::connect(&s).unwrap();
        assert!(sess.usable());
        assert!(!sess.is_full());
        assert_eq!(sess.stream_count(), 0);
        // `idleSince=0` in the binary — a session that never went idle is
        // not idle-expired even at timeout 0.
        assert!(!sess.idle_expired(Duration::from_millis(0)));
        sess.kill("test teardown");
        assert!(!sess.usable());
    }

    /// Pop one complete chunked-body chunk off `acc`.
    fn take_chunk(acc: &mut Vec<u8>) -> Option<Vec<u8>> {
        let eol = acc.iter().position(|&b| b == b'\n')?;
        let hdr = std::str::from_utf8(&acc[..eol]).ok()?.trim().to_string();
        let len = usize::from_str_radix(&hdr, 16).ok()?;
        let total = eol + 1 + len + 2;
        if acc.len() < total {
            return None;
        }
        let body: Vec<u8> = acc[eol + 1..eol + 1 + len].to_vec();
        acc.drain(..total);
        Some(body)
    }

    /// Perf leg (`--ignored`): 8 MiB up then 8 MiB echoed down through
    /// the stream-one chunked dialect on a live loopback peer.
    #[test]
    #[ignore]
    fn perf_stream_one_throughput() {
        const TOTAL: usize = 8 * 1024 * 1024;
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let mut s = srv();
        s.host = "127.0.0.1".into();
        s.port = port;
        s.mode = "stream-one".into();
        s.obfs_param = r#"{"options":{"scMinPostsIntervalMs":0,"xPaddingBytes":0}}"#.into();
        let sess = XhttpSession::connect(&s).unwrap();

        let handle = std::thread::spawn(move || {
            let (mut conn, _) = listener.accept().unwrap();
            let head = read_head(&mut conn);
            assert!(String::from_utf8_lossy(&head).starts_with("POST "));
            conn.write_all(b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n")
                .unwrap();
            conn.set_read_timeout(Some(crate::testscale::dur_secs(60 as u64)))
                .unwrap();
            let mut acc: Vec<u8> = Vec::new();
            let mut echoed = 0usize;
            let mut tmp = [0u8; 64 * 1024];
            while echoed < TOTAL {
                let n = conn.read(&mut tmp).unwrap();
                assert!(n > 0, "request conn ended early at {echoed}");
                acc.extend_from_slice(&tmp[..n]);
                while let Some(body) = take_chunk(&mut acc) {
                    if body.is_empty() {
                        continue;
                    }
                    conn.write_all(&format!("{:x}\r\n", body.len()).into_bytes())
                        .unwrap();
                    conn.write_all(&body).unwrap();
                    conn.write_all(b"\r\n").unwrap();
                    echoed += body.len();
                }
            }
            conn.write_all(b"0\r\n\r\n").unwrap();
            conn.flush().unwrap();
            conn
        });

        let t0 = Instant::now();
        let mut member = sess.open().unwrap();
        let mut wr = member.dup().unwrap();
        // `wr` rides back out of the thread — a member-stream Drop
        // closes the shared member, so it must outlive the read loop.
        let writer = std::thread::spawn(move || {
            let buf = vec![0xabu8; 32 * 1024];
            let mut sent = 0usize;
            while sent < TOTAL {
                wr.write_all(&buf).unwrap();
                sent += buf.len();
            }
            (sent, wr)
        });
        let mut buf = vec![0u8; 32 * 1024];
        let mut got = 0usize;
        while got < TOTAL {
            let n = member.read(&mut buf).unwrap();
            assert!(n > 0, "member eof at {got}");
            assert!(buf[..n].iter().all(|&b| b == 0xab), "corrupt echo at {got}");
            got += n;
        }
        let (sent, _wr) = writer.join().unwrap();
        let secs = t0.elapsed().as_secs_f64();
        eprintln!(
            "xhttp h1 perf [stream-one]: {} up + {} down in {:.2}s = {:.2} MB/s",
            sent,
            got,
            secs,
            (sent + got) as f64 / secs / 1e6
        );
        let _conn = handle.join().unwrap();
    }
}
