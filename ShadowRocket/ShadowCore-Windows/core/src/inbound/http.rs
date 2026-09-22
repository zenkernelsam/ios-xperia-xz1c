//! HTTP CONNECT handshake -> a `Request` (minimal; plain proxying out of
//! scope). The 200 answer waits for the dial, like the SOCKS5 success reply:
//! the client should learn the node's answer, not ours.

use super::Request;
use crate::io_util::Conn;

/// Cap on the request line plus header block. A client that never sends the
/// blank line would otherwise grow the read queue without bound.
const MAX_HEAD: usize = 64 * 1024;

pub fn handshake(c: &mut Conn) -> Result<Request, String> {
    let req = c.read_line_bounded(MAX_HEAD).map_err(|e| e.to_string())?;
    let text = String::from_utf8_lossy(&req).to_string();
    let mut parts = text.split_whitespace();
    let method = parts.next().unwrap_or("").to_string();
    let target = parts.next().unwrap_or("").to_string();
    // Drain headers up to the blank line; Conn keeps the body queued.
    let mut head = req.len();
    loop {
        let h = c.read_line_bounded(MAX_HEAD).map_err(|e| e.to_string())?;
        head += h.len();
        if head > MAX_HEAD {
            return Err("CONNECT header exceeds the 64 KiB bound".into());
        }
        if h == b"\r\n" || h == b"\n" || h.is_empty() {
            break;
        }
    }
    if method.eq_ignore_ascii_case("CONNECT") {
        Ok(Request::http(target))
    } else {
        Err(format!("only CONNECT supported, got {method}"))
    }
}
