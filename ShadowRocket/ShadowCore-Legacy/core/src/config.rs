//! Config loading. Two formats, one model:
//!
//! - JSON, the shape a Shadowrocket config uses (the DLWServer subset):
//!   `{"listen":"127.0.0.1:1080","servers":[{"type":"direct"}]}`
//! - the terse `key=value` form the smoke tests and hand runs use:
//!   ```text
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
    /// How that upstream is asked. The engine keeps one socket per transport
    /// (`dnsSockets[]`) and chooses per query; UDP and TCP carry the same message and
    /// differ in framing, and a truncated UDP answer is retried over TCP whichever of the
    /// two is configured here.
    #[serde(default)]
    pub dns_transport: DnsTransport,
    /// For `dot`: the name the resolver's certificate has to carry. Its own key because it is a
    /// property of the resolver, not of the address it is reached at.
    #[serde(default)]
    pub dns_sni: Option<String>,
    /// For `dot`: the CA to pin, as a DER path - this device's policy wherever a certificate is
    /// checked, so a TLS upstream has to name the one it trusts.
    #[serde(default)]
    pub dns_cert: Option<String>,
    /// The rules, as lines of the spec's format (§6.17), in the order they were written.
    ///
    /// Order is the semantics: the first rule that matches is the answer, so a config's
    /// lines mean what their sequence says rather than what a set of them contains.
    #[serde(default)]
    pub rules: Vec<String>,
    /// Rule documents to load after `rules`, in the order they are listed.
    ///
    /// The engine loads rule files (`loadWithFileName:`); what it does *not* record is how a
    /// file's rules and the config's own lines interleave, so this defines it: the inline rules
    /// come first, then each file in the order given. An earlier rule still wins, because the
    /// list is the semantics.
    #[serde(default)]
    pub rule_file: Vec<String>,
    /// Where the `GEOIP` rule's database is (`geoip=<path>`, relative to this config), and where
    /// the `IP-ASN` rule's is (`asn=<path>`).
    ///
    /// Absent means the two names are looked for next to this config, which is what the engine does
    /// with names (`+[MMDB mmdbWithName:]` asks the framework for the named resource and falls back
    /// to the packet tunnel's own directory). A path the config names has to be there; a default
    /// that is absent leaves the two rules reported as unusable rather than silently unmatched,
    /// because that is what the engine's own empty answer comes to.
    #[serde(default)]
    pub geoip: Option<String>,
    #[serde(default)]
    pub asn: Option<String>,
    /// Accept control messages without the channel's encryption (`tun_control=plain`).
    ///
    /// Off, and it stays off now that the envelope is implemented (`crate::control::envelope`): the
    /// engine's control channel puts every message in `DLWENC1`/AES-256-CBC, so an unencrypted message
    /// is either a test or a peer on this device. Turning this on says the channel is a local one, which
    /// is what a test or a peer on the same device can be; without it an unencrypted message is refused
    /// and the reason says so. It is this kernel's own switch - the spec has no such field.
    #[serde(default)]
    pub control_plain: bool,
    /// Where the channel key lives (`tun_control_key=<path>`), if not beside the configuration.
    ///
    /// The engine keeps this key in the preferences suite it shares with the app and makes one on first
    /// use; the equivalent here is a file next to the config, which is what this defaults to when the
    /// line is absent. The key itself is never read from the config: a key in a file that is also a
    /// configuration is a key in a log.
    #[serde(default)]
    pub control_key: Option<String>,
}

/// The transports the DNS hijack can put its query on.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, serde::Serialize, serde::Deserialize)]
#[serde(rename_all = "lowercase")]
pub enum DnsTransport {
    #[default]
    Udp,
    Tcp,
    /// DNS over TLS (`DLWDotSocket`): the stream framing inside a handshake, with a pinned CA.
    Dot,
    /// DNS over HTTPS (`DLWDohSocket`): the query POSTed to `/dns-query`. What RFC 8484 says about
    /// the HTTP version, and what this kernel therefore is, is in `dns_tunnel::exchange_doh`.
    Doh,
    /// DNS over QUIC (`ngtcp2`'s family): RFC 9250, one bidirectional stream per query. What the RFC
    /// fixes, and what this client does not do, is in `quic.rs`.
    Doq,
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
    /// Policy groups (§6.20), whose members name the servers above.
    ///
    /// The engine's groups live in its own store, where a member is a `serverId` (§6.20/§6.22); a
    /// member here is the `name` of one of `servers`, which is the same idea with the store this kernel
    /// has. A rule whose policy is a group's name ends up at whichever member the group picks.
    #[serde(default)]
    pub groups: Vec<GroupSpec>,
    /// When set, run as a TUN proxy instead of a listening proxy.
    #[serde(default)]
    pub tun: Option<TunConfig>,
    /// The front proxy every node is reached through (`proxy=` / `proxy_type=` / `proxy_user=` /
    /// `proxy_pass=`; JSON: a `front` object).
    ///
    /// The engine's chain proxy is one setting for all nodes (`ChainProxy` in its app group), and this
    /// is that shape: it is not a property of one server, because the point of a front hop is that the
    /// nodes behind it are otherwise unreachable. Multi-hop is this hop nested; the depth cap is
    /// [`crate::backend::MAX_DEPTH`]'s, which is the factory's own.
    #[serde(default)]
    pub front: Option<crate::backend::front::Front>,
}

/// One policy group as a config writes it: the spec's `DLWGroup` fields, under its own names.
#[derive(Clone, Debug, Default, serde::Serialize, serde::Deserialize, PartialEq, Eq)]
pub struct GroupSpec {
    pub name: String,
    /// `select`, `url-test`, `fallback` or `load-balance` - the spec's four.
    #[serde(rename = "type")]
    pub kind: String,
    /// The URL the probing asks each member to reach. Empty means the group does not measure, which is
    /// what `select` and `fallback` do anyway.
    #[serde(default)]
    pub url: String,
    #[serde(default)]
    pub interval: Option<u64>,
    #[serde(default)]
    pub timeout: Option<u64>,
    #[serde(default)]
    pub tolerance: Option<u64>,
    #[serde(default)]
    pub members: Vec<String>,
    /// `selected`: the member a `select` group is pinned to.
    #[serde(default)]
    pub selected: Option<String>,
}

fn default_listen() -> String {
    "127.0.0.1:1080".into()
}

impl Default for Config {
    fn default() -> Self {
        Config {
            listen: default_listen(),
            servers: vec![Server::default()],
            groups: Vec::new(),
            tun: None,
            front: None,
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
            // The name of the node the `server=`/`sni=`/`cert=` keys just described, so a group's member
            // can refer to it. It has to come after the server line, or there is no node to name.
            "node_name" => {
                let name = v.trim();
                if name.is_empty() {
                    return Err("node_name needs a name".into());
                }
                match cfg.servers.last_mut() {
                    Some(server) => server.name = name.to_string(),
                    None => return Err("node_name needs a server= line first".into()),
                }
            }
            // `group=<name>,<type>[,url=…][,interval=…][,timeout=…][,tolerance=…][,select=<member>]`
            "group" => cfg.groups.push(parse_group(v.trim())?),
            // `member=<group>,<node name>`, repeatable: the members in order, which is what `fallback`
            // and a `select` group's `next` are about.
            "member" => {
                let (group, member) = v.split_once(',').ok_or_else(|| {
                    "member= takes a group and a node name, as member=<group>,<node>".to_string()
                })?;
                let (group, member) = (group.trim(), member.trim());
                let spec = cfg
                    .groups
                    .iter_mut()
                    .find(|spec| spec.name == group)
                    .ok_or_else(|| {
                        format!("member= names the group {group:?}, which no group= line made")
                    })?;
                spec.members.push(member.to_string());
            }
            // Applies to the server just parsed, so the simple format can still
            // carry the extra fields a JSON config sets directly.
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
            // The user half of a credential pair, for the backends that take one (SOCKS5's RFC 1929).
            "user" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "user needs a server= line first".to_string())?;
                s.user = v.trim().to_string();
            }
            // The connection's obfuscation and what it presents (§2.8 / §6.18's `obfs`, `obfsHost`,
            // `path`): lines of their own because they describe the server= line above them, the way
            // sni= and cert= do.
            "obfs" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "obfs needs a server= line first".to_string())?;
                s.obfs = v.trim().to_string();
            }
            "obfs_host" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "obfs_host needs a server= line first".to_string())?;
                s.obfs_host = v.trim().to_string();
            }
            "path" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "path needs a server= line first".to_string())?;
                s.path = v.trim().to_string();
            }
            // The ECH config list, base64 as a DNS HTTPS record carries it. It is a line of its own for
            // the same reason `sni=` and `cert=` are: it describes the node just given, and it is long.
            "ech" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "ech needs a server= line first".to_string())?;
                s.ech = v.trim().to_string();
            }
            // uot=1|2 - which UDP-over-TCP framing this node wants (the engine's `server.uot`).
            "uot" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "uot needs a server= line first".to_string())?;
                s.uot = match v.trim() {
                    "0" | "off" => 0,
                    "1" => 1,
                    "2" => 2,
                    other => {
                        return Err(format!(
                            "bad uot {other:?}: expected 1, 2 or off (the framings are not \
                             interchangeable)"
                        ))
                    }
                };
            }
            // udp=3 - XUDP, the engine's `server.udp` value that makes `supportsXudp` true, and
            // `supportsXudp` is `udp == 3 && type in {VLESS, Vmess}` - so the type is checked here
            // rather than left for a node to discover on the wire.
            "udp" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "udp needs a server= line first".to_string())?;
                let value: u8 = match v.trim() {
                    "0" | "off" => 0,
                    "3" => 3,
                    other => {
                        return Err(format!(
                            "bad udp {other:?}: 3 is XUDP and off is the way to say no; the other \
                             values the engine has are not framings this kernel carries"
                        ))
                    }
                };
                if value == 3 && s.kind != "VLESS" && s.kind != "Vmess" {
                    return Err(format!(
                        "udp=3 is XUDP, which the engine allows only on VLESS and Vmess; this node is \
                         a {}",
                        s.kind
                    ));
                }
                s.udp = value;
            }
            // encryption=<spec> - VLESS Encryption (§6.2 corrected): `mlkem768x25519plus.<mode>.<rtt>.<key>`.
            "encryption" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "encryption needs a server= line first".to_string())?;
                // Parsed here rather than at the backend's first flow, so a setting that does not
                // parse stops the start-up instead of the traffic it would have carried.
                crate::backend::vless_enc::Spec::parse(v)?;
                s.encryption = v.trim().to_string();
            }
            // script=<path> - the Lua script that implements a `type=Lua` node's protocol (§3.5).
            "script" => {
                let s = cfg
                    .servers
                    .last_mut()
                    .ok_or_else(|| "script needs a server= line first".to_string())?;
                s.script = v.trim().to_string();
            }
            // proxy=<host>:<port> - the hop every node is reached through.
            "proxy" => {
                let (host, port) = v
                    .trim()
                    .rsplit_once(':')
                    .ok_or_else(|| format!("bad proxy {v:?}: expected host:port"))?;
                let port: u16 = port
                    .parse()
                    .map_err(|_| format!("bad proxy port {port:?}"))?;
                if host.is_empty() || port == 0 {
                    return Err(format!("bad proxy {v:?}: expected host:port"));
                }
                let mut front = cfg.front.unwrap_or(crate::backend::front::Front {
                    kind: crate::backend::front::Kind::Socks5,
                    host: String::new(),
                    port: 0,
                    user: None,
                    password: String::new(),
                });
                front.host = host.to_string();
                front.port = port;
                cfg.front = Some(front);
            }
            // proxy_type=socks5|http - which handshake that hop speaks.
            "proxy_type" => {
                let mut front = cfg
                    .front
                    .ok_or_else(|| "proxy_type needs a proxy= line first".to_string())?;
                front.kind = crate::backend::front::Kind::parse(v)?;
                cfg.front = Some(front);
            }
            // proxy_user=<name> / proxy_pass=<password> - the credential the hop wants, if any.
            "proxy_user" | "proxy_pass" => {
                let mut front = cfg
                    .front
                    .ok_or_else(|| format!("{k} needs a proxy= line first"))?;
                if k == "proxy_user" {
                    if v.trim().is_empty() {
                        return Err("proxy_user needs a name".into());
                    }
                    front.user = Some(v.trim().to_string());
                } else {
                    front.password = v.to_string();
                }
                cfg.front = Some(front);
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
                    dns_transport: DnsTransport::Udp,
                    dns_sni: None,
                    dns_cert: None,
                    rules: Vec::new(),
                    rule_file: Vec::new(),
                    geoip: None,
                    asn: None,
                    control_plain: false,
                    control_key: None,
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
            // udp (default), tcp, dot, doh or doq (the last three need tun_dns_sni and tun_dns_cert).
            "tun_dns_transport" => {
                let transport = match v.trim() {
                    "udp" => DnsTransport::Udp,
                    "tcp" => DnsTransport::Tcp,
                    "dot" => DnsTransport::Dot,
                    "doh" => DnsTransport::Doh,
                    "doq" => DnsTransport::Doq,
                    other => {
                        return Err(format!(
                            "bad tun_dns_transport {other:?}: expected udp, tcp, dot, doh or doq"
                        ))
                    }
                };
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_dns_transport needs a tun= line first".to_string())?;
                tun.dns_transport = transport;
                cfg.tun = Some(tun);
            }
            "tun_dns_sni" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_dns_sni needs a tun= line first".to_string())?;
                tun.dns_sni = Some(v.trim().to_string());
                cfg.tun = Some(tun);
            }
            "tun_dns_cert" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_dns_cert needs a tun= line first".to_string())?;
                tun.dns_cert = Some(v.trim().to_string());
                cfg.tun = Some(tun);
            }
            // A rule line, appended in the order the config writes them.
            "rule" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "rule needs a tun= line first".to_string())?;
                tun.rules.push(v.trim().to_string());
                cfg.tun = Some(tun);
            }
            // A rule document to load, resolved next to this config file.
            "rule_file" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "rule_file needs a tun= line first".to_string())?;
                tun.rule_file.push(v.trim().to_string());
                cfg.tun = Some(tun);
            }
            // Where the two databases `GEOIP` and `IP-ASN` are, resolved next to this config file.
            "geoip" | "asn" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| format!("{k} needs a tun= line first"))?;
                let path = v.trim().to_string();
                if k == "geoip" {
                    tun.geoip = Some(path);
                } else {
                    tun.asn = Some(path);
                }
                cfg.tun = Some(tun);
            }
            // Whether the control channel accepts a message it is not in the envelope. Off unless asked
            // for: the engine's channel encrypts every message, so an unencrypted one is local by
            // definition.
            "tun_control" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_control needs a tun= line first".to_string())?;
                tun.control_plain = match v.trim() {
                    "plain" => true,
                    "off" => false,
                    other => {
                        return Err(format!("bad tun_control {other:?}: expected plain or off"))
                    }
                };
                cfg.tun = Some(tun);
            }
            // Where the channel key lives. Absent means beside the configuration.
            "tun_control_key" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tun_control_key needs a tun= line first".to_string())?;
                if v.trim().is_empty() {
                    return Err("tun_control_key needs a path".into());
                }
                tun.control_key = Some(v.trim().to_string());
                cfg.tun = Some(tun);
            }
            other => return Err(format!("unknown key: {other}")),
        }
    }
    Ok(cfg)
}

/// `group=<name>,<type>[,url=…][,interval=…][,timeout=…][,tolerance=…][,select=<member>]`.
///
/// The name and the strategy are positional - a group without a type decides nothing - and everything
/// after them is `key=value`, which is the shape the rest of the terse format uses.
fn parse_group(v: &str) -> Result<GroupSpec, String> {
    let mut parts = v.split(',').map(|s| s.trim());
    let name = parts.next().unwrap_or_default();
    let kind = parts.next().unwrap_or_default();
    if name.is_empty() || kind.is_empty() {
        return Err(format!(
            "group= takes a name and a type, as group=<name>,<type>: got {v:?}"
        ));
    }
    let mut spec = GroupSpec {
        name: name.to_string(),
        kind: kind.to_string(),
        ..GroupSpec::default()
    };
    for part in parts {
        if part.is_empty() {
            continue;
        }
        let (key, value) = part.split_once('=').ok_or_else(|| {
            format!("group {name:?} has {part:?}, which is neither the type nor key=value")
        })?;
        match key.trim() {
            "url" => spec.url = value.trim().to_string(),
            "interval" => spec.interval = Some(group_number(name, "interval", value)?),
            "timeout" => spec.timeout = Some(group_number(name, "timeout", value)?),
            "tolerance" => spec.tolerance = Some(group_number(name, "tolerance", value)?),
            "select" => spec.selected = Some(value.trim().to_string()),
            other => return Err(format!("group {name:?} has an unknown setting {other:?}")),
        }
    }
    Ok(spec)
}

fn group_number(group: &str, key: &str, value: &str) -> Result<u64, String> {
    value
        .trim()
        .parse()
        .map_err(|_| format!("group {group:?}: {key} is not a number: {value:?}"))
}

impl Config {
    /// The policy groups this config asked for, checked against the nodes it has.
    ///
    /// Both checks are errors rather than warnings, and for the same reason: a group that loses a member
    /// to a typo is a group that measures and uses fewer nodes than its author wrote, and a group whose
    /// strategy is misspelled would otherwise have to become something - at which point the config says
    /// one thing and the kernel does another.
    pub fn groups(&self) -> Result<Vec<crate::group::Group>, String> {
        self.groups
            .iter()
            .map(|spec| self.one_group(spec))
            .collect()
    }

    fn one_group(&self, spec: &GroupSpec) -> Result<crate::group::Group, String> {
        let strategy = crate::group::Strategy::parse(&spec.kind).ok_or_else(|| {
            format!(
                "group {:?}: {:?} is not one of select, url-test, fallback or load-balance",
                spec.name, spec.kind
            )
        })?;
        if spec.members.is_empty() {
            return Err(format!("group {:?} has no members", spec.name));
        }
        for member in &spec.members {
            if !self.servers.iter().any(|server| server.name == *member) {
                return Err(format!(
                    "group {:?} names the member {member:?}, and no server carries that name",
                    spec.name
                ));
            }
        }
        // `url-test` decides by measurement, so a group of that kind with nothing to dial would be a group
        // that never measures - which looks like a group that always works and always picks the same member.
        // The other three do not measure, so they may leave the URL out. (The members are checked first, so
        // a group with both problems is reported by the one that is about its members.)
        if strategy == crate::group::Strategy::UrlTest && crate::group::target(&spec.url).is_none()
        {
            return Err(format!(
                "group {:?} is a url-test with no URL to dial: url=http://host/ (with a port if it is not 80 or 443)",
                spec.name
            ));
        }
        let names: Vec<&str> = spec.members.iter().map(String::as_str).collect();
        let mut group = crate::group::Group::new(&spec.name, strategy, &names);
        group.url = spec.url.clone();
        if let Some(interval) = spec.interval {
            group.interval = interval;
        }
        if let Some(timeout) = spec.timeout {
            group.timeout = timeout;
        }
        if let Some(tolerance) = spec.tolerance {
            group.tolerance = tolerance;
        }
        if let Some(selected) = &spec.selected {
            if !spec.members.contains(selected) {
                return Err(format!(
                    "group {:?} selects {selected:?}, which is not one of its members",
                    spec.name
                ));
            }
            group = group.pin(selected);
        }
        Ok(group)
    }

    /// The nodes a group's members can name, in the order the config lists them.
    pub fn named_servers(&self) -> Vec<(String, Server)> {
        self.servers
            .iter()
            .filter(|server| !server.name.is_empty())
            .map(|server| (server.name.clone(), server.clone()))
            .collect()
    }
}

/// `type[,host[,port[,password[,method[,forward]]]]]`
fn parse_server(v: &str) -> Server {
    let parts: Vec<&str> = v.split(',').map(|s| s.trim()).collect();
    let mut s = Server {
        kind: parts.first().copied().unwrap_or("direct").to_string(),
        ..Server::default()
    };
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
    if parts.len() > 7 {
        // The terse form's last slot, for the same reason `tls` is a slot: a hand-run config wants it
        // without writing JSON. The JSON name is `kcp` and it is what a real config uses.
        s.kcp = matches!(parts[7], "kcp" | "1" | "true");
    }
    s
}

#[cfg(test)]
mod tests {
    use super::*;

    /// `udp=3` is XUDP, and the engine allows it only where `supportsXudp` says so - `udp == 3 && type in
    /// {VLESS, Vmess}`. The type is checked where the config is read rather than left for a node to
    /// discover on the wire, and the other values the engine's own `udp` field has are not framings this
    /// kernel carries.
    #[test]
    fn xudp_is_only_allowed_where_the_engine_allows_it() {
        let vless = parse("server=VLESS,127.0.0.1,443,uuid\nudp=3\n").expect("a VLESS node");
        assert_eq!(vless.servers[0].udp, 3);
        let vmess = parse("server=Vmess,127.0.0.1,443,uuid\nudp=3\n").expect("a Vmess node");
        assert_eq!(vmess.servers[0].udp, 3);

        let e = parse("server=Shadowsocks,127.0.0.1,8388,pw,aes-256-gcm\nudp=3\n")
            .expect_err("a refusal");
        assert!(e.contains("VLESS and Vmess"), "got: {e}");
        let e = parse("server=VLESS,127.0.0.1,443,uuid\nudp=2\n").expect_err("a refusal");
        assert!(e.contains("bad udp"), "got: {e}");
        let off = parse("server=VLESS,127.0.0.1,443,uuid\nudp=off\n").expect("off");
        assert_eq!(
            off.servers[0].udp, 0,
            "off is how a node says it was never asked"
        );
    }

    /// A Lua node is reachable from a configuration: the type, the script and the JSON name all line up,
    /// and the registry builds it rather than reporting a known-but-missing type.
    ///
    /// This is a test because of the lesson U6 taught twice: a finished module is not a reachable one, and
    /// "the registry has an entry" is not the same claim as "a config can name it".
    #[test]
    fn a_lua_node_is_built_from_a_config() {
        let text = "server=Lua,127.0.0.1,8080,bob\nscript=/tmp/shadowcore-nonexistent.lua\n";
        let cfg = parse(text).expect("the key=value form");
        assert_eq!(cfg.servers[0].kind, "Lua");
        assert_eq!(cfg.servers[0].script, "/tmp/shadowcore-nonexistent.lua");
        assert_eq!(cfg.servers[0].host, "127.0.0.1");
        assert_eq!(cfg.servers[0].port, 8080);

        // The refusal names the file, which means the node type was found and the script was looked for:
        // "unknown type" and "the script is missing" are different answers and this is the second.
        let e = crate::backend::Registry::builtin()
            .build(&cfg.servers[0])
            .err()
            .expect("a refusal");
        assert!(e.contains("shadowcore-nonexistent.lua"), "got: {e}");

        // And the JSON form names the same field.
        let cfg = parse(r#"{"servers":[{"type":"Lua","host":"h","port":1,"script":"a.lua"}]}"#)
            .expect("the JSON form");
        assert_eq!(cfg.servers[0].script, "a.lua");
    }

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
            groups: Vec::new(),
            listen: "127.0.0.1:1080".into(),
            tun: None,
            front: None,
            servers: vec![
                Server::default(),
                Server {
                    name: String::new(),
                    kind: "Trojan".into(),
                    host: "example.com".into(),
                    port: 443,
                    user: String::new(),
                    password: "pw".into(),
                    proto: String::new(),
                    v6_mode: String::new(),
                    method: String::new(),
                    forward: true,
                    tls: false,
                    sni: String::new(),
                    cert: String::new(),
                    obfs: String::new(),
                    obfs_host: String::new(),
                    path: String::new(),
                    ech: String::new(),
                    front: None,
                    uot: 0,
                    encryption: String::new(),
                    udp: 0,
                    script: String::new(),
                    mux: false,
                    kcp: false,
                    single_mux: false,
                    keepalive: String::new(),
                    datashard: 0,
                    parityshard: 0,
                    kcp_tune: crate::mkcp_conn::Tune::default(),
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
        let e = parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1\n").expect_err("refused");
        assert!(e.contains("tun_dns"), "got: {e}");
        assert!(parse("tun_dns=1.1.1.1:53\n").is_err());

        // The transport defaults to UDP, is settable, and a typo is reported rather than
        // silently falling back to something else.
        assert_eq!(
            parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1:53\n")
                .unwrap()
                .tun
                .expect("tun")
                .dns_transport,
            DnsTransport::Udp
        );
        assert_eq!(
            parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1:53\ntun_dns_transport=tcp\n")
                .unwrap()
                .tun
                .expect("tun")
                .dns_transport,
            DnsTransport::Tcp
        );
        assert!(parse("tun=10.9.0.2/24\ntun_dns_transport=quic\n").is_err());

        // DoT carries the two things a TLS upstream cannot work without. They are separate keys
        // because they are properties of the resolver rather than of the address.
        let c = parse(
            "tun=10.9.0.2/24\ntun_dns=1.1.1.1:853\ntun_dns_transport=dot\n\
             tun_dns_sni=cloudflare-dns.com\ntun_dns_cert=/tmp/ca.der\n",
        )
        .unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.dns_transport, DnsTransport::Dot);
        assert_eq!(tun.dns_sni.as_deref(), Some("cloudflare-dns.com"));
        assert_eq!(tun.dns_cert.as_deref(), Some("/tmp/ca.der"));
        // Naming the transport but not its parameters is a config that cannot be honoured, and
        // the *device* refuses it at startup rather than sending a query unsigned.
        let bare = parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1:853\ntun_dns_transport=dot\n").unwrap();
        let bare = bare.tun.expect("tun");
        assert_eq!(
            bare.dns_transport,
            DnsTransport::Dot,
            "parsed, to be refused later"
        );
        assert!(bare.dns_sni.is_none() && bare.dns_cert.is_none());

        // DoQ is the same pair for the same reason: it is a TLS handshake over QUIC, so there is
        // still a name to check the certificate against and still an anchor to check it with.
        let c = parse(
            "tun=10.9.0.2/24\ntun_dns=1.1.1.1:853\ntun_dns_transport=doq\n\
             tun_dns_sni=cloudflare-dns.com\ntun_dns_cert=/tmp/ca.der\n",
        )
        .unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.dns_transport, DnsTransport::Doq);
        assert_eq!(tun.dns_sni.as_deref(), Some("cloudflare-dns.com"));
        let bare = parse("tun=10.9.0.2/24\ntun_dns=1.1.1.1:853\ntun_dns_transport=doq\n").unwrap();
        assert_eq!(
            bare.tun.expect("tun").dns_transport,
            DnsTransport::Doq,
            "parsed, to be refused later"
        );
    }

    /// The two GeoIP databases are paths in the config, and like `rule_file` they belong to the
    /// path that consults them: a `GEOIP` rule with nowhere to run is not a configuration.
    #[test]
    fn the_geoip_databases_are_paths_under_the_tun_path() {
        let c = parse(
            "tun=10.9.0.2/24\n\
             geoip=GeoLite2-Country.mmdb\n\
             asn=/tmp/GeoLite2-ASN.mmdb\n",
        )
        .unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.geoip.as_deref(), Some("GeoLite2-Country.mmdb"));
        assert_eq!(tun.asn.as_deref(), Some("/tmp/GeoLite2-ASN.mmdb"));
        // Absent is the normal case: the names are then looked for beside the config, which is what
        // the engine's own `mmdbWithName:` does with a name rather than a path.
        let c = parse("tun=10.9.0.2/24\n").unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.geoip, None);
        assert_eq!(tun.asn, None);
        assert!(
            parse("geoip=GeoLite2-Country.mmdb\n").is_err(),
            "needs the tun path"
        );
    }

    /// Rules are lines, in the order written, and they belong to the path that consults them.
    #[test]
    fn rules_keep_their_order_and_need_the_tun_path() {
        let c = parse(
            "tun=10.9.0.2/24\n\
             rule=DOMAIN-SUFFIX,example.com,DIRECT\n\
             rule=IP-CIDR,10.0.0.0/8,REJECT\n",
        )
        .unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.rules.len(), 2);
        assert!(tun.rules[0].starts_with("DOMAIN-SUFFIX"), "{:?}", tun.rules);
        assert!(tun.rules[1].starts_with("IP-CIDR"), "{:?}", tun.rules);
        // A rule with nowhere to apply is refused rather than ignored: the listening proxy
        // has no rule path, and a config that put one there was asking for something.
        assert!(parse("rule=DOMAIN,a.example,DIRECT\n").is_err());

        // Rule files are kept in the order listed, and are a different thing from inline rules
        // because the merge order between the two is defined rather than implied.
        let c = parse(
            "tun=10.9.0.2/24\n\
             rule=DOMAIN,a.example,PROXY\n\
             rule_file=extra.conf\n\
             rule_file=more.conf\n",
        )
        .unwrap();
        let tun = c.tun.expect("tun config");
        assert_eq!(tun.rules.len(), 1);
        assert_eq!(
            tun.rule_file,
            vec!["extra.conf".to_string(), "more.conf".to_string()]
        );
        assert!(
            parse("rule_file=extra.conf\n").is_err(),
            "needs the tun path"
        );

        // The control channel's switch is off unless the config asks, and a value that is neither on
        // nor off is an error rather than a default.
        let c = parse("tun=10.9.0.2/24\ntun_control=plain\n").unwrap();
        assert!(c.tun.expect("tun config").control_plain);
        assert!(
            !parse("tun=10.9.0.2/24\n")
                .unwrap()
                .tun
                .expect("tun")
                .control_plain,
            "off unless asked for"
        );
        assert!(parse("tun=10.9.0.2/24\ntun_control=maybe\n").is_err());
        assert!(parse("tun_control=plain\n").is_err(), "needs the tun path");

        let c =
            parse(r#"{"tun":{"address":"10.9.0.2","rules":["DOMAIN,a.example,DIRECT"]}}"#).unwrap();
        assert_eq!(c.tun.expect("json tun").rules.len(), 1);
    }

    #[test]
    fn malformed_json_is_reported_as_json() {
        let e = parse("{ not json }").expect_err("bad json");
        assert!(e.starts_with("json:"), "got: {e}");
    }

    /// Groups come from a config in both shapes: the terse one names nodes with `node_name=` and adds
    /// members a line at a time, and the JSON one carries the same two pieces under the spec's names.
    #[test]
    fn groups_are_read_from_both_shapes_of_config() {
        let c = parse(
            "server=Shadowsocks,1.2.3.4,8388,pw,aes-256-gcm\n\
             node_name=fast\n\
             server=Shadowsocks,5.6.7.8,8388,pw,aes-256-gcm\n\
             node_name=backup\n\
             group=auto,url-test,url=http://probe.test/,interval=60,timeout=3,tolerance=20\n\
             member=auto,fast\n\
             member=auto,backup\n",
        )
        .expect("the config parses");
        assert_eq!(c.named_servers().len(), 2, "both nodes carry a name");
        let groups = c.groups().expect("the groups hold together");
        assert_eq!(groups.len(), 1);
        assert_eq!(groups[0].name, "auto");
        assert_eq!(groups[0].strategy, crate::group::Strategy::UrlTest);
        assert_eq!(
            groups[0].members,
            vec!["fast".to_string(), "backup".to_string()],
            "members keep the order the config wrote them in"
        );
        assert_eq!(groups[0].url, "http://probe.test/");
        assert_eq!(
            (groups[0].interval, groups[0].timeout, groups[0].tolerance),
            (60, 3, 20)
        );

        // The JSON shape, where the nodes are an array and their names are theirs.
        let c = parse(
            r#"{"servers":[{"type":"Shadowsocks","name":"a","host":"1.2.3.4"},
                            {"type":"Shadowsocks","name":"b","host":"5.6.7.8"}],
                "groups":[{"name":"g","type":"select","members":["b","a"],"selected":"b"}]}"#,
        )
        .expect("json");
        let groups = c.groups().expect("the groups hold together");
        assert_eq!(groups[0].members, vec!["b".to_string(), "a".to_string()]);
        assert_eq!(
            groups[0].current(),
            Some("b"),
            "pinned where the config said"
        );
    }

    /// A group that does not hold together is an error, and each of these is a different way for a config
    /// to mean something other than it says.
    ///
    /// Some of them are refused while the text is being read (an unknown setting, a type that is not one
    /// of the four) and the rest when the groups are checked against the nodes - which is a second step
    /// because a `member=` line may name a node that a later line defines. The test runs both, because
    /// both are what a config goes through before it is used; the first version of it stopped at the
    /// parsing and reported a config it thought was accepted.
    #[test]
    fn a_group_that_does_not_hold_together_is_refused() {
        let nodes = "server=Shadowsocks,1.2.3.4,8388,pw,m\nnode_name=fast\n";
        let cases = [
            (
                format!("{nodes}group=auto,url-test\nmember=auto,ghost\n"),
                "no server carries that name",
            ),
            (
                format!("{nodes}group=auto,fastest\nmember=auto,fast\n"),
                "is not one of select",
            ),
            (format!("{nodes}group=auto,url-test\n"), "has no members"),
            (
                format!("{nodes}group=auto,select,select=ghost\nmember=auto,fast\n"),
                "is not one of its members",
            ),
            (
                format!("{nodes}group=auto,url-test,wat=1\nmember=auto,fast\n"),
                "unknown setting",
            ),
            (
                format!("{nodes}group=auto,url-test,interval=soon\nmember=auto,fast\n"),
                "is not a number",
            ),
            (format!("{nodes}member=auto,fast\n"), "no group= line made"),
            ("node_name=fast\n".to_string(), "needs a server= line first"),
            (format!("{nodes}group=auto\n"), "takes a name and a type"),
            (
                format!("{nodes}group=auto,url-test\nmember=auto,fast\n"),
                "no URL to dial",
            ),
            (
                format!("{nodes}group=auto,url-test,url=probe.test\nmember=auto,fast\n"),
                "no URL to dial",
            ),
        ];
        for (text, want) in cases {
            let e = match parse(&text) {
                Err(e) => e,
                Ok(config) => config
                    .groups()
                    .err()
                    .unwrap_or_else(|| panic!("{want:?} was accepted")),
            };
            assert!(e.contains(want), "wanted {want:?} in {e:?}");
        }
    }
}
