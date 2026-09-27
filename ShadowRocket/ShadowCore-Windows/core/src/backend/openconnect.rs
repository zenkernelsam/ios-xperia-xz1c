//! `DLWOpenConnectSocket`/`DLWOpenConnectBackend` — the AnyConnect/ocserv
//! clone. Evidence chain: `connect`/`tcpSocket:didConnectToHost:`/
//! `generateInitXML`/`sendRequestWithXML:`/`handleAuthInitData:`/
//! `handleAuthReplyData:`/`generateReplyXMLForAuthFields:includeGroupSelect:`/
//! `generateConnectRequest`/`handleTunnelData:`/`applyTunnelConfigurationFrom
//! Response`/`sendCSTPFrameWithType:payload:`/`processCSTPBuffer`/
//! `sendRawPacket:`/`validateIPWithBytes:length:`/`setupTimer`,
//! `DLWOpenConnectXMLParser`'s dict promotion, `supportedAuthCookieNames`.
//!
//! Flow: TCP(+TLS via backendTlsSettings) → POST init config-auth →
//! auth-request round(s) → CONNECT /CSCOSSLC/tunnel → CSTP `STF\x01` frames
//! carrying raw IP packets. IP packets ride a `TunDevice` so smoltcp's `Net`
//! gives per-flow streams, exactly the shape WireGuard uses.
//!
//! Known gap vs the binary: the DTLS data channel (BoringSSL resumption with
//! the `X-DTLS-Master-Secret` PSK) is advertised in the CONNECT request but
//! not yet established — all traffic rides CSTP, which the server accepts.

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::net::Net;
use crate::poller::Socket;
use crate::tls::{self, TlsStream};
use crate::tun::TunDevice;
use smoltcp::iface::SocketHandle;
use smoltcp::socket::udp::UdpMetadata;
use smoltcp::wire::{IpAddress, IpEndpoint};
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::net::{IpAddr, SocketAddr, TcpStream};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex, MutexGuard};
use std::time::{Duration, Instant as StdInstant};

const HANDSHAKE_TIMEOUT: Duration = Duration::from_secs(15);
const DNS_TIMEOUT: Duration = Duration::from_secs(5);
/// The lwIP connect deadline — `connectToAddress:server:withTimeout:` clamps
/// `supportsL3` dials to `a5 = 5.0` (0x10008339c) before the lwip socket arms
/// `startConnectTimeout:`.
const CONNECT_TIMEOUT: Duration = Duration::from_secs(5);
/// `X-CSTP-MTU`/`X-CSTP-Base-MTU` the CONNECT advertises (binary constant).
const CSTP_ADVERTISED_MTU: usize = 1399;
/// initWithServer defaults.
const DEFAULT_KEEPALIVE: u64 = 30;
const DEFAULT_DPD: u64 = 30;

fn invalid(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidInput, msg.into())
}
fn bad(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}
fn would_block() -> io::Error {
    io::Error::new(io::ErrorKind::WouldBlock, "openconnect: not ready")
}

// ---------------------------------------------------------------------------
// XML — DLWOpenConnectXMLParser's dict promotion as a small DOM:
// element -> node with merged attributes; repeated siblings collapse via
// `all()`; an element whose only content is text reads as its `_text`.
// ---------------------------------------------------------------------------

#[derive(Debug, Default)]
struct Node {
    name: String,
    attrs: HashMap<String, String>,
    children: Vec<Node>,
    text: String,
}

impl Node {
    fn first(&self, name: &str) -> Option<&Node> {
        self.children.iter().find(|c| c.name == name)
    }
    fn all<'s>(&'s self, name: &'s str) -> impl Iterator<Item = &'s Node> + 's {
        self.children.iter().filter(move |c| c.name == name)
    }
    fn attr(&self, name: &str) -> Option<&str> {
        self.attrs.get(name).map(String::as_str)
    }
    /// `objectForKeyedSubscript:` — for the auth flow what a "value" is:
    /// the element's text when it carries nothing else.
    fn value(&self, name: &str) -> Option<&str> {
        self.first(name).map(|n| n.text.as_str())
    }
}

/// `xmlEscapedString:` — the four escapes AnyConnect bodies need.
fn xml_escape(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for c in s.chars() {
        match c {
            '&' => out.push_str("&amp;"),
            '<' => out.push_str("&lt;"),
            '>' => out.push_str("&gt;"),
            '"' => out.push_str("&quot;"),
            '\'' => out.push_str("&apos;"),
            _ => out.push(c),
        }
    }
    out
}

/// Minimal XML pull parser — the config-auth bodies ocserv emits are plain
/// elements/attributes/text; comments and processing instructions are skipped.
fn parse_xml(data: &[u8]) -> Option<Node> {
    let s = std::str::from_utf8(data).ok()?;
    let b = s.as_bytes();
    let mut pos = 0usize;
    let mut stack: Vec<Node> = Vec::new();
    let mut root: Option<Node> = None;
    while pos < b.len() {
        if b[pos] == b'<' {
            let gt = memchr(b'>', &b[pos..])? + pos;
            let inner = &s[pos + 1..gt];
            if inner.starts_with('!') || inner.starts_with('?') {
                // comment / PI / doctype — `<!-- -->` may contain '>' so scan it.
                if inner.starts_with("!--") {
                    let end = s[pos..].find("-->")? + pos;
                    pos = end + 3;
                } else {
                    pos = gt + 1;
                }
                continue;
            }
            if let Some(name) = inner.strip_prefix('/') {
                let mut node = stack.pop()?;
                debug_assert_eq!(node.name.trim(), name.trim());
                node.text = node.text.trim().to_string();
                if let Some(parent) = stack.last_mut() {
                    parent.children.push(node);
                } else {
                    root = Some(node);
                    // Anything after the root close is ignored, like NSXMLParser.
                    break;
                }
            } else {
                let selfclose = inner.ends_with('/');
                let inner = inner.trim_end_matches('/');
                let (name, attrs) = parse_tag(inner);
                let node = Node {
                    name: name.to_string(),
                    attrs,
                    children: Vec::new(),
                    text: String::new(),
                };
                if selfclose {
                    match stack.last_mut() {
                        Some(p) => p.children.push(node),
                        None => {
                            root = Some(node);
                            break;
                        }
                    }
                } else {
                    stack.push(node);
                }
            }
            pos = gt + 1;
        } else {
            let lt = memchr(b'<', &b[pos..]).map(|o| pos + o).unwrap_or(b.len());
            if let Some(top) = stack.last_mut() {
                top.text.push_str(&s[pos..lt]);
            }
            pos = lt;
        }
    }
    root
}

fn parse_tag(inner: &str) -> (&str, HashMap<String, String>) {
    let inner = inner.trim();
    let name_end = inner
        .find(|c: char| c.is_ascii_whitespace())
        .unwrap_or(inner.len());
    let name = &inner[..name_end];
    let mut attrs = HashMap::new();
    let mut rest = inner[name_end..].trim_start();
    while !rest.is_empty() {
        let eq = match rest.find('=') {
            Some(e) => e,
            None => break,
        };
        let key = rest[..eq].trim();
        rest = rest[eq + 1..].trim_start();
        let (val, tail) = if rest.starts_with('"') {
            let end = rest[1..].find('"').map(|e| e + 1).unwrap_or(rest.len() - 1);
            (&rest[1..end], &rest[(end + 1).min(rest.len())..])
        } else if rest.starts_with('\'') {
            let end = rest[1..]
                .find('\'')
                .map(|e| e + 1)
                .unwrap_or(rest.len() - 1);
            (&rest[1..end], &rest[(end + 1).min(rest.len())..])
        } else {
            let end = rest.find(char::is_whitespace).unwrap_or(rest.len());
            (&rest[..end], &rest[end..])
        };
        attrs.insert(key.to_string(), xml_unescape(val));
        rest = tail.trim_start();
    }
    (name, attrs)
}

fn xml_unescape(s: &str) -> String {
    s.replace("&lt;", "<")
        .replace("&gt;", ">")
        .replace("&quot;", "\"")
        .replace("&apos;", "'")
        .replace("&amp;", "&")
}

fn memchr(needle: u8, hay: &[u8]) -> Option<usize> {
    hay.iter().position(|&b| b == needle)
}

// ---------------------------------------------------------------------------
// HTTP/1.1 response reader — DLWHTTPMessage semantics: headers to CRLFCRLF,
// body by Content-Length, multi-valued headers kept in order.
// ---------------------------------------------------------------------------

#[derive(Default)]
struct HttpResponse {
    status: u16,
    headers: Vec<(String, String)>,
    body: Vec<u8>,
}

impl HttpResponse {
    fn header(&self, name: &str) -> Option<&str> {
        self.headers
            .iter()
            .find(|(k, _)| k.eq_ignore_ascii_case(name))
            .map(|(_, v)| v.as_str())
    }
    fn header_all(&self, name: &str) -> impl Iterator<Item = &str> {
        let name = name.to_ascii_lowercase();
        self.headers
            .iter()
            .filter(move |(k, _)| k.eq_ignore_ascii_case(&name))
            .map(|(_, v)| v.as_str())
    }
}

/// Read one HTTP response (headers + Content-Length body) off the stream.
fn read_http<S: Read>(s: &mut S) -> io::Result<HttpResponse> {
    let mut buf = Vec::with_capacity(4096);
    let mut chunk = [0u8; 4096];
    let header_end = loop {
        if let Some(p) = find(&buf, b"\r\n\r\n") {
            break p;
        }
        let n = s.read(&mut chunk)?;
        if n == 0 {
            return Err(bad("openconnect: eof mid-headers"));
        }
        buf.extend_from_slice(&chunk[..n]);
        if buf.len() > 0x10000 {
            return Err(bad("openconnect: response headers oversized"));
        }
    };
    let head = String::from_utf8_lossy(&buf[..header_end]);
    let mut lines = head.split("\r\n");
    let status: u16 = lines
        .next()
        .and_then(|l| l.split_whitespace().nth(1))
        .and_then(|c| c.parse().ok())
        .unwrap_or(0);
    let mut resp = HttpResponse {
        status,
        ..Default::default()
    };
    for line in lines {
        if let Some((k, v)) = line.split_once(':') {
            resp.headers
                .push((k.trim().to_string(), v.trim().to_string()));
        }
    }
    let want: usize = resp
        .header("Content-Length")
        .and_then(|v| v.parse().ok())
        .unwrap_or(0);
    let mut body: Vec<u8> = buf[header_end + 4..].to_vec();
    while body.len() < want {
        let n = s.read(&mut chunk)?;
        if n == 0 {
            return Err(bad("openconnect: eof mid-body"));
        }
        body.extend_from_slice(&chunk[..n]);
    }
    // Bytes past the declared body belong to the next frame — the binary
    // drains them into readBuffer; callers that need them (CONNECT's tail is
    // CSTP data) pull them off the socket, and a short over-read is fine
    // because CSTP frames are re-parsed from the wire buffer.
    body.truncate(want);
    resp.body = body;
    Ok(resp)
}

/// `read_http` variant for the CONNECT response: headers only, then the
/// stream turns into raw CSTP — any over-read bytes must be returned so the
/// caller can seed its frame buffer.
fn read_connect_response<S: Read>(s: &mut S) -> io::Result<(HttpResponse, Vec<u8>)> {
    let mut buf = Vec::with_capacity(4096);
    let mut chunk = [0u8; 4096];
    let header_end = loop {
        if let Some(p) = find(&buf, b"\r\n\r\n") {
            break p;
        }
        let n = s.read(&mut chunk)?;
        if n == 0 {
            return Err(bad("openconnect: eof mid-headers"));
        }
        buf.extend_from_slice(&chunk[..n]);
        if buf.len() > 0x10000 {
            return Err(bad("openconnect: response headers oversized"));
        }
    };
    let head = String::from_utf8_lossy(&buf[..header_end]);
    let mut lines = head.split("\r\n");
    let status: u16 = lines
        .next()
        .and_then(|l| l.split_whitespace().nth(1))
        .and_then(|c| c.parse().ok())
        .unwrap_or(0);
    let mut resp = HttpResponse {
        status,
        ..Default::default()
    };
    for line in lines {
        if let Some((k, v)) = line.split_once(':') {
            resp.headers
                .push((k.trim().to_string(), v.trim().to_string()));
        }
    }
    let rest = buf[header_end + 4..].to_vec();
    Ok((resp, rest))
}

fn find(hay: &[u8], needle: &[u8]) -> Option<usize> {
    hay.windows(needle.len()).position(|w| w == needle)
}

// ---------------------------------------------------------------------------
// The auth conversation — `handleAuthInitData:`/`handleAuthReplyData:` collapsed
// into one synchronous loop.
// ---------------------------------------------------------------------------

struct AuthState {
    /// `authPath` — starts "/", redirected by a form `action` attribute.
    path: String,
    /// `opaque is-for="sg"` children learned from the server.
    tunnel_group: Option<String>,
    group_alias: Option<String>,
    config_hash: Option<String>,
    /// `authCookies` — Set-Cookie values collected across the conversation.
    cookies: HashMap<String, String>,
    /// `sessionToken` — `config-auth/session-token`, echoed as `webvpn`.
    session_token: Option<String>,
}

impl AuthState {
    fn new() -> Self {
        AuthState {
            path: "/".to_string(),
            tunnel_group: None,
            group_alias: None,
            config_hash: None,
            cookies: HashMap::new(),
            session_token: None,
        }
    }

    /// `cookieHeaderValueIncludingSessionToken:` — only the webvpn* names
    /// `supportedAuthCookieNames` lists ride the wire, plus `webvpn` itself
    /// stamped from the session token when `with_token`.
    fn cookie_header(&self, with_token: bool) -> String {
        const NAMES: [&str; 5] = [
            "webvpn",
            "webvpnlogin",
            "webvpncontext",
            "webvpnLang",
            "webvpnSharePoint",
        ];
        let mut merged = self.cookies.clone();
        if with_token {
            if let Some(t) = &self.session_token {
                if !t.is_empty() && !merged.contains_key("webvpn") {
                    merged.insert("webvpn".into(), t.clone());
                }
            }
        }
        let parts: Vec<String> = NAMES
            .iter()
            .filter_map(|n| merged.get(*n).map(|v| format!("{n}={v}")))
            .collect();
        parts.join("; ")
    }
}

/// `applyAuthInitDictionary:` — pull the `opaque` block out of config-auth.
fn apply_opaque(st: &mut AuthState, config_auth: &Node) {
    if let Some(opaque) = config_auth.first("opaque") {
        if let Some(v) = opaque.value("tunnel-group") {
            if !v.is_empty() {
                st.tunnel_group = Some(v.to_string());
            }
        }
        if let Some(v) = opaque.value("group-alias") {
            if !v.is_empty() {
                st.group_alias = Some(v.to_string());
            }
        }
        if let Some(v) = opaque.value("config-hash") {
            if !v.is_empty() {
                st.config_hash = Some(v.to_string());
            }
        }
    }
    // `updateAuthPathFromDictionary:` — `config-auth/@action` starting with
    // '/' replaces the POST path.
    if let Some(action) = config_auth.attr("action") {
        if action.starts_with('/') {
            st.path = action.to_string();
        }
    }
}

/// `updateAuthCookiesFromResponse` — Set-Cookie `name=value` pairs.
fn update_cookies(st: &mut AuthState, resp: &HttpResponse) {
    for v in resp.header_all("Set-Cookie") {
        if let Some((k, rest)) = v.split_once('=') {
            let val = rest.split(';').next().unwrap_or("");
            st.cookies
                .insert(k.trim().to_string(), val.trim().to_string());
        }
    }
}

/// `requestedAuthFieldsFromDictionary:` — `<form>` `<input name=…>` names.
fn requested_fields(config_auth: &Node) -> Vec<String> {
    let mut out = Vec::new();
    if let Some(auth) = config_auth.first("auth") {
        if let Some(form) = auth.first("form") {
            for inp in form.all("input") {
                if let Some(n) = inp.attr("name") {
                    out.push(n.to_string());
                }
            }
        }
    }
    out
}

/// `authRequestIncludesGroupSelectFromDictionary:` — the form's `select`
/// element names; `group_list` means the reply must carry `<group-select>`.
fn wants_group_select(config_auth: &Node) -> bool {
    if let Some(auth) = config_auth.first("auth") {
        if let Some(form) = auth.first("form") {
            return form
                .all("select")
                .filter_map(|s| s.attr("name"))
                .any(|n| n == "group_list");
        }
    }
    false
}

/// `generateInitXML` — verbatim layout, device-id unique-id = server.uuid.
fn init_xml(uuid: &str) -> String {
    format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<config-auth client=\"vpn\" type=\"init\" aggregate-auth-version=\"2\">\n    <version who=\"vpn\">Shadowrocket OpenConnect</version>\n    <device-id computer-name=\"iPhone\" device-type=\"iPhone\" platform-version=\"17.0\" unique-id=\"{}\"></device-id>\n</config-auth>",
        xml_escape(uuid)
    )
}

/// `generateReplyXMLForAuthFields:includeGroupSelect:` — verbatim layout and
/// emission rules (fields emitted when the set is empty or names them;
/// group-select when the form asks or the set is empty).
fn reply_xml(
    st: &AuthState,
    srv: &Server,
    fields: &[String],
    include_group_select: bool,
) -> String {
    let mut out = String::from(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<config-auth client=\"vpn\" type=\"auth-reply\" aggregate-auth-version=\"2\">\n",
    );
    out.push_str("    <version who=\"vpn\">Shadowrocket OpenConnect</version>\n");
    out.push_str(&format!(
        "    <device-id computer-name=\"iPhone\" device-type=\"iPhone\" platform-version=\"17.0\" unique-id=\"{}\"></device-id>\n",
        xml_escape(&srv.uuid)
    ));
    if st.tunnel_group.is_some() || st.group_alias.is_some() {
        out.push_str("    <opaque is-for=\"sg\">\n");
        if let Some(g) = &st.tunnel_group {
            out.push_str(&format!(
                "        <tunnel-group>{}</tunnel-group>\n",
                xml_escape(g)
            ));
        }
        if let Some(g) = &st.group_alias {
            out.push_str(&format!(
                "        <group-alias>{}</group-alias>\n",
                xml_escape(g)
            ));
        }
        if let Some(h) = &st.config_hash {
            out.push_str(&format!(
                "        <config-hash>{}</config-hash>\n",
                xml_escape(h)
            ));
        }
        out.push_str("    </opaque>\n");
    }
    out.push_str("    <auth>\n");
    let want = |n: &str| fields.is_empty() || fields.iter().any(|f| f == n);
    if !srv.user.is_empty() && want("username") {
        out.push_str(&format!(
            "        <username>{}</username>\n",
            xml_escape(&srv.user)
        ));
    }
    if !srv.password.is_empty() && want("password") {
        out.push_str(&format!(
            "        <password>{}</password>\n",
            xml_escape(&srv.password)
        ));
    }
    out.push_str("    </auth>\n");
    if include_group_select || fields.is_empty() {
        let group = if srv.path.is_empty() {
            "all"
        } else {
            srv.path.as_str()
        };
        out.push_str(&format!(
            "    <group-select>{}</group-select>\n",
            xml_escape(group)
        ));
    }
    out.push_str("</config-auth>");
    out
}

/// `sendRequestWithXML:` — verbatim header block.
fn post_request(st: &AuthState, host: &str, xml: &str) -> Vec<u8> {
    let mut head = format!(
        "POST {} HTTP/1.1\r\nHost: {}\r\nUser-Agent: AnyConnect Apple 4.10.06079\r\n",
        st.path, host
    );
    let cookie = st.cookie_header(false);
    if !cookie.is_empty() {
        head.push_str(&format!("Cookie: {cookie}\r\n"));
    }
    head.push_str(&format!(
        "X-CSTP-Version: 1\r\nX-Transcend-Version: 1\r\nX-Aggregate-Auth: 1\r\nX-AnyConnect-Platform: ios\r\nX-Cisco-No-Cache: 1\r\nContent-Length: {}\r\nContent-Type: application/xml\r\n\r\n",
        xml.len()
    ));
    let mut out = head.into_bytes();
    out.extend_from_slice(xml.as_bytes());
    out
}

/// `generateConnectRequest` — verbatim; the master secret is 48 fresh random
/// bytes, hex-lowercased (`a0123456789abcd_6`).
fn connect_request(st: &AuthState, host: &str, master_secret: &[u8; 48]) -> String {
    let mut hex = String::with_capacity(96);
    for b in master_secret {
        hex.push_str(&format!("{b:02x}"));
    }
    let mut head = format!(
        "CONNECT /CSCOSSLC/tunnel HTTP/1.1\r\nHost: {}\r\nUser-Agent: AnyConnect Apple 4.10.06079\r\n",
        host
    );
    let cookie = st.cookie_header(true);
    if !cookie.is_empty() {
        head.push_str(&format!("Cookie: {cookie}\r\n"));
    }
    head.push_str(&format!(
        "X-CSTP-Version: 1\r\nX-Transcend-Version: 1\r\nX-CSTP-Hostname: {}\r\nX-CSTP-Address-Type: IPv4\r\nX-CSTP-MTU: {}\r\nX-CSTP-Base-MTU: {}\r\nX-DTLS-Master-Secret: {}\r\nX-DTLS12-CipherSuite: ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256:AES128-GCM-SHA256\r\n\r\n",
        host, CSTP_ADVERTISED_MTU, CSTP_ADVERTISED_MTU, hex
    ));
    head
}

// ---------------------------------------------------------------------------
// The CSTP channel — `OcDevice` is the `TunDevice` over the TLS stream.
// ---------------------------------------------------------------------------

/// `sendCSTPFrameWithType:payload:` + `processCSTPBuffer` — `STF\x01`, len BE
/// at [4..6] covering the payload only, type at [6], [7] reserved zero.
fn cstp_frame(kind: u8, payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(8 + payload.len());
    out.extend_from_slice(b"STF\x01");
    out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    out.push(kind);
    out.push(0);
    out.extend_from_slice(payload);
    out
}

/// `validateIPWithBytes:length:` — IPv4 needs ihl*4 ≥ 20 and ≤ len, TCP wants
/// ihl+20, UDP ihl+8; IPv6 needs ≥40 then UDP > 47 / TCP > 59 strictly.
fn valid_ip_packet(p: &[u8]) -> bool {
    if p.is_empty() {
        return false;
    }
    match p[0] >> 4 {
        6 => {
            if p.len() < 40 {
                return false;
            }
            match p[6] {
                6 => p.len() > 59,
                17 => p.len() > 47,
                _ => true,
            }
        }
        4 => {
            if p.len() < 20 {
                return false;
            }
            let ihl = 4 * (p[0] & 0x3f) as usize;
            if ihl < 20 || ihl > p.len() {
                return false;
            }
            match p[9] {
                6 => ihl + 20 <= p.len(),
                17 => ihl + 8 <= p.len(),
                _ => true,
            }
        }
        _ => false,
    }
}

struct OcDevice {
    sock: TlsStream,
    /// Queued frame bytes — a would-blocking TLS write must not drop a frame
    /// mid-flight (the byte stream has to stay aligned), so partial writes
    /// accumulate here and flush before anything else touches the socket.
    txq: VecDeque<u8>,
    /// Frame reassembly buffer — `readBuffer` in the original.
    rxbuf: Vec<u8>,
    /// Last DATA payload handed to `recv` — owned so the &[] stays valid.
    pkt: Vec<u8>,
    /// `cstpMTU` — the server's `X-CSTP-MTU`, defaulting to the advertised.
    mtu: usize,
    keepalive_secs: u64,
    dpd_secs: u64,
    last_ka: StdInstant,
    last_dpd: StdInstant,
    dead: Option<String>,
    /// Tunnel-assigned addresses/nameservers for `Net` setup.
    addrs: Vec<(IpAddress, u8)>,
    dns: Vec<IpAddress>,
}

impl OcDevice {
    /// Full synchronous bring-up — `connect` → auth loop → CONNECT → state 5.
    fn establish(srv: &Server) -> io::Result<OcDevice> {
        let host = if srv.host.is_empty() {
            return Err(invalid("openconnect: server.host is empty"));
        } else {
            srv.host.clone()
        };
        let port = srv.port;
        // `connect:` — `connectToHost:` error → `connect error: %@`.
        let tcp = TcpStream::connect((host.as_str(), port))
            .map_err(|e| bad(format!("connect error: {e}")))?;
        tcp.set_nodelay(true).ok();
        tcp.set_read_timeout(Some(HANDSHAKE_TIMEOUT))?;
        tcp.set_write_timeout(Some(HANDSHAKE_TIMEOUT))?;

        // `tlsSettingsForTcpSocket:` → backendTlsSettings: `cert` pins the CA;
        // without one the session still needs a trust decision — ocserv
        // nodes are self-signed in practice, so `insecure` is the
        // operator's `skip-cert-verify` escape (`tls=0` semantics do not
        // exist for this backend; OC is always TLS).
        let sni = if srv.sni.is_empty() {
            host.clone()
        } else {
            srv.sni.clone()
        };
        let roots = if srv.cert.is_empty() {
            // No pin configured: refuse rather than silently trust nothing.
            // rustls with an empty RootCertStore rejects everything, which is
            // the honest analogue of the binary's default verify path.
            rustls::RootCertStore::empty()
        } else {
            tls::pinned_roots(&srv.cert)?
        };
        let mut tls = tls::connect_resolved(
            tcp,
            &sni,
            &host,
            Arc::new(roots),
            &[],
            srv.allow_insecure,
            &srv.fragment_cfg(),
            srv.pin_sha256(),
        )?;

        let mut st = AuthState::new();
        // `generateInitXML` → POST → auth-request loop.
        let mut xml = init_xml(&srv.uuid);
        let mut rounds = 0usize;
        loop {
            rounds += 1;
            if rounds > 8 {
                return Err(bad("openconnect: auth never completed"));
            }
            tls.write_all(&post_request(&st, &host, &xml))?;
            tls.flush()?;
            let resp = read_http(&mut tls)?;
            update_cookies(&mut st, &resp);
            if resp.status != 200 {
                // `completedAuthResponseDictionary` → `http error: %ld`.
                return Err(bad(format!("http error: {}", resp.status)));
            }
            let doc =
                parse_xml(&resp.body).ok_or_else(|| bad("openconnect: unparseable config-auth"))?;
            let config_auth = if doc.name == "config-auth" {
                doc
            } else {
                return Err(bad("openconnect: response is not config-auth"));
            };
            let ty = config_auth.attr("type").unwrap_or("");
            if ty == "auth-request" {
                apply_opaque(&mut st, &config_auth);
                let fields = requested_fields(&config_auth);
                let gs = wants_group_select(&config_auth);
                xml = reply_xml(&st, srv, &fields, gs);
                continue;
            }
            // type "complete" (or empty): session-token + cookies → CONNECT.
            if let Some(t) = config_auth.value("session-token") {
                st.session_token = Some(t.to_string());
            }
            if st.session_token.is_none() && st.cookie_header(false).is_empty() {
                return Err(bad("failed to parse session token"));
            }
            break;
        }

        // `generateConnectRequest` — 48-byte master secret, hex.
        let mut master = [0u8; 48];
        getrandom::fill(&mut master).map_err(|e| invalid(format!("openconnect: rng: {e}")))?;
        tls.write_all(connect_request(&st, &host, &master).as_bytes())?;
        tls.flush()?;
        let (resp, tail) = read_connect_response(&mut tls)?;
        if resp.status != 200 {
            // `handleTunnelData:` — `failed to parse tunnel config or
            // non-200 status: %ld`.
            return Err(bad(format!(
                "failed to parse tunnel config or non-200 status: {}",
                resp.status
            )));
        }
        // `applyTunnelConfigurationFromResponse` — the subset the stack needs.
        let mut addrs: Vec<(IpAddress, u8)> = Vec::new();
        for v in resp.header_all("X-CSTP-Address") {
            if let Ok(ip) = v.parse::<IpAddr>() {
                let plen = if ip.is_ipv4() { 32 } else { 128 };
                addrs.push((IpAddress::from(ip), plen));
            }
        }
        for v in resp.header_all("X-CSTP-Address-IP6") {
            if let Ok(ip) = v.parse::<IpAddr>() {
                if !addrs.iter().any(|(a, _)| *a == IpAddress::from(ip)) {
                    addrs.push((IpAddress::from(ip), 128));
                }
            }
        }
        let mut dns: Vec<IpAddress> = Vec::new();
        for name in ["X-CSTP-DNS", "X-CSTP-DNS-IP6"] {
            for v in resp.header_all(name) {
                if let Ok(ip) = v.parse::<IpAddr>() {
                    dns.push(IpAddress::from(ip));
                }
            }
        }
        let mut mtu = CSTP_ADVERTISED_MTU;
        if let Some(v) = resp.header("X-CSTP-MTU") {
            if let Ok(m) = v.parse::<usize>() {
                mtu = m;
            }
        }
        let mut ka = DEFAULT_KEEPALIVE;
        let mut dpd = DEFAULT_DPD;
        if let Some(v) = resp.header("X-CSTP-Keepalive") {
            if let Ok(n) = v.parse() {
                ka = n;
            }
        }
        if let Some(v) = resp.header("X-CSTP-DPD") {
            if let Ok(n) = v.parse() {
                dpd = n;
            }
        }
        tls.set_nonblocking(true)?;
        Ok(OcDevice {
            sock: tls,
            rxbuf: tail,
            txq: VecDeque::new(),
            pkt: Vec::new(),
            mtu,
            keepalive_secs: ka,
            dpd_secs: dpd,
            last_ka: StdInstant::now(),
            last_dpd: StdInstant::now(),
            dead: None,
            addrs,
            dns,
        })
    }

    /// `setupTimer` — keepalive (type 7) + DPD-REQ (type 3) cadences, driven
    /// from the pump instead of dispatch timers.
    fn tick_timers(&mut self) {
        let now = StdInstant::now();
        if self.keepalive_secs > 0
            && now.duration_since(self.last_ka).as_secs() >= self.keepalive_secs
        {
            self.last_ka = now;
            self.txq.extend(cstp_frame(7, &[]));
        }
        if self.dpd_secs > 0 && now.duration_since(self.last_dpd).as_secs() >= self.dpd_secs {
            self.last_dpd = now;
            self.txq.extend(cstp_frame(3, &[]));
        }
    }

    /// Push queued bytes until the socket would block — ordering is what
    /// matters: a frame is either fully on the wire or fully in `txq`.
    fn flush_tx(&mut self) -> io::Result<()> {
        while !self.txq.is_empty() {
            match self.sock.write(self.txq.make_contiguous()) {
                Ok(0) => break,
                Ok(n) => drop(self.txq.drain(..n)),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => return Err(e),
            }
        }
        Ok(())
    }

    fn queue_frame(&mut self, kind: u8, payload: &[u8]) {
        self.txq.extend(cstp_frame(kind, payload));
    }

    fn sock_socket(&self) -> Socket {
        self.sock.poll_socket().expect("tls stream socket")
    }

    /// Device errors are fatal to the channel — record the cause so waiters
    /// can report the real reason instead of a bare `BrokenPipe`.
    fn fail(&mut self, e: io::Error) -> io::Error {
        if e.kind() != io::ErrorKind::WouldBlock && self.dead.is_none() {
            self.dead = Some(e.to_string());
        }
        e
    }
}

impl TunDevice for OcDevice {
    fn name(&self) -> &str {
        "openconnect"
    }

    fn recv(&mut self) -> io::Result<&[u8]> {
        // `processCSTPBuffer` — scan frames out of rxbuf until a DATA packet
        // is complete; DPD-REQ is answered inline, DISCONNECT kills the
        // device, unknown types are skipped (the binary logs and continues).
        self.tick_timers();
        if let Err(e) = self.flush_tx() {
            return Err(self.fail(e));
        }
        loop {
            while self.rxbuf.len() >= 8 {
                if &self.rxbuf[..4] != b"STF\x01" {
                    return Err(self.fail(bad("invalid CSTP header")));
                }
                let len = u16::from_be_bytes([self.rxbuf[4], self.rxbuf[5]]) as usize;
                let kind = self.rxbuf[6];
                if self.rxbuf.len() < 8 + len {
                    break;
                }
                let payload: Vec<u8> = self.rxbuf[8..8 + len].to_vec();
                self.rxbuf.drain(..8 + len);
                match kind {
                    0 => {
                        if !valid_ip_packet(&payload) {
                            return Err(self.fail(bad("invalid DATA packet size")));
                        }
                        self.pkt = payload;
                        return Ok(&self.pkt);
                    }
                    3 => {
                        // DPD-REQ → DPD-RESP.
                        self.queue_frame(4, &[]);
                    }
                    5 => return Err(self.fail(dead_err("received disconnect"))),
                    _ => {}
                }
            }
            let mut tmp = [0u8; 65536];
            match self.sock.read(&mut tmp) {
                Ok(0) => return Err(self.fail(dead_err("receive eof or disconnect"))),
                Ok(n) => self.rxbuf.extend_from_slice(&tmp[..n]),
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Err(would_block()),
                Err(e) => return Err(self.fail(e)),
            }
        }
    }

    fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
        self.tick_timers();
        // `sendRawPacket:` → type-0 CSTP when the DTLS channel is absent.
        self.queue_frame(0, pkt);
        match self.flush_tx() {
            Ok(()) => Ok(()),
            Err(e) => Err(self.fail(e)),
        }
    }

    #[cfg(windows)]
    fn read_event(&self) -> Option<std::os::windows::io::RawHandle> {
        None
    }
}

fn dead_err(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::BrokenPipe, msg.into())
}

// ---------------------------------------------------------------------------
// Backend — the shared tunnel + smoltcp stack, same shape as WireGuard.
// ---------------------------------------------------------------------------

struct Inner {
    net: Net<OcDevice>,
}

impl Inner {
    fn new(dev: OcDevice) -> io::Result<Inner> {
        let addrs = if dev.addrs.is_empty() {
            // Servers that omit X-CSTP-Address get a link-local placeholder —
            // the binary leaves the interface unnumbered too; smoltcp needs
            // *something* to source packets, and any_ip accepts the replies.
            vec![(
                IpAddress::from(std::net::Ipv4Addr::new(10, 200, 200, 200)),
                32,
            )]
        } else {
            dev.addrs.clone()
        };
        let mtu = dev.mtu;
        let mut net = Net::with_addrs(dev, &addrs, mtu);
        // The tunnel's own address doubles as the default gateway — packets
        // for anything else must go out the link regardless.
        if let Some((IpAddress::Ipv4(a), _)) = addrs.first() {
            let o = a.octets();
            net.add_default_route(smoltcp::wire::Ipv4Address::new(o[0], o[1], o[2], o[3]));
        }
        Ok(Inner { net })
    }

    fn pump(&mut self) {
        self.net.dev_mut().tick_timers();
        while self.net.poll() {}
    }

    fn alloc_port(&mut self) -> u16 {
        // Same ephemeral carve-out as wireguard — deterministic seed keeps
        // traces comparable.
        static PORT: std::sync::atomic::AtomicU16 = std::sync::atomic::AtomicU16::new(49152);
        PORT.fetch_add(1, Ordering::Relaxed).max(49152) % 65000 + 1535
    }

    fn resolve(&mut self, host: &str) -> io::Result<IpAddr> {
        if let Ok(ip) = host.parse::<IpAddr>() {
            return Ok(ip);
        }
        let servers = self.net.dev_mut().dns.clone();
        if servers.is_empty() {
            return Err(invalid(format!(
                "openconnect: {host} needs resolution but the server declares no dns"
            )));
        }
        let sh = self.net.dns_open(&servers);
        let qh = self
            .net
            .dns_query(sh, host)
            .map_err(|_| invalid(format!("openconnect: dns query rejected for {host}")))?;
        let deadline = StdInstant::now() + DNS_TIMEOUT;
        let out = loop {
            self.pump();
            match self.net.dns(sh).get_query_result(qh) {
                Ok(addrs) => break addrs.first().map(|a| (*a).into()),
                Err(smoltcp::socket::dns::GetQueryResultError::Pending) => {
                    if StdInstant::now() >= deadline {
                        break None;
                    }
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(_) => break None,
            }
        };
        self.net.remove(sh);
        out.ok_or_else(|| invalid(format!("openconnect: dns failed for {host}")))
    }
}

pub struct OpenConnectBackend {
    srv: Server,
    inner: Mutex<Option<Arc<Mutex<Inner>>>>,
}

impl OpenConnectBackend {
    fn session(&self) -> io::Result<Arc<Mutex<Inner>>> {
        let mut slot = self.inner.lock().expect("openconnect session slot");
        if let Some(inner) = slot.as_ref() {
            if inner
                .lock()
                .expect("openconnect inner")
                .net
                .dev_mut()
                .dead
                .is_none()
            {
                return Ok(inner.clone());
            }
            *slot = None;
        }
        let dev = OcDevice::establish(&self.srv)?;
        let inner = Arc::new(Mutex::new(Inner::new(dev)?));
        *slot = Some(inner.clone());
        Ok(inner)
    }

    fn wait_connected(inner: &Arc<Mutex<Inner>>, handle: SocketHandle) -> io::Result<()> {
        let deadline = StdInstant::now() + CONNECT_TIMEOUT;
        loop {
            {
                let mut g = inner.lock().expect("openconnect inner");
                g.pump();
                let dead = g.net.dev_mut().dead.clone();
                let s = g.net.tcp(handle);
                //  is already true in SynSent — wait until the
                // socket can actually carry data (Established+).
                if s.may_send() && s.may_recv() {
                    return Ok(());
                }
                if let Some(d) = dead {
                    return Err(bad(d));
                }
                if !s.is_active() && !s.is_listening() && !s.is_open() {
                    return Err(bad("openconnect: connect refused"));
                }
            }
            if StdInstant::now() > deadline {
                return Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "openconnect: connect timeout",
                ));
            }
            std::thread::sleep(Duration::from_millis(4));
        }
    }
}

impl Backend for OpenConnectBackend {
    fn name(&self) -> &str {
        "OpenConnect"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| invalid(format!("openconnect: bad target {target:?}")))?;
        let port: u16 = port.parse().map_err(|_| invalid("openconnect: bad port"))?;
        let inner = self.session()?;
        let (handle, dst) = {
            let mut g = inner.lock().expect("openconnect inner");
            let ip = g.resolve(host)?;
            let local = g.alloc_port();
            let dst = SocketAddr::new(ip, port);
            let handle = g.net.connect(local, dst);
            (handle, dst)
        };
        Self::wait_connected(&inner, handle)?;
        Ok(Box::new(OcStream {
            inner,
            handle,
            dst,
            wants_write: AtomicBool::new(false),
        }))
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
    ) -> io::Result<Box<dyn Datagrams>> {
        let inner = self.session()?;
        let (handle, dst) = {
            let mut g = inner.lock().expect("openconnect inner");
            let ip = g.resolve(host)?;
            let local = g.alloc_port();
            let handle = g.net.udp_bind(local);
            (handle, IpEndpoint::new(IpAddress::from(ip), port))
        };
        inner.lock().expect("openconnect inner").pump();
        Ok(Box::new(OcUdp { inner, handle, dst }))
    }
}

struct OcStream {
    inner: Arc<Mutex<Inner>>,
    handle: SocketHandle,
    dst: SocketAddr,
    wants_write: AtomicBool,
}

impl OcStream {
    fn inner(&self) -> MutexGuard<'_, Inner> {
        self.inner.lock().expect("openconnect inner")
    }
}

impl Read for OcStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner();
        g.pump();
        if let Some(d) = g.net.dev_mut().dead.clone() {
            return Err(bad(d));
        }
        let s = g.net.tcp(self.handle);
        if !s.may_recv() {
            return Ok(0);
        }
        match s.recv_slice(buf) {
            Ok(0) => Err(would_block()),
            Ok(n) => Ok(n),
            Err(_) if !s.is_open() => Ok(0),
            Err(_) => Err(would_block()),
        }
    }
}

impl Write for OcStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut g = self.inner();
        g.pump();
        if let Some(d) = g.net.dev_mut().dead.clone() {
            return Err(bad(d));
        }
        let s = g.net.tcp(self.handle);
        if !s.may_send() {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "openconnect: flow closed",
            ));
        }
        let n = s.send_slice(buf).unwrap_or(0);
        self.wants_write.store(n < buf.len(), Ordering::Relaxed);
        if n == 0 && !buf.is_empty() {
            return Err(would_block());
        }
        g.pump();
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut g = self.inner();
        g.pump();
        Ok(())
    }
}

impl Stream for OcStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(invalid("openconnect: streams cannot be duplicated"))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        let mut g = self.inner();
        g.net.tcp(self.handle).close();
        g.pump();
        Ok(())
    }
    fn set_nonblocking(&self, _on: bool) -> io::Result<()> {
        Ok(())
    }
    fn shareable_across_threads(&self) -> bool {
        false
    }
    fn poll_socket(&self) -> Option<Socket> {
        let mut g = self.inner();
        Some(g.net.dev_mut().sock_socket())
    }
    fn wants_write(&self) -> bool {
        self.wants_write.load(Ordering::Relaxed)
    }
}

impl Drop for OcStream {
    fn drop(&mut self) {
        let mut g = self.inner();
        g.net.tcp(self.handle).abort();
        g.net.remove(self.handle);
        g.pump();
    }
}

struct OcUdp {
    inner: Arc<Mutex<Inner>>,
    handle: SocketHandle,
    dst: IpEndpoint,
}

impl Datagrams for OcUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut g = self.inner.lock().expect("openconnect inner");
        g.pump();
        let s = g.net.udp(self.handle);
        s.send_slice(data, UdpMetadata::from(self.dst))
            .map_err(|_| invalid("openconnect: udp send rejected"))?;
        g.pump();
        Ok(())
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut g = self.inner.lock().expect("openconnect inner");
        g.pump();
        let s = g.net.udp(self.handle);
        loop {
            // The binary's IP-pipe semantics: whatever the tunnel hands us
            // is delivered — no endpoint filter (a masquerading peer rewrites
            // the source anyway, e.g. ocserv's replies arrive from the tun
            // gateway address).
            match s.recv_slice(buf) {
                Ok((n, _meta)) => return Ok(n),
                Err(_) => return Err(would_block()),
            }
        }
    }

    fn poll_socket(&self) -> Option<Socket> {
        let mut g = self.inner.lock().expect("openconnect inner");
        Some(g.net.dev_mut().sock_socket())
    }
}

impl Drop for OcUdp {
    fn drop(&mut self) {
        let mut g = self.inner.lock().expect("openconnect inner");
        g.net.remove(self.handle);
        g.pump();
    }
}

/// `DLWOpenConnectBackend`'s registry builder — the backend itself stores
/// host/port and the socket does everything (`backendHandshake` returns YES).
pub fn new(s: &Server) -> Result<Box<dyn Backend>, String> {
    if s.host.is_empty() || s.port == 0 {
        return Err("openconnect: server needs host:port".into());
    }
    Ok(Box::new(OpenConnectBackend {
        srv: s.clone(),
        inner: Mutex::new(None),
    }))
}

#[cfg(test)]
mod tests;
