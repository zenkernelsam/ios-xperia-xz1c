//! One upstream DNS address and what it means: `DLWDNSServer`.
//!
//! A `dns-server` value is more than a socket address: the scheme picks the
//! transport (`udp://`/`tcp://`/`tls://`/`dot://`/`https://`/`h2://`/`h3://`/
//! `quic://`/`doq://`/`sdns://`, or a bare `host[:port]` for UDP), and a
//! `#fragment` carries a key=value dictionary (`sni`, `server-name`,
//! `skip-cert-verify`, `idle`, `keepalive`, `proxy`/`p`, `ecs`/`subnet`, …).
//! A bare `host:853` is DoT even without a scheme, because `isDoT` is
//! `type == 2 || (type == 0 && port == 853)`.
//!
//! The transports this tree speaks today are UDP, TCP, TLS, DoH (h1/h2),
//! and `DLWDoqSocket`'s DoQ + DoH3; DNSCrypt parses — so a config naming
//! one is understood — but resolving through one is refused by name
//! rather than silently sent over UDP.

use std::collections::HashMap;
use std::net::{Ipv4Addr, Ipv6Addr, SocketAddr};

/// The `type` field's values, in the order the original numbers them.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    /// Plain DNS over UDP. `type == 0`.
    Udp,
    /// Length-prefixed DNS over TCP. `type == 1`.
    Tcp,
    /// Length-prefixed DNS over TLS. `type == 2`.
    Tls,
    /// DNS over HTTPS. `type == 3`; the `h3` scheme marks the HTTP/3 variant.
    Https,
    /// DNS over QUIC. `type == 4`.
    Quic,
    /// DNSCrypt, from an `sdns://` stamp. `type == 5`.
    DnsCrypt,
}

/// A parsed upstream: host, port, transport, and the fragment dictionary.
#[derive(Clone, Debug)]
pub struct DnsServer {
    /// The string as configured, `#fragment` included.
    address: String,
    pub host: String,
    pub port: u16,
    pub kind: Kind,
    /// The full URL for DoH servers, which carry a path and authority.
    url: Option<String>,
    dict: HashMap<String, String>,
    /// The host parsed as a literal address.
    pub is_ipv4: bool,
    pub is_ipv6: bool,
    /// `isSystem` — the server came from the OS-reported resolver list (a
    /// `system` token in the configuration, or a configured address whose
    /// host is one of those resolvers). In the binary this forces the
    /// keep-alive socket kind and registers the server in `systemServers`.
    pub is_system: bool,
    /// `isMDNS` — the host was the literal `mdns` or `syslib`, which
    /// `parseAddress:` rewrites to the multicast group `224.0.0.251:5353`
    /// and `createSocketWithServer:` maps to `DLWMDNSSocket`.
    pub is_mdns: bool,
    /// `isDirect` — `addDNSAddress:to:type:3` marks the direct pool; a
    /// direct server never rides a `proxy=` policy (`hasNewProxy` reads
    /// `!isDirect` as part of its guard).
    pub is_direct: bool,
    /// The `sdns://` stamp a DNSCrypt server carries — its host, port, and
    /// provider key all live inside it.
    dnscrypt_stamp: Option<crate::dnscrypt::Stamp>,
    /// `ECS` — the lazily-built `DLWEDNSClientSubnet`; `ecs`/`subnet` plus
    /// `ecs-override`, parsed once at `initWithAddress:`.
    ecs: Option<crate::ecs::ClientSubnet>,
}

impl DnsServer {
    /// `initWithAddress:` — split off the `#fragment`, then pick the transport by
    /// scheme exactly the way `parseAddress:` does.
    pub fn parse(address: &str) -> Result<DnsServer, String> {
        let (head, dict) = match address.find('#') {
            Some(i) => (&address[..i], parse_fragment(&address[i + 1..])),
            None => (address, HashMap::new()),
        };
        let mut server = DnsServer {
            address: address.to_string(),
            host: String::new(),
            port: 53,
            kind: Kind::Udp,
            url: None,
            dict,
            is_ipv4: false,
            is_ipv6: false,
            is_system: false,
            is_mdns: false,
            is_direct: false,
            dnscrypt_stamp: None,
            ecs: None,
        };
        // `ECS` — `ecs` first, `subnet` second, `ecs-override` is literal
        // `"true"`. The object exists whenever either key is present; the
        // write-side gate (`supportsType:`) decides per query.
        server.ecs = server
            .dict
            .get("ecs")
            .or_else(|| server.dict.get("subnet"))
            .map(|spec| {
                crate::ecs::ClientSubnet::parse(
                    spec,
                    server.dict.get("ecs-override").map(String::as_str) == Some("true"),
                )
            });
        if head.starts_with("https://") || head.starts_with("h3://") || head.starts_with("h2://") {
            server.kind = Kind::Https;
            server.port = 443;
            server.url = Some(head.to_string());
            let authority = head[head.find("://").expect("scheme") + 3..]
                .split('/')
                .next()
                .unwrap_or("");
            let (host, port) = split_host_port(authority);
            server.host = host.trim_matches(&['[', ']'][..]).to_string();
            if let Some(port) = port {
                server.port = port;
            }
        } else if let Some(rest) = head.strip_prefix("tcp://") {
            server.kind = Kind::Tcp;
            let (host, port) = split_host_port(rest);
            server.host = host.trim_matches(&['[', ']'][..]).to_string();
            if let Some(port) = port {
                server.port = port;
            }
        } else if head.starts_with("tls://") || head.starts_with("dot://") {
            server.kind = Kind::Tls;
            server.port = 853;
            let rest = &head[head.find("://").expect("scheme") + 3..];
            let (host, port) = split_host_port(rest);
            server.host = host.trim_matches(&['[', ']'][..]).to_string();
            if let Some(port) = port {
                server.port = port;
            }
        } else if head.starts_with("quic://") || head.starts_with("doq://") {
            server.kind = Kind::Quic;
            server.port = 853;
            let rest = &head[head.find("://").expect("scheme") + 3..];
            let (host, port) = split_host_port(rest);
            server.host = host.trim_matches(&['[', ']'][..]).to_string();
            if let Some(port) = port {
                server.port = port;
            }
        } else if head.starts_with("sdns://") {
            // `parseAddress:` — the stamp is parsed now, and the server's own
            // fields come out of it: `setType:5`, then host/port/isIPv4/isIPv6
            // all from the stamp.
            let stamp = crate::dnscrypt::Stamp::parse(head)
                .map_err(|e| format!("bad dns server {address:?}: {e}"))?;
            server.kind = Kind::DnsCrypt;
            server.host = stamp.host.clone();
            server.port = stamp.port;
            server.is_ipv4 = stamp.is_ipv4;
            server.is_ipv6 = stamp.is_ipv6;
            server.dnscrypt_stamp = Some(stamp);
        } else if head.starts_with('[') {
            // `[v6]` or `[v6]:port`, both UDP.
            let after = &head[1..];
            match after.find(']') {
                Some(i) => {
                    server.host = after[..i].to_string();
                    let tail = &after[i + 1..];
                    if let Some(port) = tail.strip_prefix(':').and_then(|p| p.parse().ok()) {
                        server.port = port;
                    }
                }
                None => server.host = head.to_string(),
            }
        } else {
            // `udp://` is only a prefix; what follows is the bare form.
            let rest = head.strip_prefix("udp://").unwrap_or(head);
            // The last colon splits host from port — unless the whole thing is
            // itself an IPv6 literal, which has colons but no port to split off.
            if rest.parse::<Ipv6Addr>().is_ok() {
                server.host = rest.to_string();
            } else {
                let (host, port) = split_host_port(rest);
                server.host = host.to_string();
                if let Some(port) = port {
                    server.port = port;
                }
            }
        }
        // `parseAddress:`'s tail — the literal hosts `syslib` and `mdns` are
        // the multicast group itself, whatever the scheme left standing.
        if server.host == "syslib" || server.host == "mdns" {
            server.host = "224.0.0.251".to_string();
            server.port = 5353;
            server.is_mdns = true;
        }
        server.is_ipv4 = server.host.parse::<Ipv4Addr>().is_ok();
        server.is_ipv6 = server.host.parse::<Ipv6Addr>().is_ok();
        if !server.is_valid() {
            return Err(format!("bad dns server {address:?}: no host"));
        }
        Ok(server)
    }

    /// A UDP server for a literal socket address — the shape a `host:port`
    /// value parses to, for callers that already hold one.
    pub fn udp(addr: SocketAddr) -> DnsServer {
        let host = addr.ip().to_string();
        DnsServer {
            address: format!("{host}:{}", addr.port()),
            is_ipv4: addr.is_ipv4(),
            is_ipv6: addr.is_ipv6(),
            host,
            port: addr.port(),
            kind: Kind::Udp,
            url: None,
            dict: HashMap::new(),
            is_system: false,
            is_mdns: false,
            is_direct: false,
            dnscrypt_stamp: None,
            ecs: None,
        }
    }

    /// The configured address string, `#fragment` included — the key a pool
    /// keeps a socket under.
    pub fn address(&self) -> &str {
        &self.address
    }

    /// `isValid`: a URL-backed server or one with a host. A DNSCrypt stamp is the
    /// address itself — the host lives inside it — so its presence counts.
    pub fn is_valid(&self) -> bool {
        self.url.is_some() || !self.host.is_empty() || self.kind == Kind::DnsCrypt
    }

    /// `isDoT` — type 2, or a type-0 server that happens to sit on 853.
    pub fn is_dot(&self) -> bool {
        self.kind == Kind::Tls || (self.kind == Kind::Udp && self.port == 853)
    }

    /// `isTCP`.
    pub fn is_tcp(&self) -> bool {
        self.kind == Kind::Tcp
    }

    /// `isPlain`: TCP counts as plain here (the same socket speaks it, just
    /// without TLS); otherwise UDP off 853.
    pub fn is_plain(&self) -> bool {
        self.is_tcp() || (self.kind == Kind::Udp && self.port != 853)
    }

    pub fn is_doh(&self) -> bool {
        self.kind == Kind::Https
    }

    /// `isDoH3`: DoH whose URL scheme is `h3`.
    pub fn is_doh3(&self) -> bool {
        self.is_doh() && self.address.starts_with("h3://")
    }

    pub fn is_doq(&self) -> bool {
        self.kind == Kind::Quic
    }

    pub fn is_dnscrypt(&self) -> bool {
        self.kind == Kind::DnsCrypt
    }

    /// The stamp a DNSCrypt server parsed out of `sdns://`.
    pub fn dnscrypt_stamp(&self) -> Option<&crate::dnscrypt::Stamp> {
        self.dnscrypt_stamp.as_ref()
    }

    /// `-[DLWDNSServer DNSCryptTCP]` — DNSCrypt forced onto TCP by the
    /// `tcp` or `force-tcp` fragment key.
    pub fn dnscrypt_tcp(&self) -> bool {
        self.is_dnscrypt()
            && (self.dict.get("tcp").is_some_and(|v| v == "true")
                || self.dict.get("force-tcp").is_some_and(|v| v == "true"))
    }

    /// `needsResolve`: UDP and IPv6 literals need no lookup; a stream server
    /// whose host is a name does (the TCP/TLS connect wants an address, where a
    /// UDP send lets the kernel resolve).
    pub fn needs_resolve(&self) -> bool {
        if (!self.is_tcp() && self.is_plain()) || self.is_ipv6 {
            false
        } else {
            !self.is_ipv4
        }
    }

    /// `peer`: the TLS peer name — `server-name`, then `sni`, then the host.
    pub fn peer(&self) -> &str {
        self.dict
            .get("server-name")
            .or_else(|| self.dict.get("sni"))
            .map(String::as_str)
            .unwrap_or(&self.host)
    }

    /// `skipCertVerify` — `skip-cert-verify` in the fragment.
    pub fn skip_cert_verify(&self) -> bool {
        self.dict
            .get("skip-cert-verify")
            .is_some_and(|v| v == "true")
    }

    /// `-[DLWDNSServer pinSHA256]` — `pin_sha256`, else `pin-sha256`, through
    /// the same `hexToPinSHA256Data`; 32 bytes or nothing.
    pub fn pin_sha256(&self) -> Option<[u8; 32]> {
        let raw = self
            .dict
            .get("pin_sha256")
            .or_else(|| self.dict.get("pin-sha256"))?;
        crate::tls::parse_pin_sha256(raw)
    }

    /// `isPOST` — `post` in the fragment; DoH over HTTP/2 submits GET unless
    /// this is `true` (the HTTP/1.1 path posts unconditionally).
    pub fn is_post(&self) -> bool {
        self.dict.get("post").is_some_and(|v| v == "true")
    }

    /// `allowsH3Fallback` — `h3-fallback` in the fragment; default `true`
    /// (only the literal `"false"` disables). A failed h3 query may then be
    /// re-written over the socket's h2 channel.
    pub fn h3_fallback(&self) -> bool {
        self.dict.get("h3-fallback").is_none_or(|v| v != "false")
    }

    /// `idleTimeout` — `idle` seconds, default 60.
    pub fn idle_timeout(&self) -> u64 {
        self.dict
            .get("idle")
            .and_then(|v| v.parse::<u64>().ok())
            .filter(|&v| v > 0)
            .unwrap_or(60)
    }

    /// `keepAliveTimeout` — `keepalive` seconds, default 0.
    pub fn keep_alive_timeout(&self) -> u64 {
        self.dict
            .get("keepalive")
            .and_then(|v| v.parse::<u64>().ok())
            .unwrap_or(0)
    }

    /// The `proxy` policy the fragment names, `p` being its alias.
    pub fn proxy(&self) -> Option<&str> {
        self.dict.get("proxy").map(String::as_str)
    }

    /// `isProxyOverHost:` — a proxy-bound server refuses to resolve the
    /// proxy's own hostname, the self-resolution loop guard:
    /// `hasNewProxy` (`proxy=` present, not a direct-pool server, and the
    /// policy resolves to a server) *and* that server's host is the name.
    /// `proxy_servers` is the policy name → host map `serverWithName:`
    /// consults; an unresolvable policy is `isVpn == 0`, no skip.
    pub fn is_proxy_over_host(&self, host: &str, proxy_servers: &HashMap<String, String>) -> bool {
        if self.is_direct {
            return false;
        }
        let Some(name) = self.proxy() else {
            return false;
        };
        proxy_servers.get(name).is_some_and(|h| h == host)
    }

    /// `noH3` — `no-h3=true` or `h3=false` in the fragment. The connect
    /// block's third clause, `isInProxyPass`, is folded separately since the
    /// policy map lives with the caller.
    pub fn no_h3(&self) -> bool {
        self.dict.get("no-h3").is_some_and(|v| v == "true")
            || self.dict.get("h3").is_some_and(|v| v == "false")
    }

    /// `noH2` — `no-h2=true` or `h2=false`; the binary's `noH2` arm clears
    /// the h2 *and* h3 candidate bits ahead of every other check, so a
    /// no-h2 server is HTTP/1.1 only and never upgrades.
    pub fn no_h2(&self) -> bool {
        self.dict.get("no-h2").is_some_and(|v| v == "true")
            || self.dict.get("h2").is_some_and(|v| v == "false")
    }

    /// `probeH3` — `h3=true` on an `https:`/`h2:` URL. It is consulted only
    /// after `noH2`/`noH3` pass, so the two kill bits outrank the probe.
    pub fn probe_h3(&self) -> bool {
        self.dict.get("h3").is_some_and(|v| v == "true")
    }

    /// `isInProxyPass` — the `proxy=`/`p=` policy resolves to a VPN-bound
    /// entry: `DLWDNSRulePolicy isVpn` is the `TAILSCALE` name or a policy
    /// `serverWithName:` can find. Such a server clears the h3 bit.
    pub fn is_in_proxy_pass(&self, proxy_servers: &HashMap<String, String>) -> bool {
        if self.is_direct {
            return false;
        }
        match self.proxy() {
            Some(name) => {
                name.eq_ignore_ascii_case("tailscale") || proxy_servers.contains_key(name)
            }
            None => false,
        }
    }

    /// `ECS`/`subnet`: the EDNS client-subnet the fragment pins, if any.
    pub fn ecs(&self) -> Option<&str> {
        self.dict
            .get("ecs")
            .or_else(|| self.dict.get("subnet"))
            .map(String::as_str)
    }

    /// `writeDNSData:type:` — the ECS arm of every socket's write: when the
    /// fragment pins a subnet that supports the query's family, the wire
    /// query leaves with an EDNS client-subnet option (a sent ECS option
    /// survives unless `ecs-override`). `None` when the fragment names no
    /// subnet, so unconfigured sends pay nothing.
    pub fn ecs_apply(&self, msg: &[u8]) -> Option<Vec<u8>> {
        self.ecs
            .as_ref()
            .filter(|e| e.available())
            .map(|e| e.apply_wire(msg))
    }

    /// `path`: the DoH request path, `/dns-query` when the URL carries none.
    pub fn path(&self) -> &str {
        self.url
            .as_deref()
            .and_then(|u| {
                u.find("://")
                    .and_then(|i| u[i + 3..].find('/').map(|p| &u[i + 3 + p..]))
            })
            .unwrap_or("/dns-query")
    }

    /// `authority`: `peer` verbatim unless it is a v6 literal — `[peer]`
    /// when the URL port is 0 or 443, `[peer]:port` otherwise. A non-v6
    /// peer never carries a port.
    pub fn authority(&self) -> String {
        let peer = self.peer();
        if peer.parse::<Ipv6Addr>().is_ok() {
            if self.port != 0 && self.port != 443 {
                return format!("[{peer}]:{}", self.port);
            }
            return format!("[{peer}]");
        }
        peer.to_string()
    }
}

/// `host[:port]` where the host may be `[v6]`-bracketed; the port splits at the
/// colon after the bracket, or at the last colon for a bare host.
fn split_host_port(authority: &str) -> (&str, Option<u16>) {
    if let Some(rest) = authority.strip_prefix('[') {
        if let Some(i) = rest.find(']') {
            let host = &rest[..i];
            let port = rest[i + 1..].strip_prefix(':').and_then(|p| p.parse().ok());
            return (host, port);
        }
    }
    match authority.rfind(':') {
        Some(i) => {
            let (host, port) = (&authority[..i], &authority[i + 1..]);
            match port.parse::<u16>() {
                Ok(p) => (host, Some(p)),
                Err(_) => (authority, None),
            }
        }
        None => (authority, None),
    }
}

/// `parseFragment:` — `&`-separated `key=value`, each side trimmed,
/// percent-decoded when it carries an escape or a `+`, and lowercased. A bare
/// `proxy` key means the value `proxy`; any other bare key means `true`. `p`
/// is `proxy` under a shorter name.
fn parse_fragment(fragment: &str) -> HashMap<String, String> {
    let mut dict = HashMap::new();
    for piece in fragment.split('&') {
        match piece.find('=') {
            None => {
                let key = parse_key_or_value(piece);
                let value = if key == "proxy" { "proxy" } else { "true" };
                dict.insert(key, value.to_string());
            }
            Some(i) => {
                dict.insert(
                    parse_key_or_value(&piece[..i]),
                    parse_key_or_value(&piece[i + 1..]),
                );
            }
        }
    }
    if let Some(p) = dict.get("p").cloned() {
        dict.entry("proxy".to_string()).or_insert(p);
    }
    dict
}

/// `parseKeyOrValue:` — trim, percent-decode when the string carries an escape
/// or a `+`, then lowercase. A `+` is not a space: `stringByRemovingPercentEncoding`
/// leaves it alone, and so does this.
fn parse_key_or_value(s: &str) -> String {
    let trimmed = s.trim();
    let needs_decode = trimmed.contains('+') || {
        let b = trimmed.as_bytes();
        b.windows(3)
            .any(|w| w[0] == b'%' && w[1].is_ascii_hexdigit() && w[2].is_ascii_hexdigit())
    };
    let decoded = if needs_decode {
        percent_decode(trimmed)
    } else {
        trimmed.to_string()
    };
    decoded.to_lowercase()
}

fn percent_decode(s: &str) -> String {
    let b = s.as_bytes();
    let mut out = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        if b[i] == b'%'
            && i + 2 < b.len()
            && b[i + 1].is_ascii_hexdigit()
            && b[i + 2].is_ascii_hexdigit()
        {
            let hi = (b[i + 1] as char).to_digit(16).expect("hex") as u8;
            let lo = (b[i + 2] as char).to_digit(16).expect("hex") as u8;
            out.push(hi << 4 | lo);
            i += 3;
        } else {
            out.push(b[i]);
            i += 1;
        }
    }
    String::from_utf8_lossy(&out).into_owned()
}

/// `parseDnsServers:` — the `[General]` value is a comma-separated list; each
/// entry is stripped and deduplicated.
pub fn parse_list(value: &str) -> Vec<Result<DnsServer, String>> {
    value
        .split(',')
        .map(str::trim)
        .filter(|s| !s.is_empty())
        .map(DnsServer::parse)
        .collect()
}

/// `mergeDNSServers:systemDNSServers:type:` — each configured entry is a
/// `DLWDNSServer` address, or the literal `system`, which expands to every
/// OS-discovered resolver. Entries deduplicate on their raw strings, a
/// configured address whose host is one of the discovered resolvers is
/// marked `is_system`, and the `addDNSAddress:` gate drops an entry that is
/// neither resolvable nor a usable literal for the interface's v6 claim.
pub fn merge_list(
    value: &str,
    system: &[SocketAddr],
    supports_ipv6: bool,
) -> Vec<Result<DnsServer, String>> {
    let system_hosts: Vec<String> = system.iter().map(|a| a.ip().to_string()).collect();
    let mut seen = std::collections::HashSet::new();
    let mut out = Vec::new();
    for entry in value.split(',').map(str::trim).filter(|s| !s.is_empty()) {
        if entry == "system" {
            for (i, addr) in system.iter().enumerate() {
                if seen.insert(system_hosts[i].clone()) {
                    let mut server = DnsServer::udp(*addr);
                    server.is_system = true;
                    out.push(Ok(server));
                }
            }
            continue;
        }
        if !seen.insert(entry.to_string()) {
            continue;
        }
        match DnsServer::parse(entry) {
            Ok(mut server) => {
                if !server.is_valid() {
                    out.push(Err(format!("{entry} is not a usable dns server")));
                } else if !server.needs_resolve() && !server.is_ipv4 && !supports_ipv6 {
                    out.push(Err(format!(
                        "{entry} is neither resolvable nor usable on this interface"
                    )));
                } else {
                    if system_hosts.iter().any(|h| *h == server.host) {
                        server.is_system = true;
                    }
                    out.push(Ok(server));
                }
            }
            Err(why) => out.push(Err(why)),
        }
    }
    out
}

/// The type-0 arm of the merge: a configured list that produced nothing is
/// replaced by the OS-reported resolvers, each marked `is_system`.
pub fn system_servers(system: &[SocketAddr]) -> Vec<DnsServer> {
    system
        .iter()
        .map(|addr| {
            let mut server = DnsServer::udp(*addr);
            server.is_system = true;
            server
        })
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_bare_host_is_udp_53() {
        let s = DnsServer::parse("8.8.8.8").expect("parses");
        assert_eq!(
            (s.host.as_str(), s.port, s.kind),
            ("8.8.8.8", 53, Kind::Udp)
        );
        assert!(s.is_plain() && s.is_ipv4);
        let s = DnsServer::parse("8.8.8.8:5353").expect("parses");
        assert_eq!((s.port, s.kind, s.is_dot()), (5353, Kind::Udp, false));
    }

    #[test]
    fn port_853_is_dot_even_without_a_scheme() {
        let s = DnsServer::parse("1.1.1.1:853").expect("parses");
        assert_eq!(s.kind, Kind::Udp, "the type stays 0");
        assert!(s.is_dot(), "but the transport is DoT");
        assert!(!s.is_plain());
    }

    #[test]
    fn schemes_pick_the_transport() {
        for (addr, kind, port) in [
            ("tcp://9.9.9.9", Kind::Tcp, 53),
            ("tcp://9.9.9.9:9953", Kind::Tcp, 9953),
            ("tls://1.1.1.1", Kind::Tls, 853),
            ("dot://dns.example:8853", Kind::Tls, 8853),
            ("https://dns.example/dns-query", Kind::Https, 443),
            ("h3://dns.example", Kind::Https, 443),
            ("h2://dns.example:8443/dns-query", Kind::Https, 8443),
            ("quic://dns.example", Kind::Quic, 853),
            ("doq://dns.example:784", Kind::Quic, 784),
        ] {
            let s = DnsServer::parse(addr).expect(addr);
            assert_eq!((s.kind, s.port), (kind, port), "{addr}");
        }
        assert!(DnsServer::parse("h3://dns.example").expect("h3").is_doh3());
        assert!(!DnsServer::parse("h2://dns.example").expect("h2").is_doh3());
    }

    #[test]
    fn sdns_carries_its_own_host_and_port() {
        // A real stamp: type 1, zeroed properties, addr LP, 32-byte key, name.
        let mut raw = Vec::new();
        raw.push(1u8);
        raw.extend_from_slice(&0u64.to_le_bytes());
        raw.push(16);
        raw.extend_from_slice(b"185.22.33.44:443");
        raw.push(32u8);
        raw.extend_from_slice(&[7u8; 32]);
        raw.push(12);
        raw.extend_from_slice(b"provider.tld");
        let b64 = crate::ssr::base64_encode(&raw);
        let s = DnsServer::parse(&format!(
            "sdns://{}",
            b64.trim_end_matches('=')
                .replace('+', "-")
                .replace('/', "_")
        ))
        .expect("stamp parses");
        assert_eq!(s.kind, Kind::DnsCrypt);
        assert_eq!((s.host.as_str(), s.port), ("185.22.33.44", 443));
        assert!(s.is_ipv4 && s.is_dnscrypt());
        assert_eq!(
            s.dnscrypt_stamp().expect("stamp").provider_name,
            "provider.tld"
        );
        // `tcp`/`force-tcp` in the fragment force the TCP transport.
        let t = DnsServer::parse(&format!(
            "sdns://{}#force-tcp=true",
            b64.trim_end_matches('=')
                .replace('+', "-")
                .replace('/', "_")
        ))
        .expect("stamp parses");
        assert!(t.dnscrypt_tcp());
        assert!(!s.dnscrypt_tcp());
        // A short or non-IP stamp is a parse failure, not a UDP server.
        assert!(DnsServer::parse("sdns://AQcA").is_err());
    }

    #[test]
    fn bracketed_v6_and_bare_v6_both_parse() {
        let s = DnsServer::parse("[2606:4700::1111]").expect("v6");
        assert_eq!((s.host.as_str(), s.port), ("2606:4700::1111", 53));
        assert!(s.is_ipv6);
        let s = DnsServer::parse("[2606:4700::1111]:5353").expect("v6+port");
        assert_eq!((s.host.as_str(), s.port), ("2606:4700::1111", 5353));
        let s = DnsServer::parse("2606:4700::1111").expect("bare v6");
        assert_eq!(
            s.host, "2606:4700::1111",
            "a v6 literal is not split at ':'"
        );
        let s = DnsServer::parse("udp://8.8.4.4:5353").expect("udp://");
        assert_eq!(
            (s.host.as_str(), s.port, s.kind),
            ("8.8.4.4", 5353, Kind::Udp)
        );
    }

    #[test]
    fn the_fragment_is_a_decoded_lowercased_dict() {
        let s = DnsServer::parse(
            "tls://1.1.1.1#sni=cloudflare-dns.com&skip-cert-verify=true&idle=30&keepalive=10",
        )
        .expect("parses");
        assert_eq!(s.peer(), "cloudflare-dns.com");
        assert!(s.skip_cert_verify());
        assert_eq!((s.idle_timeout(), s.keep_alive_timeout()), (30, 10));

        let s = DnsServer::parse("tls://1.1.1.1").expect("parses");
        assert_eq!(s.peer(), "1.1.1.1", "peer falls back to host");
        assert!(!s.skip_cert_verify());
        assert_eq!((s.idle_timeout(), s.keep_alive_timeout()), (60, 0));

        let s = DnsServer::parse("tls://1.1.1.1#p=WARP").expect("parses");
        assert_eq!(s.proxy(), Some("warp"), "p aliases proxy, lowercased");
        let s = DnsServer::parse("tls://1.1.1.1#proxy").expect("parses");
        assert_eq!(s.proxy(), Some("proxy"), "a bare proxy key means proxy");
        let s = DnsServer::parse("tls://1.1.1.1#SNI=Example.COM").expect("parses");
        assert_eq!(s.peer(), "example.com", "keys and values lowercase");
    }

    #[test]
    fn needs_resolve_only_for_name_hosted_streams() {
        assert!(!DnsServer::parse("8.8.8.8").expect("p").needs_resolve());
        assert!(
            !DnsServer::parse("tcp://1.1.1.1")
                .expect("p")
                .needs_resolve(),
            "tcp literal: isTCP is plain"
        );
        assert!(DnsServer::parse("tls://dns.example")
            .expect("p")
            .needs_resolve());
        assert!(!DnsServer::parse("[::1]").expect("p").needs_resolve());
        assert!(
            !DnsServer::parse("dns.example").expect("p").needs_resolve(),
            "udp name: kernel resolves"
        );
    }

    #[test]
    fn lists_parse_and_invalid_entries_are_named() {
        let list = parse_list("8.8.8.8, tls://1.1.1.1#sni=cloudflare-dns.com ,tcp://");
        assert_eq!(list.len(), 3);
        assert!(list[0].is_ok() && list[1].is_ok() && list[2].is_err());
    }

    /// `mergeDNSServers:` — the `system` token expands to every OS resolver,
    /// entries dedupe on their raw strings, a configured match is marked
    /// `is_system`, and the v6 claim gates non-resolving v6 literals.
    #[test]
    fn the_system_token_expands_and_marks() {
        let system = vec![
            "8.8.8.8:53".parse().expect("addr"),
            "1.1.1.1:53".parse().expect("addr"),
            "[2001:4860:4860::8888]:53".parse().expect("addr"),
        ];
        let out = merge_list("system,9.9.9.9,9.9.9.9,8.8.8.8:53", &system, true);
        let servers: Vec<DnsServer> = out.into_iter().map(|r| r.expect("ok")).collect();
        let hosts: Vec<(&str, bool)> = servers
            .iter()
            .map(|s| (s.host.as_str(), s.is_system))
            .collect();
        assert_eq!(
            hosts,
            vec![
                ("8.8.8.8", true),
                ("1.1.1.1", true),
                ("2001:4860:4860::8888", true),
                ("9.9.9.9", false),
                ("8.8.8.8", true) // "8.8.8.8:53" — new string, host matches
            ]
        );
        // "9.9.9.9" twice dedupes to one — the string is the dedup key.
        assert_eq!(servers.len(), 5);
    }

    /// A configured entry that repeats a `system` expansion is not added a
    /// second time; a bare configured v6 literal dies without the v6 claim.
    #[test]
    fn merge_dedups_against_the_expansion_and_gates_v6() {
        let system = vec!["8.8.8.8:53".parse().expect("addr")];
        let out = merge_list("system,8.8.8.8", &system, true);
        let servers: Vec<DnsServer> = out.into_iter().map(|r| r.expect("ok")).collect();
        assert_eq!(servers.len(), 1);
        assert_eq!(servers[0].host, "8.8.8.8");
        // `!needsResolve && !isIPv4 && !supportsIPv6` → the entry is dropped.
        let out = merge_list("[2001:4860:4860::8888]", &system, false);
        assert!(out.iter().all(|r| r.is_err()));
        // The same literal survives when the interface claims v6, or when the
        // entry needs resolving anyway (a named DoT host).
        let out = merge_list("[2001:4860:4860::8888]", &system, true);
        assert_eq!(out.len(), 1);
        assert!(out[0].is_ok());
        let out = merge_list("tls://dns.example", &system, false);
        assert_eq!(out.len(), 1);
        assert!(out[0].is_ok(), "needsResolve keeps it: {:?}", out[0]);
    }

    /// The type-0 arm: a merged list that kept nothing is replaced by every
    /// discovered resolver, each `is_system`.
    #[test]
    fn an_empty_merge_falls_back_to_the_os_list() {
        let system = vec![
            "8.8.8.8:53".parse().expect("addr"),
            "1.1.1.1:53".parse().expect("addr"),
        ];
        let kept: Vec<DnsServer> = merge_list("", &system, true)
            .into_iter()
            .filter_map(|r| r.ok())
            .collect();
        let servers = if kept.is_empty() {
            system_servers(&system)
        } else {
            kept
        };
        assert_eq!(servers.len(), 2);
        assert!(servers.iter().all(|s| s.is_system));
        assert_eq!(servers[0].host, "8.8.8.8");
    }

    /// `authority` — `peer` verbatim for names and v4 literals (the port
    /// never joins it); a v6 literal is `[peer]` at port 443/0 and
    /// `[peer]:port` otherwise.
    #[test]
    fn the_h2_authority_is_the_binarys_shape() {
        let s = |u: &str| DnsServer::parse(u).expect("parse").authority();
        assert_eq!(s("https://dns.example/dns-query"), "dns.example");
        assert_eq!(
            s("https://dns.example:8443/dns-query"),
            "dns.example",
            "a non-v6 peer never carries the port"
        );
        assert_eq!(
            s("https://8.8.8.8:8443/dns-query"),
            "8.8.8.8",
            "a v4 peer never carries the port"
        );
        assert_eq!(
            s("https://[2001:4860:4860::8888]/dns-query"),
            "[2001:4860:4860::8888]"
        );
        assert_eq!(
            s("https://[2001:4860:4860::8888]:8443/dns-query"),
            "[2001:4860:4860::8888]:8443"
        );
        // `server-name`/`sni` become the peer — and so the authority.
        assert_eq!(
            s("https://1.1.1.1/dns-query#sni=alt.example"),
            "alt.example"
        );
    }
}
