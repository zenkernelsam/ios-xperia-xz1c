//! HTTP CONNECT handshake -> a `Request` (minimal; plain proxying out of
//! scope). The 200 answer waits for the dial, like the SOCKS5 success reply:
//! the client should learn the node's answer, not ours.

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
    // Drain headers up to the blank line; Conn keeps the body queued.
    let mut head = req.len();
    let mut proxy_authorization: Option<Vec<u8>> = None;
    loop {
        let h = c.read_line_bounded(MAX_HEAD).map_err(|e| e.to_string())?;
        head += h.len();
        if head > MAX_HEAD {
            return Err("CONNECT header exceeds the 64 KiB bound".into());
        }
        if h == b"\r\n" || h == b"\n" || h.is_empty() {
            break;
        }
        // The `proxyAuthorization` property: the field value, terminator
        // stripped; `proxyShareAuthorizationIsValid` trims whitespace itself.
        let line = h.strip_suffix(b"\r\n").unwrap_or(&h);
        let line = line.strip_suffix(b"\n").unwrap_or(line);
        if let Some(colon) = line.iter().position(|&x| x == b':') {
            if line[..colon].eq_ignore_ascii_case(b"proxy-authorization") {
                proxy_authorization = Some(line[colon + 1..].to_vec());
            }
        }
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
        Ok(Request::http(target))
    } else {
        Err(format!("only CONNECT supported, got {method}"))
    }
}
