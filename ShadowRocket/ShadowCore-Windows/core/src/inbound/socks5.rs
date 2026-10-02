//! SOCKS5 CONNECT handshake -> a `Request` (see PORT_SPEC §2.1).
//!
//! The parse answers the negotiation itself (method choice, command and
//! address refusals) but deliberately not the success reply: that is the
//! dial's answer, sent by `handle` once the node has actually connected.

use super::{socks5_reply, Request, ShareAuth};
use crate::io_util::Conn;
use std::io::Write;

pub fn handshake(c: &mut Conn, auth: Option<&ShareAuth>) -> Result<Request, String> {
    let b = c.read_n(2).map_err(|e| e.to_string())?;
    if b[0] != 0x05 {
        // The original answers a bad greeting version with 0xff too, so the
        // client sees a protocol refusal rather than silence.
        let _ = c.write_all(&[0x05, 0xff]);
        return Err("not socks5".into());
    }
    let methods = c.read_n(b[1] as usize).map_err(|e| e.to_string())?;
    // `requiresProxyShareAuthentication` narrows the wanted method to 0x02
    // (user/pass); without it 0x00 is the only method this proxy speaks. A
    // client that does not list the wanted method gets 0xff, "no acceptable
    // methods" (RFC 1928), rather than an answer it never agreed to.
    let want = if auth.is_some() { 0x02 } else { 0x00 };
    if !methods.contains(&want) {
        let _ = c.write_all(&[0x05, 0xff]);
        return Err("client does not offer the required method".into());
    }
    c.write_all(&[0x05, want]).map_err(|e| e.to_string())?;
    if let Some(a) = auth {
        if !userpass(c, a)? {
            return Err("proxy share authentication failed".into());
        }
    }

    let req = c.read_n(4).map_err(|e| e.to_string())?;
    // The original takes CONNECT (1) and UDP ASSOCIATE (3) - its check is
    // `(cmd & 0xfd) == 1` - and refuses anything else with 0x07.
    if req[0] != 0x05 || (req[1] != 0x01 && req[1] != 0x03) {
        // 0x07 = command not supported; the refusal is a protocol answer, so
        // the client can tell a wrong request from a dead proxy. The reply
        // still carries the socket's localAddress as BND, like the original's
        // `socks5ResponseConnectWithStatus:`.
        let rep = socks5_reply(c, 7);
        let _ = c.write_all(&rep);
        return Err(format!("unsupported cmd {}", req[1]));
    }
    let host = read_host(c, req[3])?;
    if host.is_empty() {
        // A zero-length domain is a malformed address, refused with 0x08.
        let rep = socks5_reply(c, 8);
        let _ = c.write_all(&rep);
        return Err("empty domain".into());
    }
    let pb = c.read_n(2).map_err(|e| e.to_string())?;
    let port = u16::from_be_bytes([pb[0], pb[1]]);
    // For ASSOCIATE the address is the client's hint (usually 0.0.0.0:0):
    // the original stores it for rule matching; the relay does not dial it.
    Ok(if req[1] == 0x03 {
        Request::socks5_udp(format!("{host}:{port}"))
    } else {
        Request::socks5(format!("{host}:{port}"))
    })
}

/// `socks5AuthWithData:` — the RFC 1929 block `[01][ulen][user][plen][pass]`.
/// A bad version or a zero-length field is answered `[01, 01]` outright; a
/// complete block answers `[01, !valid]`, and a failure closes the socket.
fn userpass(c: &mut Conn, auth: &ShareAuth) -> Result<bool, String> {
    let h = c.read_n(2).map_err(|e| e.to_string())?;
    if h[0] != 0x01 || h[1] == 0 {
        let _ = c.write_all(&[0x01, 0x01]);
        return Ok(false);
    }
    let user = c.read_n(h[1] as usize).map_err(|e| e.to_string())?;
    let p = c.read_n(1).map_err(|e| e.to_string())?;
    if p[0] == 0 {
        let _ = c.write_all(&[0x01, 0x01]);
        return Ok(false);
    }
    let pass = c.read_n(p[0] as usize).map_err(|e| e.to_string())?;
    let mut block = Vec::with_capacity(user.len() + pass.len() + 3);
    block.extend_from_slice(&h);
    block.extend_from_slice(&user);
    block.push(p[0]);
    block.extend_from_slice(&pass);
    let ok = auth.socks5_valid(&block);
    let _ = c.write_all(&[0x01, !ok as u8]);
    Ok(ok)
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
            if l[0] == 0 {
                return Ok(String::new());
            }
            let b = c.read_n(l[0] as usize).map_err(|e| e.to_string())?;
            Ok(String::from_utf8_lossy(&b).to_string())
        }
        other => {
            // 0x08 = address type not supported; BND is the localAddress too.
            let rep = socks5_reply(c, 8);
            let _ = c.write_all(&rep);
            Err(format!("bad atyp {other}"))
        }
    }
}
