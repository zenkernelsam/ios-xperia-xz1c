//! SOCKS5 CONNECT handshake -> "host:port" (see PORT_SPEC §2.1).

use crate::io_util::Conn;
use std::io::Write;

pub fn handshake(c: &mut Conn) -> Result<String, String> {
    let b = c.read_n(2).map_err(|e| e.to_string())?;
    if b[0] != 0x05 {
        return Err("not socks5".into());
    }
    let _methods = c.read_n(b[1] as usize).map_err(|e| e.to_string())?;
    c.write_all(&[0x05, 0x00]).map_err(|e| e.to_string())?; // no-auth

    let req = c.read_n(4).map_err(|e| e.to_string())?;
    if req[0] != 0x05 || req[1] != 0x01 {
        let _ = c.write_all(&[0x05, 0x07, 0x00, 0x01, 0, 0, 0, 0, 0, 0]);
        return Err(format!("unsupported cmd {}", req[1]));
    }
    let host = read_host(c, req[3])?;
    let pb = c.read_n(2).map_err(|e| e.to_string())?;
    let port = u16::from_be_bytes([pb[0], pb[1]]);
    // success reply, bound addr 0.0.0.0:0
    c.write_all(&[0x05, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
        .map_err(|e| e.to_string())?;
    Ok(format!("{host}:{port}"))
}

fn read_host(c: &mut Conn, atyp: u8) -> Result<String, String> {
    match atyp {
        0x01 => {
            let b = c.read_n(4).map_err(|e| e.to_string())?;
            Ok(std::net::Ipv4Addr::from([b[0], b[1], b[2], b[3]]).to_string())
        }
        0x04 => {
            let b = c.read_n(16).map_err(|e| e.to_string())?;
            let mut oct = [0u8; 16];
            oct.copy_from_slice(&b);
            // Bracketed so "host:port" stays unambiguous for the backends.
            Ok(format!("[{}]", std::net::Ipv6Addr::from(oct)))
        }
        0x03 => {
            let l = c.read_n(1).map_err(|e| e.to_string())?;
            let b = c.read_n(l[0] as usize).map_err(|e| e.to_string())?;
            Ok(String::from_utf8_lossy(&b).to_string())
        }
        other => Err(format!("bad atyp {other}")),
    }
}
