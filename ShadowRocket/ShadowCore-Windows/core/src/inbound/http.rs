//! HTTP handshake -> a `Request`: CONNECT answers 200 once the node
//! connects; a plain request (`method != 5` upstream) is looked up on its
//! target and the head rides to the node as the pending payload —
//! rewritten by `rewrite_forward_head` the way the original's
//! `rewriteRequestWithHost:path:hop:` arm cuts it.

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
    // head accumulates verbatim - a forwarded request re-sends it as-is.
    let mut head = req.clone();
    let mut host_header: Option<Vec<u8>> = None;
    let mut proxy_authorization: Option<Vec<u8>> = None;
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
            if name.eq_ignore_ascii_case(b"proxy-authorization") {
                proxy_authorization = Some(line[colon + 1..].to_vec());
            } else if name.eq_ignore_ascii_case(b"host") {
                host_header = Some(line[colon + 1..].to_vec());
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
        return Ok(Request::http(target));
    }
    // `method != 5`: a plain request. The lookup target is the authority
    // the absolute URI or the `Host` header names; an empty host
    // disconnects (`parseHTTPOpenData` LABEL_12).
    let Some(target) = forward_target(&target, host_header.as_deref()) else {
        return Err("no host for a forwarded request".into());
    };
    rewrite_forward_head(&mut head);
    Ok(Request::http_forward(target, head))
}

/// `lookupWithPendingData:result:`'s `flags & 0x1800` arm — the pending
/// head does not go out untouched: `rewriteRequestWithHost:path:hop:`
/// (nil host/nil path, hop = `hasHopRequest`) re-parses it with llhttp
/// and applies the range edits the callbacks collect. With both nil the
/// implicit mods are the whole story:
///   * an absolute-form target is cut to origin-form — the
///     `scheme://authority` prefix is dropped, an authority with no path
///     becomes `/`;
///   * the hop lines `connection`, `keep-alive`, `te`, `trailers` (the
///     plural only — the binary's match is 8 chars), and `upgrade` are
///     deleted whole-line; `trailer`, `transfer-encoding`, `proxy-*`,
///     `x-surge-*` and every other header are forwarded as sent;
///   * on an upgrade request the connection/upgrade deletions carry
///     `preserveForUpgrade` and stay.
/// The pass runs only when the request declared hop semantics —
/// `fparser.flags & 0x1405`, i.e. a `Connection: keep-alive` or
/// `upgrade` token — and an origin-form target or an RTSP version sets
/// `skip` and short-circuits it.
fn rewrite_forward_head(head: &mut Vec<u8>) {
    let Some(nl) = head.iter().position(|&b| b == b'\n') else {
        return;
    };
    let first_end = if nl > 0 && head[nl - 1] == b'\r' {
        nl - 1
    } else {
        nl
    };
    let first = &head[..first_end];
    let Some(sp1) = first.iter().position(|&b| b == b' ') else {
        return;
    };
    let Some(sp2) = first[sp1 + 1..].iter().position(|&b| b == b' ') else {
        return;
    };
    let target_start = sp1 + 1;
    let target_end = target_start + sp2;
    let version = &first[target_end + 1..];
    if version.starts_with(b"RTSP") || head[target_start] == b'/' {
        return; // `skip` — the head goes out untouched
    }
    // `hasHopRequest` — the llhttp flags that can be set by client bytes
    // are F_CONNECTION_KEEP_ALIVE and F_CONNECTION_UPGRADE.
    let mut hop = false;
    let mut conn_upgrade = false;
    let mut upgrade_hdr = false;
    let mut deletes: Vec<(usize, usize)> = Vec::new();
    let mut pos = nl + 1;
    while pos < head.len() {
        let le = head[pos..]
            .iter()
            .position(|&b| b == b'\n')
            .map(|i| pos + i + 1)
            .unwrap_or(head.len());
        let mut content = &head[pos..le];
        if content.ends_with(b"\r\n") {
            content = &content[..content.len() - 2];
        } else if content.ends_with(b"\n") {
            content = &content[..content.len() - 1];
        }
        if content.is_empty() {
            break;
        }
        if let Some(colon) = content.iter().position(|&b| b == b':') {
            let name = &content[..colon];
            if name.eq_ignore_ascii_case(b"connection") {
                deletes.push((pos, le));
                for tok in content[colon + 1..].split(|&b| b == b',') {
                    let tok = trim_ascii(tok);
                    if tok.eq_ignore_ascii_case(b"keep-alive") {
                        hop = true;
                    } else if tok.eq_ignore_ascii_case(b"upgrade") {
                        hop = true;
                        conn_upgrade = true;
                    }
                }
            } else if name.eq_ignore_ascii_case(b"keep-alive")
                || name.eq_ignore_ascii_case(b"te")
                || name.eq_ignore_ascii_case(b"trailers")
            {
                deletes.push((pos, le));
            } else if name.eq_ignore_ascii_case(b"upgrade") {
                upgrade_hdr = true;
                deletes.push((pos, le));
            }
        }
        pos = le;
    }
    if !hop {
        return;
    }
    // `preserveForUpgrade` — an upgrade request keeps its Connection and
    // Upgrade lines; every other deletion still applies.
    if conn_upgrade && upgrade_hdr {
        deletes.retain(|&(s, _)| {
            let line = &head[s..];
            let name_end = line.iter().position(|&b| b == b':').unwrap_or(0);
            !line[..name_end].eq_ignore_ascii_case(b"connection")
                && !line[..name_end].eq_ignore_ascii_case(b"upgrade")
        });
    }
    // `on_url` — absolute-form is cut to origin-form: drop
    // `scheme://authority`, keep everything from the path; an authority
    // with no path becomes `/`. A target with no scheme is left alone.
    let target = &head[target_start..target_end];
    let new_target: Vec<u8> = match target.windows(3).position(|w| w == b"://") {
        Some(sep) => {
            let after = &target[sep + 3..];
            match after.iter().position(|&b| b == b'/') {
                Some(i) => after[i..].to_vec(),
                None => b"/".to_vec(),
            }
        }
        None => target.to_vec(),
    };
    let mut out = Vec::with_capacity(head.len() + new_target.len());
    out.extend_from_slice(&head[..target_start]);
    out.extend_from_slice(&new_target);
    out.extend_from_slice(&head[target_end..nl + 1]);
    let mut pos = nl + 1;
    let mut di = 0;
    while pos < head.len() {
        if di < deletes.len() && deletes[di].0 == pos {
            pos = deletes[di].1;
            di += 1;
            continue;
        }
        let le = head[pos..]
            .iter()
            .position(|&b| b == b'\n')
            .map(|i| pos + i + 1)
            .unwrap_or(head.len());
        out.extend_from_slice(&head[pos..le]);
        pos = le;
    }
    *head = out;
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
