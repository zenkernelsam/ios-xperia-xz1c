//! ATYP address encoding shared by SS/Trojan (mirrors the wire format in
//! PORT_SPEC: ATYP 1=IPv4 / 3=domain / 4=IPv6, then 2-byte BE port).

use std::net::IpAddr;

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
}
