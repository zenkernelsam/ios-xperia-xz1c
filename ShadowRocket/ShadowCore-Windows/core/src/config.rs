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
use std::net::{Ipv4Addr, Ipv6Addr, SocketAddr};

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
    /// `stun-response-ipv6`: the mapped address a STUN probe arriving over IPv6 is
    /// answered with — `fakeStunPacket6:fakeIp:`'s separate `[General]` key.
    #[serde(default)]
    pub stun_response_ipv6: Option<Ipv6Addr>,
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
    /// `group.com.liguangming.SideStoreCompatibility` — the app-group flag the
    /// provider reads at start; on, packets to 10.7.0.1 bounce back to the
    /// client so SideStore can tell its tunnel is alive.
    #[serde(default)]
    pub side_store_compat: bool,
    /// `DLWTailscaleEnable` — the shared-defaults toggle that turns on the
    /// demux's tailnet claim. There is no Tailscale backend here, so a claimed
    /// packet is consumed the way `routeAvailable == false` consumes it.
    #[serde(default)]
    pub tailscale_enabled: bool,
    /// `group.com.liguangming.UDPSocketRelayEnabled` — the app-group UDP relay
    /// toggle `setupOptions` reads, off unless set. Off, a post-demux datagram
    /// goes straight to the direct relay with no rule consult; on, the
    /// `prepareRelayPacket:` path matches rules and can ride a proxy channel.
    #[serde(default)]
    pub udp_relay: bool,
    /// `group.com.liguangming.UDPSocketMaxClients` — the app-group cap on live
    /// relay sockets; unset reads 0, which is over-cap from the first insert,
    /// so `closeAnySockets` sweeps each fresh socket after its first write.
    #[serde(default)]
    pub udp_max_clients: u64,
    /// `group.com.liguangming.UDPSocketActiveTimeout` — the app-group idle
    /// bound; unset reads 0 which `activeTimeout` reports as 300s, a set
    /// value clamps at three seconds.
    #[serde(default)]
    pub udp_timeout: u64,
    /// `group.com.liguangming.UDPSocketAllowPorts` — the app-group allow
    /// ranges `setupOptions` parses into `_allowPorts` (`"53,1000-2000"`,
    /// same `a-b`/`a` grammar as `udp-whitelist`). `handlePacket:` rejects a
    /// datagram whose destination port is outside a nonempty set, before the
    /// rule manager's own `allowUdpPort:` pass.
    #[serde(default)]
    pub udp_allow_ports: Vec<(u32, u32)>,
    /// `group.com.liguangming.TcpMaxReadLength.v2` — the app-group per-read
    /// cap `-[DLWTcpTunnel maxReadLength]` hands every backend-socket read;
    /// unset reads 0, which is unbounded.
    #[serde(default)]
    pub tcp_max_read_length: u64,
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
    /// `proxy-dns-server` — the pool resolved through the proxy. It feeds
    /// `dns_tunnel::Pool::Proxy`: `queryWithHost:` options `0x10`/`0x18`
    /// with an empty server list fans the query out to per-server proxy
    /// sockets, skipping `needsResolve` servers under `0x10`.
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
    /// `group.com.liguangming.ChainProxyEnabled` — the global "chain proxy"
    /// switch. On, every non-mux TCP socket dials the upstream below and runs
    /// its CONNECT/SOCKS5 handshake before the stream reports connected
    /// (`DLWChainSocket`'s `type <= 1` / `type != 2` gates).
    #[serde(default)]
    pub chain_proxy_enabled: bool,
    /// `group.com.liguangming.ChainProxyAddress` — the upstream host; an
    /// empty value force-disables the feature in `reload`.
    #[serde(default)]
    pub chain_proxy_address: String,
    /// `group.com.liguangming.ChainProxyPort` — a zero port likewise
    /// force-disables.
    #[serde(default)]
    pub chain_proxy_port: u16,
    /// `group.com.liguangming.ChainProxyType` — `"SOCKS5"` runs the RFC 1928
    /// handshake, anything else HTTP CONNECT.
    #[serde(default)]
    pub chain_proxy_socks5: bool,
    /// `group.com.liguangming.ChainProxyUser` / `ChainProxyPassword` — both
    /// non-empty arm `hasAuth` (SOCKS5 user/pass or Basic `user:pass`).
    #[serde(default)]
    pub chain_proxy_user: String,
    #[serde(default)]
    pub chain_proxy_password: String,
    /// `group.com.liguangming.ProxyShareEnabled` — one half of the
    /// `config & 0x18` accept gate (`|= 0x30`): a non-loopback client is
    /// disconnected on the spot when no share feature is on; loopback
    /// always takes `config |= 6` and is served.
    #[serde(default)]
    pub proxy_share_enabled: bool,
    /// `group.com.liguangming.DebugHTTPEnabled` — the other half of the
    /// `config & 0x18` accept gate (`|= 0x68`); the debug-file/script API
    /// arms it feeds are dormant on the share stream.
    #[serde(default)]
    pub debug_http_enabled: bool,
    /// `group.com.liguangming.ProxyShareAuthentication` — demand the share
    /// credentials from every non-loopback client of the local listener
    /// (`socket:didAcceptNewSocket:` arms stream feature 0x100; loopback
    /// peers take `config |= 6` and are never asked).
    #[serde(default)]
    pub proxy_share_authentication: bool,
    /// `group.com.liguangming.ProxyShareUser` / `ProxySharePassword` — both
    /// non-empty produce the comparison tokens; an empty leg leaves them
    /// nil and every non-loopback validation then fails closed.
    #[serde(default)]
    pub proxy_share_user: String,
    #[serde(default)]
    pub proxy_share_password: String,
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
            chain_proxy_enabled: false,
            chain_proxy_address: String::new(),
            chain_proxy_port: 0,
            chain_proxy_socks5: false,
            chain_proxy_user: String::new(),
            chain_proxy_password: String::new(),
            proxy_share_enabled: false,
            debug_http_enabled: false,
            proxy_share_authentication: false,
            proxy_share_user: String::new(),
            proxy_share_password: String::new(),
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

    /// `-[DLWServerManager serverWithChain:]` — the registry lookup the
    /// `proxies` dictionary performs: the binary's `serversTable` keys and
    /// `serverWithName:` query both arrive `uppercaseString`'d, so titles
    /// compare case-insensitively here. Groups live in the same name space
    /// but in the rules' `policyGroups` table; `server_with_chain` chases
    /// them.
    pub fn server_named(&self, title: &str) -> Option<&Server> {
        self.servers
            .iter()
            .find(|s| s.title.eq_ignore_ascii_case(title))
    }

    /// `-[DLWServerManager _serverWithChain:]` — a name that lands on a
    /// policy group resolves through `lookupMatchedPolicy:group:` (depth 5
    /// inside), then the terminal name looks up the server registry.
    /// `TAILSCALE` and unknown names resolve to nothing.
    pub fn server_with_chain(&self, name: &str, rules: &crate::rules::Rules) -> Option<&Server> {
        if name.is_empty() {
            return None;
        }
        let (terminal, _) = rules.resolve_policy(name);
        self.server_named(&terminal)
    }

    /// `-[DLWServer parseChain:]` — resolve `server.chain` to the node this
    /// server dials through. The binary marks a chain missing (`support`
    /// byte `&0xF3|4`) both when the name resolves to nothing and when it
    /// resolves to a node sharing the server's own host:port.
    pub fn parse_chain(&self, server: &Server, rules: &crate::rules::Rules) -> Option<&Server> {
        if server.chain.is_empty() {
            return None;
        }
        let target = self.server_with_chain(&server.chain, rules)?;
        if target.host == server.host && target.port == server.port {
            return None;
        }
        Some(target)
    }

    /// `-[DLWServerManager serverWithName:group:]` — the server a vpn
    /// decision's policy name binds. Empty names and `DIRECT`/`REJECT*`
    /// answer nothing (the `maybeVpn` shadow arms take over); `PROXY`
    /// answers the running selection, a named hit its server, and a miss —
    /// including a policy-group name, since `serversTable` only ever holds
    /// servers and subscription `DLWGroup`s — falls back through
    /// `serverOrGroup`/`PROXY`/`current`, all of which are the running node
    /// here.
    pub fn bound_server(&self, name: &str, current: &Server) -> Option<Server> {
        if name.is_empty()
            || name.eq_ignore_ascii_case("DIRECT")
            || name.eq_ignore_ascii_case("REJECT")
            || name.to_ascii_uppercase().starts_with("REJECT-")
            || self.servers.is_empty()
        {
            return None;
        }
        if name.eq_ignore_ascii_case("PROXY") {
            return Some(current.clone());
        }
        Some(
            self.server_named(name)
                .cloned()
                .unwrap_or_else(|| current.clone()),
        )
    }

    /// `-[DLWServer isChainMissing]` — a non-empty `chain` that
    /// `parseChain:` cannot resolve.
    pub fn is_chain_missing(&self, server: &Server, rules: &crate::rules::Rules) -> bool {
        !server.chain.is_empty() && self.parse_chain(server, rules).is_none()
    }

    /// `-[DLWServer shouldCloseOnChainMissing]` — chain missing plus the
    /// `[General] close-if-proxy-chain-missing` switch.
    pub fn should_close_on_chain_missing(
        &self,
        server: &Server,
        rules: &crate::rules::Rules,
    ) -> bool {
        self.is_chain_missing(server, rules) && rules.close_if_proxy_chain_missing
    }

    /// `forwardAllowingMux:` + `parseChain:` walked to the leaf — the hop
    /// list a `DLWChainBackend` build consumes, `hops[0]` = exit node and
    /// `hops[1..]` = forwards in order. A `chain` that fails to resolve at
    /// any hop reports `Err`; the cap matches `backendWithServer:depth:`'s
    /// `a5 >= 9` recursion limit.
    pub fn chain_path<'a>(
        &'a self,
        server: &'a Server,
        rules: &'a crate::rules::Rules,
    ) -> Result<Vec<&'a Server>, String> {
        let mut hops = vec![server];
        let mut cursor = server;
        while !cursor.chain.is_empty() {
            // `forwardAllowingMux:` — a `chain` naming the node's own
            // `uuid` answers nil (a resolved, non-missing no-forward),
            // unlike an unresolvable name which marks missing.
            if !cursor.uuid.is_empty() && cursor.chain == cursor.uuid {
                break;
            }
            if hops.len() >= crate::backend::MAX_DEPTH as usize {
                return Err(format!(
                    "chain depth exceeds the cap of {}",
                    crate::backend::MAX_DEPTH
                ));
            }
            let next = self
                .parse_chain(cursor, rules)
                .ok_or_else(|| format!("chain {:?} is missing", cursor.chain))?;
            hops.push(next);
            cursor = next;
        }
        Ok(hops)
    }
}

/// Parse a config file, detecting the format.
pub fn load(path: &str) -> Result<Config, String> {
    let text = fs::read_to_string(path).map_err(|e| format!("read {path}: {e}"))?;
    parse(&text)
}

/// Parse config text in either format.
pub fn parse(text: &str) -> Result<Config, String> {
    let mut cfg: Config = if text.trim_start().starts_with('{') {
        let cfg: Config = serde_json::from_str(text).map_err(|e| format!("json: {e}"))?;
        // `initWithDictionary` defaults `udp` to 1 on a `supportsUdp` type
        // when the key is *absent* — serde can't tell absent from `0`, so
        // the raw object gets re-scanned per server.
        let seen: Vec<bool> = serde_json::from_str::<serde_json::Value>(text)
            .ok()
            .and_then(|v| v.get("servers")?.as_array().cloned())
            .unwrap_or_default()
            .iter()
            .map(|s| s.as_object().is_some_and(|o| o.contains_key("udp")))
            .collect();
        let mut cfg = cfg;
        for (i, srv) in cfg.servers.iter_mut().enumerate() {
            srv.apply_udp_default(seen.get(i).copied().unwrap_or(false));
            // `initWithDictionary`'s tail sends `upgrade`.
            srv.upgrade();
        }
        cfg
    } else if text
        .lines()
        .map(str::trim)
        .find(|l| !l.is_empty() && !l.starts_with('#') && !l.starts_with("//"))
        .is_some_and(|l| l.starts_with('[') && l.contains(']'))
    {
        // A `[Section]` header on the first meaningful line picks the
        // `.conf` grammar — `[Proxy]` lines build servers and the whole
        // text feeds the rules loader.
        parse_conf(text)?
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
            // `chain-proxy-*` — the `group.com.liguangming.ChainProxy*`
            // upstream: enabled + host + port (host-empty or port-zero
            // force-disables in `reload`), `type` picks the handshake,
            // `user`+`password` arm `hasAuth`.
            "chain_proxy_enabled" => cfg.chain_proxy_enabled = v.trim() == "true",
            "chain_proxy_address" => cfg.chain_proxy_address = v.trim().to_string(),
            "chain_proxy_port" => cfg.chain_proxy_port = v.trim().parse().unwrap_or(0),
            "chain_proxy_type" => cfg.chain_proxy_socks5 = v.trim() == "SOCKS5",
            "chain_proxy_user" => cfg.chain_proxy_user = v.trim().to_string(),
            "chain_proxy_password" => cfg.chain_proxy_password = v.trim().to_string(),
            // `proxy-share-*` — the `group.com.liguangming.ProxyShare*`
            // defaults' config-file spelling.
            "proxy_share_enabled" => cfg.proxy_share_enabled = v.trim() == "true",
            "debug_http_enabled" => cfg.debug_http_enabled = v.trim() == "true",
            "proxy_share_authentication" => cfg.proxy_share_authentication = v.trim() == "true",
            "proxy_share_user" => cfg.proxy_share_user = v.trim().to_string(),
            "proxy_share_password" => cfg.proxy_share_password = v.trim().to_string(),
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
                    stun_response_ipv6: None,
                    disable_stun: false,
                    block_quic: false,
                    side_store_compat: false,
                    tailscale_enabled: false,
                    udp_relay: false,
                    udp_max_clients: 0,
                    udp_timeout: 0,
                    udp_allow_ports: Vec::new(),
                    tcp_max_read_length: 0,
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
            // `stun-response-ipv6` — `DLWRuleManager stunResponseIpv6`, the v6
            // probe's mapped answer, parsed as an IPv6 literal.
            "stun_response_ipv6" => {
                let ip: Ipv6Addr = v
                    .trim()
                    .parse()
                    .map_err(|_| format!("bad {k} {v:?}: expected an IPv6 address"))?;
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| format!("{k} needs a tun= line first"))?;
                tun.stun_response_ipv6 = Some(ip);
                cfg.tun = Some(tun);
            }
            // `side-store-compat` — the app-group key
            // `group.com.liguangming.SideStoreCompatibility`, off unless set.
            "side_store_compat" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "side_store_compat needs a tun= line first".to_string())?;
                tun.side_store_compat = v.trim() == "true";
                cfg.tun = Some(tun);
            }
            // `tailscale-enabled` — `DLWTailscaleEnable`; on, tailnet-range
            // packets are claimed at the demux (and consumed — no socket).
            "tailscale_enabled" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tailscale_enabled needs a tun= line first".to_string())?;
                tun.tailscale_enabled = v.trim() == "true";
                cfg.tun = Some(tun);
            }
            // `udp-relay` — `group.com.liguangming.UDPSocketRelayEnabled`; on,
            // a datagram takes the rule-consult relay path, off it only ever
            // reaches the direct relay.
            "udp_relay" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "udp_relay needs a tun= line first".to_string())?;
                tun.udp_relay = v.trim() == "true";
                cfg.tun = Some(tun);
            }
            // `udp-max-clients` / `udp-timeout` — the `UDPSocketMaxClients` /
            // `UDPSocketActiveTimeout` app-group integers; unset stays 0.
            "udp_max_clients" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "udp_max_clients needs a tun= line first".to_string())?;
                tun.udp_max_clients = v.trim().parse().unwrap_or(0);
                cfg.tun = Some(tun);
            }
            "udp_timeout" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "udp_timeout needs a tun= line first".to_string())?;
                tun.udp_timeout = v.trim().parse().unwrap_or(0);
                cfg.tun = Some(tun);
            }
            // `udp-allow-ports` — the `UDPSocketAllowPorts` app-group string;
            // `setupOptions` clears `_allowPorts` then re-adds each item.
            "udp_allow_ports" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "udp_allow_ports needs a tun= line first".to_string())?;
                tun.udp_allow_ports = crate::rules::parse_udp_whitelist(v);
                cfg.tun = Some(tun);
            }
            // `tcp-max-read-length` — the `TcpMaxReadLength.v2` app-group
            // integer; unset stays 0 (unbounded reads).
            "tcp_max_read_length" => {
                let mut tun = cfg
                    .tun
                    .ok_or_else(|| "tcp_max_read_length needs a tun= line first".to_string())?;
                tun.tcp_max_read_length = v.trim().parse().unwrap_or(0);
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
        s.port = crate::backend::ns_int_value(parts[2]).clamp(0, u16::MAX as i64) as u16;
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
    let mut udp_seen = false;
    for part in &parts[4.min(parts.len())..] {
        let Some((k, v)) = part.split_once('=') else {
            continue;
        };
        udp_seen |= matches!(k.trim(), "udp" | "udp-relay" | "udp_relay");
        apply_server_kv(&mut s, k.trim(), v.trim());
    }
    reader_post_pass(&mut s, &parts[4.min(parts.len())..]);
    // `initWithDictionary`: an absent `udp` defaults to 1 on a
    // `supportsUdp` type — explicit `udp=0` stays off.
    s.apply_udp_default(udp_seen);
    // `initWithDictionary`'s tail sends `upgrade` — mux type gate, the
    // Masque/ws spellings, and the plugin normalization.
    s.upgrade();
    s
}

/// The `k=v` tail dispatch `+[DLWConfigReader parseProxyWithName:value:]`
/// applies to components after the positional schema region. Shared by the
/// `server=` simple form and the `[Proxy]` section of a `.conf` file.
fn apply_server_kv(s: &mut Server, k: &str, v: &str) {
    match k {
        // `version` is *not* a DLWServer property — it feeds Snell/TUIC
        // through the reader's type-scoped tail (`version`→`proto` copy,
        // TUIC v5 `uuid`→`user`); see `reader_post_pass`.
        "version" => s.version = v.trim().parse().unwrap_or(0),
        // `procotol` is the reader's misspelled alias; both land on
        // `proto` — Snell's version source (`proto.intValue`) and Mieru's
        // `proto == "udp"` transport check.
        "proto" | "procotol" => s.proto = v.trim().to_string(),
        // `parseProxyWithName:value:` stores the cipher under `method`;
        // `always-use-connect` rewrites it to `connect`, which the HTTP
        // backend reads as its mode switch.
        "method" => s.method = v.trim().to_string(),
        "always-use-connect" | "always_use_connect" => {
            if matches!(v.trim(), "1" | "true") {
                s.method = "connect".to_string();
            }
        }
        // `title` — the node's policy/display name; `chain` — the proxy
        // or group name this node's traffic dials through
        // (`-[DLWServer parseChain:]`).
        "title" | "name" => s.title = v.trim().to_string(),
        "chain" => s.chain = v.trim().to_string(),
        // `port-hopping` is stored verbatim as `mport`.
        "port-hopping" | "port_hopping" | "mport" => s.mport = v.trim().to_string(),
        "obfs" => s.obfs = v.trim().to_string(),
        "mode" => s.mode = v.trim().to_string(),
        "udp" => s.udp = v.trim().parse().unwrap_or(0),
        // `udp-relay` → `udp` via `numberWithBool:(v=="true")` — `1` is
        // NOT honored on the CSV path (0x100108614).
        "udp-relay" | "udp_relay" => {
            s.udp = (v.trim() == "true") as u8;
        }
        // All three aliases land on `allowInsecure`.
        "skip-cert-verify"
        | "skip_cert_verify"
        | "skip-common-name-verify"
        | "skip_common_name_verify"
        | "insecure" => {
            s.allow_insecure = matches!(v.trim(), "1" | "true");
        }
        // `parseProxyWithName:value:` credential family —
        // `psk`/`password`/`token`/`auth`/`presharedKey`/`key` all land
        // on `password`; `username` lands on `user` for SSH and on
        // `password` everywhere else.
        "psk" | "password" | "token" | "auth" | "presharedKey" | "preshared-key" | "key" => {
            s.password = v.trim().to_string()
        }
        "username" if s.kind == "SSH" => s.user = v.trim().to_string(),
        "username" => s.password = v.trim().to_string(),
        "uot" => s.uot = v.trim().parse().unwrap_or(0),
        "user" => s.user = v.trim().to_string(),
        "padding" => s.padding = matches!(v.trim(), "1" | "true"),
        // `parseProxyWithName:value:` arms `tfo|tls|mux` with
        // `numberWithBool:`(v == "true") — `tfo=1` is NOT honored here.
        "tfo" => s.tfo = (v.trim() == "true") as u8,
        // `mux`/`tls` ride the same `numberWithBool:(v=="true")` arm;
        // `reuse` maps to `mux` in the Snell-scoped tail only.
        "mux" => s.mux = v.trim() == "true",
        "reuse" => {
            if s.kind == "Snell" {
                s.mux = v.trim() == "true";
            }
        }
        "tls" => s.tls = v.trim() == "true",
        // Sudoku-scoped `multiplex`/`http-mask-multiplex` → `mux`, the
        // reader's case-insensitive "on"/"true" test.
        "multiplex" | "http-mask-multiplex" | "http_mask_multiplex" => {
            if s.kind == "Sudoku" {
                s.mux =
                    v.trim().eq_ignore_ascii_case("on") || v.trim().eq_ignore_ascii_case("true");
            }
        }
        // `upmbps`/`downmbps` are plain properties; the
        // `upload-bandwidth`/`download-bandwidth` fallbacks are the
        // Hysteria2-scoped tail (see `reader_post_pass`).
        "upmbps" | "up_mbps" => s.upmbps = v.trim().to_string(),
        "downmbps" | "down_mbps" => s.downmbps = v.trim().to_string(),
        // `xtls=` is the parser version int; `flow` is how the binary's
        // reader actually sets it — `xtls-rprx-vision*`→2, `xtls-rprx*`→1
        // (`DLWConfigReader parseProxyWithName:value:`).
        "xtls" => {
            s.xtls = match v.trim() {
                "2" => 2,
                "1" | "true" => 1,
                _ => 0,
            }
        }
        "flow" => {
            let f = v.trim();
            if f.starts_with("xtls-rprx-vision") {
                s.xtls = 2;
            } else if f.starts_with("xtls-rprx") {
                s.xtls = 1;
            }
        }
        "encryption" => s.encryption = v.trim().to_string(),
        // `fragment=1,40-60,30-50,tlshello` — `DLWServerFragment`'s spec;
        // parsed on use (`Server::fragment_cfg`).
        "fragment" => s.fragment = v.trim().to_string(),
        // `plugin=kcptun` / `pluginParam={...}` — the plugin name and its
        // option dict (`supportsPluginMux`/`isSingleQuic` inputs).
        "plugin" => s.plugin = v.trim().to_string(),
        "plugin-param" | "pluginParam" => s.plugin_param = percent_decode(v.trim()),
        // `shadow-tls-password` → `plugin=shadow-tls` +
        // `pluginParam={version:"2",host:"",password}` — the reader builds
        // the dict from the `shadow-tls-*` keys (0x100108614 LABEL_273).
        "shadow-tls-password" => {
            s.plugin = "shadow-tls".into();
            s.plugin_param = shadow_tls_param(&s.plugin_param, "password", v.trim());
        }
        "shadow-tls-version" => {
            s.plugin_param = shadow_tls_param(&s.plugin_param, "version", v.trim());
        }
        "shadow-tls-sni" => {
            s.plugin_param = shadow_tls_param(&s.plugin_param, "host", v.trim());
        }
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
        // `pinned-certchain-sha256`/`pinSHA256` → `hpkp` (the reader's
        // Juicity remap); `server-cert-fingerprint-sha256` → `hpkp`
        // (the generic TLS arm, all types).
        "pinSHA256"
        | "pinned-certchain-sha256"
        | "pinned_certchain_sha256"
        | "server-cert-fingerprint-sha256" => s.hpkp = v.trim().to_string(),
        // `fingerprint` → `tlsProfile` (the reader's TLS-impersonation key).
        "fingerprint" => s.tls_profile = v.trim().to_string(),
        // `pbk` → `publicKey` (the reader's REALITY alias — `sid` →
        // `shortId` is its sibling but only the reality TLS arm consumes
        // it); `rawPublicKey` derives for the xhttp ALPN/version gates.
        "pbk" => s.public_key = v.trim().to_string(),
        // `alterId` is a plain string property; `aead`/`vmess-aead`
        // rewrite onto it — `true` → "0" (AEAD), anything else → "".
        "alterId" | "alter_id" => s.alter_id = v.trim().to_string(),
        "aead" | "vmess-aead" | "vmess_aead" => {
            s.alter_id = if v.trim() == "true" { "0" } else { "" }.to_string();
        }
        // SSH: `idle-timeout` → `keepalive` (seconds).
        "idle-timeout" | "idle_timeout" => s.keepalive = v.trim().parse().unwrap_or(0),
        // Mieru: `transport` picks "udp" (the JSON field is `proto`,
        // which the positional form already uses for the Snell version).
        // Other types drop `transport` — `type=xhttp` is the xhttp arm.
        "transport" => s.proto = v.trim().to_string(),
        // Mieru `ota` — the user-hint nonce stamp.
        "ota" => s.ota = matches!(v.trim(), "1" | "true"),
        _ => {}
    }
}

/// `sub_10010A5BC` — the `K: V | K2: "quoted"` pipe-separated header
/// grammar (ws-headers, amneziawg obfsParam). Keys scan up to `:`; values
/// are `"`/`'` quoted or bare up to `|`; both are whitespace-trimmed.
fn header_string_dict(s: &str) -> serde_json::Map<String, serde_json::Value> {
    let b = s.as_bytes();
    let mut out = serde_json::Map::new();
    let mut i = 0;
    while i < b.len() {
        while i < b.len() && b[i].is_ascii_whitespace() {
            i += 1;
        }
        let ks = i;
        while i < b.len() && b[i] != b':' {
            i += 1;
        }
        if i >= b.len() {
            break;
        }
        let k = s[ks..i].trim().to_string();
        i += 1;
        while i < b.len() && b[i].is_ascii_whitespace() {
            i += 1;
        }
        let v = if i < b.len() && (b[i] == b'"' || b[i] == b'\'') {
            let q = b[i];
            i += 1;
            let vs = i;
            while i < b.len() && b[i] != q {
                i += 1;
            }
            let v = s[vs..i].trim().to_string();
            if i < b.len() {
                i += 1;
            }
            v
        } else {
            let vs = i;
            while i < b.len() && b[i] != b'|' {
                i += 1;
            }
            s[vs..i].trim().to_string()
        };
        out.insert(k, serde_json::Value::String(v));
        while i < b.len() && b[i].is_ascii_whitespace() {
            i += 1;
        }
        if i < b.len() && b[i] == b'|' {
            i += 1;
        }
    }
    out
}

/// `sub_10017912C`'s whitelist — the 29 xhttp option keys `extra=` may
/// carry through to `obfsParam` (String/Number values only).
const XHTTP_EXTRA_KEYS: [&str; 29] = [
    "noGRPCHeader",
    "xPaddingObfsMode",
    "xPaddingBytes",
    "xPaddingKey",
    "xPaddingHeader",
    "xPaddingPlacement",
    "xPaddingMethod",
    "uplinkHTTPMethod",
    "sessionPlacement",
    "sessionKey",
    "sessionTable",
    "sessionLength",
    "seqPlacement",
    "seqKey",
    "uplinkDataPlacement",
    "uplinkDataKey",
    "uplinkChunkSize",
    "scMaxEachPostBytes",
    "scMinPostsIntervalMs",
    "maxConcurrency",
    "maxConnections",
    "cMaxReuseTimes",
    "hMaxRequestTimes",
    "hMaxReusableSecs",
    "hKeepAlivePeriod",
    "downloadTargetHost",
    "downloadTargetPort",
    "downloadServerName",
    "downloadHTTPHost",
];

/// `parseProxyWithName:value:`'s type-scoped tail (0x100108614) — these
/// rewrites run on the assembled dict after the generic `key=value` pass,
/// so they are order-free against the component list.
fn reader_post_pass<S: AsRef<str>>(s: &mut Server, parts: &[S]) {
    // Dict values arrive percent-decoded (`sub_10010A4C8`) — e.g.
    // `extra=` carries a JSON body through the comma-split line.
    let get = |key: &str| -> Option<String> {
        parts.iter().rev().find_map(|p| {
            let (k, v) = p.as_ref().split_once('=')?;
            (k.trim() == key).then(|| percent_decode(v.trim()))
        })
    };
    let get2 = |a: &str, b: &str| get(a).or_else(|| get(b));
    match s.kind.as_str() {
        // TUIC: `version=5` reroutes `uuid` onto `user`.
        "TUIC" => {
            if s.version == 5 && !s.uuid.is_empty() {
                s.user = s.uuid.clone();
            }
        }
        // Vmess: an absent cipher is spelled `auto`.
        "Vmess" => {
            if s.method.is_empty() {
                s.method = "auto".to_string();
            }
        }
        // Snell: `version` is copied into `proto` — the string property
        // the backend reads via `intValue`.
        "Snell" => {
            if s.version != 0 {
                s.proto = s.version.to_string();
            }
        }
        // Mieru: `traffic-pattern` → `obfs`+`obfsParam`; a bare
        // `obfs-param` alone selects the same obfs name.
        "Mieru" => {
            if let Some(tp) = get2("traffic-pattern", "traffic_pattern") {
                s.obfs = "traffic-pattern".to_string();
                s.obfs_param = tp;
            } else if !s.obfs_param.is_empty() {
                s.obfs = "traffic-pattern".to_string();
            }
        }
        // Hysteria2: bandwidth fallbacks, `obfsParam`-implies-`salamander`,
        // and `obfs-password` filling `obfsParam`. The ws/obfs-host arms
        // below are for other types only — hy2 does not read them.
        "Hysteria2" => {
            if s.upmbps.is_empty() {
                if let Some(v) = get2("upload-bandwidth", "upload_bandwidth") {
                    s.upmbps = v;
                }
            }
            if s.downmbps.is_empty() {
                if let Some(v) = get2("download-bandwidth", "download_bandwidth") {
                    s.downmbps = v;
                }
            }
            if s.obfs.is_empty() {
                if !s.obfs_param.is_empty() {
                    s.obfs = "salamander".to_string();
                }
            } else if s.obfs_param.is_empty() {
                s.obfs_param = get2("obfs-password", "obfs_password").unwrap_or_default();
            }
        }
        // Sudoku: the 12 option keys are collected into `obfsParam` JSON;
        // `http-mask` falsy clears `obfs`, else it is "httpmask".
        "Sudoku" => {
            const KEYS: [&str; 12] = [
                "table-type",
                "custom-table",
                "custom-tables",
                "padding-min",
                "padding-max",
                "enable-pure-downlink",
                "http-mask",
                "httpmask",
                "http-mask-mode",
                "http-mask-host",
                "http-mask-tls",
                "path-root",
            ];
            let mut m = serde_json::Map::new();
            let mut mask_off = false;
            for k in KEYS {
                if let Some(v) = get(k) {
                    if k == "http-mask" {
                        mask_off = !matches!(v.as_str(), "1" | "true" | "yes" | "t" | "y");
                    }
                    m.insert(k.to_string(), serde_json::Value::String(v));
                }
            }
            s.obfs_param = if m.is_empty() {
                String::new()
            } else {
                serde_json::Value::Object(m).to_string()
            };
            s.obfs = if mask_off {
                String::new()
            } else {
                "httpmask".to_string()
            };
        }
        // WireGuard: `obfs=amneziawg` rewrites a non-JSON `obfsParam`
        // through the `K: V | …` header grammar into JSON.
        "WireGuard" => {
            if s.obfs == "amneziawg" && !s.obfs_param.is_empty() && !s.obfs_param.starts_with('{') {
                let d = header_string_dict(&s.obfs_param.clone());
                if !d.is_empty() {
                    s.obfs_param = serde_json::Value::Object(d).to_string();
                }
            }
        }
        _ => {}
    }
    // The outer `else` covers every non-Hysteria2 type: an explicit `obfs`
    // pulls `obfs-host`→`obfsParam` and `obfs-uri`→`path` (unconditional
    // write, clobbering a `path=` component); without `obfs`, `ws=true`
    // selects `obfs=websocket`, `ws-path`→`path` (default "/"), clears
    // `obfsParam`, then `ws-headers` reparses through the `K: V | …`
    // grammar into a JSON dict.
    if s.kind != "Hysteria2" {
        if s.obfs.is_empty() {
            if get("ws").as_deref() == Some("true") {
                s.obfs = "websocket".to_string();
                s.path = get2("ws-path", "ws_path").unwrap_or_else(|| "/".to_string());
                s.obfs_param.clear();
                if let Some(h) = get2("ws-headers", "ws_headers") {
                    let d = header_string_dict(&h);
                    if !d.is_empty() {
                        s.obfs_param = serde_json::Value::Object(d).to_string();
                    }
                }
            }
        } else {
            if s.obfs_param.is_empty() {
                s.obfs_param = get2("obfs-host", "obfs_host").unwrap_or_default();
            }
            s.path = get2("obfs-uri", "obfs_uri").unwrap_or_default();
        }
    }
    // TLS type rewrites — `HTTP`+tls → `HTTPS`, `Socks5`+tls → `SSocks5`
    // (the `tls` key is consumed). All other kinds fall to the xhttp arm:
    // `$type` (the CSV `type=` key) or `obfs` equal to `xhttp` selects
    // `obfs=xhttp` and merges `extra` through the 29-key whitelist into
    // `{"Host":<old obfsParam>, "":{…}}`.
    if s.tls && matches!(s.kind.as_str(), "HTTP" | "Socks5") {
        s.kind = if s.kind == "HTTP" {
            "HTTPS".to_string()
        } else {
            "SSocks5".to_string()
        };
    } else {
        let probe = get("type").unwrap_or_else(|| s.obfs.clone());
        if probe == "xhttp" {
            s.obfs = "xhttp".to_string();
            if let Some(extra) = get("extra") {
                let filtered: serde_json::Map<String, serde_json::Value> =
                    match serde_json::from_str::<serde_json::Value>(&extra) {
                        Ok(serde_json::Value::Object(m)) => m
                            .into_iter()
                            .filter(|(k, v)| {
                                XHTTP_EXTRA_KEYS.contains(&k.as_str())
                                    && (v.is_string() || v.is_number() || v.is_boolean())
                            })
                            .collect(),
                        _ => serde_json::Map::new(),
                    };
                s.obfs_param = if filtered.is_empty() {
                    std::mem::take(&mut s.obfs_param)
                } else {
                    let mut m = serde_json::Map::new();
                    m.insert(
                        "Host".to_string(),
                        serde_json::Value::String(std::mem::take(&mut s.obfs_param)),
                    );
                    m.insert(String::new(), serde_json::Value::Object(filtered));
                    serde_json::Value::Object(m).to_string()
                };
            }
        }
    }
}

/// Merge one `shadow-tls-*` key into `pluginParam` — the reader builds the
/// dict `{version, host, password}` key by key, so later keys merge into
/// whatever earlier ones (or an explicit `plugin-param`) left behind.
fn shadow_tls_param(existing: &str, key: &str, val: &str) -> String {
    let mut m: serde_json::Map<String, serde_json::Value> =
        serde_json::from_str::<serde_json::Value>(existing)
            .ok()
            .and_then(|v| v.as_object().cloned())
            .unwrap_or_default();
    m.insert(key.to_string(), serde_json::Value::String(val.to_string()));
    m.insert(
        "version".to_string(),
        m.get("version")
            .cloned()
            .unwrap_or_else(|| serde_json::Value::String("2".to_string())),
    );
    serde_json::Value::Object(m).to_string()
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

// -- Shadowrocket `.conf` `[Proxy]` lines -------------------------------------

/// `+[DLWConfigReader parseProxyOptions]` — the conf type name →
/// `(internal type, positional fields)` table. Types without a `fields`
/// member fall back to `["host", "port"]`.
const CONF_PROXY_SCHEMA: &[(&str, &str, &[&str])] = &[
    ("http", "HTTP", &["host", "port", "user", "password"]),
    ("https", "HTTPS", &["host", "port", "user", "password"]),
    ("socks5", "Socks5", &["host", "port", "user", "password"]),
    (
        "socks5-tls",
        "SSocks5",
        &["host", "port", "user", "password"],
    ),
    ("snell", "Snell", &["host", "port", "user"]),
    ("brook", "Brook", &["host", "port", "password"]),
    ("ss", "Shadowsocks", &["host", "port"]),
    ("vmess", "Vmess", &["host", "port"]),
    ("sudoku", "Sudoku", &["host", "port", "password"]),
    ("vless", "VLESS", &["host", "port"]),
    ("trojan", "Trojan", &["host", "port"]),
    ("tuic", "TUIC", &["host", "port"]),
    ("juicity", "Juicity", &["host", "port"]),
    ("hysteria", "Hysteria", &["host", "port"]),
    ("hysteria2", "Hysteria2", &["host", "port"]),
    ("wireguard", "WireGuard", &["host", "port"]),
    ("masque", "MASQUE", &["host", "port"]),
    ("anytls", "AnyTLS", &["host", "port", "password"]),
    ("http2", "HTTP2", &["host", "port", "user", "password"]),
    ("http3", "HTTP3", &["host", "port", "user", "password"]),
    ("ssh", "SSH", &["host", "port", "user", "password"]),
    ("mieru", "Mieru", &["host", "port", "user", "password"]),
];

/// The component scanner inside `parseProxyWithName:value:` — commas split
/// the value except inside `"…"`/`'…'` quotes or after a `\`, and every
/// character (including the backslash and the quotes) stays in the
/// component. A trailing comma produces a trailing empty component.
fn split_conf_components(value: &str) -> Vec<String> {
    let mut out = Vec::new();
    let mut cur = String::new();
    let mut escaped = false;
    let mut quote = None::<char>;
    for c in value.chars() {
        if escaped {
            cur.push(c);
            escaped = false;
            continue;
        }
        if c == '\\' {
            cur.push(c);
            escaped = true;
            continue;
        }
        if let Some(q) = quote {
            cur.push(c);
            if c == q {
                quote = None;
            }
            continue;
        }
        match c {
            ',' => {
                out.push(std::mem::take(&mut cur));
            }
            '"' | '\'' => {
                cur.push(c);
                quote = Some(c);
            }
            _ => cur.push(c),
        }
    }
    out.push(cur);
    out
}

/// `+[DLWConfigReader parseProxyWithName:value:]` — one `[Proxy]` line's
/// value: `type, <fields…>, k=v…`. The type name maps through the schema
/// table (`h2`/`hy`/`hy2` aliases first); fewer than 3 components or an
/// unknown type drops the line. Positional components zip against the
/// type's `fields`; every component from index `fields.count` on is
/// rescanned for `=` — so the last positional is kv-scanned too.
fn parse_conf_proxy(name: &str, value: &str) -> Option<Server> {
    let parts = split_conf_components(value);
    if parts.len() < 3 {
        return None;
    }
    let conf_type = match parts[0].as_str() {
        "h2" => "http2",
        "hy" => "hysteria",
        "hy2" => "hysteria2",
        t => t,
    };
    let (_, kind, fields) = CONF_PROXY_SCHEMA
        .iter()
        .find(|(key, _, _)| *key == conf_type)
        .map(|(key, kind, fields)| (key, kind, fields))?;
    let mut s = Server::default();
    s.kind = kind.to_string();
    s.title = name.to_string();
    for (i, field) in fields.iter().enumerate() {
        let Some(val) = parts.get(i + 1) else { break };
        match *field {
            "host" => s.host = val.clone(),
            "port" => s.port = crate::backend::ns_int_value(val).clamp(0, u16::MAX as i64) as u16,
            "user" => s.user = val.clone(),
            "password" => s.password = val.clone(),
            _ => {}
        }
    }
    let mut udp_seen = false;
    for part in &parts[fields.len()..] {
        if let Some((k, v)) = part.split_once('=') {
            udp_seen |= matches!(k.trim(), "udp" | "udp-relay" | "udp_relay");
            apply_server_kv(&mut s, k.trim(), v.trim());
        }
    }
    reader_post_pass(&mut s, &parts[fields.len().min(parts.len())..]);
    s.apply_udp_default(udp_seen);
    // `initWithDictionary`'s tail sends `upgrade`.
    s.upgrade();
    // The line name is the title — a `title=` component inside the value
    // list does not reach the dict key.
    s.title = name.to_string();
    Some(s)
}

/// `-[DLWConfigReader]`'s INI path — a Shadowrocket `.conf` routes its
/// `[Proxy]` section into the server registry (keyed on `title`) and the
/// whole text into the rule blob, whose loader already understands
/// `[General]`/`[Rule]`/`[URL Rewrite]`/`[Host]`/`[Proxy Group]`.
fn parse_conf(text: &str) -> Result<Config, String> {
    let mut cfg = Config {
        rules: Some(text.to_string()),
        ..Config::default()
    };
    cfg.servers.clear();
    let mut in_proxy = false;
    let mut in_general = false;
    for raw in text.lines() {
        let line = raw.trim();
        if line.is_empty() || line.starts_with('#') || line.starts_with("//") {
            continue;
        }
        if line.starts_with('[') {
            let name = line.trim_matches(|c| c == '[' || c == ']').trim();
            in_proxy = name.eq_ignore_ascii_case("proxy");
            in_general = name.eq_ignore_ascii_case("general");
            continue;
        }
        if in_general {
            if let Some((key, value)) = line.split_once('=') {
                conf_general_kv(&mut cfg, key.trim(), value.trim());
            }
        }
        if !in_proxy {
            continue;
        }
        if let Some((name, value)) = line.split_once('=') {
            if let Some(s) = parse_conf_proxy(name.trim(), value.trim()) {
                cfg.servers.push(s);
            }
        }
    }
    Ok(cfg)
}

/// `-[DLWRuleManager parseGeneral]`'s resolver-facing keys bridged into the
/// runtime `Config`: the whole section text also lands in `cfg.rules` for the
/// rule manager, but the DNS server pools and the IPv6/probe toggles are read
/// off `Config` by the resolver setup — without this a `.conf`'s `[General]`
/// `dns-server` line never reached the resolver it configures.
///
/// `dns-server` and family arrive as comma lists in the original's `general`
/// dictionary; `parseDnsServers:` strips each element's edge whitespace
/// (`dlw_stripSpace`) and dedups through an `NSMutableSet`. An element that is
/// nonempty before the strip is kept even if it strips to empty.
fn conf_general_kv(cfg: &mut Config, key: &str, val: &str) {
    fn dns_list(v: &str) -> Vec<String> {
        let mut out: Vec<String> = Vec::new();
        for part in v.split(',') {
            if part.is_empty() {
                continue;
            }
            let s = part.trim().to_string();
            if !out.contains(&s) {
                out.push(s);
            }
        }
        out
    }
    if key.eq_ignore_ascii_case("dns-server") {
        cfg.dns_server = dns_list(val);
    } else if key.eq_ignore_ascii_case("direct-dns-server") {
        cfg.direct_dns_server = dns_list(val);
    } else if key.eq_ignore_ascii_case("fallback-dns-server") {
        cfg.fallback_dns_server = dns_list(val);
    } else if key.eq_ignore_ascii_case("proxy-dns-server") {
        cfg.proxy_dns_server = dns_list(val);
    // `isEqualToString:@"true"` — every boolean arm of `parseGeneral` spells
    // the affirmative this way.
    } else if key.eq_ignore_ascii_case("dns-direct-system") {
        cfg.dns_direct_system = val == "true";
    } else if key.eq_ignore_ascii_case("allow-dns-probe") {
        cfg.allow_dns_probe = val == "true";
    } else if key.eq_ignore_ascii_case("ipv6") {
        cfg.ipv6 = val == "true";
    } else if key.eq_ignore_ascii_case("ipv6-only-if-no-ipv4-dns") {
        cfg.ipv6_only_if_no_ipv4_dns = val == "true";
    } else if key.eq_ignore_ascii_case("ipv6-pober-server") {
        // Absent or empty falls back to "gateway.icloud.com" in the original;
        // cfg carries the option so the resolver substitutes its own default.
        if !val.is_empty() {
            cfg.ipv6_pober_server = Some(val.to_string());
        }
    }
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

    /// `-[DLWServer upgrade]` — the normalization tail `initWithDictionary`
    /// runs on every ingested node: the `mux` flag clears on types outside
    /// {Vmess,VLESS,Trojan,Sudoku,Snell} and on `obfs=grpc`; `Masque`
    /// renames; Brook spells websocket `ws` while others spell it
    /// `websocket`; a plugin on an incompatible socket shape resets to
    /// `none`; an empty `pluginParam` on v2ray-plugin gains its defaults.
    #[test]
    fn upgrade_normalizes_ingested_nodes() {
        // mux=true on Shadowsocks → cleared (not a mux type).
        let s = parse_server("Shadowsocks,1.2.3.4,8388,pw,aes-256-gcm,mux=true");
        assert!(!s.mux);
        // mux=true survives on Vmess…
        let s = parse_server("Vmess,1.2.3.4,443,,,mux=true");
        assert!(s.mux);
        // …but not with obfs=grpc.
        let s = parse_server("Vmess,1.2.3.4,443,,,mux=true,obfs=grpc");
        assert!(!s.mux);
        // Masque renames to the registry's MASQUE.
        let s = parse_server("Masque,1.2.3.4,443,pw,x");
        assert_eq!(s.kind, "MASQUE");
        // Brook's spelling is `ws`; every other type's is `websocket`.
        let s = parse_server("Brook,1.2.3.4,443,pw,x,obfs=websocket");
        assert_eq!(s.obfs, "ws");
        let s = parse_server("Shadowsocks,1.2.3.4,8388,pw,aes-256-gcm,obfs=ws");
        assert_eq!(s.obfs, "websocket");
        // A plugin on a mux/h2/xhttp/grpc/mkcp shape can't ride — `none`.
        let s = parse_server("Vmess,1.2.3.4,443,,,mux=true,plugin=cloak");
        assert_eq!(s.plugin, "none");
        // v2ray-plugin with no pluginParam gains the websocket defaults.
        let s = parse_server("Vmess,1.2.3.4,443,,,plugin=v2ray-plugin");
        assert_eq!(
            s.plugin_param,
            r#"{"tls":false,"host":"cloudfront.com","mode":"websocket"}"#
        );
        // A plain plugin on a carryable socket stays untouched.
        let s = parse_server("Shadowsocks,1.2.3.4,8388,pw,aes-256-gcm,plugin=cloak");
        assert_eq!(s.plugin, "cloak");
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
        // `obfs-uri` lands on `path` only when `obfs` is set (the reader's
        // non-Hysteria2 arm); an explicit `randomhosts` list wins.
        let c = parse("server=SS,h,443,pw,,obfs=http,obfs-uri=/img,randomhosts=x.test\n").unwrap();
        assert_eq!(c.servers[0].path, "/img");
        assert_eq!(c.servers[0].random_hosts, ["x.test"]);
    }

    /// `-[DLWConfigReader parseProxyWithName:value:]`'s type-scoped tail
    /// (0x100108614) — the order-free rewrites on the assembled dict.
    #[test]
    fn reader_post_pass_type_arms() {
        // Snell: `version` is copied into `proto` (the backend's version
        // source via `intValue`); `proto=` writes it directly.
        let c = parse("server=Snell,h,443,pw,version=4\n").unwrap();
        assert_eq!(c.servers[0].proto, "4");
        let c = parse("server=Snell,h,443,pw,proto=3\n").unwrap();
        assert_eq!(c.servers[0].proto, "3");
        // `reuse` → `mux` is Snell-scoped and `v=="true"` only.
        let c = parse("server=Snell,h,443,pw,reuse=true\n").unwrap();
        assert!(c.servers[0].mux);
        let c = parse("server=Snell,h,443,pw,reuse=1\n").unwrap();
        assert!(!c.servers[0].mux);
        let c = parse("server=SS,h,443,pw,reuse=true\n").unwrap();
        assert!(!c.servers[0].mux);
        // `mux=1` is not honored either — the bool arm is `"true"` only.
        let c = parse("server=Vmess,h,443,,,mux=1\n").unwrap();
        assert!(!c.servers[0].mux);
        // `udp-relay` rides the same `v=="true"` gate.
        let c = parse("server=SS,h,443,pw,udp-relay=1\n").unwrap();
        assert_eq!(c.servers[0].udp, 0);
        let c = parse("server=SS,h,443,pw,udp-relay=true\n").unwrap();
        assert_eq!(c.servers[0].udp, 1);

        // TUIC v5 moves `uuid` onto `user`.
        let c = parse("server=TUIC,h,443,,,version=5,uuid=11111111-2222-3333-4444-555555555555\n")
            .unwrap();
        assert_eq!(c.servers[0].user, "11111111-2222-3333-4444-555555555555");
        // Juicity keeps its own uuid→user arm; v5 absent on TUIC leaves user.
        let c = parse("server=TUIC,h,443,,,uuid=u1,version=4\n").unwrap();
        assert_eq!(c.servers[0].user, "");

        // Vmess: empty cipher is spelled `auto`.
        let c = parse("server=Vmess,h,443,u\n").unwrap();
        assert_eq!(c.servers[0].method, "auto");

        // Mieru: `traffic-pattern` → `obfs=traffic-pattern` + `obfsParam`.
        let c = parse("server=Mieru,h,443,u,pw,traffic-pattern=CCoQARoECAEQCg\n").unwrap();
        assert_eq!(c.servers[0].obfs, "traffic-pattern");
        assert_eq!(c.servers[0].obfs_param, "CCoQARoECAEQCg");
        // A bare `obfs-param` selects the same obfs name.
        let c = parse("server=Mieru,h,443,u,pw,obfs-param=CCoQARoECAEQCg\n").unwrap();
        assert_eq!(c.servers[0].obfs, "traffic-pattern");

        // Hysteria2: `obfs-param` alone → `salamander`; `obfs-password`
        // fills `obfsParam` only when `obfs` is set; bandwidth fallbacks.
        let c = parse("server=Hysteria2,h,443,pw,obfs-param=secret\n").unwrap();
        assert_eq!(c.servers[0].obfs, "salamander");
        assert_eq!(c.servers[0].obfs_param, "secret");
        let c = parse("server=Hysteria2,h,443,pw,obfs=xplus,obfs-password=pw2\n").unwrap();
        assert_eq!(c.servers[0].obfs_param, "pw2");
        let c = parse("server=Hysteria2,h,443,pw,upload-bandwidth=50,downmbps=200\n").unwrap();
        assert_eq!(c.servers[0].upmbps, "50");
        assert_eq!(c.servers[0].downmbps, "200");
        // `upmbps` wins over `upload-bandwidth` regardless of order.
        let c = parse("server=Hysteria2,h,443,pw,upload-bandwidth=50,upmbps=99\n").unwrap();
        assert_eq!(c.servers[0].upmbps, "99");
        // hy2 ignores the ws arm entirely.
        let c = parse("server=Hysteria2,h,443,pw,ws=true\n").unwrap();
        assert_eq!(c.servers[0].obfs, "");

        // Non-hy2: `obfs` set → `obfs-host`→`obfsParam`, `obfs-uri`→`path`
        // (unconditional — a `path=` component loses to a missing
        // `obfs-uri`).
        let c = parse("server=SS,h,443,pw,obfs=http,obfs-host=cdn.x,path=/q\n").unwrap();
        assert_eq!(c.servers[0].obfs_param, "cdn.x");
        assert_eq!(c.servers[0].path, "");
        // `obfs-host` without `obfs` is dead outside hy2.
        let c = parse("server=SS,h,443,pw,obfs-host=cdn.x\n").unwrap();
        assert_eq!(c.servers[0].obfs_param, "");
        // `ws=true` → websocket + `ws-path`/`ws-headers`; `ws=1` is dead.
        let c = parse("server=SS,h,443,pw,ws=true,ws-path=/w,ws-headers=Host: cdn.x | X-A: 'y'\n")
            .unwrap();
        let s = &c.servers[0];
        assert_eq!(s.obfs, "websocket");
        assert_eq!(s.path, "/w");
        assert!(s.obfs_param.contains("cdn.x"));
        let c = parse("server=SS,h,443,pw,ws=1\n").unwrap();
        assert_eq!(c.servers[0].obfs, "");

        // HTTP/Socks5 + tls rewrite the type and consume `tls`.
        let c = parse("server=HTTP,h,443,,,tls=true\n").unwrap();
        assert_eq!(c.servers[0].kind, "HTTPS");
        let c = parse("server=Socks5,h,1080,,,tls=true\n").unwrap();
        assert_eq!(c.servers[0].kind, "SSocks5");
        let c = parse("server=HTTP,h,443,,,tls=1\n").unwrap();
        assert_eq!(c.servers[0].kind, "HTTP");

        // `type=xhttp` → `obfs=xhttp`; `extra` filters through the
        // 29-key whitelist into `{"Host":<old obfsParam>,"":{…}}`.
        let c = parse("server=SS,h,443,pw,type=xhttp,obfs-param=cdn.x,extra=%7B%22noGRPCHeader%22%3Atrue%2C%22junk%22%3A1%7D\n")
            .unwrap();
        let s = &c.servers[0];
        assert_eq!(s.obfs, "xhttp");
        let p: serde_json::Value = serde_json::from_str(&s.obfs_param).unwrap();
        assert_eq!(p[""]["noGRPCHeader"], true);
        assert!(p[""].get("junk").is_none());

        // WireGuard: `obfs=amneziawg` rewrites a `K: V | …` obfsParam into
        // JSON.
        let c = parse("server=WireGuard,h,51820,k,,obfs=amneziawg,obfs-param=jc: 5 | jmin: 10\n")
            .unwrap();
        let s = &c.servers[0];
        assert!(s.obfs_param.contains("\"jc\""));
        assert!(s.obfs_param.contains("\"5\""));

        // `safeSetValue:forKey:`'s `host` arm strips spaces and `[v6]`
        // brackets on every ingest path.
        let c = parse("server=SS, [2001:db8::1] ,443,pw\n").unwrap();
        assert_eq!(c.servers[0].host, "2001:db8::1");
        let c = parse(
            r#"{"servers":[{"type":"SS","host":"  [2001:db8::2]  ","port":443,"password":"pw"}]}"#,
        )
        .unwrap();
        assert_eq!(c.servers[0].host, "2001:db8::2");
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
            chain_proxy_enabled: false,
            chain_proxy_address: String::new(),
            chain_proxy_port: 0,
            chain_proxy_socks5: false,
            chain_proxy_user: String::new(),
            chain_proxy_password: String::new(),
            proxy_share_enabled: false,
            debug_http_enabled: false,
            proxy_share_authentication: false,
            proxy_share_user: String::new(),
            proxy_share_password: String::new(),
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
    fn udp_allow_ports_parses_the_setupoptions_grammar() {
        // `setupOptions` `_allowPorts`: comma items, `a-b` adds the inclusive
        // range when `b > a`, `a-a` adds the index, `b < a` drops, bare
        // `intValue` adds one.
        let c = parse("tun=10.9.0.2/24\nudp_allow_ports=53, 1000-2000,900-800,443\n").unwrap();
        assert_eq!(
            c.tun.expect("tun").udp_allow_ports,
            vec![(53, 53), (1000, 2000), (443, 443)]
        );
        // Unset reads as the empty set — `handlePacket:` gates nothing.
        assert!(parse("tun=10.9.0.2/24\n")
            .unwrap()
            .tun
            .expect("tun")
            .udp_allow_ports
            .is_empty());
        assert!(parse("udp_allow_ports=53\n").is_err());
    }

    #[test]
    fn malformed_json_is_reported_as_json() {
        let e = parse("{ not json }").err().expect("bad json");
        assert!(e.starts_with("json:"), "got: {e}");
    }

    #[test]
    fn title_chain_and_mport_parse() {
        // `title`/`chain` are server-description keys; `port-hopping` lands
        // on `mport`.
        let c =
            parse("server=direct,1.1.1.1,80,,title=edge-a,chain=grp,mport=40000-50000\n").unwrap();
        let s = &c.servers[0];
        assert_eq!(s.title, "edge-a");
        assert_eq!(s.chain, "grp");
        assert_eq!(s.mport, "40000-50000");
        let c = parse(
            r#"{"servers":[{"type":"ss","host":"h","port":8388,"title":"t","chain":"g","port-hopping":"1-2"}]}"#,
        )
        .unwrap();
        // `port-hopping` is not a serde alias — JSON uses `mport` directly.
        assert_eq!(c.servers[0].title, "t");
        assert_eq!(c.servers[0].chain, "g");
        assert!(c.servers[0].mport.is_empty());
    }

    /// `-[DLWServerManager serverWithName:group:]` — PROXY answers the
    /// running selection, a named hit its server, a miss — policy-group
    /// names included, since `serversTable` never holds them — falls back
    /// to the running node; DIRECT/REJECT* and empty names bind nothing.
    #[test]
    fn bound_server_contract() {
        let c = parse(
            "server=socks5,9.9.9.9,1080,,title=node-b\nserver=socks5,8.8.8.8,1080,,title=current\n",
        )
        .unwrap();
        let current = c.servers[1].clone();
        // PROXY and unnamed policies bind the running node.
        assert_eq!(c.bound_server("PROXY", &current).unwrap().title, "current");
        // A named hit binds that node.
        assert_eq!(c.bound_server("NODE-B", &current).unwrap().host, "9.9.9.9");
        // Case-insensitive the way `uppercaseString` keyed lookups are.
        assert_eq!(c.bound_server("node-b", &current).unwrap().title, "node-b");
        // A miss — a policy-group name hits this arm too — falls back to
        // the running node.
        assert_eq!(
            c.bound_server("GROUP-A", &current).unwrap().title,
            "current"
        );
        // DIRECT/REJECT* and an empty name bind nothing; an empty table
        // binds nothing either.
        for name in ["DIRECT", "REJECT", "REJECT-DROP", "reject-x", ""] {
            assert!(c.bound_server(name, &current).is_none(), "name {name}");
        }
        let mut e = Config::default();
        e.servers.clear();
        assert!(e.bound_server("NODE-B", &current).is_none());
    }

    #[test]
    fn parse_chain_and_chain_missing_contract() {
        // `-[DLWServer parseChain:]` — resolution failure and a target
        // sharing the server's own host:port both mark the chain missing.
        let rules = crate::rules::load(
            "[Proxy Group]\ngrp = select, node-a\n\n[General]\nclose-if-proxy-chain-missing = true\n",
        )
        .unwrap();
        let c = parse(
            r#"{"servers":[
                {"type":"direct","host":"0.0.0.0","port":1,"title":"front","chain":"grp"},
                {"type":"ss","host":"2.2.2.2","port":8388,"title":"node-a"},
                {"type":"direct","host":"0.0.0.0","port":2,"title":"broken","chain":"no-such"},
                {"type":"direct","host":"0.0.0.0","port":3,"title":"selfish","chain":"selfish"},
                {"type":"direct","host":"9.9.9.9","port":9,"title":"plain"}
            ]}"#,
        )
        .unwrap();
        let front = &c.servers[0];
        // Group chase: "grp" → selected "node-a" → the registry hit.
        let target = c.parse_chain(front, &rules).expect("grp resolves");
        assert_eq!(target.title, "node-a");
        assert!(!c.is_chain_missing(front, &rules));
        // Unresolvable chain → missing; with the switch set, close.
        let broken = &c.servers[2];
        assert!(c.is_chain_missing(broken, &rules));
        assert!(c.should_close_on_chain_missing(broken, &rules));
        // Self-chain — same title resolves to itself: `parseChain:`'s
        // host:port-equal arm marks it missing.
        let selfish = &c.servers[3];
        assert!(c.is_chain_missing(selfish, &rules));
        // No chain at all is not missing.
        assert!(!c.is_chain_missing(&c.servers[4], &rules));
        // Without `close-if-proxy-chain-missing` the missing chain does not
        // ask for a close.
        let rules = crate::rules::load("FINAL,DIRECT\n").unwrap();
        assert!(!c.should_close_on_chain_missing(broken, &rules));
    }

    /// `forwardAllowingMux:` — `chain == self.uuid` answers nil up front:
    /// the hop walk stops (no forward link) but `parseChain:` still
    /// resolves, so the chain is NOT missing.
    #[test]
    fn uuid_self_chain_is_no_forward_not_missing() {
        let rules = crate::rules::load("FINAL,DIRECT\n").unwrap();
        let c = parse(
            r#"{"servers":[
                {"type":"ss","host":"1.1.1.1","port":1111,"title":"u","uuid":"UID-1","chain":"UID-1"}
            ]}"#,
        )
        .unwrap();
        let srv = &c.servers[0];
        // `forwardAllowingMux:` cuts the walk on `chain == uuid` before
        // resolution ever runs — the node carries no forward link.
        let hops = c.chain_path(srv, &rules).unwrap();
        assert_eq!(hops.len(), 1, "uuid self-chain stops the walk");
    }

    #[test]
    fn conf_proxy_schema_zip_and_type_aliases() {
        // `parseProxyOptions` — the conf type name maps to the internal type
        // and a positional `fields` schema; `h2`/`hy`/`hy2` alias first.
        let c = parse(
            "[Proxy]\n\
             web = http,web.test,8080,alice,secret\n\
             ss1 = ss,ss.test,8388,method=aes-256-gcm,password=pw\n\
             fast = hy2,hy.test,443,password=pw2\n\
             route = snell,sn.test,8443,operator1\n",
        )
        .unwrap();
        assert_eq!(c.servers.len(), 4);
        let web = &c.servers[0];
        assert_eq!(web.kind, "HTTP");
        assert_eq!(web.title, "web");
        assert_eq!((web.host.as_str(), web.port), ("web.test", 8080));
        assert_eq!(
            (web.user.as_str(), web.password.as_str()),
            ("alice", "secret")
        );
        // `ss` has the bare [host,port] schema — everything after is kv.
        let ss1 = &c.servers[1];
        assert_eq!(ss1.kind, "Shadowsocks");
        assert_eq!(ss1.method, "aes-256-gcm");
        assert_eq!(ss1.password, "pw");
        // `hy2` → hysteria2.
        assert_eq!(c.servers[2].kind, "Hysteria2");
        assert_eq!(c.servers[2].password, "pw2");
        // Snell schema is [host,port,user] — "operator1" is the user.
        assert_eq!(c.servers[3].user, "operator1");
    }

    #[test]
    fn conf_proxy_component_scanner_quotes_and_escapes() {
        // The scanner keeps quotes and backslashes; a comma inside `"…"` or
        // after `\` does not split.
        let c = parse(
            "[Proxy]\na = ss,h.test,443,password=\"p,w\"\nb = ss,h2.test,443,password=p\\,w\n",
        )
        .unwrap();
        // Quotes stay part of the value — `"p,w"` verbatim.
        assert_eq!(c.servers[0].password, "\"p,w\"");
        // `\,` suppresses the split and the backslash survives.
        assert_eq!(c.servers[1].password, "p\\,w");
        // Fewer than 3 components or an unknown type drops the line — the
        // only server left is the normalised default `direct`.
        let c = parse("[Proxy]\nx = ss,only.two\ny = nope,a,b\n").unwrap();
        assert_eq!(c.servers.len(), 1);
        assert_eq!(c.servers[0].kind, "direct");
    }

    #[test]
    fn conf_text_flows_to_rules_and_groups() {
        // `.conf` input routes the whole text to the rules loader —
        // `[General]`, `[Rule]`, `[Host]`, `[Proxy Group]` all land.
        let c = parse(
            "[General]\nclose-if-proxy-chain-missing = true\n\
             [Proxy]\n\
             edge = ss,edge.test,8388,method=aes-256-gcm,password=pw\n\
             front = http,front.test,80,u,p,chain=grp\n\
             [Proxy Group]\ngrp = select, edge\n\
             [Rule]\nFINAL,DIRECT\n",
        )
        .unwrap();
        let rules = crate::rules::load(c.rules.as_deref().unwrap()).unwrap();
        assert!(rules.close_if_proxy_chain_missing);
        // The group's selected member resolves through the registry.
        let target = c.server_with_chain("grp", &rules).expect("grp resolves");
        assert_eq!(target.title, "edge");
        let front = c.server_named("front").unwrap();
        assert_eq!(front.chain, "grp");
        assert_eq!(c.parse_chain(front, &rules).unwrap().title, "edge");
    }

    /// `parseGeneral`'s resolver-facing arms bridged into `Config`: the DNS
    /// pools are comma lists whose elements get `dlw_stripSpace` and NSMutableSet
    /// dedup; booleans are `isEqualToString:@"true"`; `ipv6-pober-server`
    /// stores only a nonempty value.
    #[test]
    fn conf_general_bridges_resolver_keys() {
        let c = parse(
            "[General]\n\
             dns-server = 223.5.5.5, 8.8.8.8 ,223.5.5.5\n\
             direct-dns-server = system\n\
             fallback-dns-server = tls://dns.pub\n\
             proxy-dns-server = https://doh.example/dns-query\n\
             dns-direct-system = true\n\
             allow-dns-probe = TRUE\n\
             ipv6 = true\n\
             ipv6-only-if-no-ipv4-dns = true\n\
             ipv6-pober-server = probe.example\n\
             [Proxy]\nedge = ss,edge.test,8388,method=aes-256-gcm,password=pw\n",
        )
        .unwrap();
        assert_eq!(c.dns_server, ["223.5.5.5", "8.8.8.8"]);
        assert_eq!(c.direct_dns_server, ["system"]);
        assert_eq!(c.fallback_dns_server, ["tls://dns.pub"]);
        assert_eq!(c.proxy_dns_server, ["https://doh.example/dns-query"]);
        assert!(c.dns_direct_system);
        // Booleans match the literal "true", case-sensitively.
        assert!(!c.allow_dns_probe);
        assert!(c.ipv6 && c.ipv6_only_if_no_ipv4_dns);
        assert_eq!(c.ipv6_pober_server.as_deref(), Some("probe.example"));
        assert_eq!(c.servers.len(), 1);

        // An empty `ipv6-pober-server` does not overwrite the option.
        let c = parse("[General]\nipv6-pober-server =\n").unwrap();
        assert_eq!(c.ipv6_pober_server, None);
    }
}
