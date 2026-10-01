//! HTTP handshake -> a `Request`: CONNECT answers 200 once the node
//! connects; a plain request (`method != 5` upstream) is looked up on its
//! target and the raw head rides to the node as the pending payload —
//! `tcp_sniff::rewrite_head` applies the `rewriteRequestWithHost:path:hop:`
//! edits after the rule consult.

use super::{Request, ShareAuth};
use crate::io_util::Conn;
use std::io::Write;

/// Cap on the request line plus header block. A client that never sends the
/// blank line would otherwise grow the read queue without bound.
const MAX_HEAD: usize = 64 * 1024;

/// `rejectProxyShareAuthentication`'s reply, verbatim: the 407 the client
/// sees when the share credentials are missing or wrong.
const PROXY_AUTH_REQUIRED: &[u8] = b"HTTP/1.1 407 Proxy Authentication Required\r\nProxy-Authenticate: Basic realm=\"WWW-Authenticate\"\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n";

pub fn handshake(c: &mut Conn, auth: Option<&ShareAuth>) -> Result<Request, String> {
    let req = c.read_line_bounded(MAX_HEAD).map_err(|e| e.to_string())?;
    let text = String::from_utf8_lossy(&req).to_string();
    let mut parts = text.split_whitespace();
    let method = parts.next().unwrap_or("").to_string();
    let target = parts.next().unwrap_or("").to_string();
    // Drain headers up to the blank line; Conn keeps the body queued. The
    // head accumulates verbatim — the `rewriteRequestWithHost:path:hop:`
    // pass runs after the rule consult, not here.
    let mut head = req.clone();
    let mut host_header: Option<Vec<u8>> = None;
    let mut proxy_authorization: Option<Vec<u8>> = None;
    let mut meta = super::HttpMeta {
        url: target.clone(),
        method_get_or_head: method.eq_ignore_ascii_case("GET")
            || method.eq_ignore_ascii_case("HEAD"),
        ..Default::default()
    };
    let mut complete = false;
    loop {
        let h = c.read_line_bounded(MAX_HEAD).map_err(|e| e.to_string())?;
        head.extend_from_slice(&h);
        if head.len() > MAX_HEAD {
            return Err("CONNECT header exceeds the 64 KiB bound".into());
        }
        if h == b"\r\n" || h == b"\n" {
            complete = true;
            break;
        }
        if h.is_empty() {
            // EOF mid-head — `parseData:` consuming less than offered is a
            // disconnect, not a dial.
            break;
        }
        let line = h.strip_suffix(b"\r\n").unwrap_or(&h);
        let line = line.strip_suffix(b"\n").unwrap_or(line);
        if let Some(colon) = line.iter().position(|&x| x == b':') {
            let name = &line[..colon];
            let value = &line[colon + 1..];
            if name.eq_ignore_ascii_case(b"proxy-authorization") {
                proxy_authorization = Some(value.to_vec());
            } else if name.eq_ignore_ascii_case(b"host") {
                host_header = Some(value.to_vec());
            } else if name.eq_ignore_ascii_case(b"user-agent") {
                meta.user_agent = Some(String::from_utf8_lossy(trim_ascii(value)).into_owned());
            } else if name.eq_ignore_ascii_case(b"x-surge-policy") {
                meta.policy = Some(String::from_utf8_lossy(trim_ascii(value)).into_owned());
            }
        }
    }
    if !complete {
        return Err("incomplete head".into());
    }
    // `validateHTTPProxyShareAuthentication` — checked once the head is
    // complete, before the method is dispatched; a failure is the 407 then
    // the close (tag -18).
    if let Some(a) = auth {
        if !a.http_valid(proxy_authorization.as_deref()) {
            let _ = c.write_all(PROXY_AUTH_REQUIRED);
            return Err("proxy share authentication required".into());
        }
    }
    if method.eq_ignore_ascii_case("CONNECT") {
        return Ok(Request::http(meta));
    }
    // `method != 5`: a plain request. The lookup target is the authority
    // the absolute URI or the `Host` header names; an empty host
    // disconnects (`parseHTTPOpenData` LABEL_12).
    let Some(target) = forward_target(&target, host_header.as_deref()) else {
        return Err("no host for a forwarded request".into());
    };
    Ok(Request::http_forward(target, head, meta))
}

/// `parsePipelineRequestWithData:`'s head side — re-parse a pipelined
/// request head (already buffered verbatim) the same way `handshake`
/// reads one: method + request-target, the metadata-capture headers, and
/// the resolved `host:port`. `None` on a head that isn't a request.
pub(crate) fn parse_forward_head(head: &[u8]) -> Option<(String, super::HttpMeta)> {
    let end = head.windows(2).position(|w| w == b"\r\n")?;
    let text = String::from_utf8_lossy(&head[..end]);
    let mut parts = text.split_whitespace();
    let method = parts.next().unwrap_or("");
    if method.is_empty() || method.eq_ignore_ascii_case("CONNECT") {
        // A CONNECT mid-stream is not a forward head (`method != 5` arm).
        return None;
    }
    let target = parts.next().unwrap_or("");
    let mut meta = super::HttpMeta {
        url: target.to_string(),
        method_get_or_head: method.eq_ignore_ascii_case("GET")
            || method.eq_ignore_ascii_case("HEAD"),
        ..Default::default()
    };
    let mut host_header: Option<Vec<u8>> = None;
    let mut pos = end + 2;
    while pos < head.len() {
        let line_end = head[pos..]
            .iter()
            .position(|&c| c == b'\n')
            .map(|i| pos + i + 1)
            .unwrap_or(head.len());
        let line = head[pos..line_end]
            .strip_suffix(b"\r\n")
            .unwrap_or(&head[pos..line_end]);
        let line = line.strip_suffix(b"\n").unwrap_or(line);
        if line.is_empty() {
            break;
        }
        if let Some(colon) = line.iter().position(|&x| x == b':') {
            let name = &line[..colon];
            let value = &line[colon + 1..];
            if name.eq_ignore_ascii_case(b"host") {
                host_header = Some(value.to_vec());
            } else if name.eq_ignore_ascii_case(b"user-agent") {
                meta.user_agent = Some(String::from_utf8_lossy(trim_ascii(value)).into_owned());
            } else if name.eq_ignore_ascii_case(b"x-surge-policy") {
                meta.policy = Some(String::from_utf8_lossy(trim_ascii(value)).into_owned());
            }
        }
        pos = line_end;
    }
    Some((forward_target(target, host_header.as_deref())?, meta))
}

/// `splitNetLocation:host:port:` over the authority an `http://` URI or a
/// `Host` header carries — `host:port`, with 80 when the port is absent or
/// out of `intValue`'s accepted range.
fn forward_target(target: &str, host_header: Option<&[u8]>) -> Option<String> {
    let authority: &[u8] = if target.len() >= 7 && target[..7].eq_ignore_ascii_case("http://") {
        let rest = &target.as_bytes()[7..];
        let end = rest.iter().position(|&x| x == b'/').unwrap_or(rest.len());
        &rest[..end]
    } else {
        host_header?
    };
    let authority = trim_ascii(authority);
    if authority.is_empty() {
        return None;
    }
    let (host, port) = split_authority(authority);
    if host.is_empty() {
        return None;
    }
    Some(format!(
        "{}:{}",
        String::from_utf8_lossy(&host),
        port.unwrap_or(80)
    ))
}

/// `[v6]:port` / `host:port` / a bare name. A port tail is parsed with
/// `intValue` semantics (leading digits) and kept only in 1..=0xFFFE,
/// matching the binary's `v21 - 1 <= 0xFFFFD` bound.
fn split_authority(auth: &[u8]) -> (Vec<u8>, Option<u16>) {
    if auth.starts_with(b"[") {
        if let Some(close) = auth.iter().position(|&x| x == b']') {
            let host = auth[1..close].to_vec();
            if auth.get(close + 1) == Some(&b':') {
                return (host, int_value(&auth[close + 2..]));
            }
            return (host, None);
        }
    }
    let colons = auth.iter().filter(|&&x| x == b':').count();
    if colons == 1 {
        let c = auth.iter().position(|&x| x == b':').unwrap_or(0);
        (auth[..c].to_vec(), int_value(&auth[c + 1..]))
    } else {
        // No colon, or several without brackets: the whole thing is the
        // host (`splitNetLocation`'s >1-colon arm keeps the port unset).
        (auth.to_vec(), None)
    }
}

/// `intValue` — the leading sign-and-digits run.
fn int_value(b: &[u8]) -> Option<u16> {
    let s = std::str::from_utf8(b).ok()?;
    let s = s.trim_start();
    let digits: String = s.chars().take_while(|c| c.is_ascii_digit()).collect();
    let v: u32 = digits.parse().ok()?;
    (1..=0xFFFE).contains(&v).then_some(v as u16)
}

fn trim_ascii(b: &[u8]) -> &[u8] {
    let start = b
        .iter()
        .position(|&x| !x.is_ascii_whitespace())
        .unwrap_or(b.len());
    let end = b
        .iter()
        .rposition(|&x| !x.is_ascii_whitespace())
        .map_or(start, |x| x + 1);
    &b[start.min(b.len())..end.max(start.min(b.len()))]
}
