//! HTTP CONNECT handshake -> "host:port" (minimal; plain proxying out of scope).

use crate::io_util::Conn;
use std::io::Write;

pub fn handshake(c: &mut Conn) -> Result<String, String> {
    let req = c.read_line().map_err(|e| e.to_string())?;
    let text = String::from_utf8_lossy(&req).to_string();
    let mut parts = text.split_whitespace();
    let method = parts.next().unwrap_or("").to_string();
    let target = parts.next().unwrap_or("").to_string();
    // Drain headers up to the blank line; Conn keeps the body queued.
    loop {
        let h = c.read_line().map_err(|e| e.to_string())?;
        if h == b"\r\n" || h == b"\n" || h.is_empty() {
            break;
        }
    }
    if method.eq_ignore_ascii_case("CONNECT") {
        c.write_all(b"HTTP/1.1 200 Connection Established\r\n\r\n")
            .map_err(|e| e.to_string())?;
        Ok(target)
    } else {
        Err(format!("only CONNECT supported, got {method}"))
    }
}
