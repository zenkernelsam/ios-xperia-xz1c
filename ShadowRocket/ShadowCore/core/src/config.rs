//! Minimal config model (subset of DLWServer). Hand-rolled JSON-free for F1:
//! a tiny line/JSON-ish loader is avoided; we accept a simple format:
//!   listen=127.0.0.1:1080
//!   server=direct
//!   server=Shadowsocks,1.2.3.4,8388,password,aes-256-gcm
//! (JSON support arrives with serde in a later step.)

use std::fs;

#[derive(Clone, Debug)]
pub struct Server {
    pub kind: String,
    pub host: String,
    pub port: u16,
    pub password: String,
    pub method: String,
}

impl Default for Server {
    fn default() -> Self {
        Server { kind: "direct".into(), host: String::new(), port: 0, password: String::new(), method: String::new() }
    }
}

#[derive(Clone, Debug)]
pub struct Config {
    pub listen: String,
    pub servers: Vec<Server>,
}

impl Default for Config {
    fn default() -> Self {
        Config { listen: "127.0.0.1:1080".into(), servers: vec![Server::default()] }
    }
}

/// Parse the simple `key=value` config described above.
pub fn load(path: &str) -> Result<Config, String> {
    let text = fs::read_to_string(path).map_err(|e| format!("read {path}: {e}"))?;
    let mut cfg = Config::default();
    cfg.servers.clear();
    for line in text.lines() {
        let line = line.trim();
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        let (k, v) = line.split_once('=').ok_or_else(|| format!("bad line: {line}"))?;
        match k.trim() {
            "listen" => cfg.listen = v.trim().to_string(),
            "server" => {
                let parts: Vec<&str> = v.split(',').map(|s| s.trim()).collect();
                let mut s = Server::default();
                s.kind = parts.first().copied().unwrap_or("direct").to_string();
                if parts.len() > 1 { s.host = parts[1].to_string(); }
                if parts.len() > 2 { s.port = parts[2].parse().unwrap_or(0); }
                if parts.len() > 3 { s.password = parts[3].to_string(); }
                if parts.len() > 4 { s.method = parts[4].to_string(); }
                cfg.servers.push(s);
            }
            other => return Err(format!("unknown key: {other}")),
        }
    }
    if cfg.servers.is_empty() {
        cfg.servers.push(Server::default());
    }
    Ok(cfg)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn write_tmp(name: &str, body: &str) -> std::path::PathBuf {
        let p = std::env::temp_dir().join(format!("sc_cfg_{}_{name}", std::process::id()));
        fs::write(&p, body).unwrap();
        p
    }

    #[test]
    fn parses_listen_and_server() {
        let p = write_tmp("ok.txt", "# c\nlisten=127.0.0.1:1080\nserver=Shadowsocks,1.2.3.4,8388,pw,aes-256-gcm\n");
        let c = load(p.to_str().unwrap()).unwrap();
        assert_eq!(c.listen, "127.0.0.1:1080");
        let s = &c.servers[0];
        assert_eq!(s.kind, "Shadowsocks");
        assert_eq!(s.host, "1.2.3.4");
        assert_eq!(s.port, 8388);
        assert_eq!(s.password, "pw");
        assert_eq!(s.method, "aes-256-gcm");
        let _ = fs::remove_file(p);
    }

    #[test]
    fn empty_config_falls_back_to_direct() {
        let p = write_tmp("empty.txt", "\n\n");
        let c = load(p.to_str().unwrap()).unwrap();
        assert_eq!(c.servers.len(), 1);
        assert_eq!(c.servers[0].kind, "direct");
        let _ = fs::remove_file(p);
    }

    #[test]
    fn unknown_key_is_rejected() {
        let p = write_tmp("bad.txt", "nonsense=1\n");
        assert!(load(p.to_str().unwrap()).is_err());
        let _ = fs::remove_file(p);
    }
}
