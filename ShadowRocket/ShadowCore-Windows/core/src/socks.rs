//! ATYP address encoding shared by SS/Trojan (mirrors the wire format in
//! PORT_SPEC: ATYP 1=IPv4 / 3=domain / 4=IPv6, then 2-byte BE port).

use std::net::{IpAddr, Ipv4Addr, Ipv6Addr};

pub fn encode_addr(target: &str) -> Result<Vec<u8>, String> {
    let (host, port_s) = target
        .rsplit_once(':')
        .ok_or_else(|| format!("bad target {target}"))?;
    // "[::1]:443" -> "::1"; bracketed form keeps the port split unambiguous.
    let host = host
        .strip_prefix('[')
        .and_then(|h| h.strip_suffix(']'))
        .unwrap_or(host);
    let port: u16 = port_s.parse().map_err(|_| format!("bad port {port_s}"))?;
    let mut out = Vec::with_capacity(1 + host.len() + 3);
    match host.parse::<IpAddr>() {
        Ok(IpAddr::V4(v4)) => {
            out.push(1);
            out.extend_from_slice(&v4.octets());
        }
        Ok(IpAddr::V6(v6)) => {
            out.push(4);
            out.extend_from_slice(&v6.octets());
        }
        Err(_) => {
            if host.len() > 255 {
                return Err("domain too long".into());
            }
            out.push(3);
            out.push(host.len() as u8);
            out.extend_from_slice(host.as_bytes());
        }
    }
    out.extend_from_slice(&port.to_be_bytes());
    Ok(out)
}

/// The inverse of `encode_addr`, shared by the SOCKS5 UDP header (after the
/// 3-byte RSV/FRAG prefix) and the SS UDP payload (at offset 0) - both carry
/// `ATYP | addr | port`. Returns `(host, port, atyp, consumed)`, `None` when
/// the buffer cannot hold a whole address. This is the author's
/// `socks5ParseAddress:host:port:type:`.
pub fn decode_addr(buf: &[u8]) -> Option<(String, u16, u8, usize)> {
    let atyp = *buf.first()?;
    match atyp {
        1 => {
            if buf.len() < 7 {
                return None;
            }
            let host = Ipv4Addr::new(buf[1], buf[2], buf[3], buf[4]).to_string();
            let port = u16::from_be_bytes([buf[5], buf[6]]);
            Some((host, port, 1, 7))
        }
        4 => {
            if buf.len() < 19 {
                return None;
            }
            let mut oct = [0u8; 16];
            oct.copy_from_slice(&buf[1..17]);
            let host = Ipv6Addr::from(oct).to_string();
            let port = u16::from_be_bytes([buf[17], buf[18]]);
            Some((host, port, 4, 19))
        }
        3 => {
            let n = *buf.get(1)? as usize;
            if n == 0 || buf.len() < 2 + n + 2 {
                return None;
            }
            let host = String::from_utf8_lossy(&buf[2..2 + n]).to_string();
            let port = u16::from_be_bytes([buf[2 + n], buf[3 + n]]);
            Some((host, port, 3, 2 + n + 2))
        }
        _ => None,
    }
}

/// `encode_addr` for a host/port pair already split apart, preserving the
/// address family the way the client's ATYP spelled it: a literal v4 stays
/// ATYP 1, a literal v6 stays ATYP 4, anything else is carried as a domain.
pub fn encode_addr_parts(host: &str, port: u16) -> Result<Vec<u8>, String> {
    let mut out = Vec::with_capacity(host.len() + 4);
    match host.parse::<IpAddr>() {
        Ok(IpAddr::V4(v4)) => {
            out.push(1);
            out.extend_from_slice(&v4.octets());
        }
        Ok(IpAddr::V6(v6)) => {
            out.push(4);
            out.extend_from_slice(&v6.octets());
        }
        Err(_) => {
            if host.is_empty() || host.len() > 255 {
                return Err(format!("bad domain {host:?}"));
            }
            out.push(3);
            out.push(host.len() as u8);
            out.extend_from_slice(host.as_bytes());
        }
    }
    out.extend_from_slice(&port.to_be_bytes());
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::encode_addr;

    #[test]
    fn ipv4_is_atyp_1() {
        assert_eq!(
            encode_addr("1.2.3.4:8388").unwrap(),
            vec![1, 1, 2, 3, 4, 0x20, 0xc4]
        );
    }

    #[test]
    fn domain_is_atyp_3_with_length_prefix() {
        let got = encode_addr("example.com:53").unwrap();
        assert_eq!(got[0], 3);
        assert_eq!(got[1], 11);
        assert_eq!(&got[2..13], b"example.com");
        assert_eq!(&got[13..], &[0x00, 0x35]);
    }

    #[test]
    fn ipv6_is_atyp_4() {
        let got = encode_addr("[::1]:443").unwrap();
        assert_eq!(got[0], 4);
        assert_eq!(got.len(), 1 + 16 + 2);
        assert_eq!(got[16], 0x01); // last octet of ::1
        assert_eq!(&got[17..], &[0x01, 0xbb]); // port 443
    }

    #[test]
    fn rejects_bad_target() {
        assert!(encode_addr("no-port").is_err());
        assert!(encode_addr("host:notaport").is_err());
    }

    /// `decode_addr` reads back what `encode_addr` wrote, in every shape.
    #[test]
    fn decode_is_the_inverse_of_encode() {
        for target in ["1.2.3.4:53", "example.com:443", "[::1]:8080"] {
            let wire = super::encode_addr(target).unwrap();
            let (host, port, _atyp, used) = super::decode_addr(&wire).unwrap();
            assert_eq!(used, wire.len(), "{target}: consumed");
            assert_eq!(format!("{host}:{port}"), target.replace(['[', ']'], ""));
        }
        // Short buffers and bad ATYP are None, not a panic.
        assert!(super::decode_addr(&[]).is_none());
        assert!(super::decode_addr(&[1, 2, 3]).is_none());
        assert!(super::decode_addr(&[9, 0]).is_none());
        assert!(super::decode_addr(&[3, 0]).is_none()); // empty domain
    }

    #[test]
    fn encode_parts_keeps_the_family() {
        assert_eq!(
            &super::encode_addr_parts("8.8.8.8", 53).unwrap()[..5],
            &[1, 8, 8, 8, 8]
        );
        assert_eq!(super::encode_addr_parts("::1", 80).unwrap()[0], 4);
        assert_eq!(super::encode_addr_parts("a.b", 1).unwrap()[0], 3);
        assert!(super::encode_addr_parts("", 1).is_err());
    }
}
