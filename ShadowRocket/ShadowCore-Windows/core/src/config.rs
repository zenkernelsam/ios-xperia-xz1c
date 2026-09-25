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
use std::net::{Ipv4Addr, SocketAddr};

/// TUN mode: intercept traffic on a device instead of listening on a socket.
///
/// Creating the interface needs root (or a VpnService fd), so this is opt-in
/// through the config rather than the default.
#[derive(Clone, Debug, serde::Serialize, serde::Deserialize)]
pub struct TunConfig {
    /// Address the stack answers on, and the address the peer route points at.
    pub address: Ipv4Addr,
    #[serde(default = "default_prefix")]
    pub prefix: u8,
    /// Port to intercept. One smoltcp socket serves one connection, so the
    /// listener is bound to a specific port rather than to all of them.
    #[serde(default = "default_tun_port")]
    pub port: u16,
    /// Interface unit; 0 lets the OS pick the next free one.
    #[serde(default)]
    pub unit: u32,
    /// Upstream resolver for the DNS hijack: a query to port 53 is answered locally with a
    /// fake address, and the name behind that address is what an outbound flow is dialled
    /// with.
    ///
    /// Absent means no hijack at all, which is deliberate rather than a default: fake-IP mode
    /// without a resolver answers every name with an address that nothing can reach, which
    /// turns a working device into one that resolves nothing.
    #[serde(default)]
    pub dns: Option<SocketAddr>,
    /// `stun-response-ip` (falling back to `stun-response-ip-if-reject` in the
    /// original): when set, a STUN probe is answered locally claiming this as the
    /// mapped address. Unset means probes travel like any other datagram, unless
    /// `disable_stun` rejects them.
    #[serde(default)]
    pub stun_response_ip: Option<Ipv4Addr>,
    /// The original's `disableSTUN` app-group toggle: a STUN probe is rejected
    /// outright instead of being answered or forwarded.
    #[serde(default)]
    pub disable_stun: bool,
    /// `block-quic = all` (`isBlockAllQUIC`): UDP to port 443 is rejected at the demux.
    /// The other policies (`all-proxy`, `always-allow`) feed the rule engine and are
    /// accepted but do not block here.
    #[serde(default)]
    pub block_quic: bool,
    /// `hijack-dns`: destinations outside the fake-IP pool whose queries are still
    /// answered locally - `addr:port` rules, `*` for the address, port `0` for any
    /// (`udp::HijackDns` documents the original's rule shape).
    #[serde(skip)]
    pub hijack_dns: crate::udp::HijackDns,
}

fn default_prefix() -> u8 {
    24
}
fn default_tun_port() -> u16 {
    80
}

#[derive(Clone, Debug, serde::Serialize, serde::Deserialize)]
pub struct Config {
    #[serde(default = "default_listen")]
    pub listen: String,
    #[serde(default)]
    pub servers: Vec<Server>,
    /// When set, run as a TUN proxy instead of a listening proxy.
    #[serde(default)]
    pub tun: Option<TunConfig>,
    /// Inline `[Rule]`-syntax rules for the decision engine (`rules::load`
    /// documents the line format). The original keeps them compiled in a
    /// trie; the text compiles to the same tables here.
    #[serde(default)]
    pub rules: Option<String>,
    /// A file of rules in the same syntax, loaded after the inline ones so a
    /// deployment can keep a static block and a managed file.
    #[serde(default)]
    pub rule_file: Option<String>,
    /// The upstreams a resolve-gated rule detour asks — `dns-server` in the
    /// original's `[General]`, a comma-separated list in the `DLWDNSServer`
    /// grammar (`host[:port]`, `udp://`, `tcp://`, `tls://`/`dot://`, `https://`,
    /// `quic://`/`doq://`, `sdns://`, each optionally `#key=value` tagged).
    /// Without it a resolve-gated name resolves to nothing, the way a device
    /// with no DNS configured does.
    #[serde(default)]
    pub dns_server: Vec<String>,
    /// `direct-dns-server` — the pool asked through the direct route.
    #[serde(default)]
    pub direct_dns_server: Vec<String>,
    /// `fallback-dns-server` — the last resort.
    #[serde(default)]
    pub fallback_dns_server: Vec<String>,
    /// `proxy-dns-server` — the pool resolved through the proxy (parsed and
    /// stored; the proxy route itself is not wired yet).
    #[serde(default)]
    pub proxy_dns_server: Vec<String>,
    /// `ipv6-pober-server` — the host `DLWDNSIPv6Probe` resolves (AAAA-only)
    /// and then TCP-connects on :443 to prove a working IPv6 route. Without
    /// it the probe answers disabled and want-AAAA queries degrade to IP4P.
    #[serde(default)]
    pub ipv6_pober_server: Option<String>,
    /// `dns-direct-system` — `DLWRuleManager.isDNSDirectSystem`: the
    /// `resolve:` tail names the `system` pool when nothing else chose one.
    #[serde(default)]
    pub dns_direct_system: bool,
    /// `allow-dns-probe` — `DLWRuleManager.allowDNSProbe`: a freshly
    /// connected upstream socket first carries an A query for
    /// `ipv6-pober-server` and is marked failed when the probe cannot ride it.
    #[serde(default)]
    pub allow_dns_probe: bool,
    /// `ipv6` — `DLWRuleManager.isIPv6Enable`: the v6 opt-in narrows
    /// `supportsIPv6` to the network path's own claim.
    #[serde(default)]
    pub ipv6: bool,
    /// `ipv6-only-if-no-ipv4-dns` — `DLWRuleManager.allowIPv6Only`: a
    /// v6-capable path with no IPv4 resolver reports `supportsIPv4 = 0`.
    #[serde(default)]
    pub ipv6_only_if_no_ipv4_dns: bool,
    /// Explicit path to the country database (`GeoLite2-Country.mmdb` in the
    /// original, found beside the rules). Overrides the rules-dir lookup.
    #[serde(default)]
    pub geoip_mmdb: Option<String>,
    /// Explicit path to the ASN database (`GeoLite2-ASN.mmdb`). Same override.
    #[serde(default)]
    pub asn_mmdb: Option<String>,
    /// `control_key` — the 32-byte network-data encryption key for the
    /// gateway:80 control channel, as 64 hex characters. The original keeps it
    /// in the app-group defaults and generates it on first run; here it is
    /// provisioned, or generated per start and logged once when absent.
    #[serde(default)]
    pub control_key: Option<String>,
}

fn default_listen() -> String {
    "127.0.0.1:1080".into()
}

impl Default for Config {
    fn default() -> Self {
        Config {
            listen: default_listen(),
            servers: vec![Server::default()],
            tun: None,
            rules: None,
            rule_file: None,
            dns_server: Vec::new(),
            direct_dns_server: Vec::new(),
            fallback_dns_server: Vec::new(),
            proxy_dns_server: Vec::new(),
            ipv6_pober_server: None,
            dns_direct_system: false,
            allow_dns_probe: false,
            ipv6: false,
            ipv6_only_if_no_ipv4_dns: false,
            geoip_mmdb: None,
            asn_mmdb: None,
            control_key: None,
        }
    }
}

impl Config {
    /// Fill in what a config may legitimately omit, and reject what it must not
    /// get wrong. Checking here covers both the key=value and the JSON form.
    fn normalise(&mut self) -> Result<(), String> {
        if self.listen.is_empty() {
            self.listen = default_listen();
        }
        if self.servers.is_empty() {
            self.servers.push(Server::default());
        }
        if let Some(tun) = &self.tun {
            if tun.prefix > 32 {
                return Err(format!(
                    "tun prefix {} is not a valid IPv4 prefix length",
                    tun.prefix
                ));
            }
            if tun.address.is_unspecified() {
                return Err("tun needs a concrete address".into());
            }
        }
        if let Some(key) = &self.control_key {
            crate::control::parse_key(key).map_err(|e| format!("control_key: {e}"))?;
        }
        for s in &mut self.servers {
            s.derive_random_hosts();
        }
        Ok(())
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
    cfg.normalise()?;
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
        let (k, v) = line
            .split_once('=')
            .ok_or_else(|| format!("bad line: {line}"))?;
        match k.trim() {
            "listen" => cfg.listen = v.trim().to_string(),
            "server" => cfg.servers.push(parse_server(v.trim())),
            // The rule file for the decision engine; inline rules stay a
            // JSON-only form because a `key=value` line cannot carry them.
            "rule_file" => cfg.rule_file = Some(v.trim().to_string()),
            // The MMDB databases the GEOIP/IP-ASN tiers read.
            "geoip_mmdb" => cfg.geoip_mmdb = Some(v.trim().to_string()),
            "asn_mmdb" => cfg.asn_mmdb = Some(v.trim().to_string()),
            // `dns-server` and its sibling pools: comma-separated upstream lists
            // in the `DLWDNSServer` grammar, parsed when the resolver is built.
            "dns_server" => cfg
                .dns_server
                .extend(v.split(',').map(|s| s.trim().to_string())),
            "direct_dns_server" => cfg
                .direct_dns_server
                .extend(v.split(',').map(|s| s.trim().to_string())),
            "fallback_dns_server" => cfg
                .fallback_dns_server
                .extend(v.split(',').map(|s| s.trim().to_string())),
            "proxy_dns_server" => cfg
                .proxy_dns_server
                .extend(v.split(',').map(|s| s.trim().to_string())),
            // `ipv6-pober-server` — the IPv6 probe's resolve+connect host.
            "ipv6_pober_server" => cfg.ipv6_pober_server = Some(v.trim().to_string()),
            // `dns-direct-system` — `isDNSDirectSystem`, `true` or absent.
            "dns_direct_system" => cfg.dns_direct_system = v.trim() == "true",
            "allow_dns_probe" => cfg.allow_dns_probe = v.trim() == "true",
            "ipv6" => cfg.ipv6 = v.trim() == "true",
            "ipv6_only_if_no_ipv4_dns" => cfg.ipv6_only_if_no_ipv4_dns = v.trim() == "true",
            // The 32-byte control-channel key, 64 hex characters — the
            // app-group `NetworkDataEncryptionKey` provisioned directly.
            "control_key" => cfg.control_key = Some(v.trim().to_string()),
            // Applies to the server just parsed, so the simple format can still
            // carry the two fields a JSON config sets directly.
            "sni" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "sni needs a server= line first".to_string())?;
                s.sni = v.trim().to_string();
            }
            "cert" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "cert needs a server= line first".to_string())?;
                s.cert = v.trim().to_string();
            }
            // tun=<address>/<prefix>
            "tun" => {
                let (addr, prefix) = v.trim().split_once('/').unwrap_or((v.trim(), "24"));
                let address: Ipv4Addr = addr
                    .parse()
                    .map_err(|_| format!("bad tun address {addr:?}"))?;
                let prefix: u8 = prefix
                    .parse()
                    .map_err(|_| format!("bad tun prefix {prefix:?}"))?;
                let mut tun = cfg.tun.unwrap_or(TunConfig {
                    address,
                    prefix,
                    port: default_tun_port(),
                    unit: 0,
                    dns: None,
                    stun_response_ip: None,
                    disable_stun: false,
                    block_quic: false,
                    hijack_dns: crate::udp::HijackDns::default(),
                });
                tun.address = address;
                tun.prefix = prefix;
                cfg.tun = Some(tun);
            }
            "tun_port" => {
                let port: u16 = v
                    .trim()
                    .parse()
                    .map_err(|_| format!("bad tun_port {v:?}"))?;
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_port needs a tun= line first".to_string())?;
                tun.port = port;
                cfg.tun = Some(tun);
            }
            "tun_unit" => {
                let unit: u32 = v
                    .trim()
                    .parse()
                    .map_err(|_| format!("bad tun_unit {v:?}"))?;
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_unit needs a tun= line first".to_string())?;
                tun.unit = unit;
                cfg.tun = Some(tun);
            }
            // The upstream resolver for the DNS hijack, `host:port`.
            "tun_dns" => {
                let upstream: SocketAddr = v
                    .trim()
                    .parse()
                    .map_err(|_| format!("bad tun_dns {v:?}: expected host:port"))?;
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_dns needs a tun= line first".to_string())?;
                tun.dns = Some(upstream);
                cfg.tun = Some(tun);
            }
            // `stun-response-ip`, with `stun-response-ip-if-reject` as its fallback
            // exactly like the original reads them.
            "stun_response_ip" | "stun_response_ip_if_reject" => {
                let ip: Ipv4Addr = v
                    .trim()
                    .parse()
                    .map_err(|_| format!("bad {k} {v:?}: expected an IPv4 address"))?;
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| format!("{k} needs a tun= line first"))?;
                if k == "stun_response_ip" || tun.stun_response_ip.is_none() {
                    tun.stun_response_ip = Some(ip);
                }
                cfg.tun = Some(tun);
            }
            "disable_stun" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "disable_stun needs a tun= line first".to_string())?;
                tun.disable_stun = v.trim() == "true";
                cfg.tun = Some(tun);
            }
            // `block-quic`: only `all` is `isBlockAllQUIC`; the rest parse and pass.
            "block_quic" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "block_quic needs a tun= line first".to_string())?;
                tun.block_quic = v.trim() == "all";
                cfg.tun = Some(tun);
            }
            // `hijack-dns`: `addr:port` rules - `*` wildcards the address and a port
            // that does not parse becomes 0, which is the any-port marker.
            "hijack_dns" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "hijack_dns needs a tun= line first".to_string())?;
                for part in v.split(',').map(|s| s.trim()).filter(|s| !s.is_empty()) {
                    // The original's `addRule:` only takes two-part rules; a bare
                    // address is dropped, and this does the same.
                    let Some((addr, port)) = part.rsplit_once(':') else {
                        continue;
                    };
                    let port = port.parse::<u16>().unwrap_or(0);
                    match addr {
                        "*" => tun.hijack_dns.add(None, port),
                        _ => {
                            let ip: Ipv4Addr = addr
                                .parse()
                                .map_err(|_| format!("bad hijack_dns address {addr:?}"))?;
                            tun.hijack_dns.add(Some(ip), port);
                        }
                    }
                }
                cfg.tun = Some(tun);
            }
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
    if parts.len() > 6 {
        s.tls = matches!(parts[6], "tls" | "1" | "true");
    }
    // `key=value` parts at position >= 4 carry the fields the positional
    // form cannot reach (a cipher name never contains '='):
    // `server=Snell,h,p,psk,,,version=4,obfs=http`.
    for part in &parts[4.min(parts.len())..] {
        let Some((k, v)) = part.split_once('=') else {
            continue;
        };
        match k.trim() {
            "version" | "proto" => s.version = v.trim().parse().unwrap_or(0),
            // `parseProxyWithName:value:` stores the cipher under `method`;
            // `always-use-connect` rewrites it to `connect`, which the HTTP
            // backend reads as its mode switch.
            "method" => s.method = v.trim().to_string(),
            "always-use-connect" | "always_use_connect" => {
                if matches!(v.trim(), "1" | "true") {
                    s.method = "connect".to_string();
                }
            }
            "obfs" => s.obfs = v.trim().to_string(),
            "mode" => s.mode = v.trim().to_string(),
            "udp" => s.udp = v.trim().parse().unwrap_or(0),
            // `udp-relay=true` → `udp` NSNumber(true) in the reader.
            "udp-relay" | "udp_relay" => {
                s.udp = matches!(v.trim(), "1" | "true") as u8;
            }
            // All three aliases land on `allowInsecure`.
            "skip-cert-verify"
            | "skip_cert_verify"
            | "skip-common-name-verify"
            | "skip_common_name_verify"
            | "insecure" => {
                s.allow_insecure = matches!(v.trim(), "1" | "true");
            }
            "uot" => s.uot = v.trim().parse().unwrap_or(0),
            "user" => s.user = v.trim().to_string(),
            "padding" => s.padding = matches!(v.trim(), "1" | "true"),
            // `reuse=true` maps to `mux` in the original's config reader
            // (`+[DLWConfigReader parseProxyWithName:value:]` Snell branch).
            "reuse" | "mux" => s.mux = matches!(v.trim(), "1" | "true"),
            // `xtls=1` — the `supportsMux` gate that keeps VLESS XTLS off the
            // mux socket.
            "xtls" => s.xtls = matches!(v.trim(), "1" | "true"),
            // `plugin=kcptun` / `pluginParam={...}` — the plugin name and its
            // option dict (`supportsPluginMux`/`isSingleQuic` inputs).
            "plugin" => s.plugin = v.trim().to_string(),
            "plugin-param" | "pluginParam" => s.plugin_param = percent_decode(v.trim()),
            "path" => s.path = v.trim().to_string(),
            // `peer`/`sni`/`server-name` all write the single `peer` key in
            // the reader; the backends' SNI and :authority both derive from
            // it, so both fields take the value.
            "peer" | "sni" | "server-name" | "server_name" => {
                s.peer = v.trim().to_string();
                s.sni = s.peer.clone();
            }
            // A ';'-separated list — commas are the positional separator.
            "randomhost" | "randomhosts" => {
                s.random_hosts = v
                    .split(';')
                    .map(|h| h.trim().to_string())
                    .filter(|h| !h.is_empty())
                    .collect()
            }
            // The original takes a JSON dict (`{"headers":{...}}`); commas
            // cannot ride the positional syntax, so the value is
            // percent-encoded and decoded here.
            "obfs-param" | "obfsParam" => s.obfs_param = percent_decode(v.trim()),
            // `congestion-controller(_)` → `proto` (Juicity/TUIC QUIC);
            // `transport=udp` → `proto` (Mieru). Same target field.
            "congestion-controller" | "congestion_controller" => s.proto = v.trim().to_string(),
            // `uuid` → `user` (the reader's Juicity-scoped remap; other
            // types carry the uuid through `password` or JSON `uuid`).
            "uuid" if s.kind == "Juicity" => s.user = v.trim().to_string(),
            "uuid" => s.uuid = v.trim().to_string(),
            // `pinned-certchain-sha256`/`pinSHA256` → `hpkp`.
            "pinSHA256" | "pinned-certchain-sha256" | "pinned_certchain_sha256" => {
                s.hpkp = v.trim().to_string()
            }
            // SSH: `idle-timeout` → `keepalive` (seconds).
            "idle-timeout" | "idle_timeout" => s.keepalive = v.trim().parse().unwrap_or(0),
            // `ws-path` → `path` (the reader defaults "/" when absent — the
            // empty `path` field already yields "/" downstream).
            "ws-path" | "ws_path" => s.path = v.trim().to_string(),
            // `ws=true`/`websocket=true` → `obfs=websocket`; the reader's ws
            // arm also clears `obfsParam` outright.
            "ws" | "websocket" => {
                if matches!(v.trim(), "1" | "true") {
                    s.obfs = "websocket".to_string();
                    s.obfs_param.clear();
                }
            }
            // `obfs-host`/`obfs-password` → the bare `obfsParam` string
            // (`-[DLWServerObfsParameters initWithString:obfs:]` reads a
            // non-JSON value as `host`; salamander takes the raw bytes).
            "obfs-host" | "obfs_host" | "obfs-password" | "obfs_password" => {
                if s.obfs_param.is_empty() {
                    s.obfs_param = v.trim().to_string();
                }
            }
            // `obfs-uri` → `path`.
            "obfs-uri" | "obfs_uri" => s.path = v.trim().to_string(),
            // `transport=xhttp` → `obfs=xhttp`; `extra={json}` merges into
            // `obfsParam` (a bare obfsParam normalizes to `{"host":s}` first).
            "transport" if v.trim() == "xhttp" => s.obfs = "xhttp".to_string(),
            "extra" => {
                if let Ok(serde_json::Value::Object(extra)) =
                    serde_json::from_str::<serde_json::Value>(v.trim())
                {
                    let mut base = if s.obfs_param.starts_with('{') {
                        serde_json::from_str::<serde_json::Value>(&s.obfs_param)
                            .ok()
                            .and_then(|v| v.as_object().cloned())
                            .unwrap_or_default()
                    } else if s.obfs_param.is_empty() {
                        serde_json::Map::new()
                    } else {
                        serde_json::Map::from_iter([(
                            "host".to_string(),
                            serde_json::Value::String(s.obfs_param.clone()),
                        )])
                    };
                    for (k, v) in extra {
                        base.insert(k, v);
                    }
                    s.obfs_param = serde_json::Value::Object(base).to_string();
                }
            }
            // Mieru: `transport` picks "udp" (the JSON field is `proto`,
            // which the positional form already uses for the Snell version).
            "transport" => s.proto = v.trim().to_string(),
            // Mieru `ota` — the user-hint nonce stamp.
            "ota" => s.ota = matches!(v.trim(), "1" | "true"),
            _ => {}
        }
    }
    s
}

/// `%XX` decoding for the `obfs-param` JSON, which cannot carry raw commas
/// through the positional `k=v` split.
fn percent_decode(v: &str) -> String {
    let b = v.as_bytes();
    let mut out = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        let hex = (|| {
            if b[i] != b'%' || i + 2 >= b.len() {
                return None;
            }
            let h = u8::from_str_radix(&v[i + 1..i + 2], 16).ok()?;
            let l = u8::from_str_radix(&v[i + 2..i + 3], 16).ok()?;
            Some(h << 4 | l)
        })();
        match hex {
            Some(byte) => {
                out.push(byte);
                i += 3;
            }
            None => {
                out.push(b[i]);
                i += 1;
            }
        }
    }
    String::from_utf8_lossy(&out).into_owned()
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
        let p = write_tmp(
            "ok.txt",
            "# c\nlisten=127.0.0.1:1080\nserver=Shadowsocks,1.2.3.4,8388,pw,aes-256-gcm\n",
        );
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
        let p = write_tmp(
            "fwd.txt",
            "listen=127.0.0.1:1080\nserver=Trojan,h,443,pw,,forward\n",
        );
        let c = load(p.to_str().unwrap()).unwrap();
        assert!(c.servers[0].forward);
        assert_eq!(c.servers[0].method, "");
        let _ = fs::remove_file(p);
    }

    /// `always-use-connect` rewrites `method` to `connect`, the switch the
    /// HTTP backend reads; a plain `method=` value carries through.
    #[test]
    fn method_options_land_on_the_server() {
        let c = parse("server=HTTP,h,80,,,always-use-connect=true\n").unwrap();
        assert_eq!(c.servers[0].method, "connect");
        let c = parse("server=SS,h,443,pw,method=aes-256-gcm\n").unwrap();
        assert_eq!(c.servers[0].method, "aes-256-gcm");
        // The reader's allowInsecure aliases and udp-relay bool.
        let c = parse("server=HTTP,h,443,,,skip-cert-verify=true,udp-relay=true\n").unwrap();
        assert!(c.servers[0].allow_insecure);
        assert_eq!(c.servers[0].udp, 1);
        let c = parse("server=HTTP,h,443,,,insecure=1\n").unwrap();
        assert!(c.servers[0].allow_insecure);
    }

    /// `parseObfsParam` — a bare `obfsParam` string is the host, which feeds
    /// `randomHosts` split on `;,\n\r\t `; a `{...}` dict contributes `host`
    /// as a single entry. `obfs-host`/`obfs-uri` map through the reader.
    #[test]
    fn obfs_param_host_feeds_random_hosts() {
        let c = parse("server=SS,h,443,pw,,obfs=http,obfs-host=a.test;b.test\n").unwrap();
        let s = &c.servers[0];
        assert_eq!(s.obfs_param, "a.test;b.test");
        assert_eq!(s.random_hosts, ["a.test", "b.test"]);
        let c = parse(
            r#"{"servers":[{"type":"SS","host":"h","port":443,"password":"pw",
                        "obfs":"http","obfs_param":"{\"host\":\"cdn.test\"}"}]}"#,
        )
        .unwrap();
        assert_eq!(c.servers[0].random_hosts, ["cdn.test"]);
        // `obfs-uri` lands on `path`; an explicit `randomhosts` list wins.
        let c = parse("server=SS,h,443,pw,,obfs-uri=/img,randomhosts=x.test\n").unwrap();
        assert_eq!(c.servers[0].path, "/img");
        assert_eq!(c.servers[0].random_hosts, ["x.test"]);
    }

    #[test]
    fn tls_settings_parse_from_both_formats() {
        // The simple format takes tls as a field and the rest as lines that
        // apply to the server just given.
        let c = parse("server=Trojan,h,443,pw,,,tls\nsni=h\ncert=/tmp/node.der\n").unwrap();
        let s = &c.servers[0];
        assert!(s.tls);
        assert_eq!(s.sni, "h");
        assert_eq!(s.cert, "/tmp/node.der");

        let c = parse(
            r#"{"servers":[{"type":"Trojan","host":"h","port":443,
                        "password":"pw","tls":true,"sni":"h","cert":"/tmp/node.der"}]}"#,
        )
        .unwrap();
        assert!(c.servers[0].tls);
        assert_eq!(c.servers[0].cert, "/tmp/node.der");

        // Plaintext configs leave it off.
        assert!(!parse("server=direct\n").unwrap().servers[0].tls);
        // A line that attaches to nothing is refused rather than ignored.
        assert!(parse("cert=/tmp/x.der\n").is_err());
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
            tun: None,
            rules: None,
            rule_file: None,
            dns_server: Vec::new(),
            direct_dns_server: Vec::new(),
            fallback_dns_server: Vec::new(),
            proxy_dns_server: Vec::new(),
            ipv6_pober_server: None,
            dns_direct_system: false,
            allow_dns_probe: false,
            ipv6: false,
            ipv6_only_if_no_ipv4_dns: false,
            geoip_mmdb: None,
            asn_mmdb: None,
            control_key: None,
            servers: vec![
                Server::default(),
                Server {
                    kind: "Trojan".into(),
                    host: "example.com".into(),
                    port: 443,
                    password: "pw".into(),
                    method: String::new(),
                    forward: true,
                    tls: false,
                    sni: String::new(),
                    cert: String::new(),
                    ..Default::default()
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
    fn tun_mode_parses_from_both_formats() {
        let c = parse("tun=10.9.0.2/24\ntun_port=443\ntun_unit=3\n").unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.address, Ipv4Addr::new(10, 9, 0, 2));
        assert_eq!(tun.prefix, 24);
        assert_eq!(tun.port, 443);
        assert_eq!(tun.unit, 3);

        // JSON takes the same shape, and the defaults fill in the rest.
        let c = parse(r#"{"tun":{"address":"10.9.0.2"}}"#).unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.prefix, 24);
        assert_eq!(tun.port, 80);
        assert_eq!(tun.unit, 0);

        // A listening proxy has no tun section at all.
        assert!(parse("listen=127.0.0.1:1080\n").unwrap().tun.is_none());
    }

    #[test]
    fn tun_notation_errors_are_reported() {
        assert!(parse("tun=not-an-address\n").is_err());
        assert!(parse("tun=10.9.0.2/99\n").is_err());
        // A tun_port without a tun address has nothing to attach to.
        assert!(parse("tun_port=443\n").is_err());
    }

    /// The DNS hijack is opt-in through the config, because turning it on without an upstream
    /// is worse than leaving DNS alone.
    #[test]
    fn the_dns_upstream_parses_from_both_formats() {
        let c = parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1:53\n").unwrap();
        assert_eq!(
            c.tun.expect("tun config").dns,
            Some("1.1.1.1:53".parse().expect("an address"))
        );
        let c = parse(r#"{"tun":{"address":"10.9.0.2","dns":"9.9.9.9:53"}}"#).unwrap();
        assert_eq!(
            c.tun.expect("tun config from json").dns,
            Some("9.9.9.9:53".parse().expect("an address"))
        );
        // Off unless asked for.
        assert!(parse("tun=10.9.0.2/24\n")
            .unwrap()
            .tun
            .expect("tun")
            .dns
            .is_none());
        // A resolver without a port cannot be dialled, and is reported rather than dropped.
        let e = parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1\n")
            .err()
            .expect("refused");
        assert!(e.contains("tun_dns"), "got: {e}");
        assert!(parse("tun_dns=1.1.1.1:53\n").is_err());
    }

    #[test]
    fn malformed_json_is_reported_as_json() {
        let e = parse("{ not json }").err().expect("bad json");
        assert!(e.starts_with("json:"), "got: {e}");
    }
}
