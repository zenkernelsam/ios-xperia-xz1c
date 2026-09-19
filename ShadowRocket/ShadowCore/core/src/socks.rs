//! ATYP address encoding shared by SS/Trojan (mirrors the wire format in
//! PORT_SPEC: ATYP 1=IPv4 / 3=domain / 4=IPv6, then 2-byte BE port).

use std::net::IpAddr;

pub fn encode_addr(target: &str) -> Result<Vec<u8>, String> {
    let (host, port_s) = target.rsplit_once(':').ok_or_else(|| format!("bad target {target}"))?;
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
