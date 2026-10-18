//! Inbound listeners: SOCKS5 / HTTP CONNECT (mixed = sniff first byte).
//! Each connection resolves a target then hands off to a Backend.

pub mod http;
pub mod socks5;

use crate::backend::{Backend, Datagrams};
use crate::io_util::{pipe, poll_pipe, Conn, Stream};
use crate::poller::{self, PollFd, POLLIN};
use crate::relay_pool;
use crate::socks::{decode_addr, encode_addr_parts};
use std::collections::HashMap;
use std::io::{self, Read, Write};
#[cfg(test)]
use std::net::TcpStream;
use std::net::{IpAddr, Ipv4Addr, SocketAddr, TcpListener, UdpSocket};
use std::sync::Arc;
use std::thread;
use std::time::{Duration, Instant};

#[derive(Clone, Copy)]
pub enum Mode {
    Socks5,
    Http,
    Mixed,
}

/// `readLocalDataWithTag:maxLength:`'s handshake read bound — the tag
/// bitmap 0x281 gives -10/-3/-1 (and special-cased -19) a 5s read timeout
/// while every later stage and all writes run with -1 = none. The bound
/// lifts once the request is parsed and the relay takes over.
const HANDSHAKE_WAIT: Duration = Duration::from_secs(5);

/// A parsed inbound request: the target the client asked for, plus which
/// protocol's reply shape to use once the dial answers.
pub struct Request {
    /// `host:port` as the backends expect it.
    pub target: String,
    reply: Reply,
    /// `pendingData` — a non-CONNECT request head the dial writes to the
    /// node verbatim before the relay takes over (`processAndSendData`).
    /// The `rewriteRequestWithHost:path:hop:` pass runs on it after the
    /// rule consult, not during the handshake.
    head: Vec<u8>,
    /// `stream.url` — the raw request-target: CONNECT's `h:port`
    /// authority, a forward's absolute/origin URI. `None` for SOCKS5 —
    /// that arm consults `routingRuleOfDomain|Host:port:` and never sees
    /// the url tier.
    pub(crate) url: Option<String>,
    /// `User-Agent` — the UA tier of `ruleOfUrl:userAgent:host:port:`.
    pub(crate) user_agent: Option<String>,
    /// `X-Surge-Policy` — an explicit policy preempts the whole rule
    /// consult (`asyncMatchPolicyWithResult:`).
    pub(crate) policy: Option<String>,
    /// llhttp GET/HEAD — the redirect arm's 302/307 split.
    pub(crate) method_get_or_head: bool,
}

/// The answer shape a parsed request expects.
#[derive(Clone, Copy, PartialEq)]
pub(crate) enum Reply {
    Socks5,
    Socks5Udp,
    HttpConnect,
    /// `method != 5` — a plain request (GET, POST, …) forwarded as-is.
    HttpForward,
}

impl Request {
    pub(crate) fn socks5(target: String) -> Request {
        Request {
            target,
            reply: Reply::Socks5,
            head: Vec::new(),
            url: None,
            user_agent: None,
            policy: None,
            method_get_or_head: false,
        }
    }

    /// UDP ASSOCIATE: `target` is the client's hint address, kept for the
    /// log; the association binds its own socket and never dials it.
    pub(crate) fn socks5_udp(target: String) -> Request {
        Request {
            target,
            reply: Reply::Socks5Udp,
            head: Vec::new(),
            url: None,
            user_agent: None,
            policy: None,
            method_get_or_head: false,
        }
    }
}

/// What an HTTP parse hands to `asyncMatchRuleWithBlock:` — the request
/// fields the rule consult and its redirect/rewrite arms read.
#[derive(Default)]
pub(crate) struct HttpMeta {
    /// `stream.url` — the request-target verbatim.
    pub url: String,
    pub user_agent: Option<String>,
    /// `X-Surge-Policy` — `setPolicy:`'s payload.
    pub policy: Option<String>,
    pub method_get_or_head: bool,
}

impl Request {
    /// CONNECT: the target *is* the authority, and the stream's `url`
    /// records it verbatim (`on_url` accumulates the authority form).
    pub(crate) fn http(meta: HttpMeta) -> Request {
        Request {
            target: meta.url.clone(),
            reply: Reply::HttpConnect,
            head: Vec::new(),
            url: Some(meta.url),
            user_agent: meta.user_agent,
            policy: meta.policy,
            method_get_or_head: meta.method_get_or_head,
        }
    }

    /// A plain request: `host:port` from the absolute URI or the `Host`
    /// header, the raw head carried as the pending payload.
    pub(crate) fn http_forward(target: String, head: Vec<u8>, meta: HttpMeta) -> Request {
        Request {
            target,
            reply: Reply::HttpForward,
            head,
            url: Some(meta.url),
            user_agent: meta.user_agent,
            policy: meta.policy,
            method_get_or_head: meta.method_get_or_head,
        }
    }

    /// Report success to the client. Sent only once the far side answered:
    /// a node that never connected must surface as a refusal, not as a
    /// 200/0x00 followed by silence. The original sends these from
    /// `sendPendingData`, i.e. after the upstream connected.
    fn accept(&self, c: &mut Conn) -> std::io::Result<()> {
        match self.reply {
            // [ver, rep=0, rsv, atyp, bnd.addr, bnd.port]: the original fills
            // BND from the socket's localAddress - the endpoint the client
            // reached us on.
            Reply::Socks5 | Reply::Socks5Udp => {
                let rep = socks5_reply(c, 0);
                c.write_all(&rep)
            }
            Reply::HttpConnect => c.write_all(b"HTTP/1.1 200 Connection established\r\n\r\n"),
            // A forwarded request has no handshake answer of ours: the
            // node's own response is what the client is waiting for.
            Reply::HttpForward => Ok(()),
        }
    }

    /// The protocol's refusal, sent when the dial failed so the client can
    /// report the real cause instead of an abrupt close. The original's
    /// `sendCloseMessage` answers 0x01 for SOCKS5 and 503 for HTTP - any
    /// connect failure is the same generic status to the client, and the
    /// SOCKS5 head still carries the socket's localAddress as BND.
    fn refuse(&self, c: &mut Conn) {
        match self.reply {
            Reply::Socks5 | Reply::Socks5Udp => {
                let rep = socks5_reply(c, 1);
                let _ = c.write_all(&rep);
            }
            Reply::HttpConnect | Reply::HttpForward => {
                let _ = c.write_all(
                    b"HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n",
                );
            }
        }
    }

    /// The rule-reject answer — `rejectWithResult:` →
    /// `rejectDataWithResult:`'s table for HTTP kinds (plain-HTTP is the
    /// `0x1000` non-CONNECT bit), and `socks5ConnectWithType:`'s status-2
    /// reply for SOCKS5. `None` = the swallow: keep reading, answer
    /// nothing (REJECT-DROP's shape).
    fn reject_reply(&self, c: &mut Conn, name: Option<&str>, value: u64) -> Option<Vec<u8>> {
        match self.reply {
            Reply::Socks5 | Reply::Socks5Udp => Some(socks5_reply(c, 2)),
            Reply::HttpConnect => crate::reject::reject_data(name, value, false),
            Reply::HttpForward => crate::reject::reject_data(name, value, true),
        }
    }
}

/// `socks5ResponseConnectWithStatus:tag:` — `[05, status, 00, atyp | BND]`
/// where BND is the local socket's localAddress (the endpoint the client
/// reached us on), atyp 1/10 bytes for a v4 sockaddr, 4/22 for v6. A nil
/// localAddress writes nothing in the original, so an error yields an
/// empty reply.
pub(super) fn socks5_reply(c: &mut Conn, status: u8) -> Vec<u8> {
    let mut rep = Vec::with_capacity(22);
    match c.local_addr() {
        Ok(std::net::SocketAddr::V4(a)) => {
            rep.extend_from_slice(&[0x05, status, 0x00, 0x01]);
            rep.extend_from_slice(&a.ip().octets());
            rep.extend_from_slice(&a.port().to_be_bytes());
        }
        Ok(std::net::SocketAddr::V6(a)) => {
            rep.extend_from_slice(&[0x05, status, 0x00, 0x04]);
            rep.extend_from_slice(&a.ip().octets());
            rep.extend_from_slice(&a.port().to_be_bytes());
        }
        Err(_) => {}
    }
    rep
}

type Handshake = fn(&mut Conn, Option<&ShareAuth>) -> Result<Request, String>;

/// `proxyShareAuthentication` — the share credentials `reloadSettings`
/// precomputes into two comparison tokens. Feature 0x100 is armed only for
/// a non-loopback client (`socket:didAcceptNewSocket:`); the accept loop in
/// `serve` filters, so a `ShareAuth` reaching a handshake means required.
pub struct ShareAuth {
    /// `proxyShareCredentialToken` — `base64("user:pass")`, the literal tail
    /// of `Proxy-Authorization: Basic …`. `None` when a credential leg is
    /// empty: the original clears the slot and validation fails closed.
    http_token: Option<String>,
    /// `proxyShareSocks5CredentialToken` — `[ulen]user[plen]pass`. `None`
    /// when a leg overflows its one-byte length or a credential is empty.
    socks5_token: Option<Vec<u8>>,
}

impl ShareAuth {
    /// `reloadSettings`' token block: both legs non-empty produce the two
    /// tokens; anything else leaves them nil so every check fails.
    pub fn new(user: &str, password: &str) -> ShareAuth {
        if user.is_empty() || password.is_empty() {
            return ShareAuth {
                http_token: None,
                socks5_token: None,
            };
        }
        let (u, p) = (user.as_bytes(), password.as_bytes());
        let socks5_token = if u.len() > 0xFF || p.len() > 0xFF {
            None
        } else {
            let mut t = Vec::with_capacity(u.len() + p.len() + 2);
            t.push(u.len() as u8);
            t.extend_from_slice(u);
            t.push(p.len() as u8);
            t.extend_from_slice(p);
            Some(t)
        };
        ShareAuth {
            http_token: Some(crate::chain_proxy::base64::encode(format!(
                "{user}:{password}"
            ))),
            socks5_token,
        }
    }

    /// `proxyShareAuthorizationIsValid:` — leading whitespace, a
    /// case-insensitive `Basic`, at least one whitespace, then the token
    /// compared literally with surrounding whitespace trimmed.
    pub fn http_valid(&self, value: Option<&[u8]>) -> bool {
        let (Some(token), Some(b)) = (&self.http_token, value) else {
            return false;
        };
        // `whitespaceCharacterSet` is exactly space and tab — not the wider
        // ASCII set (`\n`, `\r`, `\x0C`) `is_ascii_whitespace` covers.
        let ws = |x: u8| x == b' ' || x == b'\t';
        let i = b.iter().position(|&x| !ws(x)).unwrap_or(b.len());
        if b.len() - i < 6 || !b[i..i + 5].eq_ignore_ascii_case(b"basic") || !ws(b[i + 5]) {
            return false;
        }
        let k = i
            + 5
            + b[i + 5..]
                .iter()
                .position(|&x| !ws(x))
                .unwrap_or(b.len() - i - 5);
        let e = b.iter().rposition(|&x| !ws(x)).map_or(k, |x| x + 1).max(k);
        e - k == token.len() && &b[k..e] == token.as_bytes()
    }

    /// `proxyShareSocks5AuthIsValid:` — `[01]` version then the token as a
    /// prefix; bytes past it (a pipelined request) do not count against.
    pub fn socks5_valid(&self, auth: &[u8]) -> bool {
        match &self.socks5_token {
            Some(t) => auth.len() >= t.len() + 1 && auth[0] == 1 && auth[1..1 + t.len()] == *t,
            None => false,
        }
    }
}

/// What a proxy stream needs to answer a rule question the way
/// `lookupWithPendingData:result:` asks it: the manager, a resolver for the
/// `needsResolve` detour `asyncLookupHost:` takes, the backend a DIRECT
/// answer is carried on, and the fake-IP pool the associate path reverse-
/// looks-up names through — `DLWDNSContext sharedInstance`, shared with the
/// tunnel's DNS hijack when one runs.
pub struct Consult {
    pub rules: Arc<crate::rules::Rules>,
    pub resolver: Option<Arc<crate::dns_tunnel::SharedResolver>>,
    pub direct: Option<Arc<dyn Backend>>,
    pub pool: Option<crate::udp_entry::SharedPool>,
    /// `DLWServerManager` — a vpn decision's bound server resolves to the
    /// backend that carries the flow.
    pub dispatch: Option<Arc<crate::backend::Dispatch>>,
    started: std::time::Instant,
}

impl Consult {
    pub fn new(
        rules: Arc<crate::rules::Rules>,
        resolver: Option<Arc<crate::dns_tunnel::SharedResolver>>,
        direct: Option<Arc<dyn Backend>>,
    ) -> Consult {
        Consult {
            rules,
            resolver,
            direct,
            pool: None,
            dispatch: None,
            started: std::time::Instant::now(),
        }
    }

    /// Wire the per-flow server dispatch (`serverWithName:` lookup).
    pub fn with_dispatch(mut self, dispatch: Arc<crate::backend::Dispatch>) -> Consult {
        self.dispatch = Some(dispatch);
        self
    }

    /// Wire the shared fake-IP pool (`DLWDNSContext sharedInstance`).
    pub fn with_pool(mut self, pool: crate::udp_entry::SharedPool) -> Consult {
        self.pool = Some(pool);
        self
    }

    fn now(&self) -> u64 {
        self.started.elapsed().as_secs()
    }
}

/// The fields `scheduleStreamEviction` reads on a stream: a coarse
/// lifecycle state, `lastActive` (millis since `epoch`, stamped on every
/// byte the relay moves), and a socket handle the eviction pass shuts
/// down so the stream's thread unwinds.
pub struct ShareStream {
    /// 0 = accepted, no remote yet; 1 = relaying; 2 = done.
    state: std::sync::atomic::AtomicU8,
    active_ms: std::sync::atomic::AtomicU64,
    epoch: Instant,
    /// Cancels the accepted socket's active I/O; `None` only in tests.
    kick: Option<crate::io_util::TcpCancel>,
}

impl ShareStream {
    fn stamp(&self) {
        self.active_ms.store(
            self.epoch.elapsed().as_millis() as u64,
            std::sync::atomic::Ordering::Relaxed,
        );
    }
}

/// `DLWProxyTunnel.streams` — one weak entry per accepted connection plus
/// the `streamEvictionScheduled` dedup flag.
struct ShareTable {
    epoch: Instant,
    streams: std::sync::Mutex<Vec<std::sync::Weak<ShareStream>>>,
    scheduled: std::sync::atomic::AtomicBool,
}

/// The eviction pass `sub_1000B12E4` runs: at `count >= 0x200` walk the
/// table and disconnect the best victim — a closed/finished stream first
/// (`flags & 0x80`, priority 0), then a never-connected one (1 — this arm
/// also covers `isResponseCompleted` flows, i.e. the script early-response
/// writes `writeLocalWithEarlyData:` marks; ordinary relays never raise
/// flag 0x8 since `writeLocalWithData:` does not), then a relay whose
/// last activity is over 10 s old (2); a live relay under 10 s is skipped,
/// as are `0x200000` dequeued and `0x1` disconnecting streams. Ties go to
/// the older `lastActive`. One victim per pass.
fn evict_stream(table: &ShareTable) -> Option<Arc<ShareStream>> {
    let now_ms = table.epoch.elapsed().as_millis() as u64;
    let victim = {
        let mut list = table.streams.lock().unwrap();
        list.retain(|w| w.upgrade().is_some());
        if list.len() < 0x200 {
            return None;
        }
        let mut best: Option<(u8, u64, Arc<ShareStream>)> = None;
        for w in list.iter() {
            let Some(e) = w.upgrade() else { continue };
            let last = e.active_ms.load(std::sync::atomic::Ordering::Relaxed);
            let prio = match e.state.load(std::sync::atomic::Ordering::Relaxed) {
                2 => 0u8,
                0 => 1,
                1 if now_ms.saturating_sub(last) > 10_000 => 2,
                _ => continue,
            };
            let better = match &best {
                None => true,
                Some((p, t, _)) => prio < *p || (prio == *p && last < *t),
            };
            if better {
                best = Some((prio, last, e));
            }
        }
        best.map(|(_, _, e)| e)
    };
    if let Some(v) = &victim {
        if let Some(kick) = &v.kick {
            let _ = kick.kill();
        }
        v.state.store(2, std::sync::atomic::Ordering::Relaxed);
    }
    victim
}

/// A `Stream` whose byte movement stamps the share-table entry's
/// `lastActive` — what the eviction pass reads to judge idleness.
struct ActivityStream {
    inner: Box<dyn Stream>,
    entry: Arc<ShareStream>,
}

impl Read for ActivityStream {
    fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
        let n = self.inner.read(buf)?;
        if n > 0 {
            self.entry.stamp();
        }
        Ok(n)
    }
}

impl Write for ActivityStream {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        let n = self.inner.write(buf)?;
        if n > 0 {
            self.entry.stamp();
        }
        Ok(n)
    }
    fn flush(&mut self) -> std::io::Result<()> {
        self.inner.flush()
    }
}

impl Stream for ActivityStream {
    fn dup(&self) -> std::io::Result<Box<dyn Stream>> {
        Ok(Box::new(ActivityStream {
            inner: self.inner.dup()?,
            entry: Arc::clone(&self.entry),
        }))
    }
    fn shutdown_write(&self) -> std::io::Result<()> {
        self.inner.shutdown_write()
    }
    fn kill(&self) -> std::io::Result<()> {
        self.inner.kill()
    }
    fn set_nonblocking(&self, on: bool) -> std::io::Result<()> {
        self.inner.set_nonblocking(on)
    }
    fn shareable_across_threads(&self) -> bool {
        self.inner.shareable_across_threads()
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.inner.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> std::io::Result<()> {
        self.inner.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }
    fn set_read_timeout(&self, d: Option<Duration>) -> std::io::Result<()> {
        self.inner.set_read_timeout(d)
    }
    fn is_tls(&self) -> bool {
        self.inner.is_tls()
    }
}

/// `valueForHeaderField:` — the first header line's value in `head`
/// (`Name: value`), compared case-insensitively.
fn head_header_value<'a>(head: &'a [u8], name: &str) -> Option<&'a [u8]> {
    let mut pos = head.iter().position(|&c| c == b'\n')? + 1;
    while pos < head.len() {
        let end = head[pos..]
            .iter()
            .position(|&c| c == b'\n')
            .map(|i| pos + i + 1)
            .unwrap_or(head.len());
        let bare = head[pos..end]
            .strip_suffix(b"\r\n")
            .unwrap_or(&head[pos..end]);
        if bare.is_empty() {
            break;
        }
        if let Some(c) = bare.iter().position(|&c| c == b':') {
            let (n, v) = bare.split_at(c);
            if n.eq_ignore_ascii_case(name.as_bytes()) {
                let v = &v[1..];
                let v = match v.strip_prefix(b" ") {
                    Some(t) => t,
                    None => v,
                };
                return Some(v);
            }
        }
        pos = end;
    }
    None
}

/// How the request body is framed after its head — the parser contract
/// `isRequestCompleted` reduces to: chunked wins over Content-Length
/// (RFC 9112 order), a declared length bounds, else no body.
#[derive(Clone, Copy, PartialEq)]
enum BodyFrame {
    None,
    Len(usize),
    Chunks,
}

fn body_frame(head: &[u8]) -> BodyFrame {
    if let Some(te) = head_header_value(head, "Transfer-Encoding") {
        if te
            .split(|&c| c == b',')
            .any(|t| t.trim_ascii().eq_ignore_ascii_case(b"chunked"))
        {
            return BodyFrame::Chunks;
        }
    }
    match head_header_value(head, "Content-Length")
        .and_then(|v| String::from_utf8_lossy(v).trim().parse::<usize>().ok())
    {
        Some(n) if n > 0 => BodyFrame::Len(n),
        _ => BodyFrame::None,
    }
}

/// One body fragment onward — streamed to `remote`, or buffered into
/// `sink` when the caller is collecting the body for a rewrite.
fn fwd_fragment(
    remote: &mut Option<&mut Box<dyn Stream>>,
    sink: &mut Vec<u8>,
    b: &[u8],
) -> std::io::Result<()> {
    match remote.as_deref_mut() {
        Some(r) => r.write_all(b),
        None => {
            sink.extend_from_slice(b);
            Ok(())
        }
    }
}

/// Copy `n` bytes `conn -> remote` (a Content-Length body) — or the whole
/// chunk stream for `Chunks`: each `<hex>\r\n` line then `n+2` bytes, a
/// `0` chunk then trailer lines to the blank line. Returns the buffered
/// bytes when `remote` is None (the buffered-rewrite/drain path).
fn forward_body(
    conn: &mut Conn,
    remote: Option<&mut Box<dyn Stream>>,
    frame: BodyFrame,
) -> std::io::Result<Vec<u8>> {
    let mut remote = remote;
    let mut sink = Vec::new();
    match frame {
        BodyFrame::None => {}
        BodyFrame::Len(n) => {
            let mut left = n;
            while left > 0 {
                let chunk = conn.read_n(left.min(65536))?;
                if chunk.is_empty() {
                    break;
                }
                left -= chunk.len();
                fwd_fragment(&mut remote, &mut sink, &chunk)?;
            }
        }
        BodyFrame::Chunks => loop {
            let line = conn.read_line_bounded(4096)?;
            if line.is_empty() {
                break;
            }
            fwd_fragment(&mut remote, &mut sink, &line)?;
            let text = String::from_utf8_lossy(&line);
            let size =
                usize::from_str_radix(text.split(';').next().unwrap_or("").trim(), 16).unwrap_or(0);
            if size == 0 {
                // Terminal chunk: trailer lines until the blank one.
                loop {
                    let t = conn.read_line_bounded(4096)?;
                    if t.is_empty() {
                        break;
                    }
                    fwd_fragment(&mut remote, &mut sink, &t)?;
                    if t == b"\r\n" || t == b"\n" {
                        break;
                    }
                }
                break;
            }
            let mut left = size + 2; // data + CRLF
            while left > 0 {
                let chunk = conn.read_n(left.min(65536))?;
                if chunk.is_empty() {
                    break;
                }
                left -= chunk.len();
                fwd_fragment(&mut remote, &mut sink, &chunk)?;
            }
        },
    }
    Ok(sink)
}

/// llhttp's request-line gate reduced: a known method token, a target,
/// and an `HTTP/` version. Anything else errors at offset 0 — the parser
/// consumes nothing, so the chunk lands in `pendingData` and head
/// accumulation restarts on the next line. The method table is llhttp's
/// own (lenient flags in `setType:` widen versions, not methods).
fn request_line_shaped(line: &[u8]) -> bool {
    let mut parts = line.split(|&c| c == b' ');
    let (Some(method), Some(target), Some(version)) = (parts.next(), parts.next(), parts.next())
    else {
        return false;
    };
    const METHODS: &[&[u8]] = &[
        b"ACL",
        b"ANNOUNCE",
        b"BIND",
        b"CHECKOUT",
        b"CONNECT",
        b"COPY",
        b"DELETE",
        b"DESCRIBE",
        b"FLUSH",
        b"GET",
        b"GET_PARAMETER",
        b"HEAD",
        b"LINK",
        b"LOCK",
        b"M-SEARCH",
        b"MERGE",
        b"MKACTIVITY",
        b"MKCALENDAR",
        b"MKCOL",
        b"MOVE",
        b"NOTIFY",
        b"OPTIONS",
        b"PATCH",
        b"PAUSE",
        b"PLAY",
        b"POST",
        b"PRI",
        b"PROPFIND",
        b"PROPPATCH",
        b"PURGE",
        b"PUT",
        b"QUERY",
        b"REBIND",
        b"RECORD",
        b"REDIRECT",
        b"REPORT",
        b"SEARCH",
        b"SETUP",
        b"SET_PARAMETER",
        b"SOURCE",
        b"SUBSCRIBE",
        b"TEARDOWN",
        b"TRACE",
        b"UNBIND",
        b"UNLINK",
        b"UNLOCK",
        b"UNSUBSCRIBE",
    ];
    METHODS.contains(&method)
        && !target.is_empty()
        && version.len() >= 6
        && version.starts_with(b"HTTP/")
        && version[5].is_ascii_digit()
}

/// `startScriptResponseStream`'s mounted rewrite state for one consult —
/// the matched rule actions plus the set's `responseEnabled` one-shot
/// (`executeWithHTTPResponse:` flips it off, so a later response on the
/// same consult is raw until the next consult arms a fresh cell entry).
pub(crate) struct RespArm {
    pub actions: std::sync::Arc<Vec<crate::rules::RewriteAction>>,
    /// `isResponseBodyRequired` — buffer to message-complete rather than
    /// header-complete before executing.
    pub needs_body: bool,
    /// `_responseEnabled` — consumed by the first execution.
    enabled: std::sync::atomic::AtomicBool,
}

/// The shared cell the consult arm installs into and the response pump
/// reads — `_httpRewriteSet` on the stream.
pub(crate) struct RespArmCell {
    cell: std::sync::Mutex<Option<std::sync::Arc<RespArm>>>,
    /// The pump's per-chunk "maybe armed" read — a single atomic load on
    /// the uncontended path, so a flow with nothing armed never locks.
    armed: std::sync::atomic::AtomicBool,
}

impl RespArmCell {
    fn new() -> RespArmCell {
        RespArmCell {
            cell: std::sync::Mutex::new(None),
            armed: std::sync::atomic::AtomicBool::new(false),
        }
    }

    /// Store the arm — the hint publishes after the cell so a pump that
    /// sees `armed` always finds the install.
    fn set(&self, arm: Option<std::sync::Arc<RespArm>>) {
        let has = arm.is_some();
        *self.cell.lock().unwrap() = arm;
        self.armed.store(has, std::sync::atomic::Ordering::Release);
    }

    /// The pump's snapshot — lock-free while nothing is armed.
    fn armed_snapshot(&self) -> Option<std::sync::Arc<RespArm>> {
        if !self.armed.load(std::sync::atomic::Ordering::Acquire) {
            return None;
        }
        self.cell.lock().unwrap().clone()
    }
}

/// `startScriptResponseStream` — build the armed entry for a consulted
/// url (`httpRewriteWithURLString:` + `isResponseEnabled`); None leaves
/// the response path raw.
fn resp_arm_for(rules: &crate::rules::Rules, url: &str) -> Option<std::sync::Arc<RespArm>> {
    let (enabled, needs_body) = rules.rewrite_response_gate(url);
    if !enabled {
        return None;
    }
    let actions = rules
        .rewrite_rules_matching(url)
        .flat_map(|r| r.actions.iter().cloned())
        .collect();
    Some(std::sync::Arc::new(RespArm {
        actions: std::sync::Arc::new(actions),
        needs_body,
        enabled: std::sync::atomic::AtomicBool::new(true),
    }))
}

/// `relaySocketDidClose:`'s client half — a pump copying remote bytes to
/// the client. Remote EOF closes the client only while this pump still
/// owns the connection `epoch`: a `backendCloseSocket` generation that a
/// re-dial replaced dies with its backend — it must not FIN the shared
/// client socket under the next request's in-flight answer. On
/// client-write failure the remote's write side is shut so the request
/// loop's next write fails fast. Both ends arrive already duplicated so
/// the pump borrows nothing.
fn spawn_response_pump(
    mut rd: Box<dyn Stream>,
    mut client: Box<dyn Stream>,
    epoch: std::sync::Arc<std::sync::atomic::AtomicU64>,
    mine: u64,
    responded: std::sync::Arc<std::sync::atomic::AtomicU64>,
    upgraded: std::sync::Arc<std::sync::atomic::AtomicBool>,
    completed: std::sync::Arc<std::sync::atomic::AtomicBool>,
    tracker: std::sync::Arc<std::sync::Mutex<crate::tcp_sniff::RespTracker>>,
    resp_arm: std::sync::Arc<RespArmCell>,
) -> std::thread::JoinHandle<()> {
    std::thread::spawn(move || {
        // `parseResponseWithData:` — the response bytes feed the type-2
        // llhttp before `writeLocalWithData:`; its callbacks raise
        // `flags | 8` on message_complete (`| 0x10` too on a 101), while
        // a consume that falls short latches `flags |= 0x10`.
        let mut buf = [0u8; 32 * 1024];
        // `scriptStreamWriteLocalWithData:`'s `_responseMessage` — armed
        // chunks accumulate into it instead of writing through.
        let mut resp_msg: Option<(crate::httpmsg::HttpMsg, std::sync::Arc<RespArm>)> = None;
        loop {
            match rd.read(&mut buf) {
                Ok(0) => {
                    if epoch.load(std::sync::atomic::Ordering::Relaxed) == mine {
                        let _ = client.shutdown_write();
                    }
                    break;
                }
                Ok(n) => {
                    // `flags | 0x40` is set inside `tcpSocket:didReadData`
                    // — remote bytes ARRIVING license the next pipelined
                    // head's re-consult, before the local write. Marking
                    // on read (not after the client write) reproduces the
                    // serial-queue ordering: a head sent the moment the
                    // response lands still sees the flag set. A superseded
                    // dial's late bytes belong to a backend the binary has
                    // already closed — they do not count.
                    if epoch.load(std::sync::atomic::Ordering::Relaxed) != mine {
                        break;
                    }
                    responded.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
                    for ev in tracker.lock().unwrap().feed(&buf[..n], true) {
                        use crate::tcp_sniff::RespEv::*;
                        match ev {
                            Begin => completed.store(false, std::sync::atomic::Ordering::Relaxed),
                            Complete => completed.store(true, std::sync::atomic::Ordering::Relaxed),
                            Upgrade => {
                                completed.store(true, std::sync::atomic::Ordering::Relaxed);
                                upgraded.store(true, std::sync::atomic::Ordering::Relaxed);
                            }
                            Short => upgraded.store(true, std::sync::atomic::Ordering::Relaxed),
                        }
                    }
                    // `scriptStreamWriteLocalWithData:` — with no armed
                    // message the chunk writes through (the binary's
                    // `_responseDraining` only rises in the async script
                    // completion, which this port does not model).
                    if resp_msg.is_none() {
                        let arm = resp_arm.armed_snapshot();
                        if let Some(a) = arm {
                            if a.enabled.load(std::sync::atomic::Ordering::Relaxed) {
                                resp_msg = Some((crate::httpmsg::HttpMsg::response(), a));
                            }
                        }
                    }
                    match resp_msg.as_mut() {
                        Some((m, a)) => {
                            let mut outgoing: Option<Vec<u8>> = None;
                            if !m.feed(&buf[..n]) {
                                // `writeResponseMessage` — the parse error
                                // latches `_errData` (the whole chunk) and
                                // the reserialized message flushes once;
                                // the response path stays armed for a retry.
                                outgoing = Some(m.message_data());
                                resp_msg = None;
                            } else if (a.needs_body && m.done) || (!a.needs_body && m.head_done) {
                                // `isResponseEnabled` gate +
                                // `executeWithHTTPResponse:` +
                                // `sendHTTPRewriteResponse` — one
                                // messageData write, then the message drops.
                                if a.enabled.swap(false, std::sync::atomic::Ordering::Relaxed) {
                                    crate::httpmsg::exec_actions(m, &a.actions, false);
                                }
                                outgoing = Some(m.message_data());
                                resp_msg = None;
                            }
                            if let Some(d) = outgoing {
                                if !d.is_empty() && client.write_all(&d).is_err() {
                                    let _ = rd.shutdown_write();
                                    break;
                                }
                            }
                        }
                        // Fast path: nothing armed — the received bytes go
                        // to the client without a copy, like the binary's
                        // NSData write-through.
                        None => {
                            if client.write_all(&buf[..n]).is_err() {
                                let _ = rd.shutdown_write();
                                break;
                            }
                        }
                    }
                }
                Err(_) => break,
            }
        }
    })
}

/// The gated `-4` arm's prologue — `parsePipelineRequestWithData:` runs
/// `updateRequestInfo` (clears `flags & 0x40` and seeds `lastXxx`) and
/// `setType:1` (llhttp_reset into request mode, wiping any latched
/// parse error) before feeding the chunk. A non-blank first byte then
/// fires `on_message_begin`, which clears `0x2|0x4|0x8|0x20` — modeled
/// here as the `completed` (0x8) drop; blank preamble lines lenient-skip
/// without a begin, so they do not clear it.
fn gated_arm_enter(
    tracker: &std::sync::Mutex<crate::tcp_sniff::RespTracker>,
    completed: &std::sync::atomic::AtomicBool,
    responded: &std::sync::atomic::AtomicU64,
    last_seen: &mut u64,
    fires_begin: bool,
) {
    *last_seen = responded.load(std::sync::atomic::Ordering::Relaxed);
    tracker.lock().unwrap().reset(false);
    if fires_begin {
        completed.store(false, std::sync::atomic::Ordering::Relaxed);
    }
}

/// The ungated `-4` arm's `parseData` — the chunk feeds the shared
/// llhttp purely for side-effects before `parseLocalData` forwards it
/// raw. When the parser is in type-2 (response) mode the chunk parses
/// as response bytes: a fake head's begin lowers 0x8, a fake complete
/// raises it (and a fake 101 latches 0x10 — reachable, since the remote
/// arm checks the flag first on the NEXT chunk); a short consume is the
/// unread `0x20000000` marker, not 0x10. In request mode the tracker
/// cannot model the grammar, but a fresh message's begin still clears
/// 0x8 — `begins_request_msg` marks exactly the head-starting chunk.
fn feed_shared_parser(
    tracker: &std::sync::Mutex<crate::tcp_sniff::RespTracker>,
    chunk: &[u8],
    completed: &std::sync::atomic::AtomicBool,
    upgraded: &std::sync::atomic::AtomicBool,
    begins_request_msg: bool,
) {
    let mut t = tracker.lock().unwrap();
    if !t.is_response() {
        if begins_request_msg {
            completed.store(false, std::sync::atomic::Ordering::Relaxed);
        }
        return;
    }
    use crate::tcp_sniff::RespEv::*;
    for ev in t.feed(chunk, false) {
        match ev {
            Begin => completed.store(false, std::sync::atomic::Ordering::Relaxed),
            Complete => completed.store(true, std::sync::atomic::Ordering::Relaxed),
            Upgrade => {
                completed.store(true, std::sync::atomic::Ordering::Relaxed);
                upgraded.store(true, std::sync::atomic::Ordering::Relaxed);
            }
            // `flags | 0x20000000` — set but never read
            Short => {}
        }
    }
}

/// Spawn the remote→client pump for the current dial generation, when
/// both stream halves duplicate cleanly.
fn spawn_pump(
    rd: Option<Box<dyn Stream>>,
    client: Option<Box<dyn Stream>>,
    epoch: &std::sync::Arc<std::sync::atomic::AtomicU64>,
    responded: &std::sync::Arc<std::sync::atomic::AtomicU64>,
    upgraded: &std::sync::Arc<std::sync::atomic::AtomicBool>,
    completed: &std::sync::Arc<std::sync::atomic::AtomicBool>,
    tracker: &std::sync::Arc<std::sync::Mutex<crate::tcp_sniff::RespTracker>>,
    resp_arm: &std::sync::Arc<RespArmCell>,
) -> Option<std::thread::JoinHandle<()>> {
    Some(spawn_response_pump(
        rd?,
        client?,
        std::sync::Arc::clone(epoch),
        epoch.load(std::sync::atomic::Ordering::Relaxed),
        std::sync::Arc::clone(responded),
        std::sync::Arc::clone(upgraded),
        std::sync::Arc::clone(completed),
        std::sync::Arc::clone(tracker),
        std::sync::Arc::clone(resp_arm),
    ))
}

/// `backendCloseSocket` on every exit: a live remote's `dup`'d pump handle
/// outlives the `Box`, so the guard kills the socket on drop — waking the
/// pump's blocked read — matching the binary's close of the backend.
struct RemoteGuard(Option<Box<dyn Stream>>);

impl std::ops::Deref for RemoteGuard {
    type Target = Option<Box<dyn Stream>>;
    fn deref(&self) -> &Self::Target {
        &self.0
    }
}

impl std::ops::DerefMut for RemoteGuard {
    fn deref_mut(&mut self) -> &mut Self::Target {
        &mut self.0
    }
}

impl Drop for RemoteGuard {
    fn drop(&mut self) {
        if let Some(r) = self.0.take() {
            let _ = r.kill();
        }
    }
}

/// `parsePipelineRequestWithData:` — a forwarded connection keeps the
/// HTTP parser on the client stream. Each completed pipelined head takes
/// the cached-`lastResult` path first: an identical url (`regex.url` for
/// a url-layer answer, else `lastUrl` on the same authority) reuses the
/// previous decision with no fresh consult; a same-authority head with a
/// new url re-consults but may ride the existing remote; a different
/// `host:port` closes the backend (`backendCloseSocket`) and runs a full
/// `lookupWithPendingData:` — a fresh consult AND a fresh dial even when
/// the rewrite would have landed back on the same authority. The
/// remote→client direction is a raw pump per dial generation.
fn pipeline_forward(
    mut conn: Conn,
    remote: Option<Box<dyn Stream>>,
    consult: Arc<Consult>,
    mut carrier: Arc<dyn Backend>,
    mut current: String,
    first_body: BodyFrame,
    mut last: Option<LastResult>,
    resp_arm: std::sync::Arc<RespArmCell>,
) -> std::io::Result<()> {
    let Some(mut answers) = conn.dup().ok() else {
        return Err(std::io::Error::new(
            std::io::ErrorKind::Unsupported,
            "client stream cannot be duplicated",
        ));
    };
    let mut remote = RemoteGuard(remote);
    // The pump-generation counter — bumped before every `backendCloseSocket`
    // so a superseded pump's remote EOF cannot FIN the client mid-pipeline.
    let epoch = std::sync::Arc::new(std::sync::atomic::AtomicU64::new(1));
    // `flags & 0x40` — "remote bytes observed since the last client
    // chunk was processed" (`tcpSocket:didReadData` sets it; every `-4`
    // dispatch arm and `updateRequestInfo` clear it). Modeled as a
    // counter + `last_seen` snapshot refreshed per processed chunk.
    // `flags & 0x8` — the consult gate's other half: set by a RESPONSE
    // `message_complete` callback (or `writeLocalWithEarlyData:`'s mock
    // answer), cleared by every `on_message_begin`. A head arriving
    // while a response body is still in flight finds 0x8 low and takes
    // the raw `parseLocalData` arm: forwarded verbatim, no re-consult.
    // `sendHTTPRewriteMock` answered through `writeLocalWithEarlyData:` —
    // that sets flags 0x40|0x8, so a mock-first connection enters the
    // loop already response-completed.
    let responded = std::sync::Arc::new(std::sync::atomic::AtomicU64::new(if remote.is_none() {
        1
    } else {
        0
    }));
    let completed = std::sync::Arc::new(std::sync::atomic::AtomicBool::new(remote.is_none()));
    // `flags & 0x10` — the upgrade latch. `parseResponseWithData:` sets it
    // the moment the type-2 response parser leaves bytes unconsumed, and
    // the 101 `message_complete` callback sets it directly; the `-4` arm
    // then takes `parseLocalData` raw forever — no parse, no consult, and
    // pendingData never flushes.
    let upgraded = std::sync::Arc::new(std::sync::atomic::AtomicBool::new(false));
    // The shared llhttp instance — remote chunks feed it in type-2 from
    // the pump thread, ungated client chunks feed the same parser from
    // this loop (the `-4` else-arm runs `parseData` before forwarding
    // raw), and the gated arm's `setType:1` resets it.
    let tracker = std::sync::Arc::new(std::sync::Mutex::new(crate::tcp_sniff::RespTracker::new()));
    let mut last_seen = 0u64;
    let mut _pump = spawn_pump(
        remote.as_ref().and_then(|r| r.dup().ok()),
        conn.dup().ok(),
        &epoch,
        &responded,
        &upgraded,
        &completed,
        &tracker,
        &resp_arm,
    );
    // The first request's un-buffered body is still ahead of the next
    // head on `conn` — stream it to the remote (or swallow it when a
    // mock answered before any dial existed).
    match remote.as_mut() {
        Some(r) => {
            forward_body(&mut conn, Some(r), first_body)?;
            let _ = r.flush();
        }
        None => {
            let _ = forward_body(&mut conn, None, first_body);
        }
    }
    // `pendingData` — bytes the gated parser consumed without completing
    // a message (`setPendingData:` / `appendPendingData:`). A leading
    // blank line is lenient-skipped into it; it flushes ahead of the
    // next consulted head. A parse ERROR is different: llhttp's `error`
    // field LATCHES (`llhttp__internal_execute` returns a set error
    // before reading more input), so once a gated parse fails every
    // later chunk fails instantly into `appendPendingData` and nothing
    // is ever forwarded — the connection wedges open. `wedged` drains
    // that tail into `void`, which observably goes nowhere.
    let mut pending: Vec<u8> = Vec::new();
    let mut void: Vec<u8> = Vec::new();
    let mut wedged = false;
    'heads: loop {
        let mut head = Vec::new();
        // The `-4` arm's gate is evaluated per arriving chunk, and on the
        // UNGATED arm every chunk takes `parseLocalData` raw — mid-head
        // bytes included. `open_ungated` tracks that boundary: a head
        // whose early lines already left raw. If the gate opens while
        // such a head is still in flight, its tail hits a parser RESET
        // by `setType:1` — a header line alone is a fresh-parse error
        // (wedge), while the blank head-end is lenient-skipped into
        // pendingData and the next head consults normally.
        let mut open_ungated = false;
        // Once a gated `-4` chunk leaves the head incomplete the read
        // tag re-arms as `-11`: every later chunk appends to
        // pendingData and re-parses WITHOUT re-evaluating the gate —
        // the gate is `-4`-dispatch only.
        let mut armed = false;
        loop {
            match conn.read_line_bounded(64 * 1024) {
                Ok(line) if line.is_empty() => return Ok(()),
                Ok(line) => {
                    // `flags & 0x10` checked first in the -4 dispatch —
                    // an upgraded flow forwards raw with no parser
                    // involvement at all.
                    if upgraded.load(std::sync::atomic::Ordering::Relaxed) {
                        match remote.as_mut() {
                            Some(r) => {
                                if r.write_all(&line).is_err() || r.flush().is_err() {
                                    return Ok(());
                                }
                            }
                            None => {}
                        }
                        continue;
                    }
                    if wedged {
                        void.extend_from_slice(&line);
                        continue;
                    }
                    let blank = line == b"\r\n" || line == b"\n";
                    // The gate is `0x40 && 0x8` — remote bytes arrived
                    // since `updateRequestInfo` last cleared it AND a
                    // response completed (or a mock answered). `-11`
                    // continuations skip the evaluation entirely.
                    let gated = armed
                        || (responded.load(std::sync::atomic::Ordering::Relaxed) > last_seen
                            && completed.load(std::sync::atomic::Ordering::Relaxed));
                    if open_ungated {
                        open_ungated = !blank;
                        if !gated {
                            // mid-head continuation — no new
                            // message_begin on the request grammar
                            feed_shared_parser(&tracker, &line, &completed, &upgraded, false);
                            match remote.as_mut() {
                                Some(r) => {
                                    if r.write_all(&line).is_err() || r.flush().is_err() {
                                        return Ok(());
                                    }
                                }
                                None => {}
                            }
                            if blank {
                                continue 'heads;
                            }
                            continue;
                        }
                        gated_arm_enter(&tracker, &completed, &responded, &mut last_seen, blank);
                        armed = true;
                        if blank {
                            // lenient-skip into pendingData — the read
                            // re-arms `-11`, so accumulation continues on
                            // the locked arm, not a fresh `-4` dispatch
                            pending.extend_from_slice(&line);
                            continue;
                        }
                        void.extend_from_slice(&line);
                        wedged = true;
                        continue 'heads;
                    }
                    if !gated {
                        // Ungated arm — `parseLocalData` verbatim: parseData
                        // ran only for side-effects, so the bytes forward
                        // raw whether or not they parse.
                        feed_shared_parser(&tracker, &line, &completed, &upgraded, !blank);
                        match remote.as_mut() {
                            Some(r) => {
                                if r.write_all(&line).is_err() || r.flush().is_err() {
                                    return Ok(());
                                }
                            }
                            None => {}
                        }
                        open_ungated = !blank;
                        continue;
                    }
                    // Gated arm entry — `parsePipelineRequestWithData:`
                    // runs `updateRequestInfo` (clears `flags & 0x40`)
                    // and `setType:1` (llhttp_reset into request mode)
                    // before parseData; a non-blank first line then
                    // fires `on_message_begin`, clearing `flags & 0x8`.
                    if !armed {
                        gated_arm_enter(&tracker, &completed, &responded, &mut last_seen, blank);
                        armed = true;
                    }
                    if head.is_empty() {
                        if blank {
                            // llhttp's lenient preamble skip — consumed,
                            // buffered, no error.
                            pending.extend_from_slice(&line);
                            continue;
                        }
                        if !request_line_shaped(&line) {
                            void.extend_from_slice(&line);
                            wedged = true;
                            continue 'heads;
                        }
                    } else if !blank && !line.contains(&b':') {
                        // INVALID_HEADER_TOKEN — a header line carries a
                        // colon or the parser errors out.
                        void.extend_from_slice(&head);
                        void.extend_from_slice(&line);
                        wedged = true;
                        continue 'heads;
                    }
                    head.extend_from_slice(&line);
                    if head.len() > 64 * 1024 {
                        void.extend_from_slice(&head);
                        wedged = true;
                        continue 'heads;
                    }
                    if blank {
                        break;
                    }
                }
                // A byte run with no `\n` in 64KiB can never complete a
                // head — the same split: raw on the ungated arm, wedge
                // on the gated arm (and a mid-head tail wedges too).
                Err(e) if e.kind() == std::io::ErrorKind::InvalidData => {
                    head.extend_from_slice(&conn.take_buffered());
                    if wedged {
                        void.extend_from_slice(&head);
                        continue 'heads;
                    }
                    if upgraded.load(std::sync::atomic::Ordering::Relaxed) {
                        match remote.as_mut() {
                            Some(r) => {
                                if r.write_all(&head).is_err() || r.flush().is_err() {
                                    return Ok(());
                                }
                            }
                            None => {}
                        }
                        continue 'heads;
                    }
                    let gated = armed
                        || (responded.load(std::sync::atomic::Ordering::Relaxed) > last_seen
                            && completed.load(std::sync::atomic::Ordering::Relaxed));
                    if !gated {
                        feed_shared_parser(&tracker, &head, &completed, &upgraded, !open_ungated);
                        match remote.as_mut() {
                            Some(r) => {
                                if r.write_all(&head).is_err() || r.flush().is_err() {
                                    return Ok(());
                                }
                            }
                            None => {}
                        }
                    } else {
                        if !armed {
                            gated_arm_enter(&tracker, &completed, &responded, &mut last_seen, true);
                        }
                        void.extend_from_slice(&head);
                        wedged = true;
                    }
                    continue 'heads;
                }
                Err(_) => return Ok(()),
            }
        }
        let Some((target, meta)) = http::parse_forward_head(&head) else {
            // A completed head that carries no authority still consults
            // in the binary — the lookup fails on a nil host. Our consult
            // needs a target, so the closest faithful shape is the
            // `backendCloseSocket` half of that arm: drop the remote and
            // keep serving, the head itself going nowhere.
            if remote.is_some() {
                epoch.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
                if let Some(old) = remote.take() {
                    let _ = old.kill();
                }
            }
            void.extend_from_slice(&head);
            continue;
        };
        let frame = body_frame(&head);
        let mut req = Request::http_forward(target, head, meta);
        // Consulted arm — `updateRequestInfo` latches the current
        // remote-observed mark before this head's compare runs.
        last_seen = responded.load(std::sync::atomic::Ordering::Relaxed);
        // The `parsePipelineRequestWithData:` reuse gate runs on the
        // request's ORIGINAL authority and url — before any rewrite —
        // against the previous request's effective `lastHost`/`lastUrl`.
        let (orig_host, orig_port) = split_target(&req.target);
        let orig_host = orig_host.to_string();
        let orig_url = req.url.clone();
        #[derive(Clone, Copy)]
        enum Again {
            /// `regex.url == url`, or same authority + `lastUrl == url` —
            /// `parsePipelineRequestWithData:result:` on `lastResult`.
            Reuse,
            /// Same authority, new url — `asyncMatchRuleWithBlock:`; the
            /// socket survives until the result's own compare runs.
            Fresh,
            /// `lastHost`/`lastPort` differ — `backendCloseSocket` +
            /// `lookupWithPendingData:`: fresh consult AND forced redial.
            Rebind,
        }
        let again = match &last {
            Some(l) if l.regex_url.is_some() && l.regex_url == orig_url => {
                // `setUrl:lastUrl` — restore the effective (rewritten)
                // url the cached result was produced with.
                req.url = l.url.clone();
                Again::Reuse
            }
            Some(l) if l.host != orig_host || (l.port != 0 && l.port != orig_port) => Again::Rebind,
            Some(l) => match l.url.is_some() && l.url == orig_url {
                true => Again::Reuse,
                false => Again::Fresh,
            },
            None => Again::Fresh,
        };
        // `backendCloseSocket` runs BEFORE the fresh
        // `lookupWithPendingData:` — a moved authority leaves the old
        // backend closed even when the answer rejects or mocks locally.
        if matches!(again, Again::Rebind) {
            epoch.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
            if let Some(old) = remote.take() {
                let _ = old.kill();
            }
        }
        let mut dial_override: Option<String> = None;
        let mut was_direct = false;
        let (pick, rewrite, regex_url) = match again {
            Again::Reuse => {
                let l = last.as_ref().expect("reuse requires last");
                (l.pick.clone(), l.rewrite.clone(), l.regex_url.clone())
            }
            _ => {
                let (p, r, url_rule) = decide(&req, &consult);
                (p, r, url_rule.then_some(orig_url).flatten())
            }
        };
        // `updateRequestInfo` snapshots this request's meta for the next
        // head — patched to the post-rewrite authority below when a
        // `rewriteRequestWithUrl:` ran.
        let this_last = LastResult {
            host: orig_host,
            port: orig_port,
            url: rewrite
                .as_ref()
                .and_then(|r| r.url.clone())
                .or_else(|| req.url.clone()),
            regex_url,
            pick: pick.clone(),
            rewrite: rewrite.clone(),
        };
        // Reject/redirect/mock answers still produced a `lastResult` —
        // the snapshot lands before every `continue`.
        last = Some(this_last);
        match pick {
            Pick::Reject { name, value } => {
                match crate::reject::reject_data(name.as_deref(), value, true) {
                    Some(answer) => {
                        let _ = answers.write_all(&answer);
                    }
                    None => {}
                }
                // `requestDraining` — swallow the declared body and keep
                // serving this connection.
                let _ = forward_body(&mut conn, None, frame);
                continue;
            }
            Pick::Redirect { url } => {
                let _ = answers.write_all(&crate::reject::redirect_response(
                    &url,
                    req.method_get_or_head,
                ));
                let _ = forward_body(&mut conn, None, frame);
                continue;
            }
            Pick::Drop => return Ok(()),
            Pick::Refuse => {
                let _ = answers.write_all(
                    b"HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n",
                );
                return Ok(());
            }
            Pick::Direct { backend: b, .. } => {
                carrier = b;
                was_direct = true;
            }
            Pick::Proxy {
                backend: b, dial, ..
            } => {
                if let Some(b) = b {
                    carrier = b;
                }
                dial_override = dial;
            }
        }
        if let Some(rw) = &rewrite {
            req.head =
                crate::tcp_sniff::rewrite_head(&req.head, rw.host.as_deref(), rw.path.as_deref());
            req.target = rw.target.clone();
        } else {
            req.head = crate::tcp_sniff::rewrite_head(&req.head, None, None);
        }
        // `lastHost`/`lastPort` compare the *stream's* authority — the
        // rewrite's host re-point counts, `alwaysIPAddress`'s resolved
        // dial override and the [Host] map do not (they're dial-only).
        let authority = req.target.clone();
        // `rewriteRequestWithUrl:` stores the rewritten `host`/`port` on
        // the stream — `updateRequestInfo` then snapshots THOSE, so a
        // re-pointed authority is what the next head compares against.
        if let Some(l) = last.as_mut() {
            if rewrite.is_some() {
                let (h, p) = split_target(&authority);
                l.host = h.to_string();
                l.port = p;
            }
        }
        if let Some(d) = dial_override {
            req.target = d;
        }
        if was_direct {
            let (h, p) = split_target(&req.target);
            if let Some(mapped) = consult.rules.resolve_ptr(h) {
                req.target = format!("{mapped}:{p}");
            }
        }
        // The declarative rewrite set on the new head — the same
        // `scriptRequestWithBlock:` arm the first request took.
        let url = rewrite
            .as_ref()
            .and_then(|r| r.url.as_deref())
            .or(req.url.as_deref())
            .unwrap_or("")
            .to_string();
        let (enabled, needs_body) = consult.rules.rewrite_request_gate(&url);
        // `startScriptResponseStream` — mount the response-side rewrite
        // state for the consulted url before the request leaves.
        resp_arm.set(resp_arm_for(&consult.rules, &url));
        let mut buffered: Option<Vec<u8>> = None;
        if enabled {
            if needs_body {
                buffered = Some(forward_body(&mut conn, None, frame)?);
            }
            // `processAndSendData` → `scriptStreamWriteRemoteWithData:` —
            // the head (and a buffered body) feed a `DLWHTTPMessage`;
            // actions mutate it and `messageData` reserializes.
            let mut msg = crate::httpmsg::HttpMsg::request();
            let mut feed_ok = msg.feed(&req.head);
            if feed_ok {
                if let Some(b) = &buffered {
                    feed_ok = msg.feed(b);
                }
            }
            if feed_ok && if needs_body { msg.done } else { msg.head_done } {
                let actions: Vec<crate::rules::RewriteAction> = consult
                    .rules
                    .rewrite_rules_matching(&url)
                    .flat_map(|r| r.actions.iter().cloned())
                    .collect();
                if !crate::httpmsg::exec_actions(&mut msg, &actions, true) {
                    // `sendHTTPRewriteMock` writes via
                    // `writeLocalWithEarlyData:` — it sets flags
                    // 0x40|0x8, so the next head re-consults.
                    let _ = answers.write_all(&msg.message_data());
                    responded.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
                    completed.store(true, std::sync::atomic::Ordering::Relaxed);
                    if buffered.is_none() {
                        // `requestDraining = !isRequestCompleted` — the
                        // in-flight body is swallowed.
                        let _ = forward_body(&mut conn, None, frame);
                    }
                    continue;
                }
            }
            req.head = msg.message_data();
            if buffered.is_some() {
                // The body rode inside `messageData`.
                buffered = Some(Vec::new());
            }
        }
        // `lastHost != host || lastPort != port` (or no remote yet — a
        // mock answered first, or `Rebind` already closed it) → fresh
        // dial; otherwise the live remote carries the request.
        if remote.is_none() || authority != current {
            let next = match carrier.dial(&req.target) {
                Ok(r) => r,
                Err(_) => {
                    let _ = answers.write_all(
                        b"HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n",
                    );
                    return Ok(());
                }
            };
            // `backendCloseSocket` — kill the old socket so its dup'd pump
            // read wakes and the epoch bump disowns the superseded pump.
            epoch.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
            if let Some(old) = remote.take() {
                let _ = old.kill();
            }
            *remote = Some(next);
            current = authority;
            _pump = spawn_pump(
                remote.as_ref().and_then(|r| r.dup().ok()),
                conn.dup().ok(),
                &epoch,
                &responded,
                &upgraded,
                &completed,
                &tracker,
                &resp_arm,
            );
        }
        // `lookupWithPendingData:` — pendingData (lenient preamble and
        // gated-incomplete bytes) flushes ahead of the consulted head.
        let sent_head = match remote.as_mut() {
            Some(r) => {
                let pending_ok = pending.is_empty() || r.write_all(&pending).is_ok();
                pending.clear();
                pending_ok && r.write_all(&req.head).is_ok() && r.flush().is_ok()
            }
            None => {
                pending.clear();
                false
            }
        };
        if !sent_head {
            return Ok(());
        }
        match buffered {
            Some(b) => {
                let sent = match remote.as_mut() {
                    Some(r) => r.write_all(&b).is_ok() && r.flush().is_ok(),
                    None => false,
                };
                if !sent {
                    return Ok(());
                }
            }
            None => {
                forward_body(&mut conn, remote.as_mut(), frame)?;
            }
        }
    }
}

/// `socket:didAcceptNewSocket:` — the share-listener accept gate. A peer
/// whose address cannot be parsed is disconnected outright; a non-loopback
/// peer is disconnected unless a share feature (`config & 0x18`) is on.
/// Loopback always takes `config |= 6` and is served.
fn accept_gate(peer: std::io::Result<std::net::SocketAddr>, share_enabled: bool) -> bool {
    match peer {
        Ok(p) => p.ip().is_loopback() || share_enabled,
        Err(_) => false,
    }
}

pub fn serve(
    listener: TcpListener,
    backend: Arc<dyn Backend>,
    mode: Mode,
    consult: Option<Arc<Consult>>,
    share_enabled: bool,
    share: Option<Arc<ShareAuth>>,
) {
    // `socket:didAcceptNewSocket:` — at `streams.count >= 0x200` the new
    // socket is disconnected on the spot and an eviction pass is scheduled
    // to cull the best stale victim.
    let table = Arc::new(ShareTable {
        epoch: Instant::now(),
        streams: std::sync::Mutex::new(Vec::new()),
        scheduled: std::sync::atomic::AtomicBool::new(false),
    });
    for conn in listener.incoming() {
        let c = match conn {
            Ok(c) => c,
            Err(_) => continue,
        };
        let (c, entry) = {
            let mut list = table.streams.lock().unwrap();
            list.retain(|w| w.upgrade().is_some());
            if list.len() >= 0x200 {
                drop(c);
                if !table
                    .scheduled
                    .swap(true, std::sync::atomic::Ordering::SeqCst)
                {
                    let t = Arc::clone(&table);
                    thread::spawn(move || {
                        evict_stream(&t);
                        t.scheduled
                            .store(false, std::sync::atomic::Ordering::SeqCst);
                    });
                }
                continue;
            }
            // `(config & 0x18) == 0` disconnects a non-loopback peer before
            // a stream is created; loopback is always served.
            if !accept_gate(c.peer_addr(), share_enabled) {
                drop(c);
                continue;
            }
            let c = crate::io_util::TcpStreamBox::new(c);
            let e = Arc::new(ShareStream {
                state: std::sync::atomic::AtomicU8::new(0),
                active_ms: std::sync::atomic::AtomicU64::new(0),
                epoch: table.epoch,
                kick: Some(c.cancel_handle()),
            });
            list.push(Arc::downgrade(&e));
            (c, e)
        };
        // A loopback peer takes `config |= 6` and is never asked for share
        // credentials; only a non-loopback accept arms feature 0x100.
        let auth = share.as_ref().and_then(|a| match c.socket().peer_addr() {
            Ok(p) if p.ip().is_loopback() => None,
            _ => Some(Arc::clone(a)),
        });
        let backend = Arc::clone(&backend);
        let consult = consult.clone();
        thread::spawn(move || {
            let _ = handle(c, backend, mode, consult, auth, Some(entry));
        });
    }
}

/// Marks the share-table entry done when `handle` returns, on any path.
struct MarkDone(Option<Arc<ShareStream>>);
impl Drop for MarkDone {
    fn drop(&mut self) {
        if let Some(e) = &self.0 {
            e.state.store(2, std::sync::atomic::Ordering::Relaxed);
        }
    }
}

fn handle(
    c: impl Into<crate::io_util::TcpStreamBox>,
    backend: Arc<dyn Backend>,
    mode: Mode,
    consult: Option<Arc<Consult>>,
    auth: Option<Arc<ShareAuth>>,
    entry: Option<Arc<ShareStream>>,
) -> std::io::Result<()> {
    let c = c.into();
    let _done = MarkDone(entry.clone());
    // `readLocalDataWithTag:maxLength:` — the handshake tags (-1/-3/-10/-19)
    // read with a 5s timeout; every other stage (tag -4/-9/-16, relay reads)
    // and every write use -1 = no timeout at all.
    c.set_read_timeout(Some(HANDSHAKE_WAIT)).ok();
    /// `parseOpenData:` — a TLS record head (`16 03 01`) on the share
    /// listener is answered with this fixed 7-byte blob, then the stream
    /// keeps sniffing the next chunk. The binary stores `0x10315` then
    /// `0x2B020200` over offset 3 — a fatal alert-43 record, length 2.
    const TLS_ALERT_POKE: &[u8; 7] = b"\x15\x03\x01\x00\x02\x02\x2b";
    let (mut conn, hs) = match mode {
        // `parseOpenData:` re-runs per delivered chunk: 0x05 picks SOCKS5,
        // a TLS ClientHello head earns the alert poke, anything else HTTP.
        Mode::Mixed => {
            let mut conn = Conn::new(c, None);
            let hs = loop {
                match conn.peek_byte()? {
                    Some(0x05) => break socks5::handshake as Handshake,
                    Some(0x16) => {
                        let head = conn.peek_up_to(6)?;
                        if head.len() >= 6 && head[1] == 0x03 && head[2] == 0x01 {
                            conn.write_raw(TLS_ALERT_POKE)?;
                            conn.drop_queued();
                            continue;
                        }
                        break http::handshake as Handshake;
                    }
                    Some(_) => break http::handshake as Handshake,
                    None => return Ok(()),
                }
            };
            (conn, hs)
        }
        Mode::Socks5 => (Conn::new(c, None), socks5::handshake as Handshake),
        Mode::Http => (Conn::new(c, None), http::handshake as Handshake),
    };
    let req = match hs(&mut conn, auth.as_deref()) {
        Ok(r) => r,
        Err(_) => return Ok(()),
    };
    if req.reply == Reply::Socks5Udp {
        // The association owns this connection's thread until the client
        // closes; the TCP side carries no further data.
        return udp_associate(&mut conn, &backend, &req, consult);
    }
    // `lookupWithPendingData:result:` — the rule question is asked about the
    // name; a `needsResolve` answer sends it through the resolver and the
    // question is asked again by address, and the settled answer picks the
    // carrier before anything is dialled.
    let mut carrier = Arc::clone(&backend);
    let mut was_direct = false;
    let mut final_rule = false;
    // The `PolicyFeedback` pair — the bound node plus the group that
    // produced it — reported on the dial's success/failure.
    let mut feedback: Option<(crate::backend::Server, Option<String>)> = None;
    let mut req = req;
    let mut rewrite: Option<Rewrite> = None;
    // `lastResult`'s url-layer marker plus the decision itself — the
    // pipeline loop reuses it as the seed for `lastUrl`/`regex.url`.
    let mut url_rule = false;
    let mut first_pick: Option<Pick> = None;
    // The `alwaysIPAddress` leg — applied after the url-rewrite so a
    // re-pointed target still resolves its own authority.
    let mut dial_override: Option<String> = None;
    if let Some(consult) = &consult {
        let (pick, rw, ur) = decide(&req, consult);
        url_rule = ur;
        first_pick = Some(pick.clone());
        rewrite = rw;
        match pick {
            Pick::Reject { name, value } => {
                match req.reject_reply(&mut conn, name.as_deref(), value) {
                    Some(answer) => {
                        let _ = conn.write_all(&answer);
                    }
                    // REJECT-DROP answers with nothing and keeps reading -
                    // the client's data is swallowed until it gives up.
                    None => {
                        let mut sink = [0u8; 4096];
                        loop {
                            match conn.read(&mut sink) {
                                Ok(0) | Err(_) => break,
                                Ok(_) => {}
                            }
                        }
                    }
                }
                return Ok(());
            }
            // `redirect:` — a url-rule's 302/307 answer; nothing dials.
            Pick::Redirect { url } => {
                let _ = conn.write_all(&crate::reject::redirect_response(
                    &url,
                    req.method_get_or_head,
                ));
                return Ok(());
            }
            // `close` — no answer; the socket drops when we return.
            Pick::Drop => return Ok(()),
            Pick::Refuse => {
                req.refuse(&mut conn);
                return Ok(());
            }
            Pick::Direct { backend, is_final } => {
                carrier = backend;
                was_direct = true;
                final_rule = is_final;
            }
            // A bound server overrides the carrier; an unbound or
            // unbuildable one leaves the configured backend in place.
            Pick::Proxy {
                backend,
                server,
                group,
                dial,
            } => {
                if let Some(b) = backend {
                    carrier = b;
                }
                dial_override = dial;
                feedback = server.map(|s| (s, group));
            }
        }
    }
    // The body framing is read off the RAW head — `rewrite_head` deletes
    // Transfer-Encoding, so asking `body_frame` after the rewrite would
    // lose a chunked body.
    let request_frame = match req.reply {
        Reply::HttpForward => body_frame(&req.head),
        _ => BodyFrame::None,
    };
    // `rewriteRequestWithUrl:` re-pointed the dial; and for a forwarded
    // request the pending head takes `rewriteRequestWithHost:path:hop:` —
    // the nil-nil pass when no rewrite applied (`flags & 0x1800` arm).
    if let Some(rw) = &rewrite {
        if req.reply == Reply::HttpForward {
            req.head =
                crate::tcp_sniff::rewrite_head(&req.head, rw.host.as_deref(), rw.path.as_deref());
        }
        req.target = rw.target.clone();
    } else if req.reply == Reply::HttpForward {
        req.head = crate::tcp_sniff::rewrite_head(&req.head, None, None);
    }
    // The stream authority `lastHost`/`lastPort` compare against on the
    // next pipelined request — the rewrite's re-point counts, the
    // dial-only overrides do not.
    let authority = req.target.clone();
    // The request-1 `lastResult` the pipeline loop reuses: effective
    // authority and url (post-`rewriteRequestWithUrl:`), the consulted
    // input url when a url-rule produced the answer, and the decision.
    let last = first_pick.map(|pick| {
        let (h, p) = split_target(&authority);
        LastResult {
            host: h.to_string(),
            port: p,
            url: rewrite
                .as_ref()
                .and_then(|r| r.url.clone())
                .or_else(|| req.url.clone()),
            regex_url: match url_rule {
                true => req.url.clone(),
                false => None,
            },
            pick,
            rewrite: rewrite.clone(),
        }
    });
    if let Some(d) = dial_override {
        req.target = d;
    }
    // `resolvePtrWithDomain:` — the direct arm maps its host through the
    // [Host] table before `lookupHost:` connects; a rewrite that landed
    // on DIRECT maps the rewritten authority.
    if was_direct {
        if let Some(consult) = &consult {
            let (h, p) = split_target(&req.target);
            if let Some(mapped) = consult.rules.resolve_ptr(h) {
                req.target = format!("{mapped}:{p}");
            }
        }
    }
    // `scriptRequestWithBlock:` — a forwarded head whose url matches an
    // `[Header Rewrite]`/`[Map Local]` rule takes the buffered-message path:
    // request header actions edit the pending head, and a map-local mock
    // answers the client itself (`sendHTTPRewriteMock`) with no dial at all.
    // The consult runs on `stream.url` — the rewritten url when a url-rule
    // rewrote it — and on either carrier arm.
    let resp_arm: std::sync::Arc<RespArmCell> = std::sync::Arc::new(RespArmCell::new());
    let mut rewrite_body: Option<Vec<u8>> = None;
    if req.reply == Reply::HttpForward {
        if let Some(consult) = &consult {
            let url = rewrite
                .as_ref()
                .and_then(|r| r.url.as_deref())
                .or(req.url.as_deref())
                .unwrap_or("");
            // `startScriptResponseStream` arms the response side first —
            // the rewrite set attaches to this consult's url.
            resp_arm.set(resp_arm_for(&consult.rules, url));
            let (enabled, needs_body) = consult.rules.rewrite_request_gate(url);
            if enabled {
                // `requestBuffering` — a request body action makes the
                // original read the whole Content-Length body before
                // `executeWithHTTPRequest:` runs.
                let body = match needs_body {
                    // `requestBuffering` buffers the whole message —
                    // chunked framing included, same parser contract as
                    // the pipeline drain.
                    true => Some(forward_body(&mut conn, None, request_frame)?),
                    false => None,
                };
                // `processAndSendData` → `scriptStreamWriteRemoteWithData:` —
                // the pending head feeds a `DLWHTTPMessage`; actions then
                // mutate the message and `messageData` reserializes it.
                let mut msg = crate::httpmsg::HttpMsg::request();
                let mut feed_ok = msg.feed(&req.head);
                if feed_ok {
                    if let Some(b) = &body {
                        feed_ok = msg.feed(b);
                    }
                }
                if feed_ok && if needs_body { msg.done } else { msg.head_done } {
                    let actions: Vec<crate::rules::RewriteAction> = consult
                        .rules
                        .rewrite_rules_matching(url)
                        .flat_map(|r| r.actions.iter().cloned())
                        .collect();
                    if !crate::httpmsg::exec_actions(&mut msg, &actions, true) {
                        // `sendHTTPRewriteMock` — `messageData` on the
                        // mock-loaded message IS the client answer.
                        // `requestDraining = !isRequestCompleted` — a body
                        // we did not buffer is still in flight and gets
                        // swallowed — then the parser keeps serving this
                        // connection: the pipeline loop runs with no
                        // remote and dials only when a later head routes
                        // forward.
                        let _ = conn.write_all(&msg.message_data());
                        let pending = match body.is_none() {
                            true => request_frame,
                            false => BodyFrame::None,
                        };
                        let _ = conn.clear_timeouts();
                        if let Some(e) = &entry {
                            e.stamp();
                            e.state.store(1, std::sync::atomic::Ordering::Relaxed);
                        }
                        return pipeline_forward(
                            conn,
                            None,
                            Arc::clone(consult),
                            carrier,
                            String::new(),
                            pending,
                            last,
                            resp_arm,
                        );
                    }
                }
                // `sendHTTPRewriteRequest`/`writeRequestMessage` —
                // messageData re-emits the head; a buffered body rode
                // inside the message (Content-Length already corrected by
                // the executor; a chunked request decodes in the parser
                // and re-frames by length), so the consumed flag rides an
                // empty body slot — nothing streams separately.
                req.head = msg.message_data();
                if body.is_some() {
                    rewrite_body = Some(Vec::new());
                }
            }
        }
    }
    let remote = match carrier.dial(&req.target) {
        Ok(remote) => {
            // `PolicyFeedback success` — the connect arm: `setFails:0`
            // re-arms the streak's one-shot absorb.
            if let (Some(c), Some((srv, _))) = (&consult, &feedback) {
                c.rules.policy_success(srv);
            }
            Some(remote)
        }
        Err(e) => {
            // `-[DLWBackend fallback]` — the connect-failure arm: the
            // streak's first failure is absorbed (log-only), later ones
            // rotate the producing group's tester ring.
            if let (Some(c), Some((srv, group))) = (&consult, &feedback) {
                match c.rules.policy_fallback(Some(srv), group.as_deref()) {
                    crate::rules::FeedbackOutcome::Rotated { group, item } => {
                        eprintln!("[shadowcore] policy feedback: group {group} rotates to {item}")
                    }
                    _ => {}
                }
            }
            // `switchToProxyWithHost:port:state:0` — a dial whose *lookup*
            // failed answers `dns-direct-fallback-proxy` by adopting the
            // FINAL rule: when that settles to a proxy the name rides the
            // backend and resolves remotely; anything else closes. A refused
            // or timed-out connect is not a lookup failure - the name is
            // probed once more through the resolver the match used (or the
            // system resolver when none is wired) to tell the two apart.
            let (host, _) = split_target(&req.target);
            let target_is_name = host.parse::<std::net::IpAddr>().is_err();
            let fallback = consult
                .as_ref()
                .filter(|_| was_direct && target_is_name)
                .filter(|c| c.rules.dns_direct_fallback_proxy)
                .and_then(|c| {
                    let resolves = match &c.resolver {
                        Some(r) => r
                            .lookup(host, || c.now())
                            .ok()
                            .is_some_and(|resp| resp.has_any()),
                        None => {
                            use std::net::ToSocketAddrs;
                            format!("{host}:0").to_socket_addrs().is_ok()
                        }
                    };
                    if resolves || final_rule {
                        return None;
                    }
                    let mut f = c.rules.rule_of_final();
                    bind(c.as_ref(), &mut f, Some(host));
                    f.is_vpn().then(|| {
                        // The FINAL policy's bound server carries the
                        // retry, not the carrier that just failed — and
                        // its feedback pair, so the retry's own fate feeds
                        // the same fallback consult.
                        let be = f
                            .server
                            .as_ref()
                            .zip(c.dispatch.as_ref())
                            .and_then(|(srv, dp)| dp.backend_for(srv, &c.rules))
                            .unwrap_or_else(|| Arc::clone(&backend));
                        (be, f.server.clone(), f.group.clone())
                    })
                });
            let (fallback, f_server, f_group) = match fallback {
                Some((b, s, g)) => (Some(b), s, g),
                None => (None, None, None),
            };
            match fallback {
                Some(fallback_backend) => match fallback_backend.dial(&req.target) {
                    Ok(remote) => {
                        eprintln!("[shadowcore] resolve {host} failed and use proxy");
                        if let (Some(c), Some(srv)) = (&consult, f_server.as_ref()) {
                            c.rules.policy_success(srv);
                        }
                        Some(remote)
                    }
                    Err(e) => {
                        if let (Some(c), Some(srv)) = (&consult, f_server.as_ref()) {
                            if let crate::rules::FeedbackOutcome::Rotated { group, item } =
                                c.rules.policy_fallback(Some(srv), f_group.as_deref())
                            {
                                eprintln!(
                                    "[shadowcore] policy feedback: group {group} rotates to {item}"
                                );
                            }
                        }
                        req.refuse(&mut conn);
                        eprintln!(
                            "[shadowcore] dial {} via {} failed: {e}",
                            req.target,
                            backend.name()
                        );
                        None
                    }
                },
                None => {
                    req.refuse(&mut conn);
                    eprintln!(
                        "[shadowcore] dial {} via {} failed: {e}",
                        req.target,
                        carrier.name()
                    );
                    None
                }
            }
        }
    };
    let Some(remote) = remote else { return Ok(()) };
    // Only now is success reported: the client learns the answer the
    // node gave, not the answer we hoped for. The handshake bound is
    // lifted before the relay owns the socket.
    let _ = conn.clear_timeouts();
    if req.accept(&mut conn).is_err() {
        return Ok(());
    }
    // `processAndSendData`/`sendHTTPRewriteRequest` — a forwarded request's
    // head (plus the buffered, rewritten body when a body action ran) is
    // the pending payload, written to the node before the relay owns both.
    let mut remote = remote;
    if !req.head.is_empty() && (remote.write_all(&req.head).is_err() || remote.flush().is_err()) {
        return Ok(());
    }
    if let Some(body) = &rewrite_body {
        if remote.write_all(body).is_err() || remote.flush().is_err() {
            return Ok(());
        }
    }
    // The stream is live now: the eviction pass may only touch it once its
    // `lastActive` goes stale — byte movement stamps that field.
    if req.reply == Reply::HttpForward {
        if let Some(consult) = consult {
            // `socket:didReadData:`'s -11 arm — the client side of a
            // forwarded connection keeps parsing: each pipelined head
            // re-consults and may answer or re-dial. The remote→client
            // direction is a raw pump inside `pipeline_forward`. The
            // first request's declared body (when it wasn't buffered for
            // a body rewrite) still sits on `conn` — it is streamed to
            // the remote before the next head is parsed.
            let first_body = match rewrite_body {
                Some(_) => BodyFrame::None,
                None => request_frame,
            };
            if let Some(e) = &entry {
                e.stamp();
                e.state.store(1, std::sync::atomic::Ordering::Relaxed);
            }
            return pipeline_forward(
                conn,
                Some(remote),
                consult,
                carrier,
                authority,
                first_body,
                last,
                resp_arm,
            );
        }
    }
    let client: Box<dyn Stream> = match &entry {
        Some(e) => {
            e.stamp();
            e.state.store(1, std::sync::atomic::Ordering::Relaxed);
            Box::new(ActivityStream {
                inner: conn.into_stream(),
                entry: Arc::clone(e),
            })
        }
        None => conn.into_stream(),
    };
    let finish = Box::new(move |result: io::Result<()>| {
        // The share-table lifetime follows the actual relay, not the
        // handshake thread returning after a successful pool submission.
        let _done = _done;
        if let Err(e) = result {
            // Native closeRemoteSocket first requires membership in the
            // remote chain. A local client cancellation is not a node fault.
            // No-error remote closes are normalized by their protocol owner;
            // genuine remote failures retain policy_fallback's mux handling.
            if crate::io_util::relay_error_is_remote(&e) {
                if let (Some(c), Some((srv, group))) = (&consult, &feedback) {
                    if let crate::rules::FeedbackOutcome::Rotated { group, item } =
                        c.rules.policy_fallback(Some(srv), group.as_deref())
                    {
                        eprintln!("[shadowcore] policy feedback: group {group} rotates to {item}");
                    }
                }
            }
            let (endpoint, operation) = crate::io_util::relay_error_location(&e);
            eprintln!(
                "[shadowcore] {} cannot relay {}: {e} [{endpoint} {operation}]",
                backend.name(),
                req.target
            );
        }
    });
    relay(client, remote, finish);
    Ok(())
}

/// The carrier a rule decision picks for a request.
#[derive(Clone)]
enum Pick {
    /// REJECT — the result's `name`/`value` feed `rejectDataWithResult:`'s
    /// table (or SOCKS5's status-2); a `None` answer is the swallow.
    Reject { name: Option<String>, value: u64 },
    /// `isRedirect` — the url-rule 302/307 arm (`redirect:`).
    Redirect { url: String },
    /// Bare `close` — no protocol answer. Tailscale decisions with no
    /// route (and the always-ip-address resolve miss) land here; the
    /// binary's `close` simply drops the connection.
    Drop,
    /// The protocol's generic refusal (SOCKS5 status-1, HTTP 503).
    Refuse,
    /// DIRECT - carried by the consult's direct backend when one is wired.
    /// `is_final` is the answer's `isFinalRule`: the dns-direct-fallback
    /// consult keeps a final answer rather than asking `ruleOfFinal` again.
    Direct {
        backend: Arc<dyn Backend>,
        is_final: bool,
    },
    /// Everything else - the configured backend, or the one the bound
    /// server built when a dispatch is wired. `server`/`group` are the
    /// `PolicyFeedback` pair the dial lifecycle reports success/fallback
    /// against. `dial` is the `alwaysIPAddress` override: the proxy legs
    /// to the resolved address, the name stays in the protocol headers.
    Proxy {
        backend: Option<Arc<dyn Backend>>,
        server: Option<crate::backend::Server>,
        group: Option<String>,
        dial: Option<String>,
    },
}

/// `maybeVpnWithHost:` against a consult — with a dispatch the policy's
/// name resolves through `serverWithName:` and the bound server rides
/// into the decision; without one the configured backend claims PROXY
/// and unnamed vpn policies.
fn bind(consult: &Consult, d: &mut crate::rules::Decision, host: Option<&str>) {
    let rules = &consult.rules;
    match &consult.dispatch {
        Some(dispatch) => {
            let bound = if d.vpn_pending() {
                dispatch.bound(
                    d.effective().name.as_deref().unwrap_or("PROXY"),
                    host,
                    rules,
                )
            } else {
                None
            };
            rules.settle_server_with_group(d, bound);
        }
        None => {
            let bound = d
                .effective()
                .name
                .as_deref()
                .map_or(true, |n| n.eq_ignore_ascii_case("PROXY"));
            rules.settle(d, bound);
        }
    }
}

/// The `rewriteRequestWithUrl:` plan — a url-rule match re-points the
/// dial target and, for a forwarded request, the pending head's
/// request-target (`path`) and `Host` line (`host`, only when it
/// changed).
#[derive(Clone)]
struct Rewrite {
    target: String,
    host: Option<Vec<u8>>,
    path: Option<Vec<u8>>,
    /// The substituted url `rewriteRequestWithUrl:` stores on the stream —
    /// `scriptRequestWithBlock:` consults the rewrite set on THIS url, not
    /// the original request-target.
    url: Option<String>,
}

/// The `lastResult`/`lastHost`/`lastUrl`/`lastPort` quartet a forwarded
/// connection carries into `parsePipelineRequestWithData:` — the previous
/// request's effective authority (post-`rewriteRequestWithUrl:` values),
/// its effective url, the input url a url-rule consulted on (`regex.url`,
/// set only when the URL-REGEX layer produced the answer), and the whole
/// reusable decision.
struct LastResult {
    host: String,
    port: u16,
    url: Option<String>,
    regex_url: Option<String>,
    pick: Pick,
    rewrite: Option<Rewrite>,
}

/// `lookupWithPendingData:result:` reduced to the fields a socket request
/// carries. The consult is protocol-shaped: an explicit `X-Surge-Policy`
/// preempts everything (`asyncMatchPolicyWithResult:`), HTTP asks
/// `ruleOfUrl:userAgent:host:port:`, and SOCKS5 asks
/// `routingRuleOfDomain|Host:port:` — it never sees the url tier.
fn decide(req: &Request, consult: &Arc<Consult>) -> (Pick, Option<Rewrite>, bool) {
    let rules = &consult.rules;
    let (host, port) = split_target(&req.target);
    let literal = host.parse::<std::net::IpAddr>().ok();
    let literal_s = literal.as_ref().map(|ip| ip.to_string());
    let http = matches!(req.reply, Reply::HttpConnect | Reply::HttpForward);
    let mut d = match req.policy.as_deref().filter(|p| http && !p.is_empty()) {
        Some(policy) => crate::rules::Decision::policy_named(policy),
        None if http => rules.rule_of_url_user_agent_host_port(
            req.url.as_deref().unwrap_or(""),
            req.user_agent.as_deref().unwrap_or(""),
            host,
            port,
        ),
        None => rules.routing_rule_of_domain_ip_port(
            if literal.is_none() { Some(host) } else { None },
            literal_s.as_deref(),
            port,
        ),
    };
    // `needsResolve`: `asyncLookupHost:` resolves the name, then the question
    // is asked again as `routingRuleOfIp:resolved:YES`. A failed attempt still
    // marks the answer resolved - a proxy carries the name regardless, and a
    // direct one fails at dial exactly where `lookupHost:` fails.
    let mut resolved_ip = literal_s.clone();
    if d.needs_resolve() && literal.is_none() {
        let answer = consult.resolver.as_ref().and_then(|r| {
            r.lookup(host, || consult.now())
                .ok()
                .and_then(|resp| resp.preferred_ip())
        });
        match answer {
            Some(ip) => {
                resolved_ip = Some(ip.to_string());
                let mut r = rules.routing_rule_of_ip_resolved_port(&ip.to_string(), true, port);
                // `lookupRuleResult:ip:host:port:` — the paused domain
                // consult keeps the answer when the ip question comes back
                // final or strictly later-order; only an earlier rule wins.
                if r.is_final() || d.order() < r.order() {
                    d.mark_resolved();
                } else {
                    r.mark_resolved();
                    d = r;
                }
            }
            None => d.mark_resolved(),
        }
    }
    // `asyncMatchRuleWithResult:` — the logical layer runs against the meta
    // the request carried, skipped for routing-mode and url-rule answers. A
    // needs-resolve leaf takes the same resolver detour the base consult did,
    // and `destIP` carries whatever the resolution landed.
    if !d.is_routing_rule() && !d.is_url_rule() {
        let mut meta = crate::rules::Meta {
            domain: if literal.is_none() {
                Some(host.to_string())
            } else {
                None
            },
            host: Some(host.to_string()),
            dest_ip: resolved_ip.clone(),
            port,
            protocol: Some("TCP".to_string()),
            user_agent: req.user_agent.clone(),
            url: req.url.clone(),
            ..Default::default()
        };
        rules.match_logical(&mut meta, &mut d, &mut |m| {
            m.final_host().and_then(|h| {
                consult.resolver.as_ref().and_then(|r| {
                    r.lookup(h, || consult.now())
                        .ok()
                        .and_then(|resp| resp.preferred_ip())
                        .map(|ip| ip.to_string())
                })
            })
        });
    }
    // `lastResult.regex` — a url-layer answer keeps the matched rule
    // (HEADER results included), so the pipeline's same-url arm can
    // reuse it without re-asking.
    let url_rule = d.is_url_rule();
    bind(consult, &mut d, Some(host));
    // The dispatch order `lookupWithPendingData:result:` uses: reject
    // first, then the url arms (redirect, rewrite), then the carrier.
    if d.is_reject() {
        return (
            Pick::Reject {
                name: d.name.clone(),
                value: d.value,
            },
            None,
            url_rule,
        );
    }
    if http {
        if d.is_redirect() {
            return (
                Pick::Redirect {
                    url: d.url.take().unwrap_or_default(),
                },
                None,
                url_rule,
            );
        }
        // A HEADER answer's wrapper carries the rewrite half; the routing
        // half it wraps settles the carrier.
        let mut rewrite_url = d.url.clone();
        if d.is_header() {
            if let Some(inner) = d.result.take() {
                d = *inner;
            }
            if rewrite_url.is_none() {
                rewrite_url = d.url.clone();
            }
        }
        if let Some(u) = rewrite_url {
            // `rewriteRequestWithUrl:` — a substituted string that does
            // not parse as `scheme://authority` (a HEADER payload) leaves
            // target and head alone.
            if u.as_bytes().windows(3).any(|w| w == b"://") {
                let (h, tail, p) = crate::tcp_sniff::rewrite_target(&u, Some(host));
                let dial_host = h.clone().unwrap_or_else(|| host.to_string());
                let rewrite = Rewrite {
                    target: format!("{dial_host}:{p}"),
                    host: h.map(String::into_bytes),
                    path: tail.map(String::into_bytes),
                    url: Some(u.clone()),
                };
                return (
                    // `connectToProxyHost:` runs on the rewritten
                    // authority — the always-ip resolve targets it.
                    carrier_pick(d, consult, &dial_host, p, None),
                    Some(rewrite),
                    url_rule,
                );
            }
        }
    }
    (
        carrier_pick(d, consult, host, port, resolved_ip),
        None,
        url_rule,
    )
}

/// The carrier half of `lookupWithPendingData:result:` — everything past
/// the reject/redirect/rewrite arms, including `connectToProxyHost:`'s
/// failure arms: an unbuildable `backendWithServer:` falls back to
/// `lookupHost:port:` (direct), and `alwaysIPAddress` resolves the name
/// before the proxy legs to the answer.
fn carrier_pick(
    d: crate::rules::Decision,
    consult: &Arc<Consult>,
    host: &str,
    port: u16,
    resolved_ip: Option<String>,
) -> Pick {
    if d.is_direct() {
        if let Some(direct) = &consult.direct {
            return Pick::Direct {
                backend: Arc::clone(direct),
                is_final: d.is_final_rule(),
            };
        }
    }
    // `DLWTailscaleSocket` is not implemented — the binary's no-route arm
    // is a bare `close`, which is what `Drop` means here.
    if d.is_tailscale() {
        return Pick::Drop;
    }
    let backend = match (&consult.dispatch, &d.server) {
        (Some(dispatch), Some(srv)) => match dispatch.backend_for(srv, &consult.rules) {
            Some(b) => Some(b),
            // "proxy backend fail to direct" — `lookupHost:port:` runs
            // instead of the proxy leg.
            None => {
                return match &consult.direct {
                    Some(direct) => Pick::Direct {
                        backend: Arc::clone(direct),
                        is_final: false,
                    },
                    None => Pick::Refuse,
                }
            }
        },
        _ => None,
    };
    // `alwaysIPAddress`: a name target resolves through the DNS tunnel and
    // the proxy legs to the answer; no answer (or `0.0.0.0`) closes.
    let mut dial = None;
    if consult.rules.always_ip_address && host.parse::<std::net::IpAddr>().is_err() {
        let ip = resolved_ip.or_else(|| {
            consult.resolver.as_ref().and_then(|r| {
                r.lookup(host, || consult.now())
                    .ok()
                    .and_then(|resp| resp.preferred_ip())
                    .map(|ip| ip.to_string())
            })
        });
        match ip {
            Some(ip) if ip != "0.0.0.0" => dial = Some(format!("{ip}:{port}")),
            _ => return Pick::Drop,
        }
    }
    Pick::Proxy {
        backend,
        server: d.server.clone(),
        group: d.group.clone(),
        dial,
    }
}

/// `-[NSString isFakeIp]`'s parse: a v4 literal, or a v6 whose first eight
/// bytes are zero and bytes 8-11 spell one of the two mapped forms the
/// binary accepts (`00 00 FF FF` — the standard `::ffff:` mapping — or its
/// `FF FF 00 00` variant). The answer is the v4 tail the pool can test.
fn fake_v4_of(host: &str) -> Option<Ipv4Addr> {
    if let Ok(v4) = host.parse::<Ipv4Addr>() {
        return Some(v4);
    }
    let v6: std::net::Ipv6Addr = host.parse().ok()?;
    let oct = v6.octets();
    if oct[..8] != [0; 8] {
        return None;
    }
    if oct[8..12] != [0, 0, 0xFF, 0xFF] && oct[8..12] != [0xFF, 0xFF, 0, 0] {
        return None;
    }
    Some(Ipv4Addr::new(oct[12], oct[13], oct[14], oct[15]))
}

/// `host:port` with the brackets an IPv6 literal wears.
fn split_target(target: &str) -> (&str, u16) {
    let (host, port) = target.rsplit_once(':').unwrap_or((target, "0"));
    (
        host.trim_matches(|c| c == '[' || c == ']'),
        port.parse().unwrap_or(0),
    )
}

/// `httpResponseWithCode:contentType:body:contentLength:` reduced to the one
/// shape a reject writes: a 404 with no body and the html content type, Date
/// in the GMT form the original formats.
fn http_response(code: u16) -> String {
    let reason = match code {
        404 => "404 Not Found",
        405 => "405 Not Allowed",
        _ => "200 OK",
    };
    format!(
        "HTTP/1.1 {reason}\r\nContent-Length: 0\r\nContent-Type: text/html; charset=UTF-8\r\nDate: {}\r\nConnection: close\r\n\r\n",
        http_date()
    )
}

/// RFC 1123 GMT date (`Mon, 21 Sep 2026 10:00:00 GMT`) from the system clock -
/// the form `httpResponseWithCode:` writes, computed without a date library.
fn http_date() -> String {
    const WDAYS: [&str; 7] = ["Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed"];
    const MONTHS: [&str; 12] = [
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
    ];
    let secs = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0);
    let days = secs / 86400;
    let tod = secs % 86400;
    // Civil-from-days (Howard Hinnant's algorithm).
    let z = days as i64 + 719_468;
    let era = z.div_euclid(146_097);
    let doe = z.rem_euclid(146_097);
    let yoe = (doe - doe / 1460 + doe / 36524 - doe / 146_096) / 365;
    let y = yoe + era * 400;
    let doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    let mp = (5 * doy + 2) / 153;
    let day = doy - (153 * mp + 2) / 5 + 1;
    let month = if mp < 10 { mp + 3 } else { mp - 9 };
    let year = if month <= 2 { y + 1 } else { y };
    format!(
        "{}, {:02} {} {} {:02}:{:02}:{:02} GMT",
        WDAYS[(days % 7) as usize],
        day,
        MONTHS[(month - 1) as usize],
        year,
        tod / 3600,
        tod % 3600 / 60,
        tod % 60
    )
}

/// UDP ASSOCIATE (cmd 0x03): bind a datagram socket for the client, answer
/// with its endpoint, then move datagrams between it and one backend channel
/// per destination - the original's `relaySockets` map, keyed `host:port`.
///
/// The association lives while the TCP connection does (a client close ends
/// it). The first datagram's source becomes the one client address, and
/// foreign senders are dropped: that is `udpSocket:didReceiveData:`'s
/// `socks5Address` learning plus its "receive data error address" drop.
///
/// Per new destination the original runs the rule question —
/// `socks5LookupHost:port:type:data:` consults `routingRuleOfDomain:port:`
/// (ATYP 3) or `routingRuleOfHost:port:` (literal, or a name recovered from
/// a fake address) and settles with `maybeVpnWithHost:`; a reject drops the
/// datagram silently, a `needsResolve` takes the DNS detour, and
/// `socks5SendHost:` opens a `DLWRelaySocket` on the result's server — nil
/// for DIRECT, and nil too when the vpn server cannot relay
/// (`supportsFinalRelay`), which is a per-destination direct fallback rather
/// than a refused association.
fn udp_associate(
    conn: &mut Conn,
    backend: &Arc<dyn Backend>,
    req: &Request,
    consult: Option<Arc<Consult>>,
) -> std::io::Result<()> {
    // `socks5RelayWithRequest:` binds and accepts unconditionally — a UDP-
    // incapable backend is handled per destination, where the socket the
    // flow gets is simply a direct one.
    // `bindToPort:0 interface:nil` is the wildcard of the TCP socket's
    // family, not the TCP local address — a datagram is accepted however
    // it reaches the host.
    let local_ip = conn.local_addr()?.ip();
    let wildcard = match local_ip {
        IpAddr::V4(_) => IpAddr::V4(std::net::Ipv4Addr::UNSPECIFIED),
        IpAddr::V6(_) => IpAddr::V6(std::net::Ipv6Addr::UNSPECIFIED),
    };
    let udp = match UdpSocket::bind((wildcard, 0)) {
        Ok(u) => u,
        Err(e) => {
            req.refuse(conn);
            return Err(e);
        }
    };
    udp.set_nonblocking(true)?;
    crate::poller::udp_no_connreset(&udp);
    let udp_port = udp.local_addr()?.port();
    let mut rep = Vec::with_capacity(24);
    rep.extend_from_slice(&[0x05, 0x00, 0x00]);
    match local_ip {
        IpAddr::V4(a) => {
            rep.push(1);
            rep.extend_from_slice(&a.octets());
        }
        IpAddr::V6(a) => {
            rep.push(4);
            rep.extend_from_slice(&a.octets());
        }
    }
    rep.extend_from_slice(&udp_port.to_be_bytes());
    conn.write_all(&rep)?;
    conn.flush()?;
    // The handshake bound is spent; the poll loop owns both sockets now.
    let _ = conn.clear_timeouts();
    conn.set_nonblocking(true)?;

    /// One destination's channel plus its reply header, precomputed.
    struct Relay {
        chan: Box<dyn Datagrams>,
        poll_range: std::ops::Range<usize>,
        /// `[00 00 00 atyp addr port]` prepended to replies: the original
        /// rebuilds it from the relay's key (`socketId`), not from the
        /// packet, so it is fixed when the channel opens.
        header: Vec<u8>,
        last: Instant,
    }
    /// A runaway client cannot grow the destination map without bound.
    const MAX_RELAYS: usize = 512;
    /// A silent channel is dropped; a fresh packet re-dials it.
    const IDLE: Duration = Duration::from_secs(180);
    /// The poll timeout doubles as the idle-sweep cadence.
    const SWEEP_MS: i32 = 30_000;

    let mut client: Option<SocketAddr> = None;
    let mut relays: HashMap<(String, u16), Relay> = HashMap::new();
    let mut buf = vec![0u8; 64 * 1024];
    let mut fds = Vec::new();
    let mut reply = Vec::new();
    loop {
        // Each relay can expose its payload socket and nested control streams.
        // Reuse storage and remember ranges instead of cloning every key.
        fds.clear();
        fds.push(PollFd::new(poller::socket(&udp), POLLIN));
        let tcp_fd = conn.poll_socket().unwrap_or(poller::INVALID_SOCKET);
        fds.push(PollFd::new(tcp_fd, POLLIN));
        for r in relays.values_mut() {
            let start = fds.len();
            r.chan.poll_set(&mut fds, false);
            r.poll_range = start..fds.len();
        }
        poller::poll(&mut fds, SWEEP_MS)?;

        // Any TCP event means either stray bytes (discarded) or the close
        // that ends the association.
        if fds[1].revents != 0 {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(_) => {}
                Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {}
                Err(_) => break,
            }
        }

        // Retire an expired control association before a simultaneous client
        // packet can reuse it. A new datagram may then open a fresh relay.
        relays.retain(|_, r| {
            fds[r.poll_range.clone()]
                .iter()
                .filter(|event| event.revents != 0)
                .all(|event| r.chan.on_ready(event).is_ok())
        });

        // Client datagrams: learn the source once, drop other senders, parse
        // the header at offset 3 (RSV/FRAG are not validated - they are not
        // in the original either), forward the payload.
        if fds[0].revents & POLLIN != 0 {
            loop {
                let (n, src) = match udp.recv_from(&mut buf) {
                    Ok(v) => v,
                    Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => break,
                    Err(ref e)
                        if e.kind() == std::io::ErrorKind::Interrupted
                            || e.kind() == std::io::ErrorKind::ConnectionReset =>
                    {
                        continue;
                    }
                    Err(_) => return Ok(()),
                };
                // `setMaxReceiveIPv4/6BufferSize:1500` — the original
                // truncates a client datagram at 1500 bytes.
                let n = n.min(1500);
                match client {
                    None => client = Some(src),
                    Some(known) if known != src => continue,
                    _ => {}
                }
                if n < 4 {
                    continue;
                }
                let Some((host, port, atyp, used)) = decode_addr(&buf[3..n]) else {
                    continue;
                };
                // `host.isFakeIp` → `domainOfAddress:` — a fake address is
                // replaced by the name it was assigned for; a pool member
                // with no live mapping is an "invalid dummy ip" and earns
                // the TCP-side status-2 `socks5Reject` (the datagram is
                // dropped either way).
                let mut host = host;
                if let Some(consult) = &consult {
                    if let Some(pool) = &consult.pool {
                        if let Some(v4) = fake_v4_of(&host) {
                            let guard = match pool.lock() {
                                Ok(g) => g,
                                Err(_) => continue,
                            };
                            if guard.contains(v4) {
                                match guard.domain_of(v4) {
                                    Some(name) => {
                                        let name = name.to_string();
                                        drop(guard);
                                        host = name;
                                    }
                                    None => {
                                        drop(guard);
                                        // invalid dummy ip =>
                                        // socks5ResponseConnectWithStatus:2
                                        let rep = socks5_reply(conn, 2);
                                        let _ = conn.write_all(&rep);
                                        let _ = conn.flush();
                                        continue;
                                    }
                                }
                            }
                        }
                    }
                }
                let payload = &buf[3 + used..n];
                let key = (host.clone(), port);
                let now = Instant::now();
                if let Some(r) = relays.get_mut(&key) {
                    let sent = r.chan.send(payload);
                    if sent.is_ok() {
                        r.last = now;
                    }
                    if sent.is_err_and(|e| {
                        !matches!(
                            e.kind(),
                            std::io::ErrorKind::WouldBlock | std::io::ErrorKind::Interrupted
                        )
                    }) {
                        relays.remove(&key);
                    }
                    continue;
                }
                if relays.len() >= MAX_RELAYS {
                    continue;
                }
                // `socks5LookupHost:port:type:data:` — one rule consult per
                // new destination key. ATYP 3 asks the domain question, a
                // literal (or a name recovered from a fake address, whose
                // type byte is unchanged) asks the host one. Reject drops
                // silently; needsResolve on a name takes the DNS detour and
                // the question is asked again by resolved address.
                let mut want_proxy = true;
                let mut bound_backend: Option<Arc<dyn Backend>> = None;
                if let Some(consult) = &consult {
                    let rules = &consult.rules;
                    let mut d = if atyp == 3 {
                        rules.routing_rule_of_domain_ip_port(Some(&host), None, port)
                    } else {
                        rules.routing_rule_of_host_port(&host, port)
                    };
                    bind(consult, &mut d, Some(&host));
                    if d.is_reject() {
                        continue;
                    }
                    // The DNS detour applies to whatever the consult returns:
                    // a name is resolvable whether the client spelled it
                    // ATYP 3 or a fake address recovered it; a literal is not.
                    if d.needs_resolve() && host.parse::<IpAddr>().is_err() {
                        let answer = consult.resolver.as_ref().and_then(|r| {
                            r.lookup(&host, || consult.now())
                                .ok()
                                .and_then(|resp| resp.preferred_ip())
                        });
                        match answer {
                            Some(ip) => {
                                let mut r = rules.routing_rule_of_ip_resolved_port(
                                    &ip.to_string(),
                                    true,
                                    port,
                                );
                                // `lookupRuleResult:ip:host:port:` — the
                                // paused consult wins when the ip answer is
                                // final or strictly later-order.
                                if r.is_final() || d.order() < r.order() {
                                    d.mark_resolved();
                                } else {
                                    r.mark_resolved();
                                    d = r;
                                }
                            }
                            None => d.mark_resolved(),
                        }
                        bind(consult, &mut d, Some(&host));
                        if d.is_reject() {
                            continue;
                        }
                    }
                    want_proxy = !d.is_direct() && !d.is_tailscale();
                    // The backend a proxy answer relays over — the bound
                    // server's own when a dispatch is wired, the configured
                    // one otherwise.
                    bound_backend = d.server.as_ref().and_then(|srv| {
                        consult
                            .dispatch
                            .as_ref()
                            .and_then(|dispatch| dispatch.backend_for(srv, rules))
                    });
                }
                // A direct answer, or a vpn server that cannot relay
                // (`supportsFinalRelay` -> nil server): the socket the flow
                // gets is the direct one either way.
                let relay = bound_backend.unwrap_or_else(|| Arc::clone(backend));
                let carrier: Arc<dyn Backend> = if !want_proxy || !relay.udp_capable() {
                    match consult.as_ref().and_then(|c| c.direct.clone()) {
                        Some(direct) => direct,
                        None => {
                            match crate::backend::direct::new(&crate::backend::Server::default()) {
                                Ok(direct) => Arc::from(direct),
                                Err(_) => Arc::clone(backend),
                            }
                        }
                    }
                } else {
                    relay
                };
                // quicMatched 0 — the associate path has no UDP-rule meta,
                // so the binary's sniffer never runs here.
                match carrier.dial_udp(&host, port, atyp, false) {
                    Ok(mut chan) => {
                        let _ = chan.send(payload);
                        let header = match encode_addr_parts(&host, port) {
                            Ok(a) => {
                                let mut h = vec![0, 0, 0];
                                h.extend_from_slice(&a);
                                h
                            }
                            Err(_) => continue,
                        };
                        relays.insert(
                            key,
                            Relay {
                                chan,
                                poll_range: 0..0,
                                header,
                                last: now,
                            },
                        );
                    }
                    Err(e) => {
                        eprintln!(
                            "[shadowcore] udp {} via {} failed: {e}",
                            req.target,
                            backend.name()
                        );
                    }
                }
            }
        }

        // Backend replies: wrap the payload in this destination's header and
        // return it to the one client address (`relaySocket:didReceiveData:`).
        relays.retain(|_, r| {
            if !fds[r.poll_range.clone()]
                .iter()
                .any(|event| event.revents != 0)
            {
                return r.last.elapsed() < IDLE;
            }
            loop {
                match r.chan.recv(&mut buf) {
                    Ok(n) => {
                        r.last = Instant::now();
                        if let Some(c) = client {
                            reply.clear();
                            reply.extend_from_slice(&r.header);
                            reply.extend_from_slice(&buf[..n]);
                            let _ = udp.send_to(&reply, c);
                        }
                    }
                    Err(ref e) if e.kind() == std::io::ErrorKind::Interrupted => continue,
                    Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => break,
                    Err(_) => return false,
                }
            }
            r.last.elapsed() < IDLE
        });
    }
    Ok(())
}

/// Pollable pairs use the shared worker pool. Completion belongs to the
/// actual flow; submission does not finish share accounting or feedback.
/// SC_RELAY_POLL selects the dedicated poll loop, and
/// SHADOWCORE_RELAY_POOL=0 retains the legacy pipe/poll selection.
fn relay(mut client: Box<dyn Stream>, mut remote: Box<dyn Stream>, finish: relay_pool::Completion) {
    let force_poll = std::env::var_os("SC_RELAY_POLL").is_some();
    if !force_poll
        && relay_pool::enabled()
        && client.poll_socket().is_some()
        && remote.poll_socket().is_some()
    {
        if let Some(pool) = relay_pool::RelayPool::global() {
            match crate::io_util::Relay::prepare(client, remote) {
                Ok(relay) => {
                    pool.submit_prepared(relay, finish);
                    return;
                }
                Err((c, r, _error)) => {
                    client = c;
                    remote = r;
                }
            }
        }
    }
    if !force_poll && client.shareable_across_threads() && remote.shareable_across_threads() {
        match pipe(client, remote) {
            Ok(()) => {
                finish(Ok(()));
                return;
            }
            Err((c, r)) => {
                client = c;
                remote = r;
            }
        }
    }
    if client.poll_socket().is_some() && remote.poll_socket().is_some() {
        finish(poll_pipe(client, remote));
        return;
    }
    // Better a precise refusal than a hang: this stream owns both
    // directions and offers no descriptor to poll, so neither shape can
    // carry it.
    finish(Err(io::Error::new(
        io::ErrorKind::Unsupported,
        "it owns both directions and cannot split for a relay",
    )));
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::TcpStreamBox;
    use std::io::{Read, Write};
    use std::time::Duration;

    /// A backend that ignores the requested target and dials a fixed local
    /// address - an echo server the relay can be checked against.
    struct DialTo(std::net::SocketAddr);
    impl Backend for DialTo {
        fn name(&self) -> &str {
            "dial-to"
        }
        fn dial(&self, _: &str) -> std::io::Result<Box<dyn Stream>> {
            Ok(Box::new(TcpStreamBox::new(TcpStream::connect(self.0)?)))
        }
    }

    /// A backend whose dial always fails, so the refusal path is observable.
    struct Refuse;
    impl Backend for Refuse {
        fn name(&self) -> &str {
            "refuse"
        }
        fn dial(&self, _: &str) -> std::io::Result<Box<dyn Stream>> {
            Err(std::io::Error::new(
                std::io::ErrorKind::ConnectionRefused,
                "no node",
            ))
        }
    }

    /// A backend that records the requested target, then dials a fixed
    /// local address - what the rule question and the dial saw.
    struct RecordDial(std::net::SocketAddr, Arc<std::sync::Mutex<Vec<String>>>);
    impl Backend for RecordDial {
        fn name(&self) -> &str {
            "record-dial"
        }
        fn dial(&self, target: &str) -> std::io::Result<Box<dyn Stream>> {
            self.1.lock().unwrap().push(target.to_string());
            Ok(Box::new(TcpStreamBox::new(TcpStream::connect(self.0)?)))
        }
    }

    fn echo_server() -> std::net::SocketAddr {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        std::thread::spawn(move || {
            for c in l.incoming() {
                let Ok(mut s) = c else { break };
                std::thread::spawn(move || {
                    let mut b = [0u8; 4096];
                    loop {
                        match s.read(&mut b) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                if s.write_all(&b[..n]).is_err() {
                                    break;
                                }
                            }
                        }
                    }
                });
            }
        });
        addr
    }

    fn pair() -> (TcpStream, TcpStream) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let a = l.local_addr().unwrap();
        let c = TcpStream::connect(a).unwrap();
        let (s, _) = l.accept().unwrap();
        c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
            .unwrap();
        (c, s)
    }

    #[test]
    fn relay_completion_keeps_share_entry_live_after_handshake_thread_returns() {
        assert!(
            relay_pool::enabled() && std::env::var_os("SC_RELAY_POLL").is_none(),
            "this test requires the default pooled relay"
        );
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let backend = Arc::new(DialTo(listener.local_addr().unwrap()));
        let (mut client, socket) = pair();
        let entry = Arc::new(ShareStream {
            state: std::sync::atomic::AtomicU8::new(0),
            active_ms: std::sync::atomic::AtomicU64::new(0),
            epoch: Instant::now(),
            kick: None,
        });
        let owned_entry = entry.clone();
        let (tx, rx) = std::sync::mpsc::channel();
        let handler = thread::spawn(move || {
            let result = handle(socket, backend, Mode::Socks5, None, None, Some(owned_entry));
            let _ = tx.send(result);
        });
        client.write_all(&[5, 1, 0]).unwrap();
        let mut greeting = [0; 2];
        client.read_exact(&mut greeting).unwrap();
        assert_eq!(greeting, [5, 0]);
        client
            .write_all(&[5, 1, 0, 1, 127, 0, 0, 1, 0, 80])
            .unwrap();
        let (mut origin, _) = listener.accept().unwrap();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(5)))
            .unwrap();
        let mut reply = [0; 10];
        client.read_exact(&mut reply).unwrap();
        assert_eq!(&reply[..2], &[5, 0]);
        rx.recv_timeout(crate::testscale::dur_secs(5))
            .unwrap()
            .unwrap();
        handler.join().unwrap();
        assert_eq!(
            entry.state.load(std::sync::atomic::Ordering::Acquire),
            1,
            "submission marked the connection done"
        );
        client.write_all(b"hello").unwrap();
        client.shutdown(std::net::Shutdown::Write).unwrap();
        let mut request = Vec::new();
        origin.read_to_end(&mut request).unwrap();
        assert_eq!(request, b"hello");
        origin.write_all(b"reply").unwrap();
        origin.shutdown(std::net::Shutdown::Write).unwrap();
        let mut response = Vec::new();
        client.read_to_end(&mut response).unwrap();
        assert_eq!(response, b"reply");
        let deadline = Instant::now() + crate::testscale::dur_secs(5);
        while entry.state.load(std::sync::atomic::Ordering::Acquire) != 2 {
            assert!(
                Instant::now() < deadline,
                "completion did not retire the share entry"
            );
            thread::yield_now();
        }
    }

    /// A client that does not offer no-auth gets 0xff, not a claimed method.
    #[test]
    fn socks5_refuses_a_client_without_no_auth() {
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, Arc::new(Refuse), Mode::Socks5, None, None, None));
        c.write_all(&[0x05, 0x01, 0x02]).unwrap(); // offers only user/pass
        let mut reply = [0u8; 2];
        c.read_exact(&mut reply).unwrap();
        assert_eq!(reply, [0x05, 0xff], "must refuse, not pick a method");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `reloadSettings`' token block: empty legs leave the slots nil and
    /// every validation fails; the SOCKS5 token is `[ulen]user[plen]pass`,
    /// the HTTP token `base64("user:pass")` compared literally after a
    /// case-insensitive `Basic`.
    #[test]
    fn share_auth_tokens_match_the_reload_settings_shape() {
        let a = ShareAuth::new("u", "pw");
        assert!(a.http_valid(Some(b"Basic dTpwdw==")));
        assert!(a.http_valid(Some(b"  basic   dTpwdw==\t")));
        assert!(!a.http_valid(Some(b"Basic dTpwdX==")));
        assert!(!a.http_valid(Some(b"dTpwdw==")));
        assert!(!a.http_valid(Some(b"Basic")));
        assert!(!a.http_valid(Some(b"Basic   ")));
        assert!(!a.http_valid(None));
        assert!(a.socks5_valid(&[0x01, 0x01, b'u', 0x02, b'p', b'w']));
        // Bytes past the token do not count against validity.
        assert!(a.socks5_valid(&[0x01, 0x01, b'u', 0x02, b'p', b'w', 0x05]));
        assert!(!a.socks5_valid(&[0x01, 0x01, b'u', 0x02, b'p', b'x']));
        let empty = ShareAuth::new("", "pw");
        assert!(!empty.http_valid(Some(b"Basic dTpwdw==")));
        assert!(!empty.socks5_valid(&[0x01, 0x01, b'u', 0x02, b'p', b'w']));
    }

    /// `requiresProxyShareAuthentication` — the greeting picks 0x02, a
    /// correct RFC 1929 block passes and the request relays.
    #[test]
    fn socks5_share_auth_negotiates_userpass_then_relays() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let auth = Arc::new(ShareAuth::new("u", "pw"));
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(DialTo(echo)),
                Mode::Socks5,
                None,
                Some(auth),
                None,
            )
        });
        // Offering only no-auth is refused once share auth is required.
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0xff], "no-auth is not enough under share auth");
        drop(c);
        h.join().unwrap().unwrap();

        let (mut c, s) = pair();
        let auth = Arc::new(ShareAuth::new("u", "pw"));
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(DialTo(echo)),
                Mode::Socks5,
                None,
                Some(auth),
                None,
            )
        });
        c.write_all(&[0x05, 0x01, 0x02]).unwrap();
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x02]);
        c.write_all(&[0x01, 0x01, b'u', 0x02, b'p', b'w']).unwrap();
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x01, 0x00], "valid credentials pass");
        c.write_all(&[0x05, 0x01, 0x00, 0x01, 127, 0, 0, 1, 0, 80])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00]);
        c.write_all(b"ping").unwrap();
        let mut p = [0u8; 4];
        c.read_exact(&mut p).unwrap();
        assert_eq!(&p, b"ping", "the authenticated request must relay");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A wrong password answers `[01, 01]` and closes the socket.
    #[test]
    fn socks5_share_auth_rejects_bad_credentials() {
        let (mut c, s) = pair();
        let auth = Arc::new(ShareAuth::new("u", "pw"));
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Socks5, None, Some(auth), None)
        });
        c.write_all(&[0x05, 0x01, 0x02]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x02]);
        c.write_all(&[0x01, 0x01, b'u', 0x02, b'n', b'o']).unwrap();
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x01, 0x01], "a wrong password fails the share check");
        let mut b = [0u8; 8];
        assert!(
            matches!(c.read(&mut b), Ok(0) | Err(_)),
            "the failed auth closes"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `validateHTTPProxyShareAuthentication` — a head without the right
    /// `Proxy-Authorization` gets the 407 verbatim; the right `Basic`
    /// token reaches the dial.
    #[test]
    fn http_share_auth_answers_407_then_relays_with_credentials() {
        let (mut c, s) = pair();
        let auth = Arc::new(ShareAuth::new("u", "pw"));
        let h =
            thread::spawn(move || handle(s, Arc::new(Refuse), Mode::Http, None, Some(auth), None));
        c.write_all(b"CONNECT example.com:443 HTTP/1.1\r\n\r\n")
            .unwrap();
        let mut resp = Vec::new();
        let mut buf = [0u8; 512];
        while !resp.windows(4).any(|w| w == b"\r\n\r\n") {
            let n = c.read(&mut buf).unwrap();
            assert!(n > 0, "connection closed before the 407");
            resp.extend_from_slice(&buf[..n]);
        }
        let text = String::from_utf8_lossy(&resp);
        assert!(text.starts_with("HTTP/1.1 407 Proxy Authentication Required"));
        assert!(text.contains("Proxy-Authenticate: Basic realm=\"WWW-Authenticate\""));
        drop(c);
        h.join().unwrap().unwrap();

        let echo = echo_server();
        let (mut c, s) = pair();
        let auth = Arc::new(ShareAuth::new("u", "pw"));
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(DialTo(echo)),
                Mode::Http,
                None,
                Some(auth),
                None,
            )
        });
        // base64("u:pw") = "dTpwdw=="
        c.write_all(
            b"CONNECT example.com:443 HTTP/1.1\r\nProxy-Authorization: Basic dTpwdw==\r\n\r\n",
        )
        .unwrap();
        let mut resp = Vec::new();
        while !resp.windows(4).any(|w| w == b"\r\n\r\n") {
            let n = c.read(&mut buf).unwrap();
            assert!(n > 0, "connection closed before the 200");
            resp.extend_from_slice(&buf[..n]);
        }
        assert!(String::from_utf8_lossy(&resp).starts_with("HTTP/1.1 200"));
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `method != 5` — a plain request consults `host:port` from the
    /// absolute URI and the head reaches the node verbatim; the node's own
    /// reply is what the client reads, no 200 of ours first.
    #[test]
    fn http_forward_sends_the_head_verbatim_to_the_node() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 2048];
            let n = s.read(&mut b).unwrap();
            tx.send(b[..n].to_vec()).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let (mut c, s) = pair();
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let h = thread::spawn(move || handle(s, backend, Mode::Http, None, None, None));
        c.write_all(
            b"GET http://example.com:8080/x?q=1 HTTP/1.1\r\nHost: example.com:8080\r\nX-A: b\r\n\r\n",
        )
        .unwrap();
        let got = rx.recv().unwrap();
        assert_eq!(
            got,
            b"GET http://example.com:8080/x?q=1 HTTP/1.1\r\nHost: example.com:8080\r\nX-A: b\r\n\r\n",
            "the head reaches the node verbatim"
        );
        let mut resp = Vec::new();
        let mut buf = [0u8; 512];
        let n = c.read(&mut buf).unwrap();
        resp.extend_from_slice(&buf[..n]);
        assert!(
            String::from_utf8_lossy(&resp).starts_with("HTTP/1.1 200 OK"),
            "the node's own answer, not a proxy 200"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["example.com:8080".to_string()],
            "the lookup/dial target is the URI authority"
        );
    }

    /// `flags & 0x1800` on `lookupWithPendingData:result:` —
    /// `rewriteRequestWithHost:path:hop:` runs when `hasHopRequest` (a
    /// `Connection` header or chunked `Transfer-Encoding`): an
    /// absolute-form target is cut to origin-form; the hop lines
    /// (connection, keep-alive, te, trailers, upgrade) go, and
    /// `proxy-authenticate`/`proxy-authorization`/`proxy-connection`/
    /// `transfer-encoding`/`x-surge-*` are deleted unconditionally.
    #[test]
    fn http_forward_rewrites_the_head_when_hop_headers_declare_it() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 2048];
            let n = s.read(&mut b).unwrap();
            tx.send(b[..n].to_vec()).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let (mut c, s) = pair();
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let h = thread::spawn(move || handle(s, backend, Mode::Http, None, None, None));
        c.write_all(
            b"GET http://example.com:8080/x?q=1 HTTP/1.1\r\nHost: example.com:8080\r\nConnection: keep-alive\r\nKeep-Alive: timeout=5\r\nTE: gzip\r\nTrailers: x\r\nTrailer: y\r\nTransfer-Encoding: chunked\r\nProxy-Connection: keep-alive\r\nProxy-Authorization: Basic dQ==\r\nX-A: b\r\n\r\n",
        )
        .unwrap();
        let got = rx.recv().unwrap();
        assert_eq!(
            String::from_utf8_lossy(&got),
            "GET /x?q=1 HTTP/1.1\r\nHost: example.com:8080\r\nTrailer: y\r\nX-A: b\r\n\r\n",
            "absolute-form cut to origin-form; hop lines deleted; \
             proxy-*/transfer-encoding/x-surge-* go unconditionally"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["example.com:8080".to_string()]
        );
    }

    /// An upgrade request's Connection/Upgrade lines carry
    /// `preserveForUpgrade` — they survive the rewrite; the other hop
    /// headers are still deleted.
    #[test]
    fn http_forward_preserves_connection_and_upgrade_on_an_upgrade_request() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 2048];
            let n = s.read(&mut b).unwrap();
            tx.send(b[..n].to_vec()).unwrap();
            s.write_all(b"HTTP/1.1 101 Switching Protocols\r\n\r\n")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let (mut c, s) = pair();
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let h = thread::spawn(move || handle(s, backend, Mode::Http, None, None, None));
        c.write_all(
            b"GET http://example.com/ws HTTP/1.1\r\nHost: example.com\r\nConnection: upgrade\r\nUpgrade: websocket\r\nKeep-Alive: x\r\n\r\n",
        )
        .unwrap();
        let got = rx.recv().unwrap();
        assert_eq!(
            String::from_utf8_lossy(&got),
            "GET /ws HTTP/1.1\r\nHost: example.com\r\nConnection: upgrade\r\nUpgrade: websocket\r\n\r\n",
            "Connection+Upgrade preserved, Keep-Alive deleted, URI cut to origin-form"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `ruleOfUrl:userAgent:host:port:`'s redirect arm — a [URL Rewrite]
    /// rule with the `302` policy makes `isRedirect` true, and the stream
    /// answers `redirect:` with the substituted Location; nothing dials.
    #[test]
    fn http_forward_url_rule_redirects_with_302() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult(
            "[URL Rewrite]\n^http://r\\.test/(.*) http://go.test/$1 302\nFINAL,DIRECT",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://r.test/x HTTP/1.1\r\nHost: r.test\r\n\r\n")
            .unwrap();
        let mut rep = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.windows(4).any(|w| w == b"\r\n\r\n") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no redirect arrived");
        }
        let text = String::from_utf8_lossy(&rep);
        assert!(
            text.starts_with("HTTP/1.1 302 Found\r\n"),
            "a GET gets the 302 shape: {text}"
        );
        assert!(
            text.contains("Location: http://go.test/x\r\n"),
            "the substituted url is the Location: {text}"
        );
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A non-GET redirect takes the 307 form — the method is carried
    /// from the parsed head, not assumed.
    #[test]
    fn http_forward_url_rule_redirects_with_307_on_post() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult(
            "[URL Rewrite]\n^http://r\\.test/ http://go.test/ 302\nFINAL,DIRECT",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"POST http://r.test/x HTTP/1.1\r\nHost: r.test\r\nContent-Length: 0\r\n\r\n")
            .unwrap();
        let mut rep = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.windows(4).any(|w| w == b"\r\n\r\n") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no redirect arrived");
        }
        let text = String::from_utf8_lossy(&rep);
        assert!(
            text.starts_with("HTTP/1.1 307 Temporary Redirect\r\n"),
            "POST keeps the method under a 307: {text}"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A url-rule carrying a routing policy is match-only —
    /// `isRewrite` is exactly {302, 307, HEADER}, so the result's `url`
    /// is nil and the dial stays on the request's own authority. What
    /// the match does is route: DIRECT beats the PROXY final.
    #[test]
    fn http_forward_url_rule_routes_without_repointing() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 2048];
            let n = s.read(&mut b).unwrap();
            tx.send(b[..n].to_vec()).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[URL Rewrite]\n^http://o\\.test/(.*) http://n.test/$1 DIRECT\nFINAL,PROXY",
            None,
            Some(direct),
        );
        let backend = Refuse;
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/x HTTP/1.1\r\nHost: o.test\r\nX-A: b\r\n\r\n")
            .unwrap();
        let got = rx.recv().unwrap();
        assert_eq!(
            String::from_utf8_lossy(&got),
            "GET http://o.test/x HTTP/1.1\r\nHost: o.test\r\nX-A: b\r\n\r\n",
            "a match-only url rule leaves the head alone"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "the url rule routed DIRECT; the dial kept the request authority"
        );
    }

    /// The User-Agent tier sits inside the url chain — an HTTP forward
    /// sees it where a SOCKS5 consult never would.
    #[test]
    fn http_forward_user_agent_rule_fires() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult("USER-AGENT,*bot*,REJECT-DICT\nFINAL,DIRECT", None, None);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"GET http://ok.test/ HTTP/1.1\r\nHost: ok.test\r\nUser-Agent: curlbot/1.0\r\n\r\n",
        )
        .unwrap();
        let mut rep = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.ends_with(b"{}") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no reject body arrived");
        }
        assert!(
            rep.ends_with(b"{}"),
            "REJECT-DICT's payload: {}",
            String::from_utf8_lossy(&rep)
        );
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `X-Surge-Policy` is `asyncMatchPolicyWithResult:` — the header
    /// names a policy outright, preempting the whole rule consult. A
    /// named REJECT is `rejectNoneData`'s 404, not the value-decode 200.
    #[test]
    fn x_surge_policy_preempts_the_rule_consult() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult("FINAL,DIRECT", None, None);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"GET http://ok.test/ HTTP/1.1\r\nHost: ok.test\r\nX-Surge-Policy: REJECT\r\n\r\n",
        )
        .unwrap();
        let mut rep = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.windows(4).any(|w| w == b"\r\n\r\n") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no reject reply arrived");
        }
        assert!(
            rep.starts_with(b"HTTP/1.1 404 Not Found\r\n"),
            "the named-policy arm answers rejectNoneData: {}",
            String::from_utf8_lossy(&rep)
        );
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// An origin-form target takes `host:port` from the `Host` header;
    /// no usable host disconnects without a dial.
    #[test]
    fn http_forward_reads_the_target_from_the_host_header() {
        let echo = echo_server();
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let (mut c, s) = pair();
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(echo, Arc::clone(&targets)));
        let h = thread::spawn(move || handle(s, backend, Mode::Http, None, None, None));
        c.write_all(b"GET /path HTTP/1.1\r\nHost: plain.test\r\n\r\n")
            .unwrap();
        let mut b = [0u8; 4];
        let _ = c.read(&mut b);
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["plain.test:80".to_string()],
            "the Host header supplies host and the default port"
        );

        // No URI authority and no Host header: nothing to ask, no dial.
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let (mut c, s) = pair();
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(echo, Arc::clone(&targets)));
        let h = thread::spawn(move || handle(s, backend, Mode::Http, None, None, None));
        c.write_all(b"GET /path HTTP/1.1\r\nX-A: b\r\n\r\n")
            .unwrap();
        let mut b = [0u8; 8];
        assert!(
            matches!(c.read(&mut b), Ok(0) | Err(_)),
            "a hostless request disconnects"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert!(targets.lock().unwrap().is_empty(), "no dial happened");
    }

    /// `scheduleStreamEviction` — under 0x200 nothing runs; over it the
    /// victim order is finished (0) > never-connected (1) > idle relay
    /// (2), oldest `lastActive` first, and a live relay is skipped.
    #[test]
    fn eviction_prefers_the_finished_stream_then_the_idle_relay() {
        use std::sync::atomic::Ordering::Relaxed;
        // An epoch 120 s old so a "60 s idle" entry is representable.
        let epoch = Instant::now()
            .checked_sub(std::time::Duration::from_secs(120))
            .unwrap();
        let table = ShareTable {
            epoch,
            streams: std::sync::Mutex::new(Vec::new()),
            scheduled: std::sync::atomic::AtomicBool::new(false),
        };
        let add = |table: &ShareTable, state: u8, idle_ms: u64| {
            let e = Arc::new(ShareStream {
                state: std::sync::atomic::AtomicU8::new(state),
                active_ms: std::sync::atomic::AtomicU64::new(
                    (epoch.elapsed().as_millis() as u64).saturating_sub(idle_ms),
                ),
                epoch,
                kick: None,
            });
            table.streams.lock().unwrap().push(Arc::downgrade(&e));
            e
        };
        // Under quota: no victim.
        let keep: Vec<Arc<ShareStream>> = (0..511).map(|_| add(&table, 1, 0)).collect();
        assert!(evict_stream(&table).is_none());
        // 512th entry tips the count; the finished stream wins over a
        // 60-second-idle relay, and the live relays stay untouched.
        let done = add(&table, 2, 0);
        let stale = add(&table, 1, 60_000);
        let victim = evict_stream(&table).expect("a victim at quota");
        assert!(Arc::ptr_eq(&victim, &done), "finished first");
        assert_eq!(done.state.load(Relaxed), 2);
        assert_eq!(stale.state.load(Relaxed), 1, "the idle relay survives");
        // With no finished stream left the idle relay is next.
        table
            .streams
            .lock()
            .unwrap()
            .retain(|w| w.upgrade().is_some_and(|e| e.state.load(Relaxed) != 2));
        let victim = evict_stream(&table).expect("the idle relay next");
        assert!(Arc::ptr_eq(&victim, &stale));
        // All live relays under 10 s: nothing is evictable.
        let table2 = ShareTable {
            epoch,
            streams: std::sync::Mutex::new(Vec::new()),
            scheduled: std::sync::atomic::AtomicBool::new(false),
        };
        let _keep2: Vec<Arc<ShareStream>> = (0..512).map(|_| add(&table2, 1, 0)).collect();
        assert!(evict_stream(&table2).is_none(), "live relays are skipped");
        drop(keep);
        drop(done);
        drop(stale);
    }

    #[test]
    fn eviction_cancels_a_client_waiting_for_its_first_request() {
        use std::sync::atomic::{AtomicU64, AtomicU8};
        let epoch = Instant::now();
        let table = ShareTable {
            epoch,
            streams: std::sync::Mutex::new(Vec::new()),
            scheduled: std::sync::atomic::AtomicBool::new(false),
        };
        let mut keep = Vec::new();
        for _ in 0..511 {
            let entry = Arc::new(ShareStream {
                state: AtomicU8::new(1),
                active_ms: AtomicU64::new(0),
                epoch,
                kick: None,
            });
            table.streams.lock().unwrap().push(Arc::downgrade(&entry));
            keep.push(entry);
        }
        let (_client, accepted) = pair();
        let socket = TcpStreamBox::new(accepted);
        let entry = Arc::new(ShareStream {
            state: AtomicU8::new(0),
            active_ms: AtomicU64::new(0),
            epoch,
            kick: Some(socket.cancel_handle()),
        });
        table.streams.lock().unwrap().push(Arc::downgrade(&entry));
        let (done_tx, done_rx) = std::sync::mpsc::channel();
        let owned = Arc::clone(&entry);
        let worker = thread::spawn(move || {
            let result = handle(
                socket,
                Arc::new(Refuse),
                Mode::Mixed,
                None,
                None,
                Some(owned),
            );
            let _ = done_tx.send(result);
        });
        thread::sleep(Duration::from_millis(50));
        let victim = evict_stream(&table).unwrap();
        assert!(Arc::ptr_eq(&victim, &entry));
        let result = done_rx.recv_timeout(crate::testscale::dur_ms(500));
        entry.kick.as_ref().unwrap().kill().ok();
        worker.join().unwrap();
        assert!(result.is_ok(), "eviction must wake the pending handshake");
    }

    /// `didAcceptNewSocket:` — loopback is always served; a non-loopback
    /// peer needs a share feature on (`config & 0x18`) or is disconnected
    /// before a stream exists; an unparseable address is dropped.
    #[test]
    fn the_accept_gate_disconnects_non_loopback_until_sharing_is_on() {
        let lan: std::net::SocketAddr = "192.168.1.20:5050".parse().unwrap();
        let lo: std::net::SocketAddr = "127.0.0.1:5050".parse().unwrap();
        let lo6: std::net::SocketAddr = "[::1]:5050".parse().unwrap();
        assert!(accept_gate(Ok(lo), false));
        assert!(accept_gate(Ok(lo6), false));
        assert!(!accept_gate(Ok(lan), false), "share off → disconnect");
        assert!(accept_gate(Ok(lan), true));
        assert!(!accept_gate(
            Err(std::io::Error::new(std::io::ErrorKind::Other, "no addr")),
            true
        ));
    }

    /// `parseOpenData:` — a TLS record head on the share listener gets the
    /// fixed 7-byte poke, and the stream keeps sniffing: a SOCKS5 greeting
    /// right after still parses.
    #[test]
    fn a_tls_hello_gets_the_alert_poke_then_the_stream_resniffs() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let h =
            thread::spawn(move || handle(s, Arc::new(DialTo(echo)), Mode::Mixed, None, None, None));
        c.write_all(b"\x16\x03\x01\x00\x2a\x01hello").unwrap();
        let mut poke = [0u8; 7];
        c.read_exact(&mut poke).unwrap();
        assert_eq!(&poke, b"\x15\x03\x01\x00\x02\x02\x2b");
        // The next chunk re-enters the same dispatch — SOCKS5 proceeds.
        socks5_connect(&mut c, "example.com", 80);
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..4], &[0x05, 0x00, 0x00, 0x01]);
        c.write_all(b"ping").unwrap();
        let mut r = [0u8; 4];
        c.read_exact(&mut r).unwrap();
        assert_eq!(&r, b"ping");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `sendCloseMessage` answers 0x01 (general failure) for a refused node,
    /// not 0x00 "succeeded".
    #[test]
    fn socks5_reports_the_dial_result_not_a_premature_success() {
        let (mut c, s) = pair();
        let local = s.local_addr().unwrap();
        let h = thread::spawn(move || handle(s, Arc::new(Refuse), Mode::Socks5, None, None, None));
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x00]);
        // CONNECT 1.2.3.4:80
        c.write_all(&[0x05, 0x01, 0x00, 0x01, 1, 2, 3, 4, 0, 80])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(rep[0], 0x05);
        assert_eq!(rep[1], 0x01, "a refused dial must not claim success");
        // `socks5ResponseConnectWithStatus:tag:` embeds the socket's
        // localAddress as BND even on a failure status.
        assert_eq!(rep[3], 0x01);
        let std::net::SocketAddr::V4(local4) = local else {
            panic!("the loopback pair is v4");
        };
        assert_eq!(&rep[4..8], &local4.ip().octets());
        assert_eq!(&rep[8..10], &local4.port().to_be_bytes());
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// Success arrives only after the dial, and then the path relays.
    #[test]
    fn socks5_success_waits_for_the_dial_then_relays() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(DialTo(echo)), Mode::Socks5, None, None, None)
        });
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x00]);
        c.write_all(&[0x05, 0x01, 0x00, 0x01, 127, 0, 0, 1, 0, 80])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00], "success after the dial");
        c.write_all(b"ping").unwrap();
        let mut p = [0u8; 4];
        c.read_exact(&mut p).unwrap();
        assert_eq!(&p, b"ping", "the accepted request must relay");
        drop(c);
        let _ = h.join();
    }

    /// A CONNECT whose target cannot be reached answers 503, not 200 - the
    /// exact reply the original's `sendCloseMessage` writes.
    #[test]
    fn http_connect_reports_503_when_the_dial_fails() {
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, Arc::new(Refuse), Mode::Http, None, None, None));
        c.write_all(b"CONNECT example.com:443 HTTP/1.1\r\nHost: example.com\r\n\r\n")
            .unwrap();
        let mut resp = Vec::new();
        c.read_to_end(&mut resp).unwrap();
        let text = String::from_utf8_lossy(&resp);
        assert!(
            text.starts_with("HTTP/1.1 503 Service Unavailable"),
            "got: {text}"
        );
        h.join().unwrap().unwrap();
    }

    /// And on success the 200 is followed by a live relay.
    #[test]
    fn http_connect_answers_200_then_relays() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let h =
            thread::spawn(move || handle(s, Arc::new(DialTo(echo)), Mode::Http, None, None, None));
        c.write_all(b"CONNECT example.com:443 HTTP/1.1\r\n\r\n")
            .unwrap();
        let mut resp = Vec::new();
        let mut buf = [0u8; 512];
        while !resp.windows(4).any(|w| w == b"\r\n\r\n") {
            let n = c.read(&mut buf).unwrap();
            assert!(n > 0, "connection closed before the 200");
            resp.extend_from_slice(&buf[..n]);
        }
        let text = String::from_utf8_lossy(&resp);
        assert!(text.starts_with("HTTP/1.1 200"), "got: {text}");
        c.write_all(b"ping").unwrap();
        let mut p = [0u8; 4];
        c.read_exact(&mut p).unwrap();
        assert_eq!(&p, b"ping");
        drop(c);
        let _ = h.join();
    }

    /// A header block that never terminates cannot grow the read queue
    /// without bound; the connection is refused rather than parked.
    #[test]
    fn a_connect_header_past_the_bound_is_refused() {
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, Arc::new(Refuse), Mode::Http, None, None, None));
        c.write_all(b"CONNECT example.com:443 HTTP/1.1\r\n")
            .unwrap();
        // One header line far beyond the bound, no terminator in sight.
        c.write_all(&vec![b'a'; 80 * 1024]).unwrap();
        c.shutdown(std::net::Shutdown::Write).unwrap();
        let mut resp = Vec::new();
        let _ = c.read_to_end(&mut resp);
        assert!(
            resp.is_empty(),
            "an unbounded header must be refused, got: {}",
            String::from_utf8_lossy(&resp)
        );
        h.join().unwrap().ok();
    }

    /// F09: the wire owes nobody one-read-per-phase. A greeting and request
    /// dribbled in mid-field must parse exactly like a contiguous one.
    #[test]
    fn socks5_parses_a_handshake_split_mid_field() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(DialTo(echo)), Mode::Socks5, None, None, None)
        });
        for b in [0x05u8, 0x01, 0x00] {
            c.write_all(&[b]).unwrap();
            std::thread::sleep(Duration::from_millis(20));
        }
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x00]);
        // The CONNECT request splits inside the address field.
        let req = [0x05, 0x01, 0x00, 0x01, 127, 0, 0, 1, 0, 80];
        c.write_all(&req[..4]).unwrap();
        std::thread::sleep(Duration::from_millis(20));
        c.write_all(&req[4..]).unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00]);
        c.write_all(b"split-ok").unwrap();
        let mut p = [0u8; 8];
        c.read_exact(&mut p).unwrap();
        assert_eq!(&p, b"split-ok");
        drop(c);
        let _ = h.join();
    }

    /// `socks5ResponseConnectWithStatus:tag:` fills BND.ADDR/BND.PORT from
    /// the accepted socket's localAddress — even a refusal carries where the
    /// client connected, not `0.0.0.0:0`.
    #[test]
    fn socks5_refusal_bnd_is_the_listener_address() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let want = s.local_addr().unwrap();
        let h = thread::spawn(move || {
            handle(s, Arc::new(DialTo(echo)), Mode::Socks5, None, None, None)
        });
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x00]);
        // cmd=2 (BIND) — unsupported, refused 0x07.
        c.write_all(&[0x05, 0x02, 0x00, 0x01, 127, 0, 0, 1, 0, 80])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(rep[1], 0x07);
        assert_eq!(rep[3], 0x01, "v4 BND");
        assert_eq!(&rep[4..8], &[127, 0, 0, 1]);
        assert_eq!(
            u16::from_be_bytes([rep[8], rep[9]]),
            want.port(),
            "BND.PORT is the port the client connected to"
        );
        drop(c);
        let _ = h.join();
    }

    /// F09: a pipelined client writes greeting, request and first payload in
    /// one segment. The handshake must not eat the payload - the bytes
    /// read-ahead during parsing are replayed into the relay.
    #[test]
    fn socks5_replays_payload_sent_with_the_request() {
        let echo = echo_server();
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(DialTo(echo)), Mode::Socks5, None, None, None)
        });
        let mut wire = vec![
            0x05, 0x01, 0x00, 0x05, 0x01, 0x00, 0x01, 127, 0, 0, 1, 0, 80,
        ];
        wire.extend_from_slice(b"early-bird");
        c.write_all(&wire).unwrap();
        let mut rep = [0u8; 12]; // 2-byte greeting + 10-byte connect reply
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00]);
        assert_eq!(rep[3], 0x00, "connect succeeded");
        let mut p = [0u8; 10];
        c.read_exact(&mut p).unwrap();
        assert_eq!(&p, b"early-bird", "pre-read payload must reach the relay");
        drop(c);
        let _ = h.join();
    }

    /// F09 (mixed listener): the protocol sniff is a peek - the byte that
    /// picked the parser still belongs to the handshake, for both shapes.
    #[test]
    fn mixed_mode_sniffs_without_eating_the_first_byte() {
        let echo = echo_server();
        // SOCKS5 on a mixed listener: the peeked 0x05 must still reach the
        // greeting parse, or the method count would be read as 0x01.
        let (mut c, s) = pair();
        let h =
            thread::spawn(move || handle(s, Arc::new(DialTo(echo)), Mode::Mixed, None, None, None));
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x00], "the sniffed 0x05 must reach the greeting");
        c.write_all(&[0x05, 0x01, 0x00, 0x01, 127, 0, 0, 1, 0, 80])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00]);
        drop(c);
        let _ = h.join();

        // HTTP on the same listener: a leading 'C' picks the CONNECT parser.
        let (mut c2, s2) = pair();
        let h2 = thread::spawn(move || {
            handle(s2, Arc::new(DialTo(echo)), Mode::Mixed, None, None, None)
        });
        c2.write_all(b"CONNECT example.com:443 HTTP/1.1\r\n\r\n")
            .unwrap();
        let mut resp = Vec::new();
        let mut buf = [0u8; 512];
        while !resp.windows(4).any(|w| w == b"\r\n\r\n") {
            let n = c2.read(&mut buf).unwrap();
            assert!(n > 0, "connection closed before the 200");
            resp.extend_from_slice(&buf[..n]);
        }
        assert!(String::from_utf8_lossy(&resp).starts_with("HTTP/1.1 200"));
        drop(c2);
        let _ = h2.join();
    }

    fn udp_echo() -> UdpSocket {
        let e = UdpSocket::bind("127.0.0.1:0").unwrap();
        let srv = e.try_clone().unwrap();
        thread::spawn(move || {
            let mut b = [0u8; 2048];
            while let Ok((n, src)) = srv.recv_from(&mut b) {
                if srv.send_to(&b[..n], src).is_err() {
                    break;
                }
            }
        });
        e
    }

    fn socks5_greeting(c: &mut TcpStream) {
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        assert_eq!(r, [0x05, 0x00]);
    }

    /// UDP ASSOCIATE end to end: the reply carries the bound UDP endpoint,
    /// a `[00 00 00 ATYP dst]` datagram to it comes back wrapped in the
    /// responder's address, and closing the TCP side ends the association.
    #[test]
    fn socks5_udp_associate_relays_a_datagram() {
        let echo = udp_echo();
        let echo_addr = echo.local_addr().unwrap();
        let echo_ip: Vec<u8> = match echo_addr.ip() {
            IpAddr::V4(a) => a.octets().to_vec(),
            _ => panic!("v4 echo expected"),
        };
        let (mut c, s) = pair();
        let backend = crate::backend::direct::new(&crate::backend::Server::default()).unwrap();
        let h =
            thread::spawn(move || handle(s, Arc::from(backend), Mode::Socks5, None, None, None));

        socks5_greeting(&mut c);
        // ASSOCIATE with the conventional empty hint 0.0.0.0:0.
        c.write_all(&[0x05, 0x03, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..4], &[0x05, 0x00, 0x00, 0x01], "associate refused");
        let bnd = u16::from_be_bytes([rep[8], rep[9]]);
        assert_ne!(bnd, 0, "the relay port must be bound");

        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        cu.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let mut pkt = vec![0, 0, 0, 1];
        pkt.extend_from_slice(&echo_ip);
        pkt.extend_from_slice(&echo_addr.port().to_be_bytes());
        pkt.extend_from_slice(b"ping");
        cu.send_to(&pkt, ("127.0.0.1", bnd)).unwrap();

        let mut rb = [0u8; 512];
        let (n, _) = cu.recv_from(&mut rb).unwrap();
        // [00 00 00 01 <echo ip> <echo port>] + payload, header rebuilt from
        // the relay's destination key.
        assert_eq!(&rb[..3], &[0, 0, 0]);
        assert_eq!(rb[3], 1);
        assert_eq!(&rb[4..8], &echo_ip[..]);
        assert_eq!(
            u16::from_be_bytes([rb[8], rb[9]]),
            echo_addr.port(),
            "reply source must be the destination"
        );
        assert_eq!(&rb[10..n], b"ping");

        // A foreign sender is dropped, not answered.
        let stranger = UdpSocket::bind("127.0.0.1:0").unwrap();
        stranger
            .set_read_timeout(Some(crate::testscale::dur_ms(400 as u64)))
            .unwrap();
        let mut bad = vec![0, 0, 0, 1];
        bad.extend_from_slice(&echo_ip);
        bad.extend_from_slice(&echo_addr.port().to_be_bytes());
        bad.extend_from_slice(b"spoof");
        stranger.send_to(&bad, ("127.0.0.1", bnd)).unwrap();
        let mut sb = [0u8; 64];
        assert!(
            stranger.recv_from(&mut sb).is_err(),
            "a datagram from another address must be dropped"
        );

        // Closing the TCP side ends the association: the UDP port stops
        // answering.
        drop(c);
        h.join().unwrap().unwrap();
        cu.send_to(&pkt, ("127.0.0.1", bnd)).unwrap();
        let mut zb = [0u8; 64];
        assert!(
            cu.recv_from(&mut zb).is_err(),
            "the association should die with its TCP connection"
        );
    }

    /// ASSOCIATE to a backend without a datagram path is still accepted —
    /// `socks5RelayWithRequest:` has no capability check — and each
    /// destination that would have ridden the proxy simply gets a direct
    /// socket instead (`supportsFinalRelay` -> nil server).
    #[test]
    fn socks5_udp_associate_falls_back_to_direct_when_the_backend_cannot_relay() {
        let echo = udp_echo();
        let echo_addr = echo.local_addr().unwrap();
        let echo_ip: Vec<u8> = match echo_addr.ip() {
            IpAddr::V4(a) => a.octets().to_vec(),
            _ => panic!("v4 echo expected"),
        };
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, Arc::new(Refuse), Mode::Socks5, None, None, None));
        socks5_greeting(&mut c);
        c.write_all(&[0x05, 0x03, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..4], &[0x05, 0x00, 0x00, 0x01], "associate accepted");
        let bnd = u16::from_be_bytes([rep[8], rep[9]]);
        assert_ne!(bnd, 0);

        // The backend cannot relay (Refuse), so the datagram rides a direct
        // socket — the echo still comes back.
        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        cu.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let mut pkt = vec![0, 0, 0, 1];
        pkt.extend_from_slice(&echo_ip);
        pkt.extend_from_slice(&echo_addr.port().to_be_bytes());
        pkt.extend_from_slice(b"ping");
        cu.send_to(&pkt, ("127.0.0.1", bnd)).unwrap();
        let mut rb = [0u8; 512];
        let (n, _) = cu.recv_from(&mut rb).unwrap();
        assert_eq!(&rb[..3], &[0, 0, 0]);
        assert_eq!(&rb[10..n], b"ping", "the direct fallback must relay");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A domain destination is carried to the backend unresolved: the dial
    /// sees the name, not a local lookup result.
    #[test]
    fn socks5_udp_associate_carries_domains_to_the_backend() {
        struct Rec(std::sync::Mutex<Vec<(String, u16)>>);
        struct DomainBackend(Arc<Rec>);
        impl Backend for DomainBackend {
            fn name(&self) -> &str {
                "domain"
            }
            fn dial(&self, _: &str) -> std::io::Result<Box<dyn Stream>> {
                unreachable!()
            }
            fn udp_capable(&self) -> bool {
                true
            }
            fn dial_udp(
                &self,
                host: &str,
                port: u16,
                _atyp: u8,
                _quic_matched: bool,
            ) -> std::io::Result<Box<dyn Datagrams>> {
                self.0 .0.lock().unwrap().push((host.to_string(), port));
                struct Silent;
                impl Datagrams for Silent {
                    fn send(&mut self, _: &[u8]) -> std::io::Result<()> {
                        Ok(())
                    }
                    fn recv(&mut self, _: &mut [u8]) -> std::io::Result<usize> {
                        Err(std::io::ErrorKind::WouldBlock.into())
                    }
                }
                Ok(Box::new(Silent))
            }
        }
        let seen = Arc::new(Rec(std::sync::Mutex::new(Vec::new())));
        let (mut c, s) = pair();
        let b = DomainBackend(Arc::clone(&seen));
        let h = thread::spawn(move || handle(s, Arc::new(b), Mode::Socks5, None, None, None));
        socks5_greeting(&mut c);
        c.write_all(&[0x05, 0x03, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(rep[1], 0x00);
        let bnd = u16::from_be_bytes([rep[8], rep[9]]);
        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        let mut pkt = vec![0, 0, 0, 3, 11];
        pkt.extend_from_slice(b"example.com");
        pkt.extend_from_slice(&53u16.to_be_bytes());
        pkt.extend_from_slice(b"query");
        cu.send_to(&pkt, ("127.0.0.1", bnd)).unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        loop {
            {
                let v = seen.0.lock().unwrap();
                if !v.is_empty() {
                    assert_eq!(v[0], ("example.com".to_string(), 53));
                    break;
                }
            }
            assert!(Instant::now() < deadline, "backend never saw the domain");
            std::thread::sleep(Duration::from_millis(10));
        }
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A UDP-capable backend that records every `(host, port, atyp)` it was
    /// asked to relay, so the associate path's per-destination consult and
    /// fake-IP recovery are observable. Replies never arrive (`poll_socket`
    /// is absent, so the channel simply has nothing to say).
    struct UdpTargets(Arc<std::sync::Mutex<Vec<(String, u16, u8)>>>);
    impl Backend for UdpTargets {
        fn name(&self) -> &str {
            "udp-targets"
        }
        fn dial(&self, _: &str) -> std::io::Result<Box<dyn Stream>> {
            unreachable!("the associate path only opens datagrams")
        }
        fn udp_capable(&self) -> bool {
            true
        }
        fn dial_udp(
            &self,
            host: &str,
            port: u16,
            atyp: u8,
            _quic_matched: bool,
        ) -> std::io::Result<Box<dyn Datagrams>> {
            self.0.lock().unwrap().push((host.to_string(), port, atyp));
            struct Silent;
            impl Datagrams for Silent {
                fn send(&mut self, _: &[u8]) -> std::io::Result<()> {
                    Ok(())
                }
                fn recv(&mut self, _: &mut [u8]) -> std::io::Result<usize> {
                    Err(std::io::ErrorKind::WouldBlock.into())
                }
            }
            Ok(Box::new(Silent))
        }
    }

    /// SOCKS5 greeting + `UDP ASSOCIATE`, returning the bound relay port.
    fn socks5_udp(c: &mut TcpStream) -> u16 {
        socks5_greeting(c);
        c.write_all(&[0x05, 0x03, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..4], &[0x05, 0x00, 0x00, 0x01], "associate accepted");
        let bnd = u16::from_be_bytes([rep[8], rep[9]]);
        assert_ne!(bnd, 0, "the relay port must be bound");
        bnd
    }

    /// One `[00 00 00 ATYP dst port]` datagram to the associate's bound port.
    /// `addr` is the encoded `ATYP | addr | port` tail.
    fn udp_send(cu: &UdpSocket, bnd: u16, addr: &[u8], payload: &[u8]) {
        let mut pkt = vec![0u8, 0, 0];
        pkt.extend_from_slice(addr);
        pkt.extend_from_slice(payload);
        cu.send_to(&pkt, ("127.0.0.1", bnd)).unwrap();
    }

    /// A fake-IP pool in the shape `DLWDNSContext` shares it, with one name
    /// assigned. TTL 3600 so a slow test machine cannot outlive the lease.
    fn shared_pool(name: &str) -> (crate::udp_entry::SharedPool, Ipv4Addr) {
        let pool: crate::udp_entry::SharedPool = Arc::new(std::sync::Mutex::new(
            crate::fakeip::FakeIp::default_range().expect("the default range"),
        ));
        let addr = pool.lock().unwrap().assign(name);
        (pool, addr)
    }

    /// A consult wired to a shared pool (the `DLWDNSContext sharedInstance`
    /// shape), no resolver or direct override.
    fn consult_pool(text: &str, pool: crate::udp_entry::SharedPool) -> Arc<Consult> {
        let rules = crate::rules::load(text).expect("rules");
        Arc::new(Consult::new(Arc::new(rules), None, None).with_pool(pool))
    }

    /// Poll a recorder until it has `n` entries or the deadline passes.
    fn recorded(
        seen: &Arc<std::sync::Mutex<Vec<(String, u16, u8)>>>,
        n: usize,
    ) -> Vec<(String, u16, u8)> {
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        loop {
            let v = seen.lock().unwrap().clone();
            if v.len() >= n || Instant::now() >= deadline {
                return v;
            }
            std::thread::sleep(Duration::from_millis(10));
        }
    }

    /// `host.isFakeIp` -> `domainOfAddress:` — a fake IPv4 destination is
    /// replaced by the name the DNS hijack assigned it for, and *that* name
    /// is what the rule consult and the backend dial see. The client's ATYP
    /// byte is unchanged, so the consult is the host question rather than
    /// the domain one.
    #[test]
    fn socks5_udp_associate_recovers_the_name_behind_a_fake_v4() {
        let (pool, fake) = shared_pool("api.example");
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = UdpTargets(Arc::clone(&seen));
        let consult = consult_pool("FINAL,PROXY", pool);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        let bnd = socks5_udp(&mut c);

        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        let mut addr = vec![1u8];
        addr.extend_from_slice(&fake.octets());
        addr.extend_from_slice(&443u16.to_be_bytes());
        udp_send(&cu, bnd, &addr, b"ping");

        assert_eq!(
            recorded(&seen, 1),
            vec![("api.example".to_string(), 443, 1u8)],
            "the fake address becomes its name; the client's ATYP survives"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// The pseudo-IPv6 forms are fake addresses too: both the standard
    /// `::ffff:` mapping and the binary's `ff ff 00 00` variant recover the
    /// same name — and because the name keys the relay, both spellings share
    /// one channel (one dial).
    #[test]
    fn socks5_udp_associate_recovers_pseudo_v6_forms_into_one_channel() {
        let (pool, fake) = shared_pool("v6.example");
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = UdpTargets(Arc::clone(&seen));
        let consult = consult_pool("FINAL,PROXY", pool);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        let bnd = socks5_udp(&mut c);

        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        // `::ffff:a.b.c.d` — oct[8..12] = 00 00 FF FF.
        let mut mapped = vec![4u8];
        mapped.extend_from_slice(&[0u8; 8]);
        mapped.extend_from_slice(&[0, 0, 0xFF, 0xFF]);
        mapped.extend_from_slice(&fake.octets());
        mapped.extend_from_slice(&443u16.to_be_bytes());
        udp_send(&cu, bnd, &mapped, b"one");
        // `::ffff:0:hi:lo` — the `ff ff 00 00` variant `pseudo_v6` writes.
        let mut variant = vec![4u8];
        variant.extend_from_slice(&[0u8; 8]);
        variant.extend_from_slice(&[0xFF, 0xFF, 0, 0]);
        variant.extend_from_slice(&fake.octets());
        variant.extend_from_slice(&443u16.to_be_bytes());
        udp_send(&cu, bnd, &variant, b"two");

        assert_eq!(
            recorded(&seen, 1),
            vec![("v6.example".to_string(), 443, 4u8)],
            "both spellings recover the one name and share its channel"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A pool member with no live mapping is an "invalid dummy ip": the
    /// datagram is dropped and the TCP side gets the status-2 reject.
    #[test]
    fn socks5_udp_associate_rejects_an_unmapped_pool_address() {
        let (pool, _) = shared_pool("kept.example");
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = UdpTargets(Arc::clone(&seen));
        let consult = consult_pool("FINAL,PROXY", pool);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        let bnd = socks5_udp(&mut c);

        // Inside 198.18.0.0/15 but never assigned.
        let unmapped = Ipv4Addr::new(198, 18, 9, 9);
        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        let mut addr = vec![1u8];
        addr.extend_from_slice(&unmapped.octets());
        addr.extend_from_slice(&443u16.to_be_bytes());
        udp_send(&cu, bnd, &addr, b"ping");

        c.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .unwrap();
        let mut rej = [0u8; 10];
        c.read_exact(&mut rej).unwrap();
        assert_eq!(
            &rej[..4],
            &[0x05, 0x02, 0x00, 0x01],
            "an unmapped fake address earns the status-2 reject"
        );
        assert!(seen.lock().unwrap().is_empty(), "and nothing was relayed");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A rule reject on the recovered name drops the datagram silently — the
    /// association itself survives to serve the next destination.
    #[test]
    fn socks5_udp_associate_drops_a_rejected_destination() {
        let (pool, fake) = shared_pool("bad.example");
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = UdpTargets(Arc::clone(&seen));
        let consult = consult_pool("DOMAIN,bad.example,REJECT\nFINAL,PROXY", pool);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        let bnd = socks5_udp(&mut c);

        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        let mut addr = vec![1u8];
        addr.extend_from_slice(&fake.octets());
        addr.extend_from_slice(&443u16.to_be_bytes());
        udp_send(&cu, bnd, &addr, b"drop me");

        // Give the drop time to happen, then prove the association lives:
        // a second destination still relays.
        std::thread::sleep(Duration::from_millis(200));
        let mut good = vec![3u8, 9];
        good.extend_from_slice(b"ok.domain");
        good.extend_from_slice(&53u16.to_be_bytes());
        udp_send(&cu, bnd, &good, b"keep me");

        assert_eq!(
            recorded(&seen, 1),
            vec![("ok.domain".to_string(), 53, 3u8)],
            "the rejected destination never dials; the next one does"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A resolve-gated rule takes the DNS detour on the associate path too:
    /// `socks5LookupHost:` resolves the name and asks the question again by
    /// address, which flips this FINAL,DIRECT to the CIDR's PROXY.
    #[test]
    fn socks5_udp_associate_reconsults_after_the_dns_detour() {
        let (dns_at, dns_h) = dns_stub([93, 184, 216, 7]);
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = UdpTargets(Arc::clone(&seen));
        let rules =
            crate::rules::load("IP-CIDR,93.184.216.7/32,PROXY\nFINAL,DIRECT").expect("rules");
        let resolver = {
            let mut ups = crate::dns_tunnel::Upstreams::new();
            ups.push(
                crate::dns_tunnel::Pool::System,
                crate::dns_server::DnsServer::udp(dns_at),
            );
            crate::dns_tunnel::Resolver::new(ups)
        };
        let consult = Arc::new(Consult::new(
            Arc::new(rules),
            Some(Arc::new(crate::dns_tunnel::SharedResolver::new(resolver))),
            None,
        ));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        let bnd = socks5_udp(&mut c);

        let cu = UdpSocket::bind("127.0.0.1:0").unwrap();
        let mut addr = vec![3u8, 16];
        addr.extend_from_slice(b"resolved.example");
        addr.extend_from_slice(&443u16.to_be_bytes());
        udp_send(&cu, bnd, &addr, b"query");

        assert_eq!(
            recorded(&seen, 1),
            vec![("resolved.example".to_string(), 443, 3u8)],
            "the resolved IP hit the CIDR: PROXY carries the name"
        );
        drop(c);
        h.join().unwrap().unwrap();
        dns_h.join().unwrap();
    }

    /// A backend that records every target it was asked for, so which carrier
    /// a rule decision took can be read back.
    struct Targets(Arc<std::sync::Mutex<Vec<String>>>);
    impl Backend for Targets {
        fn name(&self) -> &str {
            "targets"
        }
        fn dial(&self, target: &str) -> std::io::Result<Box<dyn Stream>> {
            self.0.lock().unwrap().push(target.to_string());
            Err(std::io::Error::new(
                std::io::ErrorKind::ConnectionRefused,
                "no upstream",
            ))
        }
    }

    fn consult(
        text: &str,
        resolver: Option<SocketAddr>,
        direct: Option<Arc<dyn Backend>>,
    ) -> Arc<Consult> {
        let rules = crate::rules::load(text).expect("rules");
        let resolver = resolver.map(|server| {
            let mut ups = crate::dns_tunnel::Upstreams::new();
            ups.push(
                crate::dns_tunnel::Pool::System,
                crate::dns_server::DnsServer::udp(server),
            );
            Arc::new(crate::dns_tunnel::SharedResolver::new(
                crate::dns_tunnel::Resolver::new(ups),
            ))
        });
        Arc::new(Consult::new(Arc::new(rules), resolver, direct))
    }

    fn socks5_connect(c: &mut TcpStream, host: &str, port: u16) {
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut m = [0u8; 2];
        c.read_exact(&mut m).unwrap();
        let mut req = vec![0x05, 0x01, 0x00, 0x03, host.len() as u8];
        req.extend_from_slice(host.as_bytes());
        req.extend_from_slice(&port.to_be_bytes());
        c.write_all(&req).unwrap();
    }

    /// A DNS responder that answers every A query with one fixed address, for
    /// the `needsResolve` detour a resolve-gated rule sends a name through.
    fn dns_stub(addr: [u8; 4]) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
        let at = sock.local_addr().unwrap();
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            sock.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
                .unwrap();
            while let Ok((n, from)) = sock.recv_from(&mut buf) {
                let q = &buf[..n];
                let mut end = 12;
                while end < q.len() && q[end] != 0 {
                    end += q[end] as usize + 1;
                }
                if q[end + 1..end + 3] == [0, 28] {
                    // Concurrent DNS asks AAAA before A. This fixed-v4
                    // fixture must keep its A response for the A question.
                    let mut nodata = q[..end + 5].to_vec();
                    nodata[2..4].copy_from_slice(&0x8180u16.to_be_bytes());
                    nodata[6..12].fill(0);
                    let _ = sock.send_to(&nodata, from);
                    continue;
                }
                let mut reply = Vec::new();
                reply.extend_from_slice(&q[..2]);
                reply.extend_from_slice(&0x8180u16.to_be_bytes());
                reply.extend_from_slice(&[0, 1, 0, 1, 0, 0, 0, 0]);
                reply.extend_from_slice(&q[12..end + 5]);
                reply.extend_from_slice(&[0xC0, 0x0C]);
                reply.extend_from_slice(&[0, 1, 0, 1]);
                reply.extend_from_slice(&60u32.to_be_bytes());
                reply.extend_from_slice(&[0, 4]);
                reply.extend_from_slice(&addr);
                let _ = sock.send_to(&reply, from);
                break;
            }
        });
        (at, handle)
    }

    /// `socks5ConnectWithType:`'s `isReject` arm is `socks5Reject` — a
    /// status-2 reply carrying the socket's localAddress as BND, sent for
    /// every reject subtype on a SOCKS5 stream, and nothing is dialled.
    #[test]
    fn a_reject_rule_answers_status_2_on_socks5() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult("DOMAIN,bad.example,REJECT\nFINAL,PROXY", None, None);
        let (mut c, s) = pair();
        let local = s.local_addr().unwrap();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        socks5_connect(&mut c, "bad.example", 80);
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..4], &[0x05, 0x02, 0x00, 0x01], "status-2 reject");
        let std::net::IpAddr::V4(ip) = local.ip() else {
            panic!("the pair is v4")
        };
        assert_eq!(&rep[4..8], &ip.octets(), "BND = localAddress");
        assert_eq!(rep[8..], local.port().to_be_bytes());
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// The HTTP side of the same rule goes through `rejectWithResult:` →
    /// `rejectDataWithResult:` — a nameless value decodes its action
    /// subtype, and subtype 0 (`REJECT`) is `reject200Data`: a bare 200.
    /// The 404 shell is `rejectNoneData` — the named-policy arm's or the
    /// non-plain-HTTP stream's answer.
    #[test]
    fn a_reject_rule_answers_200_on_plain_http() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult("DOMAIN,bad.example,REJECT\nFINAL,PROXY", None, None);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://bad.example/x HTTP/1.1\r\nHost: bad.example\r\n\r\n")
            .unwrap();
        let mut rep = Vec::new();
        c.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.windows(4).any(|w| w == b"\r\n\r\n") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no reject reply arrived");
        }
        assert!(
            rep.starts_with(b"HTTP/1.1 200 OK\r\n"),
            "subtype 0 decodes to reject200Data: {}",
            String::from_utf8_lossy(&rep)
        );
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `scriptRequestWithBlock:` — a `[Header Rewrite]` rule whose pattern
    /// hits the request url edits the forwarded head before the dial:
    /// `header-add` sets the field, `header-del` removes its `|`-split names.
    #[test]
    fn header_rewrites_edit_the_forwarded_head() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 4096];
            let n = s.read(&mut b).unwrap();
            tx.send(b[..n].to_vec()).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Header Rewrite]\n\
             example\\.com header-add X-New yes\n\
             example\\.com header-del X-A\n\
             FINAL,DIRECT\n",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, backend, Mode::Http, Some(consult), None, None));
        c.write_all(b"GET http://example.com/x HTTP/1.1\r\nHost: example.com\r\nX-A: b\r\n\r\n")
            .unwrap();
        let got = String::from_utf8_lossy(&rx.recv().unwrap()).into_owned();
        assert!(got.contains("X-New: yes\r\n"), "header-add ran: {got}");
        assert!(!got.contains("X-A:"), "header-del ran: {got}");
        assert!(got.contains("Host: example.com\r\n"));
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `isRequestBodyRequired` buffers the whole `Content-Length` body,
    /// `executeWithString:` runs the regex/template pairs on it, and the
    /// re-serialized head carries the corrected length.
    #[test]
    fn a_body_rewrite_buffers_and_rewrites_the_request() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 4096];
            let mut got = Vec::new();
            s.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
                .unwrap();
            // Head + body may arrive split — read until the trailer.
            while !got.ends_with(b"world world") {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => got.extend_from_slice(&b[..n]),
                }
            }
            tx.send(got).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Body Rewrite]\n\
             http-request body\\.test hello world\n\
             FINAL,DIRECT\n",
            None,
            None,
        );
        let (mut c, s) = pair();
        let (finished_tx, finished_rx) = std::sync::mpsc::channel();
        let h = thread::spawn(move || {
            let result = handle(s, backend, Mode::Http, Some(consult), None, None);
            let _ = finished_tx.send(());
            result
        });
        c.write_all(
            b"POST http://body.test/x HTTP/1.1\r\nHost: body.test\r\nContent-Length: 11\r\n\r\nhello hello",
        )
        .unwrap();
        let got = String::from_utf8_lossy(
            &rx.recv_timeout(crate::testscale::dur_secs(10))
                .expect("body-rewrite origin did not receive the complete request"),
        )
        .into_owned();
        assert!(got.contains("Content-Length: 11\r\n"), "{got}");
        assert!(got.ends_with("world world"), "{got}");
        drop(c);
        finished_rx
            .recv_timeout(crate::testscale::dur_secs(10))
            .expect("body-rewrite handler did not finish after client close");
        h.join().unwrap().unwrap();
    }

    /// `http-request-jq` — `DLWJQManager processJSONString:`: the buffered
    /// body is the jq input, the first output re-serializes it, and the
    /// head's `Content-Length` tracks the rewritten size.
    #[test]
    fn a_jq_rewrite_buffers_and_rewrites_the_json_body() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 4096];
            let mut got = Vec::new();
            s.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
                .unwrap();
            while !got.ends_with(br#"{"count":2,"tag":"x","extra":"yes"}"#) {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => got.extend_from_slice(&b[..n]),
                }
            }
            tx.send(got).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Body Rewrite]\n\
             http-request-jq jq\\.test .count = 2 | .extra = \"yes\"\n\
             FINAL,DIRECT\n",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, backend, Mode::Http, Some(consult), None, None));
        c.write_all(
            b"POST http://jq.test/x HTTP/1.1\r\nHost: jq.test\r\nContent-Length: 21\r\n\r\n{\"count\":1,\"tag\":\"x\"}",
        )
        .unwrap();
        let got = String::from_utf8_lossy(&rx.recv().unwrap()).into_owned();
        // 21 -> 35 bytes: the head's Content-Length tracks the rewrite.
        assert!(got.contains("Content-Length: 35\r\n"), "{got}");
        assert!(
            got.ends_with(r#"{"count":2,"tag":"x","extra":"yes"}"#),
            "{got}"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A body that is not JSON passes a jq rewrite untouched —
    /// `jv_parse` invalid short-circuits `processJSONString:`.
    #[test]
    fn a_jq_rewrite_leaves_a_non_json_body_alone() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 4096];
            let mut got = Vec::new();
            s.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
                .unwrap();
            while !got.ends_with(b"plain text body") {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => got.extend_from_slice(&b[..n]),
                }
            }
            tx.send(got).unwrap();
            s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n")
                .unwrap();
            std::thread::sleep(Duration::from_millis(300));
        });
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Body Rewrite]\n\
             http-request-jq jq2\\.test .count = 2\n\
             FINAL,DIRECT\n",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || handle(s, backend, Mode::Http, Some(consult), None, None));
        c.write_all(
            b"POST http://jq2.test/x HTTP/1.1\r\nHost: jq2.test\r\nContent-Length: 15\r\n\r\nplain text body",
        )
        .unwrap();
        let got = String::from_utf8_lossy(&rx.recv().unwrap()).into_owned();
        assert!(got.contains("Content-Length: 15\r\n"), "{got}");
        assert!(got.ends_with("plain text body"), "{got}");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `header-replace` only touches an existing field;
    /// `header-replace-regex` rewrites the value through its pattern.
    #[test]
    fn header_replace_variants() {
        let head = b"GET /x HTTP/1.1\r\nHost: a.test\r\nX-B: abc123\r\n\r\n".to_vec();
        let rules = crate::rules::load(
            "[Header Rewrite]\n\
             a\\.test header-replace X-Miss no\n\
             a\\.test header-replace X-B swapped\n\
             a\\.test header-replace-regex X-B [0-9]+ #\n",
        )
        .unwrap();
        // `scriptStreamWriteRemoteWithData:` — the head feeds a
        // DLWHTTPMessage and reserializes through `messageData`.
        let mut msg = crate::httpmsg::HttpMsg::request();
        assert!(msg.feed(&head) && msg.head_done);
        let actions: Vec<crate::rules::RewriteAction> = rules
            .rewrite_rules_matching("http://a.test/x")
            .flat_map(|r| r.actions.iter().cloned())
            .collect();
        assert!(crate::httpmsg::exec_actions(&mut msg, &actions, true));
        let s = String::from_utf8_lossy(&msg.message_data()).into_owned();
        assert!(!s.contains("X-Miss"), "replace skips absent fields: {s}");
        assert!(s.contains("X-B: swapped\r\n"), "{s}");
    }

    /// `[Map Local]` — the mock short-circuits the dial: the client gets the
    /// canned response (`http/1.1` status line, corrected Content-Length)
    /// and nothing reaches the backend.
    #[test]
    fn a_map_local_mock_answers_without_dialing() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult(
            "[Map Local]\n\
             mock\\.test status-code=404 data=nope\n\
             FINAL,DIRECT\n",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://mock.test/x HTTP/1.1\r\nHost: mock.test\r\n\r\n")
            .unwrap();
        let mut rep = Vec::new();
        c.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.ends_with(b"nope") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no mock reply arrived");
        }
        let s = String::from_utf8_lossy(&rep);
        assert!(s.starts_with("http/1.1 404 Not Found\r\n"), "{s}");
        assert!(s.contains("Content-Length: 4\r\n"));
        assert!(s.ends_with("\r\n\r\nnope"));
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `data-type=tiny-gif` through the full path — a 43-byte GIF body with
    /// `image/gif` and no dial.
    #[test]
    fn a_map_local_tiny_gif_serves_the_canned_body() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult(
            "[Map Local]\nimg\\.test data-type=tiny-gif\nFINAL,DIRECT\n",
            None,
            None,
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://img.test/p.gif HTTP/1.1\r\nHost: img.test\r\n\r\n")
            .unwrap();
        let mut rep = Vec::new();
        c.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while rep.len() < 4 || !rep.ends_with(&[0x00, 0x3b]) {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no mock reply arrived");
        }
        assert!(rep.starts_with(b"http/1.1 200 OK\r\n"));
        assert!(
            rep.windows(23).any(|w| w == b"Content-Type: image/gif"),
            "{}",
            String::from_utf8_lossy(&rep)
        );
        assert!(rep.windows(43).any(|w| w.starts_with(b"GIF89a")));
        assert!(seen.lock().unwrap().is_empty());
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A backend whose dial target picks a local listener — for the
    /// pipeline re-dial tests.
    struct ByName(
        Arc<std::sync::Mutex<Vec<String>>>,
        Vec<(String, std::net::SocketAddr)>,
    );
    impl Backend for ByName {
        fn name(&self) -> &str {
            "by-name"
        }
        fn dial(&self, target: &str) -> std::io::Result<Box<dyn Stream>> {
            self.0.lock().unwrap().push(target.to_string());
            let addr = self
                .1
                .iter()
                .find(|(k, _)| k == target)
                .map(|(_, a)| *a)
                .ok_or_else(|| std::io::Error::new(std::io::ErrorKind::NotFound, "unmapped"))?;
            Ok(Box::new(TcpStreamBox::new(TcpStream::connect(addr)?)))
        }
    }

    /// An origin that answers `requests` heads on one accepted conn —
    /// each reply is `HTTP/1.1 200 OK` with a `res-N` body — then holds
    /// briefly so the proxy sees the close after the last answer.
    fn canned_origin(requests: usize) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<String>) {
        canned_origin_lifetime(requests, false)
    }

    fn canned_origin_lifetime(
        requests: usize,
        until_peer_closes: bool,
    ) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<String>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let Ok((mut s, _)) = l.accept() else { return };
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
            let mut buf = Vec::new();
            let mut b = [0u8; 4096];
            let mut done = 0;
            while done < requests {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => {
                        buf.extend_from_slice(&b[..n]);
                        while let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                            let head: Vec<u8> = buf.drain(..p + 4).collect();
                            let _ = tx.send(String::from_utf8_lossy(&head).into_owned());
                            let body = format!("res-{done}");
                            let reply = format!(
                                "HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}",
                                body.len(),
                                body
                            );
                            if s.write_all(reply.as_bytes()).is_err() {
                                return;
                            }
                            done += 1;
                            if done >= requests {
                                break;
                            }
                        }
                    }
                }
            }
            if until_peer_closes {
                // Keep a keep-alive origin alive until the proxy retires it;
                // a fixed sleep can race a delayed next client request.
                while s.read(&mut b).map(|n| n > 0).unwrap_or(false) {}
            } else {
                std::thread::sleep(Duration::from_millis(300));
            }
        });
        (addr, rx)
    }

    /// Read the client until `marker` appears `n` times (or a 5s
    /// deadline) — pipelined answers can arrive in any chunking.
    fn read_until_count(c: &mut TcpStream, marker: &[u8], n: usize) -> Vec<u8> {
        let mut rep = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(5 as u64);
        loop {
            let seen = rep.windows(marker.len()).filter(|w| *w == marker).count();
            if seen >= n {
                return rep;
            }
            let mut b = [0u8; 2048];
            match c.read(&mut b) {
                Ok(0) => return rep,
                Ok(m) => rep.extend_from_slice(&b[..m]),
                Err(_) => return rep,
            }
            assert!(
                Instant::now() < deadline,
                "timed out waiting for {marker:?} x{n}: {}",
                String::from_utf8_lossy(&rep)
            );
        }
    }

    /// Read the client until every marker has appeared (or a 5s
    /// deadline) — an answer and a mock can arrive in either order.
    fn read_until_all(c: &mut TcpStream, markers: &[&[u8]]) -> Vec<u8> {
        let mut rep = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(5 as u64);
        loop {
            if markers
                .iter()
                .all(|m| rep.windows(m.len()).any(|w| w == *m))
            {
                return rep;
            }
            let mut b = [0u8; 2048];
            match c.read(&mut b) {
                Ok(0) => return rep,
                Ok(m) => rep.extend_from_slice(&b[..m]),
                Err(_) => return rep,
            }
            assert!(
                Instant::now() < deadline,
                "timed out waiting for {markers:?}: {}",
                String::from_utf8_lossy(&rep)
            );
        }
    }

    /// `parsePipelineRequestWithData:` — a completed second head on the
    /// forwarded client socket re-runs the consult; the same authority
    /// (`lastHost`/`lastPort` unchanged) rides the existing remote — one
    /// dial, two requests on one upstream connection.
    #[test]
    fn a_pipelined_second_request_rides_the_same_remote() {
        let (origin, got) = canned_origin(2);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        // Only now does the binary's `flags & 0x40` hold — a head sent
        // before the response takes the raw-forward arm, not the consult.
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-1", 1);
        let text = String::from_utf8_lossy(&rep);
        assert!(
            text.contains("res-1"),
            "both replies arrived on one client conn: {text}"
        );
        let first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let second = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            first.starts_with("GET http://o.test/a HTTP/1.1\r\n"),
            "{first}"
        );
        assert!(
            second.starts_with("GET http://o.test/b HTTP/1.1\r\n"),
            "{second}"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "same authority = one dial"
        );
    }

    /// `lastHost != host` — a pipelined head at a different authority
    /// drops the old remote and re-dials (`backendCloseSocket` + a fresh
    /// `lookupWithPendingData:`).
    #[test]
    fn a_pipelined_request_to_a_new_authority_redials() {
        let (a_addr, a_got) = canned_origin_lifetime(1, true);
        let (b_addr, b_got) = canned_origin_lifetime(1, true);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(ByName(
            Arc::clone(&targets),
            vec![
                ("a.test:80".to_string(), a_addr),
                ("b.test:80".to_string(), b_addr),
            ],
        ));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://a.test/1 HTTP/1.1\r\nHost: a.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-0"),
            "the first reply arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        // Deliberately exceed the old fixture's 300 ms lifetime. The old
        // origin remains open until the authority change retires it.
        thread::sleep(Duration::from_millis(400));
        c.write_all(b"GET http://b.test/2 HTTP/1.1\r\nHost: b.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-0"),
            "the re-dialled reply arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        assert!(a_got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap()
            .starts_with("GET http://a.test/1"));
        assert!(b_got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap()
            .starts_with("GET http://b.test/2"));
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["a.test:80".to_string(), "b.test:80".to_string()],
            "the authority change closed the old remote and re-dialled"
        );
    }

    /// The second head runs the same consult — a pipelined request that
    /// hits `[Map Local]` takes the canned answer on the live socket and
    /// never dials.
    #[test]
    fn a_pipelined_request_can_be_answered_by_map_local() {
        let (origin, _got) = canned_origin(1);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Map Local]\nmock\\.test status-code=200 data=local!\nFINAL,DIRECT\n",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_all(&mut c, &[b"res-0"]);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-0"),
            "the first reply still arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        c.write_all(b"GET http://mock.test/x HTTP/1.1\r\nHost: mock.test\r\n\r\n")
            .unwrap();
        let rep = read_until_all(&mut c, &[b"local!"]);
        let text = String::from_utf8_lossy(&rep);
        assert!(text.contains("http/1.1 200 OK\r\n"), "{text}");
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "the mock never dialled"
        );
    }

    /// The map-local arm keeps the connection after answering —
    /// `requestDraining` swallows the declared body and the HTTP parser
    /// runs on: the next head routes forward and dials for real.
    #[test]
    fn a_first_request_mock_keeps_the_connection_for_a_pipelined_forward() {
        let (origin, got) = canned_origin(1);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Map Local]\nmock\\.test data=local!\nFINAL,DIRECT\n",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"POST http://mock.test/x HTTP/1.1\r\nHost: mock.test\r\nContent-Length: 3\r\n\r\nabc\
              GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n",
        )
        .unwrap();
        let rep = read_until_all(&mut c, &[b"local!", b"res-0"]);
        let text = String::from_utf8_lossy(&rep);
        assert!(text.contains("http/1.1 200 OK\r\n"), "{text}");
        assert!(
            got.recv_timeout(crate::testscale::dur_secs(2 as u64))
                .unwrap()
                .contains("o.test/a"),
            "the pipelined forward request reached the origin"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "the second request dialled after the mock"
        );
    }

    /// A chunked request body still forwards on the pipeline's framing —
    /// `rewrite_head` strips `Transfer-Encoding` from the upstream head
    /// (the binary's delete set), while the chunk bytes flow verbatim and
    /// the next head still parses.
    #[test]
    fn a_pipelined_chunked_body_forwards_then_the_next_head_parses() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let Ok((mut s, _)) = l.accept() else { return };
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
            // The upstream head lost Transfer-Encoding, so the origin sees
            // head + raw chunk bytes — answer res-0 on the head, then the
            // pipelined GET lands (its own consulted head) → res-1.
            let mut buf = Vec::new();
            let mut b = [0u8; 4096];
            let deadline = Instant::now() + crate::testscale::dur_secs(8 as u64);
            while !buf.windows(4).any(|w| w == b"\r\n\r\n") {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => buf.extend_from_slice(&b[..n]),
                }
                if Instant::now() > deadline {
                    break;
                }
            }
            let _ = s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nres-0");
            while !buf.windows(9).any(|w| w == b"o.test/b ") {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => buf.extend_from_slice(&b[..n]),
                }
                if Instant::now() > deadline {
                    break;
                }
            }
            let _ = tx.send(String::from_utf8_lossy(&buf).into_owned());
            let _ = s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nres-1");
            std::thread::sleep(Duration::from_millis(300));
        });
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"POST http://o.test/up HTTP/1.1\r\nHost: o.test\r\nTransfer-Encoding: chunked\r\n\r\n\
              4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n",
        )
        .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-1", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-1"),
            "the head after a chunked body still parsed"
        );
        let got = rx
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            got.starts_with("POST /up HTTP/1.1\r\n"),
            "the chunked TE raised hop, so the head normalized to origin-form: {got}"
        );
        assert!(
            !got.contains("Transfer-Encoding"),
            "rewrite_head's delete set strips TE upstream: {got}"
        );
        assert!(
            got.contains("4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n"),
            "{got}"
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(*targets.lock().unwrap(), vec!["o.test:80".to_string()]);
    }
    /// A REJECT mid-pipeline answers `reject200Data`'s empty 200 (the
    /// unnamed value-decode arm a DOMAIN rule takes) and drains the
    /// declared body. The reject went through `backendCloseSocket` first
    /// (the authority moved) and `updateRequestInfo` re-snapshotted
    /// bad.test — and since the reject wrote locally (`local writeData`,
    /// no `flags | 0x40`), the next head takes the raw arm into the nil
    /// backend: swallowed, never dialled, never answered.
    #[test]
    fn a_pipelined_reject_drains_and_keeps_serving() {
        let (origin, got) = canned_origin(1);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("DOMAIN,bad.test,REJECT\nFINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        assert!(got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap()
            .contains("o.test/a"));
        c.write_all(
            b"POST http://bad.test/x HTTP/1.1\r\nHost: bad.test\r\nContent-Length: 4\r\n\r\nbody",
        )
        .unwrap();
        let rep = read_until_count(&mut c, b"Connection: close\r\n\r\n", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("Content-Length: 0"),
            "the pipelined reject answered the canned empty 200: {}",
            String::from_utf8_lossy(&rep)
        );
        // The post-reject head beats any new response — the raw arm drops
        // it into the closed backend: no second dial, no res-1.
        c.write_all(b"GET http://o.test/c HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let _ = c.set_read_timeout(Some(crate::testscale::dur_ms(400 as u64)));
        let mut b = [0u8; 512];
        let got_extra = c.read(&mut b).unwrap_or(0);
        assert_eq!(got_extra, 0, "the raw arm dropped the head: {b:?}");
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "only the first request dialled — the reject closed the backend"
        );
        assert!(
            got.recv_timeout(Duration::from_millis(200)).is_err(),
            "the third head never reached an origin"
        );
    }

    /// An origin that accepts `conns` connections and answers one
    /// `res-N` request on each — the forced-redial pipeline arms open a
    /// fresh upstream per dial.
    fn multi_origin(conns: usize) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<String>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            for i in 0..conns {
                let Ok((mut s, _)) = l.accept() else { return };
                let tx = tx.clone();
                thread::spawn(move || {
                    let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
                    let mut buf = Vec::new();
                    let mut b = [0u8; 4096];
                    loop {
                        match s.read(&mut b) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                buf.extend_from_slice(&b[..n]);
                                if let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                                    let head: Vec<u8> = buf.drain(..p + 4).collect();
                                    let _ = tx.send(String::from_utf8_lossy(&head).into_owned());
                                    let body = format!("res-{i}");
                                    let reply = format!(
                                        "HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}",
                                        body.len(),
                                        body
                                    );
                                    let _ = s.write_all(reply.as_bytes());
                                    // Keep-alive: hold the socket until
                                    // the client goes away — a FIN here
                                    // would FIN the proxy's client side
                                    // mid-pipeline.
                                    let mut drain = [0u8; 4096];
                                    while matches!(s.read(&mut drain), Ok(n) if n > 0) {}
                                    break;
                                }
                            }
                        }
                    }
                });
            }
        });
        (addr, rx)
    }

    /// `lastUrl == url` on the same authority → `lastResult` is reused
    /// and the consult never re-runs: the second request carries a
    /// `User-Agent` that a fresh consult would reject, but the cached
    /// DIRECT answer still forwards it. A third request on a new url
    /// re-consults and takes the reject answer.
    #[test]
    fn a_pipelined_same_url_reuses_the_result_without_reconsult() {
        let (origin, got) = canned_origin(2);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("USER-AGENT,*evil*,REJECT\nFINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let _ = read_until_count(&mut c, b"res-0", 1);
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\nUser-Agent: evilbot\r\n\r\n")
            .unwrap();
        let _ = read_until_count(&mut c, b"res-1", 1);
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\nUser-Agent: evilbot\r\n\r\n")
            .unwrap();
        let rep = read_until_all(&mut c, &[b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n"]);
        let text = String::from_utf8_lossy(&rep);
        assert!(
            text.contains("HTTP/1.1 200 OK\r\nContent-Length: 0\r\n"),
            "the changed url re-consulted and took the UA reject: {text}"
        );
        let first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let second = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(first.contains("o.test/a") && second.contains("o.test/a"));
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "reuse + reject: one dial total"
        );
    }

    /// `lastHost != host` — the compare runs on the ORIGINAL authority
    /// against the previous request's EFFECTIVE (post-rewrite) one. A
    /// head whose own rewrite would land back on the same authority still
    /// takes `backendCloseSocket` + `lookupWithPendingData:` — a fresh
    /// consult AND a fresh dial, so the origin sees two connections.
    #[test]
    fn a_pipelined_authority_change_redials_even_into_the_same_target() {
        let (origin, got) = multi_origin(2);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(ByName(
            Arc::clone(&targets),
            vec![("b.test:80".to_string(), origin)],
        ));
        // HEADER is the only url-rule verb that re-points a forward:
        // `isRewrite` + the url arm of `parsePipelineRequestWithData:
        // result:`; the wrapped routing answer (FINAL,DIRECT) carries.
        let consult = consult(
            "[URL Rewrite]\n^http://a\\.test/(.*)$ http://b.test/$1 HEADER\n\
             ^http://c\\.test/(.*)$ http://b.test/$1 HEADER\n[Rule]\nFINAL,DIRECT\n",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-0"),
            "the first dial's reply arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        c.write_all(b"GET http://c.test/y HTTP/1.1\r\nHost: c.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-1", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-1"),
            "the second dial's reply arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        let first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let second = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(first.contains("b.test"), "{first}");
        assert!(second.contains("/y"), "{second}");
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["b.test:80".to_string(), "b.test:80".to_string()],
            "the authority change forced a second dial to the same target"
        );
    }

    /// Read the client for `ms`, returning what arrived — unlike
    /// `read_until_count` a timeout is a verdict, not a panic. Each read
    /// is bounded at 150ms so the deadline is honored instead of
    /// blocking inside one long recv.
    fn read_for(c: &mut TcpStream, ms: u64) -> Vec<u8> {
        let _ = c.set_read_timeout(Some(crate::testscale::dur_ms(150 as u64)));
        let deadline = Instant::now() + crate::testscale::dur_ms(ms as u64);
        let mut rep = Vec::new();
        let mut b = [0u8; 2048];
        while Instant::now() < deadline {
            match c.read(&mut b) {
                Ok(0) => {
                    rep.push(0); // an EOF marker — distinguishes close from silence
                    return rep;
                }
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => {}
            }
        }
        rep
    }

    /// Gated arm (`flags & 0x40` observed): a chunk llhttp rejects is a
    /// parse ERROR — and llhttp's `error` field latches
    /// (`llhttp__internal_execute` returns it before consuming more
    /// input). Every later chunk fails instantly, lands in
    /// `appendPendingData`, and is never forwarded: the pipeline wedges
    /// while the socket stays open.
    #[test]
    fn a_gated_parse_error_wedges_the_pipeline() {
        let (origin, got) = canned_origin(2);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        c.write_all(b"GARBAGE-NOT-A-REQUEST\r\n").unwrap();
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let _first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            got.recv_timeout(Duration::from_secs(2)).is_err(),
            "a wedged parser never produces a second message"
        );
        let rep = read_for(&mut c, 1200);
        assert!(
            rep.is_empty(),
            "no response — but no EOF either (the wedge keeps reading): {}",
            String::from_utf8_lossy(&rep)
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// Same bytes on the UNGATED arm (`flags & 0x40` clear — no response
    /// seen yet): `parseData`'s error does not gate `parseLocalData`, so
    /// the garbage and the next head both pass to the remote verbatim.
    #[test]
    fn an_ungated_parse_error_still_forwards_raw() {
        let (origin, got) = canned_origin(2);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        // Written BEFORE res-0 is observed — the gate never engages.
        c.write_all(b"GARBAGE-NOT-A-REQUEST\r\n").unwrap();
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_all(&mut c, &[b"res-0", b"res-1"]);
        let rep = String::from_utf8_lossy(&rep);
        assert!(rep.contains("res-0") && rep.contains("res-1"), "{rep}");
        let _first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let second = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            second.starts_with("GARBAGE-NOT-A-REQUEST\r\nGET http://o.test/b HTTP/1.1\r\n"),
            "the raw arm passed the chunk verbatim: {second}"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A post-request binary payload (an upgraded protocol's frames) has
    /// no `\n` and exceeds any line cap — on the gated arm that is the
    /// same llhttp error: the parser latches, the tail appends to
    /// `pendingData` forever, and the socket stays open but silent.
    #[test]
    fn a_gated_binary_blob_over_the_line_cap_wedges_the_pipeline() {
        let (origin, got) = canned_origin(2);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        let blob = vec![b'A'; 80 * 1024];
        c.write_all(&blob).unwrap();
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let _first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            got.recv_timeout(Duration::from_secs(2)).is_err(),
            "the wedged parser never delivers the trailing head"
        );
        let rep = read_for(&mut c, 1200);
        assert!(
            rep.is_empty(),
            "wedged — open but silent: {}",
            String::from_utf8_lossy(&rep)
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A head SPLIT across the response boundary: its first line leaves
    /// raw on the ungated arm, then res-0 raises `flags & 0x40` — and the
    /// gated `-4` arm runs `setType:1` first, so the arriving tail feeds
    /// a RESET llhttp. A header line alone is INVALID_METHOD → the
    /// parser latches and the pipeline wedges; the remote keeps only
    /// the head's raw half.
    #[test]
    fn a_head_split_across_the_response_boundary_wedges_on_its_tail() {
        let (origin, got) = canned_origin(2);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        // The next head's first line races res-0 — sent before it is
        // observed, so it leaves raw.
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\n").unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        // Now gated: the tail hits a reset parser — "Host:" alone is not
        // a request line.
        c.write_all(b"Host: o.test\r\n\r\n").unwrap();
        let _first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            got.recv_timeout(Duration::from_secs(2)).is_err(),
            "the reset parser errors on the tail — no second message"
        );
        let rep = read_for(&mut c, 1200);
        assert!(rep.is_empty(), "wedged: {}", String::from_utf8_lossy(&rep));
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// Same split, but the gated tail is the blank head-end: llhttp
    /// lenient-skips leading CRLFs, so the `\r\n` lands in pendingData
    /// with no error — and the NEXT head consults, its forward carrying
    /// the stray blank ahead of it (the origin sees req-b's head
    /// completed by exactly that byte pair).
    #[test]
    fn a_blank_tail_pends_and_the_next_head_consults() {
        let (origin, got) = canned_origin(3);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        // req-b's lines leave raw — everything but its terminating CRLF.
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("res-0"));
        // Gated now: the blank tail is lenient preamble — pendingData.
        c.write_all(b"\r\n").unwrap();
        // The next head consults and forwards pending + head — the stray
        // CRLF completes req-b at the origin.
        c.write_all(b"GET http://o.test/c HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_all(&mut c, &[b"res-1", b"res-2"]);
        let rep = String::from_utf8_lossy(&rep);
        assert!(rep.contains("res-1"), "req-b completed: {rep}");
        assert!(rep.contains("res-2"), "req-c consulted: {rep}");
        let _first = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let second = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            second.starts_with("GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n"),
            "the raw half plus the pended CRLF: {second}"
        );
        let third = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        assert!(
            third.starts_with("GET http://o.test/c HTTP/1.1\r\n"),
            "the consulted head: {third}"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// An origin that answers the first head with a canned reply, then
    /// hands every further client byte to the channel verbatim — the
    /// post-latch side of an upgraded/malformed-response flow.
    fn raw_origin(
        reply: &'static [u8],
    ) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<Vec<u8>>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let Ok((mut s, _)) = l.accept() else { return };
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
            let mut buf = Vec::new();
            let mut b = [0u8; 4096];
            loop {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => return,
                    Ok(n) => {
                        buf.extend_from_slice(&b[..n]);
                        if let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                            let _head: Vec<u8> = buf.drain(..p + 4).collect();
                            // This host's loopback holds the last
                            // fragment of an outbound stream until a
                            // following segment or the socket drops, so a
                            // trailing `\r\n` is sent as sacrificial
                            // padding — the parser skips it as a
                            // keep-alive preamble on the next response.
                            if s.write_all(reply).is_err() || s.write_all(b"\r\n").is_err() {
                                return;
                            }
                            // bytes already queued past the head are
                            // post-upgrade payload
                            if !buf.is_empty() {
                                let _ = tx.send(std::mem::take(&mut buf));
                            }
                            break;
                        }
                    }
                }
            }
            while let Ok(n) = s.read(&mut b) {
                if n == 0 {
                    return;
                }
                let _ = tx.send(b[..n].to_vec());
            }
        });
        (addr, rx)
    }

    /// Splits the first response around a `Content-Length` body:
    /// answers the first head with `head` then `prefix` (a body
    /// prefix), reports every later client chunk verbatim, writes
    /// `tail` (the body remainder — the response's message_complete)
    /// on the first post-prefix chunk, then answers each further
    /// complete head with a canned `res-{from}` body. The head and
    /// prefix go out as separate sends: a trailing fragment of one
    /// big write can stall for seconds on this host's loopback.
    fn split_body_origin(
        head: &'static [u8],
        prefix: &'static [u8],
        tail: &'static [u8],
        from: usize,
    ) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<Vec<u8>>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let Ok((mut s, _)) = l.accept() else { return };
            // nodelay — a partial-body write must not sit behind Nagle
            let _ = s.set_nodelay(true);
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
            let mut buf = Vec::new();
            let mut b = [0u8; 4096];
            loop {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => return,
                    Ok(n) => {
                        buf.extend_from_slice(&b[..n]);
                        if let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                            let head: Vec<u8> = buf.drain(..p + 4).collect();
                            let _ = tx.send(head);
                            break;
                        }
                    }
                }
            }
            if s.write_all(head).is_err() || s.write_all(prefix).is_err() {
                return;
            }
            let mut tailed = false;
            let mut n_resp = from;
            loop {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => return,
                    Ok(n) => {
                        buf.extend_from_slice(&b[..n]);
                        let _ = tx.send(b[..n].to_vec());
                        if !tailed {
                            if s.write_all(tail).is_err() {
                                return;
                            }
                            tailed = true;
                        }
                        while let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                            let _head: Vec<u8> = buf.drain(..p + 4).collect();
                            let body = format!("res-{n_resp}");
                            n_resp += 1;
                            let reply = format!(
                                "HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}",
                                body.len(),
                                body
                            );
                            if s.write_all(reply.as_bytes()).is_err() {
                                return;
                            }
                        }
                    }
                }
            }
        });
        (addr, rx)
    }

    /// Answers the first head with `reply` verbatim and every later
    /// complete head with a canned `res-{from}` body, reporting each
    /// drained head on the channel.
    fn scripted_origin(
        reply: &'static [u8],
        mut n_resp: usize,
    ) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<Vec<u8>>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let Ok((mut s, _)) = l.accept() else { return };
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
            let mut buf = Vec::new();
            let mut b = [0u8; 4096];
            let mut first = true;
            loop {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => return,
                    Ok(n) => {
                        buf.extend_from_slice(&b[..n]);
                        while let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                            let head: Vec<u8> = buf.drain(..p + 4).collect();
                            let _ = tx.send(head);
                            let out = if first {
                                first = false;
                                reply.to_vec()
                            } else {
                                let body = format!("res-{n_resp}");
                                n_resp += 1;
                                format!(
                                    "HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}",
                                    body.len(),
                                    body
                                )
                                .into_bytes()
                            };
                            if s.write_all(&out).is_err() {
                                return;
                            }
                        }
                    }
                }
            }
        });
        (addr, rx)
    }

    /// `parseResponseWithData:` — the type-2 response parser pauses at a
    /// 101's message_complete; the server's first frame is already past
    /// the pause point, so the consume falls short and `flags |= 0x10`.
    /// Every client byte after that takes `parseLocalData` raw — the
    /// `-4` dispatch checks 0x10 FIRST, so even a GET-shaped blob
    /// forwards verbatim on the same remote with no re-consult.
    #[test]
    fn an_upgrade_response_latches_the_pipeline_raw() {
        let (origin, got) = raw_origin(
            b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n\x81\x05hello",
        );
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        // A rewrite to a different authority would dial — post-latch it
        // must never be reached.
        let consult = consult(
            "[URL Rewrite]\n^http://(.*)$ http://else.test/$1 HEADER\n[Rule]\nFINAL,DIRECT\n",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"GET http://u.test/chat HTTP/1.1\r\nHost: u.test\r\nUpgrade: websocket\r\n\r\n",
        )
        .unwrap();
        // `hello` only reaches the client after the pump fed it through
        // the response tracker — the latch is already set here.
        let rep = read_until_count(&mut c, b"hello", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("101"),
            "the upgrade reply arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        // A tunnel frame, then a request-shaped blob — both raw.
        c.write_all(b"\x81\x82\x37\xfa\x21\x8d").unwrap();
        c.write_all(b"GET http://z.test/z HTTP/1.1\r\nHost: z.test\r\n\r\n")
            .unwrap();
        let mut acc = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while Instant::now() < deadline {
            match got.recv_timeout(crate::testscale::dur_secs(2 as u64)) {
                Ok(chunk) => {
                    acc.extend_from_slice(&chunk);
                    if acc.windows(7).any(|w| w == b"z.test/") {
                        break;
                    }
                }
                Err(_) => break,
            }
        }
        let frame = b"\x81\x82\x37\xfa\x21\x8d";
        assert!(
            acc.windows(frame.len()).any(|w| w == frame),
            "the tunnel frame forwarded raw: {}",
            String::from_utf8_lossy(&acc)
        );
        let blob = b"GET http://z.test/z HTTP/1.1\r\n";
        assert!(
            acc.windows(blob.len()).any(|w| w == blob),
            "even a request-shaped blob stays raw post-latch: {}",
            String::from_utf8_lossy(&acc)
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["else.test:80".to_string()],
            "one dial ever — the latched flow never re-consults"
        );
    }

    /// Same latch from the error side: a malformed response head makes
    /// `parseData` stop at the error offset — a short consume — and
    /// `flags |= 0x10` settles the flow raw.
    #[test]
    fn a_malformed_response_latches_the_pipeline_too() {
        let (origin, got) = raw_origin(b"HTTP/1.1 XYZ bogus\r\n\r\n");
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"bogus", 1);
        assert!(String::from_utf8_lossy(&rep).contains("XYZ bogus"));
        c.write_all(b"GET http://w.test/w HTTP/1.1\r\nHost: w.test\r\n\r\n")
            .unwrap();
        let acc = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let needle = b"w.test/w";
        assert!(
            acc.windows(needle.len()).any(|w| w == needle),
            "post-error-latch bytes forward raw: {}",
            String::from_utf8_lossy(&acc)
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "still one dial — the latched flow never re-consults"
        );
    }

    /// The 101 latch fires in `on_message_complete` itself — the reply
    /// needs no trailing frame. A bare `101 …\r\n\r\n` settles the flow
    /// raw before any post-upgrade byte exists.
    #[test]
    fn a_bare_101_latches_without_trailing_bytes() {
        let (origin, got) =
            raw_origin(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n");
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"GET http://u.test/chat HTTP/1.1\r\nHost: u.test\r\nUpgrade: websocket\r\n\r\n",
        )
        .unwrap();
        let rep = read_until_count(&mut c, b"Switching Protocols", 1);
        assert!(String::from_utf8_lossy(&rep).contains("Switching Protocols"));
        // the pump sets the latch before the client ever sees the head —
        // a request-shaped blob still forwards raw, no consult, no dial
        c.write_all(b"GET http://z.test/z HTTP/1.1\r\nHost: z.test\r\n\r\n")
            .unwrap();
        let acc = got
            .recv_timeout(crate::testscale::dur_secs(2 as u64))
            .unwrap();
        let needle = b"z.test/z";
        assert!(
            acc.windows(needle.len()).any(|w| w == needle),
            "the post-101 head stays raw on the same remote: {}",
            String::from_utf8_lossy(&acc)
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["u.test:80".to_string()],
            "one dial — the bare 101 latched on message_complete"
        );
    }

    /// `flags & 0x8` — the consult gate needs a COMPLETED response, not
    /// just response bytes. A head sent while the body is still in
    /// flight takes the raw `parseLocalData` arm verbatim — the shared
    /// type-2 parser consumes those bytes as the in-flight body, then
    /// errors on the head-shaped rest, so the parser wedges dead and the
    /// NEXT remote chunk latches `0x10`: everything after flows raw.
    #[test]
    fn a_head_sent_mid_body_forwards_raw_and_the_poison_latches() {
        let (origin, got) = split_body_origin(
            b"HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\n",
            b"res-0",
            b"res-1",
            2,
        );
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("FINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.set_read_timeout(Some(crate::testscale::dur_secs(15 as u64)))
            .unwrap();
        // a generous read: loopback on this host has been seen holding a
        // write's tail segment for seconds
        fn read_for(c: &mut TcpStream, needle: &[u8], secs: u64) -> Vec<u8> {
            let mut acc = Vec::new();
            let deadline = Instant::now() + crate::testscale::dur_secs(secs as u64);
            while Instant::now() < deadline && !acc.windows(needle.len()).any(|w| w == needle) {
                let mut b = [0u8; 2048];
                match c.read(&mut b) {
                    Ok(0) => break,
                    Ok(m) => acc.extend_from_slice(&b[..m]),
                    Err(_) if Instant::now() < deadline => continue,
                    Err(_) => break,
                }
            }
            acc
        }
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_for(&mut c, b"Content-Length: 10", 12);
        assert!(
            String::from_utf8_lossy(&rep).contains("200 OK"),
            "the partial response head arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        // mid-body — 0x40 set, 0x8 still low → raw arm, verbatim
        c.write_all(b"GET http://w.test/b HTTP/1.1\r\nHost: w.test\r\n\r\n")
            .unwrap();
        // the client-fed head completes the parser's body count then
        // dies on its tail — the remote tail chunk latches 0x10
        let rep = read_for(&mut c, b"res-2", 12);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-2"),
            "tail + the raw head's own reply flowed: {}",
            String::from_utf8_lossy(&rep)
        );
        c.write_all(b"GET http://q.test/c HTTP/1.1\r\nHost: q.test\r\n\r\n")
            .unwrap();
        let rep = read_for(&mut c, b"res-3", 12);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-3"),
            "latched heads keep forwarding to the same remote: {}",
            String::from_utf8_lossy(&rep)
        );
        let mut acc = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while Instant::now() < deadline {
            match got.recv_timeout(crate::testscale::dur_secs(2 as u64)) {
                Ok(chunk) => {
                    acc.extend_from_slice(&chunk);
                    if acc.windows(9).any(|w| w == b"q.test/c") {
                        break;
                    }
                }
                Err(_) => break,
            }
        }
        for needle in [
            b"GET http://w.test/b HTTP/1.1",
            b"GET http://q.test/c HTTP/1.1",
        ]
        .into_iter()
        {
            assert!(
                acc.windows(needle.len()).any(|w| w == needle),
                "{:?} forwarded verbatim: {}",
                String::from_utf8_lossy(needle),
                String::from_utf8_lossy(&acc)
            );
        }
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "one dial — mid-body + post-latch heads never consult"
        );
    }

    /// A chunked response ends at its `0\r\n\r\n` terminator — the
    /// message_complete there re-arms `0x8`, so the next head re-arms
    /// the consult gate instead of riding raw.
    #[test]
    fn a_chunked_response_rearms_the_consult_gate() {
        let (origin, _got) = scripted_origin(
            b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nres-0\r\n0\r\n\r\n",
            1,
        );
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("USER-AGENT,*stop*,REJECT\nFINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(String::from_utf8_lossy(&rep).contains("chunked"));
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\nUser-Agent: stop\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"Content-Length: 0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("200 OK"),
            "the consulted head took the reject answer: {}",
            String::from_utf8_lossy(&rep)
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["o.test:80".to_string()],
            "one dial — the gate re-armed and consulted"
        );
    }

    /// Head-only responses (204/304/1xx) complete at the blank line —
    /// the gate re-arms without waiting for a body that never comes.
    #[test]
    fn a_head_only_response_rearms_the_consult_gate() {
        let (origin, _got) = scripted_origin(b"HTTP/1.1 204 No Content\r\n\r\n", 1);
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("USER-AGENT,*stop*,REJECT\nFINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"No Content", 1);
        assert!(String::from_utf8_lossy(&rep).contains("No Content"));
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\nUser-Agent: stop\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"Content-Length: 0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("200 OK"),
            "post-204 head consulted: {}",
            String::from_utf8_lossy(&rep)
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(*targets.lock().unwrap(), vec!["o.test:80".to_string()]);
    }

    /// Two responses inside ONE remote chunk emit their begin/complete
    /// pairs in order — the gate sees the settled `0x8`, not a mid-pair
    /// state, and the next head consults.
    #[test]
    fn two_responses_in_one_remote_chunk_still_rearm() {
        let (origin, _got) = scripted_origin(
            b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nres-0\
              HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nres-1",
            2,
        );
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult("USER-AGENT,*stop*,REJECT\nFINAL,DIRECT", None, Some(direct));
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        // req-b goes out before any response — ungated raw arm, both
        // pipelined answers then land inside one remote chunk
        c.write_all(b"GET http://o.test/b HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-2", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("res-2"),
            "the pair plus req-b's answer arrived: {}",
            String::from_utf8_lossy(&rep)
        );
        c.write_all(b"GET http://o.test/c HTTP/1.1\r\nHost: o.test\r\nUser-Agent: stop\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"Content-Length: 0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("200 OK"),
            "the gate re-armed after the in-chunk pair: {}",
            String::from_utf8_lossy(&rep)
        );
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(*targets.lock().unwrap(), vec!["o.test:80".to_string()]);
    }

    /// A CONNECT is not a plain-HTTP request — the same nameless REJECT
    /// there gets `rejectNoneData`'s 404 (and the binary warns MITM is
    /// needed for anything fancier).
    #[test]
    fn a_reject_rule_answers_404_on_connect() {
        let seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let backend = Targets(Arc::clone(&seen));
        let consult = consult("DOMAIN,bad.example,REJECT\nFINAL,PROXY", None, None);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"CONNECT bad.example:443 HTTP/1.1\r\nHost: bad.example:443\r\n\r\n")
            .unwrap();
        let mut rep = Vec::new();
        c.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(3 as u64);
        while !rep.windows(4).any(|w| w == b"\r\n\r\n") {
            let mut b = [0u8; 512];
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => rep.extend_from_slice(&b[..n]),
                Err(_) => break,
            }
            assert!(Instant::now() < deadline, "no reject reply arrived");
        }
        assert!(
            rep.starts_with(b"HTTP/1.1 404 Not Found\r\n"),
            "non-plain HTTP gets the 404 shell: {}",
            String::from_utf8_lossy(&rep)
        );
        assert!(seen.lock().unwrap().is_empty(), "nothing was dialled");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// REJECT-DROP's subtype is the silent shape on HTTP: no reply at all,
    /// and the connection is kept while the client's bytes are swallowed.
    #[test]
    fn a_reject_drop_answers_nothing_and_swallows() {
        let consult = consult("DOMAIN,drop.example,REJECT-DROP\nFINAL,PROXY", None, None);
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://drop.example/x HTTP/1.1\r\nHost: drop.example\r\n\r\n")
            .unwrap();
        c.write_all(b"more bytes for the sink").unwrap();
        c.set_read_timeout(Some(crate::testscale::dur_ms(300 as u64)))
            .unwrap();
        let mut b = [0u8; 64];
        let err = c.read(&mut b).unwrap_err();
        assert!(
            matches!(
                err.kind(),
                std::io::ErrorKind::WouldBlock | std::io::ErrorKind::TimedOut
            ),
            "silent means silent, not a reply and not a close: {err:?}"
        );
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `needsResolve`: a name under a resolve-gated FINAL is resolved first and
    /// the question asked again by address - the re-ask flips FINAL,DIRECT to
    /// a PROXY CIDR here, and the proxy backend is what dials the name.
    #[test]
    fn a_resolve_gated_name_is_asked_again_by_address() {
        let (dns_at, dns_h) = dns_stub([93, 184, 216, 7]);
        let proxy_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let consult = consult(
            "IP-CIDR,93.184.216.7/32,PROXY\nFINAL,DIRECT",
            Some(dns_at),
            Some(Arc::new(Targets(Arc::clone(&direct_seen)))),
        );
        let (mut c, s) = pair();
        let backend = Targets(Arc::clone(&proxy_seen));
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        socks5_connect(&mut c, "resolved.example", 443);
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(rep[1], 0x01, "the proxy dial is refused, but it was asked");
        assert_eq!(
            proxy_seen.lock().unwrap().as_slice(),
            &["resolved.example:443".to_string()],
            "the re-asked answer says proxy"
        );
        assert!(direct_seen.lock().unwrap().is_empty());
        drop(c);
        h.join().unwrap().unwrap();
        dns_h.join().unwrap();
    }

    /// `lookupRuleResult:ip:host:port:` — the paused consult keeps its
    /// answer when the resolved-ip question lands a strictly LATER-order
    /// rule: here the UA rule (order 1) beat the domain hit (order 2) and
    /// the CIDR the name resolves to sits at order 3 — the ip answer loses
    /// and the proxy carrier dials.
    #[test]
    fn a_later_order_ip_hit_loses_to_the_paused_consult() {
        let (dns_at, dns_h) = dns_stub([93, 184, 216, 7]);
        let proxy_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let consult = consult(
            "IP-CIDR,192.0.2.9/32,REJECT\n\
             USER-AGENT,*bot*,PROXY\n\
             DOMAIN,keep.test,DIRECT\n\
             IP-CIDR,93.184.216.7/32,DIRECT\n\
             FINAL,DIRECT",
            Some(dns_at),
            Some(Arc::new(Targets(Arc::clone(&direct_seen)))),
        );
        let (mut c, s) = pair();
        let backend = Targets(Arc::clone(&proxy_seen));
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"GET http://keep.test/ HTTP/1.1\r\nHost: keep.test\r\nUser-Agent: evilbot\r\n\r\n",
        )
        .unwrap();
        let rep = read_until_count(&mut c, b"503", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("503"),
            "the refused proxy dial still answers: {}",
            String::from_utf8_lossy(&rep)
        );
        assert_eq!(
            proxy_seen.lock().unwrap().as_slice(),
            &["keep.test:80".to_string()],
            "the paused UA answer survives the later-order CIDR hit"
        );
        assert!(direct_seen.lock().unwrap().is_empty());
        drop(c);
        h.join().unwrap().unwrap();
        dns_h.join().unwrap();
    }

    /// The mirror image: the ip answer wins when it is earlier-order —
    /// the same consult flags for resolve but the CIDR the name lands on
    /// outranks the UA rule.
    #[test]
    fn an_earlier_order_ip_hit_wins_the_remotely_asked_question() {
        let (dns_at, dns_h) = dns_stub([93, 184, 216, 7]);
        let proxy_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let consult = consult(
            "IP-CIDR,93.184.216.7/32,DIRECT\n\
             IP-CIDR,192.0.2.9/32,REJECT\n\
             USER-AGENT,*bot*,PROXY\n\
             DOMAIN,keep.test,REJECT\n\
             FINAL,PROXY",
            Some(dns_at),
            Some(Arc::new(Targets(Arc::clone(&direct_seen)))),
        );
        let (mut c, s) = pair();
        let backend = Targets(Arc::clone(&proxy_seen));
        let h = thread::spawn(move || {
            handle(s, Arc::new(backend), Mode::Http, Some(consult), None, None)
        });
        c.write_all(
            b"GET http://keep.test/ HTTP/1.1\r\nHost: keep.test\r\nUser-Agent: evilbot\r\n\r\n",
        )
        .unwrap();
        let rep = read_until_count(&mut c, b"503", 1);
        let _ = rep;
        assert_eq!(
            direct_seen.lock().unwrap().as_slice(),
            &["keep.test:80".to_string()],
            "the earlier CIDR beats the paused UA answer"
        );
        assert!(proxy_seen.lock().unwrap().is_empty());
        drop(c);
        h.join().unwrap().unwrap();
        dns_h.join().unwrap();
    }

    /// A DIRECT decision rides the consult's direct backend, not the
    /// configured one - the recorders show which side was asked.
    #[test]
    fn a_direct_decision_rides_the_direct_backend() {
        let proxy_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct_seen = Arc::new(std::sync::Mutex::new(Vec::new()));
        let consult = consult(
            "DOMAIN,ok.example,DIRECT\nFINAL,PROXY",
            None,
            Some(Arc::new(Targets(Arc::clone(&direct_seen)))),
        );
        let (mut c, s) = pair();
        let backend = Targets(Arc::clone(&proxy_seen));
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(backend),
                Mode::Socks5,
                Some(consult),
                None,
                None,
            )
        });
        socks5_connect(&mut c, "ok.example", 443);
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(rep[1], 0x01);
        assert_eq!(
            direct_seen.lock().unwrap().as_slice(),
            &["ok.example:443".to_string()]
        );
        assert!(proxy_seen.lock().unwrap().is_empty());
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// R000-F08, end to end: a client writes its request and half-closes,
    /// and the origin answers only after the request's EOF arrives. The
    /// relay must flush every pending byte before the FIN it forwards - a
    /// relay that lets the EOF overtake the tail hands the origin a short
    /// request, and one that never forwards it leaves the origin waiting
    /// forever. The request is larger than a socket buffer on purpose, so
    /// the tail is genuinely pending when the half-close is asked for.
    #[test]
    fn relay_flushes_the_request_before_the_eof_the_origin_waits_for() {
        use std::net::Shutdown;

        // The origin blocks on EOF, then answers: the response's existence
        // is itself proof the FIN arrived, and `got` proves nothing ahead
        // of it was lost.
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let origin_addr = ol.local_addr().unwrap();
        let origin_thread = thread::spawn(move || {
            let (mut s, _) = ol.accept().unwrap();
            s.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .unwrap();
            let mut got = Vec::new();
            let mut b = [0u8; 8192];
            loop {
                match s.read(&mut b) {
                    Ok(0) => break,
                    Ok(n) => got.extend_from_slice(&b[..n]),
                    Err(e) => panic!("origin read: {e}"),
                }
            }
            s.write_all(b"SHADOWCORE_REPLY").unwrap();
            got
        });

        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(
                s,
                Arc::new(DialTo(origin_addr)),
                Mode::Socks5,
                None,
                None,
                None,
            )
        });
        c.write_all(&[0x05, 0x01, 0x00]).unwrap();
        let mut r = [0u8; 2];
        c.read_exact(&mut r).unwrap();
        c.write_all(&[0x05, 0x01, 0x00, 0x01, 127, 0, 0, 1, 0, 80])
            .unwrap();
        let mut rep = [0u8; 10];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00]);

        // One shot, then the half-close: the tail is still in flight when
        // the FIN is asked for, which is the ordering under test.
        let request: Vec<u8> = (0..262_144u32).map(|i| (i % 251) as u8).collect();
        c.write_all(&request).unwrap();
        c.shutdown(Shutdown::Write).unwrap();

        let mut back = Vec::new();
        let mut b = [0u8; 8192];
        loop {
            match c.read(&mut b) {
                Ok(0) => break,
                Ok(n) => back.extend_from_slice(&b[..n]),
                Err(e) => panic!("client read: {e}"),
            }
        }
        let got = origin_thread.join().unwrap();
        assert_eq!(
            got.len(),
            request.len(),
            "the EOF must not overtake pending request bytes"
        );
        assert_eq!(got, request);
        assert_eq!(back, b"SHADOWCORE_REPLY");
        let _ = h.join();
    }

    /// `maybeVpnWithHost:` + `serverWithName:` — a rule naming a node binds
    /// that node's backend for the flow, while PROXY and misses bind the
    /// running one. The bound backend's dial lands at its node's relay.
    #[test]
    fn a_named_server_rule_binds_its_own_backend() {
        let (relay_port, reached) = crate::backend::chain_tests::socks5_relay();
        let mut cfg = crate::config::Config::default();
        let mut node_b = crate::backend::chain_tests::node("Socks5", relay_port);
        node_b.title = "NODE-B".into();
        let mut current = crate::backend::chain_tests::node("direct", 0);
        current.title = "CURRENT".into();
        cfg.servers = vec![node_b, current.clone()];
        let default: Arc<dyn Backend> = Arc::from(crate::backend::direct::new(&current).unwrap());
        let dispatch = Arc::new(crate::backend::Dispatch::new(
            Arc::new(cfg),
            current,
            Arc::clone(&default),
        ));
        let rules = crate::rules::load(
            "DOMAIN,probe.test,NODE-B\nDOMAIN,grouped.test,GROUP-A\nFINAL,PROXY\n",
        )
        .expect("rules");
        let consult = Arc::new(Consult::new(Arc::new(rules), None, None).with_dispatch(dispatch));
        // The named node answers with its own backend — a socks5 one whose
        // CONNECT asks the relay for the flow's target.
        let picked = match decide(&Request::socks5("probe.test:443".into()), &consult).0 {
            Pick::Proxy {
                backend: Some(backend),
                ..
            } => backend,
            _ => panic!("expected a proxy pick with a bound backend"),
        };
        assert_eq!(picked.name(), "socks5");
        let _ = picked.dial("probe.test:443");
        assert_eq!(reached.join().unwrap(), ("probe.test".to_string(), 443));
        // A policy-group name misses `serversTable` and falls back to the
        // running node — the binary's own quirk.
        match decide(&Request::socks5("grouped.test:443".into()), &consult).0 {
            Pick::Proxy {
                backend: Some(b), ..
            } => {
                assert_eq!(b.name(), "direct", "group names fall back");
            }
            _ => panic!("expected a proxy pick"),
        }
    }

    /// `connectToProxyHost:`'s backend-fail arm is "proxy backend fail to
    /// direct" — an unbuildable bound server legs the flow through
    /// `lookupHost:port:`, not a refusal.
    #[test]
    fn an_unbuildable_bound_server_falls_back_to_direct() {
        let origin = echo_server();
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let mut cfg = crate::config::Config::default();
        let mut bogus = crate::backend::chain_tests::node("No-Such-Proto", 1);
        bogus.title = "BOGUS".into();
        let mut current = crate::backend::chain_tests::node("direct", 0);
        current.title = "CURRENT".into();
        cfg.servers = vec![bogus, current.clone()];
        let default: Arc<dyn Backend> = Arc::from(crate::backend::direct::new(&current).unwrap());
        let dispatch = Arc::new(crate::backend::Dispatch::new(
            Arc::new(cfg),
            current,
            Arc::clone(&default),
        ));
        let rules = crate::rules::load("DOMAIN,probe.test,BOGUS\nFINAL,PROXY\n").expect("rules");
        let consult =
            Arc::new(Consult::new(Arc::new(rules), None, Some(direct)).with_dispatch(dispatch));
        match decide(&Request::socks5("probe.test:443".into()), &consult).0 {
            Pick::Direct { backend, .. } => {
                assert_eq!(backend.name(), "record-dial");
                let _ = backend.dial("probe.test:443");
                assert_eq!(
                    *targets.lock().unwrap(),
                    vec!["probe.test:443".to_string()],
                    "the failed proxy leg becomes a direct dial"
                );
            }
            _ => panic!("expected the direct fallback"),
        }
    }

    /// `alwaysIPAddress`: a vpn decision on a name resolves through the
    /// DNS tunnel and the proxy legs to the answer.
    #[test]
    fn always_ip_address_legs_the_proxy_to_the_answer() {
        let (dns, _jh) = dns_stub([10, 9, 8, 7]);
        let consult = consult("always-ip-address = true\nFINAL,PROXY", Some(dns), None);
        match decide(&Request::socks5("probe.test:443".into()), &consult).0 {
            Pick::Proxy { dial, .. } => {
                assert_eq!(
                    dial.as_deref(),
                    Some("10.9.8.7:443"),
                    "the proxy legs to the resolved address"
                );
            }
            _ => panic!("expected a proxy pick"),
        }
    }

    /// An empty answer (or `0.0.0.0`) under `alwaysIPAddress` is the
    /// binary's `close` — `Pick::Drop`, no reply.
    #[test]
    fn always_ip_address_closes_when_the_lookup_misses() {
        let (dns, _jh) = dns_stub([0, 0, 0, 0]);
        let consult = consult("always-ip-address = true\nFINAL,PROXY", Some(dns), None);
        match decide(&Request::socks5("probe.test:443".into()), &consult).0 {
            Pick::Drop => {}
            Pick::Proxy { dial: None, .. } => panic!("a missed lookup still proxied"),
            _ => panic!("expected the close"),
        }
    }

    /// `lookupHost:port:`'s `resolvePtrWithDomain:` — a direct dial maps
    /// its host through the [Host] table (under
    /// `use-local-host-item-for-proxy`) before the connect.
    #[test]
    fn a_direct_dial_maps_the_host_through_the_host_table() {
        let echo = echo_server();
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(echo, Arc::clone(&targets)));
        let consult = consult(
            "use-local-host-item-for-proxy = true\n[Host]\nprobe.test = 10.0.0.9\nFINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Socks5, Some(consult), None, None)
        });
        socks5_connect(&mut c, "probe.test", 443);
        let mut rep = [0u8; 4];
        c.read_exact(&mut rep).unwrap();
        assert_eq!(&rep[..2], &[0x05, 0x00], "the direct leg connected");
        let mut rest = [0u8; 6];
        c.read_exact(&mut rest).unwrap();
        drop(c);
        h.join().unwrap().unwrap();
        assert_eq!(
            *targets.lock().unwrap(),
            vec!["10.0.0.9:443".to_string()],
            "the [Host] entry re-pointed the direct dial"
        );
    }

    /// `startScriptResponseStream` + `scriptStreamWriteLocalWithData:` —
    /// an `http-response header-add` rule buffers the answer head into a
    /// `DLWHTTPMessage`, mutates it, and `messageData` reserializes to the
    /// client.
    #[test]
    fn a_response_header_add_rewrites_the_answer() {
        let (origin, _rx) =
            raw_origin(b"HTTP/1.1 200 OK\r\nServer: orig\r\nContent-Length: 3\r\n\r\nok!");
        let targets = Arc::new(std::sync::Mutex::new(Vec::new()));
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(origin, Arc::clone(&targets)));
        let consult = consult(
            "[Header Rewrite]\n\
             http-response o\\.test header-add X-RW yes\n\
             FINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"ok!", 1);
        let s = String::from_utf8_lossy(&rep);
        assert!(s.contains("X-RW: yes\r\n"), "the added header: {s}");
        assert!(s.contains("Server: orig\r\n"), "kept fields: {s}");
        assert!(s.contains("Content-Length: 3\r\n"), "{s}");
        // the origin's sacrificial `\r\n` may trail the body
        assert!(s.contains("\r\n\r\nok!"), "{s}");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `http-response` body rewrite — the whole message buffers
    /// (`isResponseBodyRequired`), `executeWithString:` runs the regex,
    /// `Content-Length` tracks the new body.
    #[test]
    fn a_response_body_rewrite_reframes_length() {
        let (origin, _rx) = raw_origin(b"HTTP/1.1 200 OK\r\nContent-Length: 3\r\n\r\nabc");
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult(
            "[Body Rewrite]\n\
             http-response o\\.test b LONGERB\n\
             FINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"aLONGERBc", 1);
        let s = String::from_utf8_lossy(&rep);
        assert!(s.contains("Content-Length: 9\r\n"), "CL reframed: {s}");
        assert!(s.contains("\r\n\r\naLONGERBc"), "{s}");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `http-response-jq` — the buffered body runs through the jq program.
    #[test]
    fn a_response_body_jq_rewrite() {
        let (origin, _rx) = raw_origin(
            b"HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 12\r\n\r\n{\"count\":1}",
        );
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult(
            "[Body Rewrite]\n\
             http-response-jq o\\.test .count = 2\n\
             FINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"{\"count\":2}", 1);
        let s = String::from_utf8_lossy(&rep);
        // `{"count":2}` reframes to 11 bytes.
        assert!(s.contains("Content-Length: 11\r\n"), "reframed length: {s}");
        assert!(s.contains("{\"count\":2}"), "{s}");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A chunked response: the message parser decodes the framing, a body
    /// action runs on the payload, and `unzipBody` clears the TE header —
    /// the answer goes out length-framed.
    #[test]
    fn a_chunked_response_rewrite_reframes() {
        let (origin, _rx) = raw_origin(
            b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n0\r\n\r\n",
        );
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult(
            "[Body Rewrite]\n\
             http-response o\\.test abc xyz\n\
             FINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"xyz", 1);
        let s = String::from_utf8_lossy(&rep);
        assert!(s.contains("Content-Length: 3\r\n"), "CL set: {s}");
        assert!(!s.contains("chunked"), "unzipBody cleared TE: {s}");
        assert!(s.contains("\r\n\r\nxyz"), "{s}");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `canned_origin` whose non-final replies carry a trailing `\r\n` —
    /// this host's loopback holds the last fragment of an outbound
    /// stream until a following segment or the socket drops, so the
    /// padding is sacrificed to flush the rewrite; the parser skips it
    /// as keep-alive preamble.
    fn padded_canned_origin(
        requests: usize,
    ) -> (std::net::SocketAddr, std::sync::mpsc::Receiver<String>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let Ok((mut s, _)) = l.accept() else { return };
            let _ = s.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)));
            let mut buf = Vec::new();
            let mut b = [0u8; 4096];
            let mut done = 0;
            while done < requests {
                match s.read(&mut b) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => {
                        buf.extend_from_slice(&b[..n]);
                        while let Some(p) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
                            let head: Vec<u8> = buf.drain(..p + 4).collect();
                            let _ = tx.send(String::from_utf8_lossy(&head).into_owned());
                            let body = format!("res-{done}");
                            let reply = format!(
                                "HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n{}",
                                body.len(),
                                body
                            );
                            done += 1;
                            let tail: &[u8] = if done < requests { b"\r\n" } else { b"" };
                            if s.write_all(reply.as_bytes()).is_err() || s.write_all(tail).is_err()
                            {
                                return;
                            }
                            if done >= requests {
                                break;
                            }
                        }
                    }
                }
            }
            let _ = tx.send(String::new());
            drop(s);
        });
        (addr, rx)
    }

    /// One-shot per consult: `executeWithHTTPResponse:` consumes
    /// `_responseEnabled`, so a pipelined request whose url matches gets
    /// its answer rewritten while a second url that matches nothing
    /// passes raw.
    #[test]
    fn a_response_rewrite_arms_per_consult() {
        let (origin, got) = padded_canned_origin(2);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult(
            "[Header Rewrite]\n\
             http-response hit\\.test header-add X-RW yes\n\
             FINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://hit.test/a HTTP/1.1\r\nHost: hit.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-0", 1);
        assert!(
            String::from_utf8_lossy(&rep).contains("X-RW: yes"),
            "first answer rewritten: {}",
            String::from_utf8_lossy(&rep)
        );
        c.write_all(b"GET http://miss.test/b HTTP/1.1\r\nHost: miss.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"res-1", 1);
        let s = String::from_utf8_lossy(&rep);
        assert!(!s.contains("X-RW"), "unmatched url stays raw: {s}");
        assert!(s.contains("res-1"), "{s}");
        let _ = got.recv_timeout(crate::testscale::dur_secs(2 as u64));
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// A gzipped answer: `unzipBody` decodes it before the body action
    /// runs and clears `Content-Encoding`; the outgoing bytes carry the
    /// rewritten plaintext and a corrected length.
    #[test]
    fn a_gzipped_response_decodes_before_the_body_action() {
        use std::io::Write as _;
        let mut e = flate2::write::GzEncoder::new(Vec::new(), flate2::Compression::fast());
        e.write_all(b"abc").unwrap();
        let gz = e.finish().unwrap();
        let mut reply = format!(
            "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: {}\r\n\r\n",
            gz.len()
        )
        .into_bytes();
        reply.extend_from_slice(&gz);
        let reply: &'static [u8] = Box::leak(reply.into_boxed_slice());
        let (origin, _rx) = raw_origin(reply);
        let direct: Arc<dyn Backend> = Arc::new(RecordDial(
            origin,
            Arc::new(std::sync::Mutex::new(Vec::new())),
        ));
        let consult = consult(
            "[Body Rewrite]\n\
             http-response o\\.test abc xyz\n\
             FINAL,DIRECT",
            None,
            Some(direct),
        );
        let (mut c, s) = pair();
        let h = thread::spawn(move || {
            handle(s, Arc::new(Refuse), Mode::Http, Some(consult), None, None)
        });
        c.write_all(b"GET http://o.test/a HTTP/1.1\r\nHost: o.test\r\n\r\n")
            .unwrap();
        let rep = read_until_count(&mut c, b"xyz", 1);
        let s = String::from_utf8_lossy(&rep);
        assert!(s.contains("Content-Length: 3\r\n"), "CL reframed: {s}");
        assert!(!s.contains("Content-Encoding"), "CE cleared: {s}");
        assert!(s.contains("\r\n\r\nxyz"), "{s}");
        drop(c);
        h.join().unwrap().unwrap();
    }

    /// `ef6688c3` audit arm — the publish/clear race the `RespArmCell`
    /// atomic hint exists for. A snapshot taken while `armed` reads false
    /// must be `None`; one taken after `set(Some)` must return THAT arm,
    /// never a torn or stale state. The toggling writer is a smoke check
    /// that concurrent publish/clear never panics or wedges the lock.
    #[test]
    fn resp_arm_cell_publish_clear_is_coherent() {
        let cell = std::sync::Arc::new(RespArmCell::new());
        assert!(cell.armed_snapshot().is_none());
        let arm = std::sync::Arc::new(RespArm {
            actions: std::sync::Arc::new(Vec::new()),
            needs_body: false,
            enabled: std::sync::atomic::AtomicBool::new(true),
        });
        cell.set(Some(std::sync::Arc::clone(&arm)));
        let snap = cell.armed_snapshot().expect("armed snapshot");
        assert!(std::sync::Arc::ptr_eq(&snap, &arm));
        cell.set(None);
        assert!(cell.armed_snapshot().is_none());
        let stop = std::sync::Arc::new(std::sync::atomic::AtomicBool::new(false));
        let writer = {
            let cell = std::sync::Arc::clone(&cell);
            let arm = std::sync::Arc::clone(&arm);
            let stop = std::sync::Arc::clone(&stop);
            std::thread::spawn(move || {
                while !stop.load(std::sync::atomic::Ordering::Relaxed) {
                    cell.set(Some(std::sync::Arc::clone(&arm)));
                    cell.set(None);
                }
            })
        };
        for _ in 0..10_000 {
            let _ = cell.armed_snapshot();
        }
        stop.store(true, std::sync::atomic::Ordering::Relaxed);
        writer.join().unwrap();
        cell.set(None);
        assert!(cell.armed_snapshot().is_none());
    }

    /// `aae684de` audit arm — `RemoteGuard::drop` runs `kill()`, so a
    /// `backendCloseSocket` wakes a pump parked in a blocking read on the
    /// duplicated half (the two halves share one socket).
    #[test]
    fn remote_guard_drop_wakes_the_dupd_pump() {
        let (remote, _peer) = pair();
        let dup = remote.try_clone().unwrap();
        let mut rd: Box<dyn Stream> = Box::new(TcpStreamBox::new(remote));
        let parked = std::thread::spawn(move || {
            let mut b = [0u8; 16];
            rd.read(&mut b)
        });
        std::thread::sleep(Duration::from_millis(50));
        {
            let _guard = RemoteGuard(Some(Box::new(TcpStreamBox::new(dup))));
        }
        // The guard's kill() shut the shared socket — the parked read on
        // its sibling half returns (EOF or error), not a hang.
        assert!(matches!(parked.join().unwrap(), Ok(0) | Err(_)));
    }

    /// `aae684de` audit arm — the epoch contract end to end: a pump whose
    /// generation was superseded by `backendCloseSocket` must NOT FIN the
    /// shared client when its remote dies; one still owning the epoch must.
    #[test]
    fn a_superseded_pump_cannot_fin_the_client() {
        use std::sync::atomic::{AtomicBool, AtomicU64, Ordering};
        // Case 1: same epoch -> remote EOF FINs the client socket.
        {
            let (remote_sock, remote_peer) = pair();
            let (client_sock, mut app) = pair();
            drop(remote_peer);
            let epoch = std::sync::Arc::new(AtomicU64::new(1));
            let rd: Box<dyn Stream> = Box::new(TcpStreamBox::new(remote_sock));
            // The pump gets a dup; the test keeps a handle like
            // `pipeline_forward` keeps `conn` — otherwise the pump's drop
            // closes the socket outright and a FIN cannot be told apart.
            let _kept = client_sock.try_clone().unwrap();
            let cl: Box<dyn Stream> = Box::new(TcpStreamBox::new(client_sock));
            spawn_response_pump(
                rd,
                cl,
                epoch,
                1,
                std::sync::Arc::new(AtomicU64::new(0)),
                std::sync::Arc::new(AtomicBool::new(false)),
                std::sync::Arc::new(AtomicBool::new(false)),
                std::sync::Arc::new(std::sync::Mutex::new(crate::tcp_sniff::RespTracker::new())),
                std::sync::Arc::new(RespArmCell::new()),
            );
            let mut b = [0u8; 4];
            app.set_read_timeout(Some(crate::testscale::dur_secs(2 as u64)))
                .unwrap();
            match app.read(&mut b) {
                Ok(0) => {}
                other => panic!("same-epoch remote EOF did not FIN the client: {other:?}"),
            }
        }
        // Case 2: bumped epoch -> the same remote EOF must leave the client
        // open; the app's read stays pending (timeout, not EOF).
        {
            let (remote_sock, remote_peer) = pair();
            let (client_sock, mut app) = pair();
            let epoch = std::sync::Arc::new(AtomicU64::new(1));
            let rd: Box<dyn Stream> = Box::new(TcpStreamBox::new(remote_sock));
            let _kept = client_sock.try_clone().unwrap();
            let cl: Box<dyn Stream> = Box::new(TcpStreamBox::new(client_sock));
            spawn_response_pump(
                rd,
                cl,
                std::sync::Arc::clone(&epoch),
                1,
                std::sync::Arc::new(AtomicU64::new(0)),
                std::sync::Arc::new(AtomicBool::new(false)),
                std::sync::Arc::new(AtomicBool::new(false)),
                std::sync::Arc::new(std::sync::Mutex::new(crate::tcp_sniff::RespTracker::new())),
                std::sync::Arc::new(RespArmCell::new()),
            );
            epoch.fetch_add(1, Ordering::Relaxed);
            drop(remote_peer);
            std::thread::sleep(Duration::from_millis(100));
            app.set_read_timeout(Some(crate::testscale::dur_ms(300 as u64)))
                .unwrap();
            let mut b = [0u8; 4];
            match app.read(&mut b) {
                Ok(0) => panic!("superseded pump FIN'd the client"),
                Err(ref e)
                    if e.kind() == std::io::ErrorKind::WouldBlock
                        || e.kind() == std::io::ErrorKind::TimedOut => {}
                other => panic!("unexpected client read result: {other:?}"),
            }
        }
    }
}
