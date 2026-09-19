//! HTTP CONNECT handshake -> "host:port" (minimal; plain proxying out of scope).

use crate::io_util::Duplex;
use std::io::{BufRead, BufReader, Write};

pub fn handshake(c: &mut dyn Duplex) -> Result<String, String> {
    // Wrap without consuming past headers is hard on a &mut dyn; read line by line.
    let mut line = Vec::new();
    read_line(c, &mut line)?;
    let text = String::from_utf8_lossy(&line).to_string();
    let mut parts = text.split_whitespace();
    let method = parts.next().unwrap_or("");
    let target = parts.next().unwrap_or("").to_string();
    // drain headers
    loop {
        let mut h = Vec::new();
        if read_line(c, &mut h)? == 0 {
            break;
        }
        if h == b"\r\n" || h == b"\n" {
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

fn read_line(c: &mut dyn Duplex, out: &mut Vec<u8>) -> Result<usize, String> {
    let mut br = BufReader::new(&mut *c);
    br.read_until(b'\n', out).map_err(|e| e.to_string())
}
