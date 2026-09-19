//! Config loading. Two formats, one model:
//!
//! - JSON, the shape a Shadowrocket config uses (the DLWServer subset):
//!   `{"listen":"127.0.0.1:1080","servers":[{"type":"direct"}]}`
//! - the terse `key=value` form the smoke tests and hand runs use:
//!   ```
//!   listen=127.0.0.1:1080
//!   server=direct
//!   server=Shadowsocks,1.2.3.4,8388,password,aes-256-gcm
//!   server=Trojan,host,443,pw,,forward   # 6th field: chain through this node
//!   ```
//!
//! `load` picks by the first non-space character, so callers do not care.

use crate::backend::Server;
use std::fs;

#[derive(Clone, Debug, serde::Serialize, serde::Deserialize)]
pub struct Config {
    #[serde(default = "default_listen")]
    pub listen: String,
    #[serde(default)]
    pub servers: Vec<Server>,
}

fn default_listen() -> String {
    "127.0.0.1:1080".into()
}

impl Default for Config {
    fn default() -> Self {
        Config {
            listen: default_listen(),
            servers: vec![Server::default()],
        }
    }
}

impl Config {
    /// Fill in what a config may legitimately omit.
    fn normalise(&mut self) {
        if self.listen.is_empty() {
            self.listen = default_listen();
        }
        if self.servers.is_empty() {
            self.servers.push(Server::default());
        }
    }
}

/// Parse a config file, detecting the format.
pub fn load(path: &str) -> Result<Config, String> {
    let text = fs::read_to_string(path).map_err(|e| format!("read {path}: {e}"))?;
    parse(&text)
}

/// Parse config text in either format.
pub fn parse(text: &str) -> Result<Config, String> {
    let mut cfg = if text.trim_start().starts_with('{') {
        serde_json::from_str(text).map_err(|e| format!("json: {e}"))?
    } else {
        parse_pairs(text)?
    };
    cfg.normalise();
    Ok(cfg)
}

/// Serialise to JSON, for `-gen-config` and for round-trip tests.
pub fn to_json(cfg: &Config) -> Result<String, String> {
    serde_json::to_string_pretty(cfg).map_err(|e| e.to_string())
}

fn parse_pairs(text: &str) -> Result<Config, String> {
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
            "server" => cfg.servers.push(parse_server(v.trim())),
            other => return Err(format!("unknown key: {other}")),
        }
    }
    Ok(cfg)
}

/// `type[,host[,port[,password[,method[,forward]]]]]`
fn parse_server(v: &str) -> Server {
    let parts: Vec<&str> = v.split(',').map(|s| s.trim()).collect();
    let mut s = Server::default();
    s.kind = parts.first().copied().unwrap_or("direct").to_string();
    if parts.len() > 1 {
        s.host = parts[1].to_string();
    }
    if parts.len() > 2 {
        s.port = parts[2].parse().unwrap_or(0);
    }
    if parts.len() > 3 {
        s.password = parts[3].to_string();
    }
    if parts.len() > 4 {
        s.method = parts[4].to_string();
    }
    if parts.len() > 5 {
        s.forward = matches!(parts[5], "forward" | "1" | "true");
    }
    s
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
        assert!(!s.forward);
        let _ = fs::remove_file(p);
    }

    #[test]
    fn the_sixth_field_requests_chaining() {
        let p = write_tmp("fwd.txt", "listen=127.0.0.1:1080\nserver=Trojan,h,443,pw,,forward\n");
        let c = load(p.to_str().unwrap()).unwrap();
        assert!(c.servers[0].forward);
        assert_eq!(c.servers[0].method, "");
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

    #[test]
    fn json_uses_the_same_model_as_the_author_config() {
        let c = parse(
            r#"{
              "listen": "0.0.0.0:1080",
              "servers": [
                {"type": "direct"},
                {"type": "Shadowsocks", "host": "1.2.3.4", "port": 8388,
                 "password": "pw", "method": "aes-256-gcm", "forward": true}
              ]
            }"#,
        )
        .unwrap();
        assert_eq!(c.listen, "0.0.0.0:1080");
        assert_eq!(c.servers.len(), 2);
        assert_eq!(c.servers[0].kind, "direct");
        assert_eq!(c.servers[1].port, 8388);
        assert!(c.servers[1].forward);
    }

    #[test]
    fn omitted_json_fields_take_defaults() {
        let c = parse(r#"{"servers":[{"type":"direct"}]}"#).unwrap();
        assert_eq!(c.listen, "127.0.0.1:1080", "listen defaults");
        assert_eq!(c.servers[0].port, 0);
        assert!(!c.servers[0].forward);
        // An empty server list is a valid "use direct" request.
        let c = parse(r#"{"listen":"127.0.0.1:1"}"#).unwrap();
        assert_eq!(c.servers.len(), 1);
        assert_eq!(c.servers[0].kind, "direct");
    }

    #[test]
    fn json_round_trips_through_gen_config() {
        let before = Config {
            listen: "127.0.0.1:1080".into(),
            servers: vec![
                Server::default(),
                Server {
                    kind: "Trojan".into(),
                    host: "example.com".into(),
                    port: 443,
                    password: "pw".into(),
                    method: String::new(),
                    forward: true,
                },
            ],
        };
        let text = to_json(&before).unwrap();
        let after = parse(&text).unwrap();
        assert_eq!(after.listen, before.listen);
        assert_eq!(after.servers.len(), 2);
        assert_eq!(after.servers[1].kind, "Trojan");
        assert_eq!(after.servers[1].port, 443);
        assert!(after.servers[1].forward);
    }

    #[test]
    fn malformed_json_is_reported_as_json() {
        let e = parse("{ not json }").err().expect("bad json");
        assert!(e.starts_with("json:"), "got: {e}");
    }
}

