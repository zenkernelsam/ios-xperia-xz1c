//! SOCKS5 CONNECT handshake -> "host:port" (see PORT_SPEC §2.1).

use crate::io_util::Duplex;
use std::io::Read;

pub fn handshake(c: &mut dyn Duplex) -> Result<String, String> {
    let mut b = [0u8; 2];
    c.read_exact(&mut b).map_err(|e| e.to_string())?;
    if b[0] != 0x05 {
        return Err("not socks5".into());
    }
    let mut methods = vec![0u8; b[1] as usize];
    c.read_exact(&mut methods).map_err(|e| e.to_string())?;
    c.write_all(&[0x05, 0x00]).map_err(|e| e.to_string())?; // no-auth

    let mut req = [0u8; 4];
    c.read_exact(&mut req).map_err(|e| e.to_string())?;
    if req[0] != 0x05 || req[1] != 0x01 {
        let _ = c.write_all(&[0x05, 0x07, 0x00, 0x01, 0, 0, 0, 0, 0, 0]);
        return Err(format!("unsupported cmd {}", req[1]));
    }
    let host = read_host(c, req[3])?;
    let mut pb = [0u8; 2];
    c.read_exact(&mut pb).map_err(|e| e.to_string())?;
    let port = u16::from_be_bytes(pb);
    // success reply, bound addr 0.0.0.0:0
    c.write_all(&[0x05, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
        .map_err(|e| e.to_string())?;
    Ok(format!("{host}:{port}"))
}

fn read_host(c: &mut dyn Duplex, atyp: u8) -> Result<String, String> {
    match atyp {
        0x01 => {
            let mut b = [0u8; 4];
            c.read_exact(&mut b).map_err(|e| e.to_string())?;
            Ok(std::net::Ipv4Addr::from(b).to_string())
        }
        0x04 => {
            let mut b = [0u8; 16];
            c.read_exact(&mut b).map_err(|e| e.to_string())?;
            Ok(std::net::Ipv6Addr::from(b).to_string())
        }
        0x03 => {
            let mut l = [0u8; 1];
            c.read_exact(&mut l).map_err(|e| e.to_string())?;
            let mut b = vec![0u8; l[0] as usize];
            c.read_exact(&mut b).map_err(|e| e.to_string())?;
            Ok(String::from_utf8_lossy(&b).to_string())
        }
        other => Err(format!("bad atyp {other}")),
    }
}
