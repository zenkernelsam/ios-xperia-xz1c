//! HTTP-mask transport for the Sudoku backend, cloned from the binary's
//! `wa_sudoku_httpmask_*` helpers and `DLWSudokuBackend`'s wrap/unwrap glue.
//!
//! Modes: 0=legacy (POST header once, then raw payload), 1=ws (WebSocket
//! upgrade then binary frames), 2/3/4 = split transports the binary rejects.

use crate::ssr::{base64_encode, rand_bytes};
use hmac::digest::KeyInit;
use hmac::{Hmac, Mac};
use sha1::Sha1;
use sha2::{Digest, Sha256};

const B64URL: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
/// `wa_sudoku_httpmask_websocket_write_frame`/`read_frame_view` ceiling.
pub const WS_MAX_PAYLOAD: usize = 0x400000;
/// `wa_sudoku_httpmask_response_header_read` header cap.
pub const HDR_CAP: usize = 0x4000;

/// `wa_sudoku_httpmask_mode_parse`: trim + case-insensitive match; empty →
/// legacy. `None` when the string names no mode.
pub fn mode_parse(s: &str) -> Option<u8> {
    let t = s.trim_matches(|c: char| matches!(c, '\t' | '\n' | '\x0b' | '\x0c' | '\r' | ' '));
    if t.is_empty() || t.eq_ignore_ascii_case("legacy") {
        Some(0)
    } else if t.eq_ignore_ascii_case("ws") || t.eq_ignore_ascii_case("websocket") {
        Some(1)
    } else if t.eq_ignore_ascii_case("stream") {
        Some(2)
    } else if t.eq_ignore_ascii_case("poll") {
        Some(3)
    } else if t.eq_ignore_ascii_case("auto") {
        Some(4)
    } else {
        None
    }
}

/// `wa_sudoku_httpmask_mode_name`.
pub fn mode_name(mode: u8) -> &'static str {
    ["legacy", "ws", "stream", "poll", "auto"]
        .get(mode as usize)
        .copied()
        .unwrap_or("legacy")
}

/// `wa_sudoku_httpmask_mode_uses_split_transport` — modes the binary does not
/// carry on this socket path.
pub fn mode_uses_split_transport(mode: u8) -> bool {
    mode == 4 || (mode & !1) == 2
}

/// `wa_sudoku_httpmask_normalize_path_root`: strip leading/trailing `/`;
/// remaining chars must be `[0-9A-Za-z_-]`. Result is `"/stem"` or `""`.
pub fn normalize_path_root(s: &str) -> Option<String> {
    let t = s.trim_matches(|c: char| matches!(c, '\t' | '\n' | '\x0b' | '\x0c' | '\r' | ' '));
    let stem = t.trim_matches('/');
    if stem.is_empty() {
        return Some(String::new());
    }
    if !stem
        .bytes()
        .all(|b| b.is_ascii_alphanumeric() || b == b'_' || b == b'-')
    {
        return None;
    }
    Some(format!("/{stem}"))
}

/// `wa_sudoku_httpmask_host_header(host, port, tls)`: bracket bare
/// colon-hosts, append `:port` only when non-zero and non-default
/// (443 with TLS, 80 without). Rejects control characters.
pub fn host_header(host: &str, port: u16, tls: bool) -> Option<String> {
    if host.is_empty() || host.bytes().any(|b| b < 0x20 || b == 127) {
        return None;
    }
    let default = if tls { 443 } else { 80 };
    let mut out = String::with_capacity(host.len() + 8);
    let bracket = host.contains(':') && !host.starts_with('[');
    if bracket {
        out.push('[');
    }
    out.push_str(host);
    if bracket {
        out.push(']');
    }
    if port != 0 && port != default {
        out.push_str(&format!(":{port}"));
    }
    Some(out)
}

/// `sub_1004BB5AC` with the URL alphabet and no padding.
pub fn b64url_nopad(data: &[u8]) -> String {
    let mut out = String::with_capacity(data.len().div_ceil(3) * 4);
    for chunk in data.chunks(3) {
        let b0 = chunk[0] as u32;
        let b1 = *chunk.get(1).unwrap_or(&0) as u32;
        let b2 = *chunk.get(2).unwrap_or(&0) as u32;
        let n = (b0 << 16) | (b1 << 8) | b2;
        out.push(B64URL[(n >> 18) as usize & 63] as char);
        out.push(B64URL[(n >> 12) as usize & 63] as char);
        if chunk.len() > 1 {
            out.push(B64URL[(n >> 6) as usize & 63] as char);
        }
        if chunk.len() > 2 {
            out.push(B64URL[n as usize & 63] as char);
        }
    }
    out
}

/// `sub_1004BB6F0` — base64url decoder (accepts `+/` too, ignores `=`).
pub fn b64url_decode(s: &str) -> Option<Vec<u8>> {
    fn val(b: u8) -> Option<u32> {
        match b {
            b'A'..=b'Z' => Some((b - b'A') as u32),
            b'a'..=b'z' => Some((b - b'a' + 26) as u32),
            b'0'..=b'9' => Some((b - b'0' + 52) as u32),
            b'+' | b'-' => Some(62),
            b'/' | b'_' => Some(63),
            _ => None,
        }
    }
    let mut out = Vec::with_capacity(s.len() * 3 / 4);
    let mut acc = 0u32;
    let mut nbits = 0u32;
    for &b in s.as_bytes() {
        if b == b'=' {
            continue;
        }
        acc = (acc << 6) | val(b)?;
        nbits += 6;
        if nbits >= 8 {
            nbits -= 8;
            out.push((acc >> nbits) as u8);
        }
    }
    if nbits >= 6 {
        return None;
    }
    Some(out)
}

/// `wa_sudoku_httpmask_auth_token`: `SHA256("sudoku-httpmask-auth-v1:"‖key)`
/// keys `HMAC(mode‖0‖METHOD‖0‖path‖0‖BE64(ts))`; token is
/// `b64url_nopad(BE64(ts)‖mac[..16])`. The binary only builds it for modes
/// 1..=3 and rejects an empty key.
pub fn auth_token(key: &str, mode: u8, method: &str, path: &str, ts: u64) -> Option<String> {
    if key.is_empty() || !(1..=3).contains(&mode) {
        return None;
    }
    fn trim<'a>(s: &'a str) -> &'a str {
        s.trim_matches(|c: char| matches!(c, '\t' | '\n' | '\x0b' | '\x0c' | '\r' | ' '))
    }
    let method = trim(method);
    let method = if method.is_empty() { "GET" } else { method };
    let path = trim(path);

    let mut seed = Vec::with_capacity(24 + key.len());
    seed.extend_from_slice(b"sudoku-httpmask-auth-v1:");
    seed.extend_from_slice(key.as_bytes());
    let md = Sha256::digest(&seed);

    let mut input = Vec::with_capacity(mode_name(mode).len() + method.len() + path.len() + 11);
    input.extend_from_slice(mode_name(mode).as_bytes());
    input.push(0);
    input.extend(method.bytes().map(|b| b.to_ascii_uppercase()));
    input.push(0);
    input.extend_from_slice(path.as_bytes());
    input.push(0);
    input.extend_from_slice(&ts.to_be_bytes());

    let mut mac = <Hmac<Sha256> as KeyInit>::new_from_slice(&md).expect("hmac key");
    mac.update(&input);
    let tag = mac.finalize().into_bytes();

    let mut tok = Vec::with_capacity(24);
    tok.extend_from_slice(&ts.to_be_bytes());
    tok.extend_from_slice(&tag[..16]);
    Some(b64url_nopad(&tok))
}

/// `wa_sudoku_httpmask_websocket_key`: 16 random bytes, standard base64.
pub fn websocket_key() -> (String, [u8; 16]) {
    let mut raw = [0u8; 16];
    rand_bytes(&mut raw);
    (base64_encode(&raw), raw)
}

/// `wa_sudoku_httpmask_websocket_accept`: `b64(SHA1(key‖GUID))`.
pub fn websocket_accept(key: &str) -> String {
    let mut h = Sha1::new();
    use sha1::Digest;
    h.update(key.as_bytes());
    h.update(b"258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
    base64_encode(&h.finalize())
}

/// `wa_sudoku_httpmask_join_path`: `root + suffix`, inserting `/` when the
/// suffix does not start with one. `root` must already be normalized.
pub fn join_path(root: &str, suffix: &str) -> String {
    let suffix = if suffix.is_empty() { "/" } else { suffix };
    let mut out = String::with_capacity(root.len() + suffix.len() + 1);
    out.push_str(root);
    if !suffix.starts_with('/') {
        out.push('/');
    }
    out.push_str(suffix);
    out
}

/// `wa_sudoku_httpmask_build_path(root, suffix, auth, token, early)`:
/// `join_path` plus query params `auth`, `ed` (b64url early data) and
/// `token` — each emitted only when non-empty.
pub fn build_path(root: &str, suffix: &str, auth: &str, token: &str, early: &[u8]) -> String {
    let mut out = join_path(root, suffix);
    let mut first = true;
    let mut param = |out: &mut String, name: &str, val: &str| {
        if val.is_empty() {
            return;
        }
        out.push(if first { '?' } else { '&' });
        first = false;
        out.push_str(name);
        out.push('=');
        out.push_str(val);
    };
    param(&mut out, "auth", auth);
    param(&mut out, "ed", &b64url_nopad(early));
    param(&mut out, "token", token);
    out
}

/// `wa_sudoku_httpmask_websocket_request`: the upgrade GET, capped at 0x4000.
/// `auth` and `ws_key` must be non-empty and free of control characters.
pub fn websocket_request(
    host_hdr: &str,
    path_root: &str,
    auth: &str,
    ws_key: &str,
    early: &[u8],
) -> Option<Vec<u8>> {
    let bad = |s: &str| s.is_empty() || s.bytes().any(|b| b < 0x20 || b == 127);
    if bad(host_hdr) || bad(ws_key) {
        return None;
    }
    let path = build_path(path_root, "/ws", auth, "", early);
    let mut req = Vec::with_capacity(path.len() + host_hdr.len() + ws_key.len() + 560);
    req.extend_from_slice(b"GET ");
    req.extend_from_slice(path.as_bytes());
    req.extend_from_slice(b" HTTP/1.1\r\nHost: ");
    req.extend_from_slice(host_hdr.as_bytes());
    req.extend_from_slice(b"\r\n");
    req.extend_from_slice(
        b"User-Agent: Mozilla/5.0 (Macintosh; Intel Mac OS X 14_2_1) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.2 Safari/605.1.15\r\n\
          Accept: */*\r\n\
          Accept-Language: en-US,en;q=0.9\r\n\
          Accept-Encoding: gzip, deflate, br\r\n\
          Cache-Control: no-cache\r\n\
          Pragma: no-cache\r\n\
          X-Sudoku-Tunnel: ws\r\n\
          X-Sudoku-Version: 1\r\n\
          Connection: Upgrade\r\n\
          Upgrade: websocket\r\n\
          Sec-WebSocket-Version: 13\r\n\
          Sec-WebSocket-Key: ",
    );
    req.extend_from_slice(ws_key.as_bytes());
    req.extend_from_slice(b"\r\n");
    if !auth.is_empty() {
        req.extend_from_slice(b"Authorization: Bearer ");
        req.extend_from_slice(auth.as_bytes());
        req.extend_from_slice(b"\r\n");
    }
    req.extend_from_slice(b"\r\n");
    if req.len() > HDR_CAP {
        return None;
    }
    Some(req)
}

/// `DLWSudokuBackend legacyHTTPMaskHeader` — POST over one of four built-in
/// paths, Safari UA, random large Content-Length.
pub fn legacy_header(host_hdr: &str, path_root: &str, rand: &mut impl Fn(u32) -> u32) -> Vec<u8> {
    const PATHS: [&str; 4] = [
        "/api/v1/upload",
        "/data/sync",
        "/uploads/raw",
        "/api/report",
    ];
    let path = format!("{}{}", path_root, PATHS[(rand(4) % 4) as usize]);
    let len = rand(0x100000) + 4096;
    format!(
        "POST {path} HTTP/1.1\r\nHost: {host_hdr}\r\nUser-Agent: Mozilla/5.0 AppleWebKit/605.1.15 Safari/605.1.15\r\nAccept: */*\r\nConnection: keep-alive\r\nContent-Type: application/octet-stream\r\nContent-Length: {len}\r\n\r\n"
    )
    .into_bytes()
}

/// `wa_sudoku_httpmask_websocket_write_frame`: FIN always set; canonical
/// length encoding; control frames (opcode ≥8) refuse payloads over 125.
/// `mask` applies a random client mask. `None` on bad args.
pub fn ws_write_frame(opcode: u8, mask: bool, payload: &[u8]) -> Option<Vec<u8>> {
    if opcode > 0xF
        || payload.len() > WS_MAX_PAYLOAD
        || (opcode >= 8 && payload.len() > 125)
        || !(opcode <= 0xA && (0x707u16 >> opcode) & 1 == 1)
    {
        return None;
    }
    let mut hdr = Vec::with_capacity(14);
    hdr.push(opcode | 0x80);
    if payload.len() > 125 {
        if payload.len() > 0xFFFF {
            hdr.push(127);
            hdr.extend_from_slice(&(payload.len() as u64).to_be_bytes());
        } else {
            hdr.push(126);
            hdr.extend_from_slice(&(payload.len() as u16).to_be_bytes());
        }
    } else {
        hdr.push(payload.len() as u8);
    }
    let mut mask_key = [0u8; 4];
    if mask {
        hdr[1] |= 0x80;
        rand_bytes(&mut mask_key);
        hdr.extend_from_slice(&mask_key);
    }
    let mut out = Vec::with_capacity(hdr.len() + payload.len());
    out.extend_from_slice(&hdr);
    if mask {
        out.extend(payload.iter().enumerate().map(|(i, b)| b ^ mask_key[i & 3]));
    } else {
        out.extend_from_slice(payload);
    }
    Some(out)
}

/// `wa_sudoku_httpmask_websocket_read_frame_view` result.
pub enum WsRead<'a> {
    /// Need more bytes.
    Incomplete,
    /// Malformed header.
    Invalid,
    Frame(WsFrame<'a>),
}

pub struct WsFrame<'a> {
    pub opcode: u8,
    pub fin: bool,
    pub masked: bool,
    pub mask: [u8; 4],
    pub payload: &'a [u8],
    pub consumed: usize,
}

/// `wa_sudoku_httpmask_websocket_read_frame_view`: RSV must be clear;
/// canonical lengths only; control frames need FIN and ≤125.
pub fn ws_read_frame_view(buf: &[u8]) -> WsRead<'_> {
    if buf.len() < 2 {
        return WsRead::Incomplete;
    }
    let b0 = buf[0];
    if b0 & 0x70 != 0 {
        return WsRead::Invalid;
    }
    let opcode = b0 & 0xF;
    let fin = b0 & 0x80 != 0;
    if opcode > 0xA || (1 << opcode) & 0x707 == 0 {
        return WsRead::Invalid;
    }
    let masked = buf[1] & 0x80 != 0;
    let len7 = buf[1] & 0x7F;
    let (len, hdr) = if len7 == 126 {
        if buf.len() < 4 {
            return WsRead::Incomplete;
        }
        let n = u16::from_be_bytes(buf[2..4].try_into().unwrap()) as usize;
        if n < 126 {
            return WsRead::Invalid;
        }
        (n, 4)
    } else if len7 == 127 {
        if buf.len() < 10 {
            return WsRead::Incomplete;
        }
        let n = u64::from_be_bytes(buf[2..10].try_into().unwrap());
        if !(0x10001..=WS_MAX_PAYLOAD as u64).contains(&n) {
            return WsRead::Invalid;
        }
        (n as usize, 10)
    } else {
        (len7 as usize, 2)
    };
    // Control frames: FIN required, payload ≤125.
    if opcode >= 8 && !(fin && len <= 125) {
        return WsRead::Invalid;
    }
    let mut hdr = hdr;
    let mut mask = [0u8; 4];
    if masked {
        if buf.len() < hdr + 4 {
            return WsRead::Incomplete;
        }
        mask.copy_from_slice(&buf[hdr..hdr + 4]);
        hdr += 4;
    }
    if buf.len() < hdr + len {
        return WsRead::Incomplete;
    }
    WsRead::Frame(WsFrame {
        opcode,
        fin,
        masked,
        mask,
        payload: &buf[hdr..hdr + len],
        consumed: hdr + len,
    })
}

/// `wa_sudoku_httpmask_response_header_read` status.
pub enum HdrRead {
    /// Need more bytes.
    Incomplete,
    /// Malformed or over the 0x4000 cap.
    Invalid,
    /// `(status, consumed)` — consumed counts through the final CRLFCRLF.
    Done(u16, usize),
}

/// `wa_sudoku_httpmask_response_header_read`: locate CRLFCRLF within the
/// first 0x4000 bytes, validate the status line and every header field.
pub fn response_header_read(buf: &[u8]) -> HdrRead {
    if buf.len() < 4 {
        return if buf.len() >> 14 != 0 {
            HdrRead::Invalid
        } else {
            HdrRead::Incomplete
        };
    }
    let cap = buf.len().min(HDR_CAP);
    let mut end = None;
    for i in 0..cap - 3 {
        if &buf[i..i + 4] == b"\r\n\r\n" {
            end = Some(i);
            break;
        }
    }
    let Some(end) = end else {
        return if buf.len() >> 14 != 0 {
            HdrRead::Invalid
        } else {
            HdrRead::Incomplete
        };
    };
    let head = &buf[..end + 2]; // through the last line's CRLF
    if end < 0xC
        || !(head.starts_with(b"HTTP/1.0 ") || head.starts_with(b"HTTP/1.1 "))
        || !head[9].is_ascii_digit()
        || !head[10].is_ascii_digit()
        || !head[11].is_ascii_digit()
        || !(head[12] == b' ' || head[12] == b'\r')
    {
        return HdrRead::Invalid;
    }
    // Every byte of the header block: NUL banned, LF must follow CR, CR must
    // precede LF.
    for (i, &b) in head.iter().enumerate() {
        if b == 0
            || (b == b'\n' && (i == 0 || head[i - 1] != b'\r'))
            || (b == b'\r' && (i + 1 == head.len() || head[i + 1] != b'\n'))
        {
            return HdrRead::Invalid;
        }
    }
    // Per-line field validation: token name, printable/tab value.
    let body = &head[head
        .windows(2)
        .position(|w| w == b"\r\n")
        .map(|p| p + 2)
        .unwrap_or(head.len())..];
    for line in body.split(|&b| b == b'\r') {
        let line = match line.strip_prefix(b"\n") {
            Some(l) => l,
            None => line,
        };
        if line.is_empty() {
            continue;
        }
        let Some(colon) = line.iter().position(|&b| b == b':') else {
            return HdrRead::Invalid;
        };
        if colon == 0 {
            return HdrRead::Invalid;
        }
        for &b in &line[..colon] {
            let tok = b.is_ascii_alphanumeric()
                || matches!(
                    b,
                    b'!' | b'#'
                        | b'$'
                        | b'%'
                        | b'&'
                        | b'\''
                        | b'*'
                        | b'+'
                        | b'-'
                        | b'.'
                        | b'^'
                        | b'_'
                        | b'`'
                        | b'~'
                        | b'|'
                );
            if !tok {
                return HdrRead::Invalid;
            }
        }
        for &b in &line[colon + 1..] {
            if (b < 0x20 && b != b'\t') || b == 127 {
                return HdrRead::Invalid;
            }
        }
    }
    let status =
        (head[9] - b'0') as u16 * 100 + (head[10] - b'0') as u16 * 10 + (head[11] - b'0') as u16;
    HdrRead::Done(status, end + 4)
}

/// `wa_sudoku_httpmask_header_value`: case-insensitive name match, SP/TAB
/// trimmed value. `Ok(Some)` found, `Ok(None)` absent, `Err` malformed.
pub fn header_value<'a>(headers: &'a [u8], name: &str) -> Result<Option<&'a [u8]>, ()> {
    let HdrRead::Done(_, consumed) = response_header_read(headers) else {
        return Err(());
    };
    let start = headers[..consumed]
        .windows(2)
        .position(|w| w == b"\r\n")
        .map(|p| p + 2)
        .unwrap_or(consumed);
    for line in headers[start..consumed - 2].split(|&b| b == b'\n') {
        let line = line.strip_suffix(b"\r").unwrap_or(line);
        let Some(colon) = line.iter().position(|&b| b == b':') else {
            continue;
        };
        if line[..colon].eq_ignore_ascii_case(name.as_bytes()) {
            let v = &line[colon + 1..];
            let v = &v[v
                .iter()
                .position(|&b| b != b' ' && b != b'\t')
                .unwrap_or(v.len())..];
            let end = v
                .iter()
                .rposition(|&b| b != b' ' && b != b'\t')
                .map(|p| p + 1)
                .unwrap_or(0);
            return Ok(Some(&v[..end]));
        }
    }
    Ok(None)
}

/// `sub_1004BC964`: comma-token membership inside a header value,
/// case-insensitive (`Upgrade`/`Connection` checks).
pub fn header_has_token(headers: &[u8], name: &str, token: &str) -> bool {
    let Ok(Some(value)) = header_value(headers, name) else {
        return false;
    };
    value.split(|&b| b == b',').any(|t| {
        let t = &t[t
            .iter()
            .position(|&b| b != b' ' && b != b'\t')
            .unwrap_or(t.len())..];
        let end = t
            .iter()
            .rposition(|&b| b != b' ' && b != b'\t')
            .map(|p| p + 1)
            .unwrap_or(0);
        t[..end].eq_ignore_ascii_case(token.as_bytes())
    })
}

/// `wa_sudoku_httpmask_websocket_response_validate`: 101 + `Upgrade:
/// websocket` + `Connection: Upgrade` + matching `Sec-WebSocket-Accept`.
/// Returns optional `X-Sudoku-Early` payload (b64url-decoded).
pub fn websocket_response_validate(headers: &[u8], ws_key: &str) -> Option<Option<Vec<u8>>> {
    let HdrRead::Done(101, _) = response_header_read(headers) else {
        return None;
    };
    if !header_has_token(headers, "Upgrade", "websocket")
        || !header_has_token(headers, "Connection", "Upgrade")
    {
        return None;
    }
    let Ok(Some(accept)) = header_value(headers, "Sec-WebSocket-Accept") else {
        return None;
    };
    if accept != websocket_accept(ws_key).as_bytes() {
        return None;
    }
    match header_value(headers, "X-Sudoku-Early") {
        Ok(Some(v)) => {
            let s = std::str::from_utf8(v).ok()?;
            Some(b64url_decode(s))
        }
        Ok(None) => Some(None),
        Err(()) => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn mode_strings() {
        assert_eq!(mode_parse(""), Some(0));
        assert_eq!(mode_parse(" legacy "), Some(0));
        assert_eq!(mode_parse("ws"), Some(1));
        assert_eq!(mode_parse("WebSocket"), Some(1));
        assert_eq!(mode_parse("stream"), Some(2));
        assert_eq!(mode_parse("poll"), Some(3));
        assert_eq!(mode_parse("auto"), Some(4));
        assert_eq!(mode_parse("nope"), None);
        assert!(mode_uses_split_transport(2));
        assert!(!mode_uses_split_transport(1));
        assert_eq!(mode_name(1), "ws");
    }

    #[test]
    fn host_header_ports() {
        assert_eq!(
            host_header("example.com", 443, true).unwrap(),
            "example.com"
        );
        assert_eq!(
            host_header("example.com", 8443, true).unwrap(),
            "example.com:8443"
        );
        assert_eq!(
            host_header("example.com", 80, false).unwrap(),
            "example.com"
        );
        assert_eq!(
            host_header("example.com", 8080, false).unwrap(),
            "example.com:8080"
        );
        assert_eq!(host_header("::1", 443, true).unwrap(), "[::1]");
        assert_eq!(host_header("::1", 8443, true).unwrap(), "[::1]:8443");
        assert_eq!(host_header("[::1]", 443, true).unwrap(), "[::1]");
        assert!(host_header("", 443, true).is_none());
    }

    #[test]
    fn b64url_roundtrip_nopad() {
        assert_eq!(b64url_nopad(b"hello"), "aGVsbG8");
        assert_eq!(b64url_nopad(b""), "");
        assert_eq!(b64url_decode("aGVsbG8").unwrap(), b"hello");
        assert_eq!(b64url_decode("aGVsbG8=").unwrap(), b"hello");
        // URL-safe alphabet: 0xFB 0xFF → "-_8" (62,63 then 4-bit tail).
        assert_eq!(b64url_nopad(&[0xfb, 0xff]), "-_8");
        assert_eq!(b64url_decode("-_8").unwrap(), [0xfb, 0xff]);
        assert!(b64url_decode("***").is_none());
    }

    #[test]
    fn auth_token_shape() {
        let t = auth_token("seed", 1, "GET", "/ws", 0x0102030405060708).unwrap();
        let raw = b64url_decode(&t).unwrap();
        assert_eq!(raw.len(), 24); // BE64 ts + 16-byte tag
        assert_eq!(&raw[..8], &0x0102030405060708u64.to_be_bytes());
        assert!(auth_token("", 1, "GET", "/ws", 0).is_none());
        assert!(auth_token("k", 0, "GET", "/ws", 0).is_none()); // only modes 1..=3
                                                                // Different mode/method/path → different tag.
        let t2 = auth_token("seed", 1, "GET", "/ws", 0x0102030405060708).unwrap();
        assert_eq!(t, t2);
        let t3 = auth_token("seed", 1, "post", "/ws", 0x0102030405060708).unwrap();
        // method is uppercased — same token.
        let t4 = auth_token("seed", 1, "POST", "/ws", 0x0102030405060708).unwrap();
        assert_eq!(t3, t4);
        assert_ne!(t, t4);
    }

    #[test]
    fn websocket_accept_rfc_vector() {
        // RFC 6455 §1.3 example.
        assert_eq!(
            websocket_accept("dGhlIHNhbXBsZSBub25jZQ=="),
            "s3pPLMBiTxaQ9kYGzzhZRbK+xOo="
        );
    }

    #[test]
    fn websocket_key_is_16_raw_bytes() {
        let (b64, raw) = websocket_key();
        assert_eq!(raw.len(), 16);
        assert_eq!(crate::ssr::base64_decode(&b64).unwrap(), raw);
    }

    #[test]
    fn join_and_build_path() {
        assert_eq!(join_path("", "/ws"), "/ws");
        assert_eq!(join_path("/root", "ws"), "/root/ws");
        assert_eq!(join_path("/root/", "/ws"), "/root//ws");
        // build_path appends only non-empty params, in order auth/ed/token.
        let p = build_path("", "/ws", "tok", "", b"early");
        assert_eq!(p, "/ws?auth=tok&ed=ZWFybHk");
        let p2 = build_path("/r", "/ws", "", "tk", b"");
        assert_eq!(p2, "/r/ws?token=tk");
        let p3 = build_path("", "/ws", "", "", b"");
        assert_eq!(p3, "/ws");
    }

    #[test]
    fn ws_frame_roundtrip_tiers() {
        for (len, hdr_size) in [(0usize, 2), (125, 2), (126, 4), (65535, 4), (65537, 10)] {
            let payload = vec![7u8; len];
            let w = ws_write_frame(2, false, &payload).unwrap();
            assert_eq!(w.len(), hdr_size + len);
            let WsRead::Frame(f) = ws_read_frame_view(&w) else {
                panic!("len {len}");
            };
            assert_eq!(f.payload, &payload[..]);
            assert_eq!(f.consumed, w.len());
            assert_eq!(f.opcode, 2);
            assert!(f.fin);
        }
        // The canonical gate: 127-coding is only legal for len ≥ 0x10001 —
        // a 65536 frame writes out but the reader refuses it, like the
        // binary's asymmetric write/read contract.
        let w = ws_write_frame(2, false, &[0u8; 65536]).unwrap();
        assert!(matches!(ws_read_frame_view(&w), WsRead::Invalid));
    }

    #[test]
    fn ws_frame_masking() {
        let w = ws_write_frame(2, true, b"masked-payload").unwrap();
        assert!(w[1] & 0x80 != 0);
        let WsRead::Frame(f) = ws_read_frame_view(&w) else {
            panic!();
        };
        let un: Vec<u8> = f
            .payload
            .iter()
            .enumerate()
            .map(|(i, b)| b ^ f.mask[i & 3])
            .collect();
        assert_eq!(un, b"masked-payload");
    }

    #[test]
    fn ws_frame_canonical_lengths() {
        // 126-coded length < 126 → invalid.
        let bad = [0x82u8, 126, 0, 100];
        assert!(matches!(ws_read_frame_view(&bad), WsRead::Invalid));
        // 127-coded length < 0x10001 → invalid.
        let mut bad2 = vec![0x82u8, 127];
        bad2.extend_from_slice(&1000u64.to_be_bytes());
        bad2.extend_from_slice(&[0u8; 1000]);
        assert!(matches!(ws_read_frame_view(&bad2), WsRead::Invalid));
        // Control frames: ≤125 and FIN required.
        assert!(ws_write_frame(9, false, &[0u8; 126]).is_none());
        assert!(ws_write_frame(9, false, &[0u8; 125]).is_some());
        assert!(ws_write_frame(0xB, false, b"").is_none()); // opcode out of set
    }

    #[test]
    fn response_header_read_validation() {
        let ok = b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n";
        let HdrRead::Done(101, n) = response_header_read(ok) else {
            panic!()
        };
        assert_eq!(n, ok.len());
        let ok2 = b"HTTP/1.0 200 OK\r\nX-A: b\r\n\r\nrest";
        let HdrRead::Done(200, n2) = response_header_read(ok2) else {
            panic!()
        };
        assert_eq!(&ok2[n2..], b"rest");
        assert!(matches!(
            response_header_read(b"HTTP/1.1 200 OK"),
            HdrRead::Incomplete
        ));
        // Bare LF / NUL / missing colon are malformed.
        assert!(matches!(
            response_header_read(b"HTTP/1.1 200\nA: b\r\n\r\n"),
            HdrRead::Invalid
        ));
        assert!(matches!(
            response_header_read(b"HTTP/1.1 200 OK\r\nnocolon\r\n\r\n"),
            HdrRead::Invalid
        ));
    }

    #[test]
    fn websocket_response_validate_full() {
        let key = "dGhlIHNhbXBsZSBub25jZQ==";
        let accept = websocket_accept(key);
        let resp = format!(
            "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: keep-alive, Upgrade\r\nSec-WebSocket-Accept: {accept}\r\nX-Sudoku-Early: aGVsbG8\r\n\r\n"
        );
        let early = websocket_response_validate(resp.as_bytes(), key).unwrap();
        assert_eq!(early.unwrap(), b"hello");
        // Missing early header → Some(None).
        let resp2 = format!(
            "HTTP/1.1 101\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: {accept}\r\n\r\n"
        );
        assert_eq!(
            websocket_response_validate(resp2.as_bytes(), key),
            Some(None)
        );
        // Wrong accept → reject.
        let resp3 = resp2.replace(&accept, "bogus");
        assert!(websocket_response_validate(resp3.as_bytes(), key).is_none());
        // Non-101 → reject.
        let resp4 = resp2.replace("101", "200");
        assert!(websocket_response_validate(resp4.as_bytes(), key).is_none());
        // Wrong key → accept mismatch → reject.
        assert!(websocket_response_validate(resp2.as_bytes(), "other").is_none());
    }

    #[test]
    fn legacy_header_shape() {
        let i = std::cell::Cell::new(0u32);
        let h = legacy_header("h.example", "", &mut |_| {
            i.set(i.get() + 1);
            i.get()
        });
        let s = String::from_utf8(h).unwrap();
        assert!(s.starts_with("POST /api/v1/upload HTTP/1.1") || s.starts_with("POST /"));
        assert!(s.contains("Host: h.example"));
        assert!(s.contains("Content-Length: "));
        assert!(s.ends_with("\r\n\r\n"));
    }

    #[test]
    fn websocket_request_template() {
        let req = websocket_request(
            "h.example",
            "",
            "tok123",
            "dGhlIHNhbXBsZSBub25jZQ==",
            b"HELLO",
        )
        .unwrap();
        let s = String::from_utf8(req).unwrap();
        assert!(s.starts_with("GET /ws?auth=tok123&ed=SEVMTE8 HTTP/1.1\r\n"));
        for need in [
            "Host: h.example\r\n",
            "X-Sudoku-Tunnel: ws\r\n",
            "X-Sudoku-Version: 1\r\n",
            "Connection: Upgrade\r\n",
            "Upgrade: websocket\r\n",
            "Sec-WebSocket-Version: 13\r\n",
            "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n",
            "Authorization: Bearer tok123\r\n",
        ] {
            assert!(s.contains(need), "missing {need:?}");
        }
        assert!(s.ends_with("\r\n\r\n"));
        // Control chars rejected.
        assert!(websocket_request("bad\thost", "", "t", "k", b"").is_none());
    }
}
