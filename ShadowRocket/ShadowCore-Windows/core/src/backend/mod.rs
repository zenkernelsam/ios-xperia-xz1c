//! F7: the backend contract, its registry, and chain construction (§2.7).
//!
//! The author's `+[DLWBackend initialize]` fills one static dictionary of type
//! string -> class, and `backendWithServer:delegate:depth:` looks a type up,
//! refuses past a depth of 9, and wraps the result in a chain backend when the
//! server asks to forward. This module is that shape.
//!
//! Every type string from the dictionary is listed here, including the ones
//! that share an implementation class, so a config naming a real backend gets
//! a precise answer: unknown type, or known type whose implementation has not
//! landed yet. Adding a backend is one row plus its file; nothing in the core
//! changes, which is the F7 acceptance.

pub mod anytls;
pub mod brook;
mod datagram_queue;
pub mod direct;
pub mod gfwpress;
pub mod gost;
pub mod http;
pub mod http2;
pub mod http3;
pub mod hysteria;
#[cfg(test)]
pub(crate) mod interop_test;
pub mod kcptun;
pub mod lua;
pub mod masque;
pub mod mieru;
pub mod mkcp;
pub mod obfs;
pub mod openconnect;
pub mod snell;
pub mod socks5;
pub mod ss;
pub mod ssh;
pub mod ssr;
pub mod sudoku;
pub mod trojan;
pub mod tuic;
pub mod vmess;
pub mod wireguard;
pub mod ws;

use crate::io_util::Stream;
use std::io;
use std::net::UdpSocket;
use std::sync::{Arc, Mutex};

/// Outbound node description (subset of DLWServer).
///
/// Field names follow the JSON a Shadowrocket config uses, so a real node
/// config deserialises into this directly.
#[derive(Clone, Debug, serde::Serialize, serde::Deserialize)]
pub struct Server {
    #[serde(rename = "type")]
    pub kind: String,
    #[serde(default)]
    pub host: String,
    /// `-[DLWServer port]` after `safeSetValue:` — an NSNumber arrives
    /// stringified (`"8000"`); a dict string stays verbatim, so range text
    /// lands intact and `finalPort` ranges over it.
    #[serde(default, deserialize_with = "de_port")]
    pub port: u16,
    #[serde(default)]
    pub password: String,
    /// Auth username (Socks5/HTTP credentials, `user` in the original).
    #[serde(default)]
    pub user: String,
    #[serde(default)]
    pub method: String,
    /// Route through this node's own outbound, i.e. chain instead of direct.
    #[serde(default)]
    pub forward: bool,
    /// Speak TLS to this node. Trojan and several others require it.
    #[serde(default)]
    pub tls: bool,
    /// Name to verify the certificate against; empty means the host.
    #[serde(default)]
    pub sni: String,
    /// `cert` — the `DLWCert` client-credential spec (`password:base64-PFX`
    /// inline, or `Certs/<name>.cert`). Only `supportsCert` backends
    /// (HTTPS/HTTP2/SSocks5/Trojan/AnyTLS) present it; server trust comes
    /// from the platform root set plus `hpkp`/`pinSHA256`.
    #[serde(default)]
    pub cert: String,
    /// Protocol version — `proto` in the original's server description
    /// (Snell's dialect selector). 0 means 1.
    #[serde(default)]
    pub version: u8,
    /// obfs plugin name (`obfs=http|tls` on the original's servers).
    #[serde(default)]
    pub obfs: String,
    /// Shape mode (`mode=unshaped|raw|unsafe-raw`, Snell v6's selector).
    #[serde(default)]
    pub mode: String,
    /// UDP relay mode (`udp`; 2 makes Snell v5 QUIC-proxy eligible).
    #[serde(default)]
    pub udp: u8,
    /// `padding` in the original's server description — the HTTP backend's
    /// fake-response/`Padding:` gate and a CONNECT-mode force.
    #[serde(default)]
    pub padding: bool,
    /// `reuse=true` in the original's config (`mux` internally) — Snell
    /// session streams on v2 always and on v4–v6 when set. It is only an
    /// *input* to `supports_mux`/`mux_session_kind` — never mux on it alone.
    #[serde(default)]
    pub mux: bool,
    /// `xtls` in the original's server description — VLESS XTLS flow. Set
    /// nodes are excluded from the generic mux layer (`supportsMux`'s gate).
    #[serde(default)]
    /// `-[DLWServer xtls]` is an int, not a bool: the reader's `flow` arm
    /// writes 2 for `xtls-rprx-vision*`, 1 for other `xtls-rprx*` (`xtls=`
    /// maps `1|true`→1, `2`→2). `GCDXTLSParser`/`VLESS_VISION` both read
    /// the version through this value.
    pub xtls: u8,
    /// `tfo` — TCP Fast Open request flag. `safeSetValue:` stores it via
    /// `intValue` (nonzero counts), and `supportsTFO` only honors it on a
    /// `plugin=none` node; `pluginParam["tfo"].boolValue` is the plugin
    /// override. Drives `setFastOpenEnabled:` on the stream socket and the
    /// Hysteria session's optimistic handshake (`flags | 0x200`).
    #[serde(default)]
    pub tfo: u8,
    /// `fragment` — `DLWServerFragment`'s spec string; parsed into a
    /// `FragCfg` that rewrites in-range TLS records into segments
    /// (`GCDAsyncSocketSSLFragment`).
    #[serde(default)]
    pub fragment: String,
    /// `plugin` in the original's server description — the transport plugin
    /// name (`kcptun`/`cloak`/`gost`/`v2ray-plugin`/`obfs-local`…).
    #[serde(default)]
    pub plugin: String,
    /// `pluginParam` in the original's server description — a JSON dict of
    /// plugin options (`route`, `mux`, `mode`, …). Positional configs spell
    /// it `plugin-param` percent-encoded, like `obfs-param`.
    #[serde(default, alias = "pluginParam", alias = "plugin-param")]
    pub plugin_param: String,
    /// HTTP obfs request path (`path` in the original; `/` when empty).
    #[serde(default)]
    pub path: String,
    /// `peer` in the original's server description — the obfs layer's
    /// fallback Host header when no random-host list exists.
    #[serde(default)]
    pub peer: String,
    /// Random-host list for the obfs Host header (`randomhost` in the
    /// original, comma-separated in ours).
    #[serde(default)]
    pub random_hosts: Vec<String>,
    /// Raw `obfs-param` value — a JSON dict carrying `headers`/`host`/
    /// `options` (`DLWServerObfsParameters` in the original).
    #[serde(default)]
    pub obfs_param: String,
    /// `uot` in the original's server description — the UDP-over-TCP
    /// dialect: `isUoTVersion2` is `uot == 2`, anything else is the
    /// per-packet-address form.
    #[serde(default)]
    pub uot: u8,
    /// `proto` in the original's server description — the SSR protocol
    /// plugin (`verify_simple`/`auth_sha1_v4`/`auth_chain_a`…). Empty means
    /// `origin`.
    #[serde(default)]
    pub proto: String,
    /// `proto_param` in the original's server description — the auth
    /// family's `uid:key` user token.
    #[serde(default)]
    pub proto_param: String,
    /// `alpns` in the original's server description — the QUIC/TLS ALPN
    /// protocol list, comma-separated in ours. TUIC defaults to `h3`.
    #[serde(default)]
    pub alpn: String,
    /// `ech` in the original's server description — the ECH source
    /// parsed by `-[DLWServerECH initWithString:]` (`auto` / base64
    /// config list / lookup host / `[host+]resolver://…`).
    #[serde(default)]
    pub ech: String,
    /// `keepalive` in the original's server description — the QUIC
    /// keep-alive period in seconds (`< 5` falls back to 30).
    #[serde(default)]
    pub keepalive: u64,
    /// `upmbps` in the original's server description — the upload rate
    /// string Hysteria sends as `hysteria-cc-rx`'s sibling and uses for CC
    /// selection (`auto` or `<n>[b|k|m|g|p|t]`, run through
    /// `hy_conv_bandwidth`).
    #[serde(default)]
    pub upmbps: String,
    /// `downmbps` in the original's server description — the download rate
    /// string Hysteria2 sends as the `hysteria-cc-rx` auth header.
    #[serde(default)]
    pub downmbps: String,
    /// `ip` in the original's server description — the tunnel interface's own
    /// addresses, comma-separated (WireGuard `Address`, one v4 and/or v6).
    #[serde(default)]
    pub ip: String,
    /// `dns` in the original's server description — nameservers reachable
    /// through the tunnel (WireGuard `DNS`), comma-separated.
    #[serde(default)]
    pub dns: String,
    /// `mtu` in the original's server description — the tunnel link MTU;
    /// 0 leaves the transport default (WireGuard 1420).
    #[serde(default)]
    pub mtu: u16,
    /// `publicKey` in the original's server description — the WireGuard
    /// peer's base64 x25519 public key; on an `obfs=xhttp` node the
    /// decoded value (`rawPublicKey`) also gates the ALPN/httpVersion arms.
    #[serde(default, alias = "publicKey")]
    pub public_key: String,
    /// `privateKey` in the original's server description — our base64 x25519
    /// static private key.
    #[serde(default, alias = "privateKey")]
    pub private_key: String,
    /// `reserved` in the original's server description — either `0x…` reserved
    /// bytes stamped into bytes 1–3 of every WireGuard packet, or a 9-field
    /// AmneziaWG parameter string.
    #[serde(default)]
    pub reserved: String,
    /// `ota` in the original's server description — Mieru's
    /// `userHintIsMandatory`: stamp `SHA256(user ‖ nonce[0..16])[0..4]` into
    /// nonce[20..24].
    #[serde(default)]
    pub ota: bool,
    /// `hpkp` in the original's server description — two consumers read it
    /// raw: the SSH host-key pin (base64/hex fingerprint of the wire blob)
    /// and `pinSHA256`, the TLS certificate pin parsed as colon/dash hex
    /// (`server-cert-fingerprint-sha256`). Only checked at exactly 32 bytes.
    #[serde(default)]
    pub hpkp: String,
    /// `uuid` in the original's server description — the per-node identifier
    /// OpenConnect sends as `<device-id unique-id>` in config-auth bodies.
    #[serde(default)]
    pub uuid: String,
    /// `alterId` — a string property in the original (`parseSettings` reads
    /// it via `intValue`: `"0"`→AEAD, empty/unparseable→`0xFFFFFFFF`,
    /// else the legacy counter). Only the literal `"0"` arms AEAD — every
    /// other value, including absent, rides the legacy id chain.
    #[serde(default, alias = "alterId", deserialize_with = "de_stringish")]
    pub alter_id: String,
    /// `h2` in the original's server description — MASQUE's transport
    /// selector: unset rides HTTP/3 over QUIC, set rides HTTP/2 over TCP+TLS.
    /// `maybeSupportsHTTP2` also reads it as the lazy h2-upgrade flag.
    #[serde(default)]
    pub h2: bool,
    /// Set by `switch_to_http2` — the node was promoted after connect, so
    /// its TLS already negotiated WITHOUT `h2` ALPN (`alpns` is computed
    /// from the pre-switch server). `H2MuxSession` must not inject the
    /// `[h2, http/1.1]` default for it.
    #[serde(skip)]
    pub h2_switched: bool,
    /// `link` in the original's server description — MASQUE's CONNECT-IP
    /// request URI (`https://cloudflareaccess.com` when empty).
    #[serde(default)]
    pub link: String,
    /// `allowInsecure` in the original's server description — skips the
    /// peer public-key pin check (MASQUE) or certificate validation.
    #[serde(default, rename = "allowInsecure")]
    pub allow_insecure: bool,
    /// `tlsProfile` in the original's server description — the ClientHello
    /// impersonation profile name resolved by
    /// `-[GCDSSLSessionCache resolvedTLSProfileOpts:]`. Stored verbatim;
    /// `resolved_tls_profile()` applies the alias/default rules.
    #[serde(default, rename = "tlsProfile")]
    pub tls_profile: String,
    /// `title` in the original's server description — the display/policy
    /// name this node registers under (`parseProxyWithName:`'s name argument;
    /// empty string when absent).
    #[serde(default)]
    pub title: String,
    /// `chain` in the original's server description — the name of the proxy
    /// or policy group this node's traffic dials through. Resolution is
    /// `-[DLWServer parseChain:]`/`-[DLWRuleManager lookupMatchedPolicy:group:]`.
    #[serde(default)]
    pub chain: String,
    /// `mport` in the original's server description — the port-hopping
    /// spec `port-hopping` maps onto (e.g. `40000-50000`). Stored verbatim;
    /// the binary exposes no decoded consumer yet.
    #[serde(default)]
    pub mport: String,
    /// `encryption` in the original's server description — the VLESS
    /// encryption selector. `-[DLWServer needsTLSWrapBackend]`'s VLESS arm
    /// reads it: a non-empty value forces the TLS wrap even when `xtls`
    /// is set.
    #[serde(default)]
    pub encryption: String,
    /// `resolvePtrWithDomain:`'s rewrite of the connect host — the binary
    /// runs `finalHost` through the `[Host]` table inside
    /// `lookupHost:port:` on every connect, including chain hops. Stashed
    /// at load (the table is static) so `final_host()` keeps the raw
    /// value SNI and wrap-header consumers read.
    #[serde(skip)]
    pub ptr_host: Option<String>,
    /// The same `[Host]` rewrite applied to the raw `host` — the UDP
    /// relay's `finalHost` getter answers `last.host` (not `finalHost`)
    /// when `supportsPlugin` holds, and `lookupHost:port:` rewrites that.
    #[serde(skip)]
    pub ptr_raw_host: Option<String>,
    /// `DLWServer`'s `_fails` + `support` byte-4 0x10/0x20 marks — the
    /// `supportsFallback`/`setFails:` feedback state. Shared across
    /// clones so every flow that binds the same node row sees one
    /// streak, the way the singleton `DLWServer` object behaves.
    #[serde(skip)]
    pub feedback: Arc<Mutex<ServerFeedback>>,
}

/// `-[DLWServer supportsFallback]`'s mutable pair under `_lock`.
#[derive(Debug, Default)]
pub struct ServerFeedback {
    /// `_fails` — the failure streak, `setFails:0` on success.
    pub fails: u32,
    /// `support` byte 4 — bit 0x10 marks a granted absorb; 0x20 is the
    /// sibling mark the grant clears (`(mark & 0x30)` is the gate).
    pub mark: u8,
}

impl Server {
    /// `-[DLWServer supportsSelfTLS]` — whether this node's TLS session is
    /// lifted into a `DLWTLSBackend` when it terminates a chain. Cached in
    /// `support` bits 10–11 upstream; computed fresh here. True when:
    /// `tls` is set, `obfs` is `quic`/`wss`/`ssl`, or the type is one of
    /// HTTP2/HTTPS/SSocks5/Hysteria/Hysteria2/TUIC/Juicity/AnyTLS/
    /// OpenConnect/TrustTunnel/Trojan.
    pub fn supports_self_tls(&self) -> bool {
        if self.tls {
            return true;
        }
        if matches!(self.obfs.as_str(), "quic" | "wss" | "ssl") {
            return true;
        }
        matches!(
            self.kind.as_str(),
            "HTTP2"
                | "HTTPS"
                | "SSocks5"
                | "Hysteria"
                | "Hysteria2"
                | "TUIC"
                | "Juicity"
                | "AnyTLS"
                | "OpenConnect"
                | "TrustTunnel"
                | "Trojan"
        )
    }

    /// `-[DLWServer needsTLSWrapBackend]` — a chained exit node's TLS moves
    /// into the forward link's `DLWTLSBackend`. VLESS is special-cased:
    /// `tls && (!xtls || encryption non-empty)` — an `xtls` Vision node with
    /// no encryption keeps its own TLS machinery. Every other type defers
    /// to `supportsSelfTLS`.
    pub fn needs_tls_wrap(&self) -> bool {
        if self.kind == "VLESS" {
            self.tls && (self.xtls == 0 || !self.encryption.is_empty())
        } else {
            self.supports_self_tls()
        }
    }

    /// `-[DLWServer obfsHost]` — `obfsParameters.host` after `parseDictionary:`:
    /// a bare `obfs-param` string IS the host (sanitized); `"{}"`/empty produce
    /// nothing. A dict with `headers`/`options` keys takes the `host` key, then
    /// promotes `headers`' first `Host` (any case) when `host` is empty. A dict
    /// with neither key is legacy: the `Host` key (any case) carries the host.
    pub fn obfs_host(&self) -> String {
        let p = obfs_str_raw(&self.obfs_param);
        if p.is_empty() || p == "{}" {
            return String::new();
        }
        // `{...}` shape with a failed/non-dict JSON parse keeps host empty —
        // the bare-string arm only fires when the braces are absent.
        if p.starts_with('{') && p.ends_with('}') && self.obfs_dict().is_none() {
            return String::new();
        }
        let Some(d) = self.obfs_dict() else {
            return p;
        };
        if d.contains_key("headers") || d.contains_key("options") {
            let mut host = d.get("host").map(obfs_str).unwrap_or_default();
            if host.is_empty() {
                if let Some((_, v)) = d
                    .get("headers")
                    .and_then(|h| h.as_object())
                    .and_then(|h| h.iter().find(|(k, _)| k.eq_ignore_ascii_case("host")))
                {
                    host = obfs_str(v);
                }
            }
            return host;
        }
        d.iter()
            .find(|(k, _)| k.eq_ignore_ascii_case("host"))
            .map(|(_, v)| obfs_str(v))
            .unwrap_or_default()
    }

    /// The `obfs-param` JSON object — `parseDictionary:`'s input. `None` for
    /// empty/`"{}"`/non-JSON/bare-host strings.
    pub(crate) fn obfs_dict(&self) -> Option<serde_json::Map<String, serde_json::Value>> {
        let p = obfs_str_raw(&self.obfs_param);
        if p.is_empty() || p == "{}" || !(p.starts_with('{') && p.ends_with('}')) {
            return None;
        }
        serde_json::from_str::<serde_json::Value>(&p)
            .ok()?
            .as_object()
            .cloned()
    }

    /// `+[DLWServerObfsParameters treatsLegacyDictionaryAsHeadersForObfs:]` —
    /// a flat obfs dict lands in `headers` for the HTTP-family obfs names, in
    /// `options` for everything else.
    pub(crate) fn obfs_legacy_to_headers(&self) -> bool {
        matches!(
            self.obfs.as_str(),
            "http" | "ws" | "h1" | "wss" | "httpupgrade" | "xhttp" | "grpc" | "websocket"
        )
    }

    /// `obfsParameters.headers` — structured arm: `dict["headers"]` with every
    /// key/value sanitized, minus the first `Host` (any case) which promoted
    /// to `obfs_host`. Legacy arm on an HTTP-family obfs: every flat key
    /// stringified (the `Host` key already went to `obfs_host`). Any other
    /// shape leaves it empty.
    pub fn obfs_headers(&self) -> Vec<(String, String)> {
        let Some(d) = self.obfs_dict() else {
            return Vec::new();
        };
        if d.contains_key("headers") || d.contains_key("options") {
            let Some(h) = d.get("headers").and_then(|v| v.as_object()) else {
                return Vec::new();
            };
            let mut host_removed = false;
            return h
                .iter()
                .filter_map(|(k, v)| {
                    let k = obfs_str_raw(k);
                    let v = obfs_str(v);
                    if k.is_empty() || v.is_empty() {
                        return None;
                    }
                    if !host_removed && k.eq_ignore_ascii_case("host") {
                        host_removed = true;
                        return None;
                    }
                    Some((k, v))
                })
                .collect();
        }
        if !self.obfs_legacy_to_headers() {
            return Vec::new();
        }
        d.iter()
            .filter_map(|(k, v)| {
                let k = obfs_str_raw(k);
                if k.is_empty() || k.eq_ignore_ascii_case("host") {
                    return None;
                }
                let v = obfs_str(v);
                (!v.is_empty()).then(|| (k, v))
            })
            .collect()
    }

    /// `obfsParameters.options` — structured arm:
    /// `normalizedOptionsDictionary(dict["options"])` (non-null values pass
    /// verbatim). Legacy arm on a non-HTTP-family obfs: every flat key
    /// verbatim (the `Host` key went to `obfs_host`); on `xhttp`, a `""` key
    /// carrying a dict merges its normalized entries instead. HTTP-family
    /// legacy leaves options empty — the flat keys became `headers`.
    pub fn obfs_options(&self) -> serde_json::Map<String, serde_json::Value> {
        let Some(d) = self.obfs_dict() else {
            return serde_json::Map::new();
        };
        if d.contains_key("headers") || d.contains_key("options") {
            return d
                .get("options")
                .and_then(|v| v.as_object())
                .map(|o| {
                    o.iter()
                        .filter_map(|(k, v)| {
                            let k = obfs_str_raw(k);
                            (!k.is_empty() && !v.is_null()).then(|| (k, v.clone()))
                        })
                        .collect()
                })
                .unwrap_or_default();
        }
        let headers_arm = self.obfs_legacy_to_headers();
        let mut out = serde_json::Map::new();
        for (k, v) in &d {
            let k = obfs_str_raw(k);
            if k.is_empty() {
                if self.obfs == "xhttp" {
                    if let Some(inner) = v.as_object() {
                        out.extend(inner.iter().filter_map(|(k, v)| {
                            let k = obfs_str_raw(k);
                            (!k.is_empty() && !v.is_null()).then(|| (k, v.clone()))
                        }));
                    }
                }
            } else if !k.eq_ignore_ascii_case("host") && !headers_arm && !v.is_null() {
                out.insert(k, v.clone());
            }
        }
        out
    }

    /// `-[DLWServer fragment]` → `DLWServerFragment parseFragment:` — the
    /// parsed `fragment=` spec; `is_disabled` when absent, malformed, or
    /// `PacketsEnd == 0` (`initWithDict:` returning nil).
    pub fn fragment_cfg(&self) -> crate::fragment::FragCfg {
        // `-[DLWServer parseFragment]` — gated on `maybeSupportTLS`, and the
        // spec rides `reserved` (the field WireGuard borrows for reserved
        // bytes; disjoint grammar since WG never arms TLS). `self.fragment`
        // stays an ingest alias for configs that spell it `fragment=`.
        if !self.maybe_supports_tls() {
            return crate::fragment::FragCfg::default();
        }
        let spec = if self.reserved.is_empty() {
            &self.fragment
        } else {
            &self.reserved
        };
        crate::fragment::parse_fragment(spec)
    }

    /// `-[DLWServer finalHost]` — `pluginParam["address"]` wins when it is
    /// a non-empty *string* (`length` on a non-NSString reads 0, so numbers
    /// fall through); otherwise the node's own host.
    pub fn final_host(&self) -> String {
        match self.plugin_param_raw("address") {
            Some(serde_json::Value::String(s)) if !s.is_empty() => s,
            _ => self.host.clone(),
        }
    }

    /// The host a socket connect hands to `lookupHost:port:` — `finalHost`
    /// after `-[DLWRuleManager resolvePtrWithDomain:]`'s `[Host]`-table
    /// rewrite. Populated per configured node at startup; `None` dials
    /// `finalHost` verbatim.
    pub fn dial_host(&self) -> String {
        self.ptr_host.clone().unwrap_or_else(|| self.final_host())
    }

    /// `raw_host` variant of `dial_host` — the UDP relay's `finalHost`
    /// reads `last.host` under `supportsPlugin`, and `lookupHost:port:`
    /// rewrites that string the same way.
    pub fn raw_dial_host(&self) -> String {
        self.ptr_raw_host
            .clone()
            .unwrap_or_else(|| self.host.clone())
    }

    /// `-[DLWServer parsePort]` — the range list `finalPort` draws from:
    /// `pluginParam["port"]` when non-empty, else the stored port (whose
    /// NSString form is already int-truncated — `parseProxy` NSNumbers it
    /// on the `server=` path). Comma items are `a` → `(a,a)` or `a-b` →
    /// `(a,b)`, each side `intValue`-parsed and kept only when `0 < v <
    /// 0x10000`; invalid items are dropped from the count.
    pub fn port_ranges(&self) -> Vec<(u16, u16)> {
        let spec = match self.plugin_param_raw("port") {
            Some(serde_json::Value::String(p)) if !p.is_empty() => p,
            _ => self.port.to_string(),
        };
        spec.split(',')
            .filter_map(|item| match item.split_once('-') {
                None => {
                    let v = ns_int_value(item);
                    (v > 0 && v < 0x10000).then_some((v as u16, v as u16))
                }
                Some((a, b)) => {
                    let (a, b) = (ns_int_value(a), ns_int_value(b));
                    (a > 0 && a < 0x10000 && b > 0 && b < 0x10000).then_some((a as u16, b as u16))
                }
            })
            .collect()
    }

    /// `-[DLWServer finalPort]` — `arc4random_uniform` over the parsed
    /// ranges then within `[min,max]` (reversed bounds pick the same span);
    /// an empty list dials port 0 exactly like the binary's zeroed `v6`.
    pub fn final_port(&self) -> u16 {
        pick_port(&self.port_ranges())
    }

    /// `finalHost`/`finalPort` packed for a backend that keeps its own
    /// connect target — the host resolves once while the port re-picks
    /// inside the parsed ranges on every dial.
    pub fn dial_addr(&self) -> DialAddr {
        DialAddr {
            host: self.dial_host(),
            ranges: self.port_ranges(),
        }
    }

    /// `-[DLWServer hasMultiPort]` (0x100067dbc) — the parsed range list
    /// can yield more than one port: >1 entry, or one entry with
    /// `max > min`. Upstream it arms the Hysteria/TUIC hop timers and
    /// `DLWMuxSession nextAddress`'s per-channel repick.
    pub fn has_multi_port(&self) -> bool {
        let r = self.port_ranges();
        r.len() > 1 || r.first().map(|(min, max)| max > min).unwrap_or(false)
    }

    /// `-[DLWServer pinSHA256]` → `-[NSString hexToPinSHA256Data]`: `hpkp`
    /// parsed as colon/dash-separated hex, valid only at exactly 32 bytes —
    /// `GCDAsyncSocketSSLPinSHA256`. The same `hpkp` ivar also feeds the SSH
    /// host-key check, which wants a different encoding — both read it raw.
    pub fn pin_sha256(&self) -> Option<[u8; 32]> {
        crate::tls::parse_pin_sha256(&self.hpkp)
    }

    /// `-[DLWServer supportsCert]` — only HTTPS/HTTP2/SSocks5/Trojan/AnyTLS
    /// may present a client certificate.
    pub fn supports_cert(&self) -> bool {
        matches!(
            self.kind.as_str(),
            "HTTPS" | "HTTP2" | "SSocks5" | "Trojan" | "AnyTLS"
        )
    }

    /// `-[DLWServer certs]` → `kCFStreamSSLCertificates`: `cert` parsed via
    /// `DLWCert` (`password:base64-PFX` inline or `Certs/<name>.cert` under
    /// the working dir). Empty spec, unsupported type, or a parse failure
    /// means the socket sends no client certificate — never an error.
    pub fn client_auth(&self) -> Option<crate::tls::ClientAuth> {
        if self.cert.is_empty() || !self.supports_cert() {
            return None;
        }
        crate::tls::client_auth_from_spec(&self.cert, std::path::Path::new(""))
    }

    /// `-[DLWServer tlsPeerWithAllowInsecure:]` — the SNI the TLS stage
    /// uses, plus the effective `allowInsecure` (a quic/tls-route plugin's
    /// `allowInsecure` overrides the server flag). Precedence:
    /// `peer` (our `sni`), then per-type `obfsHost` (Trojan always;
    /// Vmess/VLESS unless `obfs` is `h2`/`mkcp`; Brook only for `wss`;
    /// Shadowsocks unless a quic/tls plugin route supplies its own peer),
    /// then `pluginParam.peer|host|address`, then `host`.
    pub fn tls_peer(&self) -> (String, bool) {
        let insecure = self.allow_insecure;
        if !self.sni.is_empty() {
            return (self.sni.clone(), insecure);
        }
        let kind = self.kind.as_str();
        let obfs_host = self.obfs_host();
        let or_host = |h: String| {
            if h.is_empty() {
                self.host.clone()
            } else {
                h
            }
        };
        match kind {
            "Trojan" => return (or_host(obfs_host), insecure),
            "Vmess" | "VLESS" => {
                // The binary's `obfs` check sits ahead of the plugin arm for
                // these types: `h2`/`mkcp` keep an empty peer → `host`.
                return if matches!(self.obfs.as_str(), "h2" | "mkcp") {
                    (self.host.clone(), insecure)
                } else {
                    (or_host(obfs_host), insecure)
                };
            }
            "Brook" if self.obfs == "wss" => return (or_host(obfs_host), insecure),
            _ => {}
        }
        let plugin_route = self.plugin_param_get("mode").is_some_and(|v| v == "quic")
            || self.plugin_param_get("route").is_some_and(|v| v == "tls");
        if plugin_route {
            let peer = ["peer", "host", "address"]
                .iter()
                .find_map(|k| self.plugin_param_get(k).filter(|s| !s.is_empty()))
                .unwrap_or_default();
            // `*a3 = [pluginParam[@"allowInsecure"] boolValue]` — the write is
            // unconditional upstream: an absent key yields NO, not the
            // server's own allowInsecure.
            let insecure = self
                .plugin_param_raw("allowInsecure")
                .map(|v| boolish(&v))
                .unwrap_or(false);
            return (
                if peer.is_empty() && kind == "Shadowsocks" {
                    or_host(obfs_host)
                } else {
                    or_host(peer)
                },
                insecure,
            );
        }
        if kind == "Shadowsocks" {
            return (or_host(obfs_host), insecure);
        }
        (self.host.clone(), insecure)
    }

    /// `plugin=shadow-tls` — `-[DLWConfigReader parseProxyWithName:value:]`
    /// builds `pluginParam = {version, host, password}` from the
    /// `shadow-tls-*` keys. The mimic peer and the insecure flag depend on
    /// `supportsSelfTLS` (`_backendTlsSettings` @ 0x1000ae0f0):
    ///
    /// - self-TLS backend → `tlsSettingsWithPeer:…plugin:NO` —
    ///   `ShadowTLSPeerName = pluginParam.host || "www.apple.com"` and the
    ///   socket's `allowInsecure` is the server's own flag. The backend TLS
    ///   session still runs inside the mimic one (`config & 0x80` selects
    ///   `kCFStreamSSLPeerName` on the second arming) — TLS-in-TLS.
    /// - other backend → `_backendPluginTlsSettings` (`plugin:YES`) —
    ///   `pluginTLSPeerWithAllowInsecure:` resolves `peer`, then `host`
    ///   (Brook-wss uses `obfsHost || host`; Vmess/VLESS h2|grpc treat a
    ///   `www.example.com` host as empty and fall to `address || host`),
    ///   then `pluginParam.address`, then `host`; `allowInsecure` comes
    ///   from `pluginParam.allowInsecure` only — nil.boolValue == 0.
    pub fn shadow_tls_cfg(&self) -> Option<crate::shadowtls::ShadowTlsCfg> {
        if self.plugin != "shadow-tls" {
            return None;
        }
        let password = self.plugin_param_get("password").unwrap_or_default();
        let version = self
            .plugin_param_get("version")
            .and_then(|v| v.parse::<u8>().ok())
            .unwrap_or(2);
        let (peer, allow_insecure) = if self.supports_self_tls() {
            (
                self.plugin_param_get("host")
                    .filter(|s| !s.is_empty())
                    .unwrap_or_else(|| "www.apple.com".to_string()),
                self.allow_insecure,
            )
        } else {
            let (peer, insecure) = self.plugin_tls_peer();
            return Some(crate::shadowtls::ShadowTlsCfg {
                version,
                peer,
                password,
                allow_insecure: insecure,
                // `ssl_startTLS` applies `GCDAsyncSocketSSLALPNProtocols`
                // (= `alpns` post-arms) onto the context before the mimic
                // handshake; `ShadowTLSALPNProtocols` is a dead key.
                alpn: self.h2_session_alpn(false),
            });
        };
        Some(crate::shadowtls::ShadowTlsCfg {
            version,
            peer,
            password,
            allow_insecure,
            alpn: self.h2_session_alpn(false),
        })
    }

    /// `pluginTLSPeerWithAllowInsecure:` (0x100062854) — resolves
    /// `peer`, then `host` (Brook-wss uses `obfsHost || host`;
    /// Vmess/VLESS h2|grpc treat a `www.example.com` host as empty and
    /// fall to `address || host`), then `pluginParam.address`, then
    /// `host`; `allowInsecure` comes from `pluginParam.allowInsecure`
    /// only — nil.boolValue == 0.
    pub fn plugin_tls_peer(&self) -> (String, bool) {
        let host = self
            .plugin_param_get("host")
            .filter(|s| !s.is_empty())
            .map(|h| {
                let vmess_h2 = matches!(self.kind.as_str(), "Vmess" | "VLESS")
                    && matches!(self.obfs.as_str(), "h2" | "grpc");
                if (self.kind == "Brook" && self.obfs == "wss")
                    || (vmess_h2 && h == "www.example.com")
                {
                    // `pluginTLSPeer`'s per-type fallbacks — Brook-wss
                    // prefers `obfsHost`; h2/grpc vmess treat the
                    // sentinel host as unset.
                    if vmess_h2 {
                        self.plugin_param_get("address")
                            .filter(|s| !s.is_empty())
                            .unwrap_or_else(|| self.host.clone())
                    } else {
                        let oh = self.obfs_host();
                        if oh.is_empty() {
                            h
                        } else {
                            oh
                        }
                    }
                } else {
                    h
                }
            });
        let peer = self
            .plugin_param_get("peer")
            .filter(|s| !s.is_empty())
            .or(host)
            .or_else(|| self.plugin_param_get("address").filter(|s| !s.is_empty()))
            .unwrap_or_else(|| self.host.clone());
        let insecure = self
            .plugin_param_raw("allowInsecure")
            .map(|v| boolish(&v))
            .unwrap_or(false);
        (peer, insecure)
    }

    /// `supportsPluginForward`'s socket-level wrap — when the plugin is
    /// `shadow-tls` the fresh node socket runs the mimic handshake before
    /// any backend bytes move; otherwise the socket passes through boxed.
    /// A `version` outside {"2","3"} leaves `GCDAsyncSocketShadowTLSVersion`
    /// unset upstream — the parser never installs and the socket runs a
    /// plain TLS handshake to the mimic peer instead.
    pub fn shadow_tls_over(&self, tcp: std::net::TcpStream) -> io::Result<Box<dyn Stream>> {
        match self.shadow_tls_cfg() {
            Some(cfg) if cfg.version == 2 || cfg.version == 3 => {
                Ok(Box::new(crate::shadowtls::connect(tcp, &cfg)?))
            }
            Some(cfg) => Ok(Box::new(crate::tls::connect_over_resolved(
                Box::new(crate::io_util::TcpStreamBox::new(tcp)),
                &cfg.peer,
                &cfg.peer,
                std::sync::Arc::new(crate::tls::public_roots()),
                &cfg.alpn,
                cfg.allow_insecure,
                &crate::fragment::FragCfg::default(),
                None,
                None,
            )?)),
            None => Ok(Box::new(crate::io_util::TcpStreamBox::new(tcp))),
        }
    }
}

impl Default for Server {
    fn default() -> Self {
        Server {
            kind: "direct".into(),
            host: String::new(),
            port: 0,
            password: String::new(),
            method: String::new(),
            forward: false,
            tls: false,
            sni: String::new(),
            cert: String::new(),
            version: 0,
            obfs: String::new(),
            mode: String::new(),
            udp: 0,
            user: String::new(),
            padding: false,
            mux: false,
            xtls: 0,
            tfo: 0,
            fragment: String::new(),
            plugin: String::new(),
            plugin_param: String::new(),
            path: String::new(),
            peer: String::new(),
            random_hosts: Vec::new(),
            obfs_param: String::new(),
            uot: 0,
            proto: String::new(),
            proto_param: String::new(),
            alpn: String::new(),
            ech: String::new(),
            keepalive: 0,
            upmbps: String::new(),
            downmbps: String::new(),
            ip: String::new(),
            dns: String::new(),
            mtu: 0,
            public_key: String::new(),
            private_key: String::new(),
            reserved: String::new(),
            ota: false,
            hpkp: String::new(),
            uuid: String::new(),
            alter_id: String::new(),
            h2: false,
            h2_switched: false,
            link: String::new(),
            allow_insecure: false,
            tls_profile: String::new(),
            title: String::new(),
            chain: String::new(),
            mport: String::new(),
            encryption: String::new(),
            ptr_host: None,
            ptr_raw_host: None,
            feedback: Arc::new(Mutex::new(ServerFeedback::default())),
        }
    }
}

/// Which socket `-[DLWChainSocket setServer:]` (0x100082f58) selects for a
/// connection, in the binary's exact precedence: L3 tunnel, Sudoku-datagram
/// carve-out, single QUIC stream, generic mux, else plain TCP.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SocketKind {
    /// type 0 — one TCP connection per stream.
    Plain,
    /// type 2 — `DLWMuxSocket`; a session from `mux_session_kind` carries
    /// every stream. Datagram Snell is excluded by the binary itself.
    Mux,
    /// type 3 — the L3 tunnel adapters (WireGuard/OpenConnect/MASQUE/
    /// Tailscale).
    L3,
    /// type 4 — `DLWQuicSocket`: one QUIC connection per socket.
    SingleQuic,
}

/// The `-[DLWServer sessionClass]` dispatch (0x1000bb1e8) — which
/// `DLWMuxSession` dialect a mux socket creates. Each arm is an early return
/// in the binary, so the order below is the precedence order.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum MuxSessionKind {
    Http2,
    Kcp,
    Cloak,
    Gost,
    Hysteria,
    Http3,
    Tuic,
    Mieru,
    Ssh,
    AnyTls,
    Sudoku,
    Snell,
    TrustTunnel,
    TrustTunnel3,
    Xhttp,
    /// `DLWV2raySession` — mux.cool, the default for every unmatched type.
    V2ray,
}

impl Server {
    /// `-[DLWServer supportsL3]` (0x100065670) — types whose backend owns a
    /// virtual interface rather than streams.
    pub fn supports_l3(&self) -> bool {
        matches!(
            self.kind.as_str(),
            "WireGuard" | "OpenConnect" | "MASQUE" | "Tailscale"
        )
    }

    /// `-[DLWServer supportsXudp]` (0x100065594) — `udp=3` XUDP, VLESS/Vmess
    /// only.
    pub fn supports_xudp(&self) -> bool {
        self.udp == 3 && matches!(self.kind.as_str(), "VLESS" | "Vmess")
    }

    /// `-[DLWServer supportsTFO]` (0x100068cfc) — the `tfo` flag only
    /// counts when the node is literally `plugin=none`; otherwise
    /// `pluginParam["tfo"].boolValue` answers (absent → NO).
    pub fn supports_tfo(&self) -> bool {
        if self.tfo != 0 && self.plugin == "none" {
            return true;
        }
        self.plugin_param_raw("tfo")
            .map(|v| boolish(&v))
            .unwrap_or(false)
    }

    /// `-[DLWChainSocket setServer:]`'s tail — `setFastOpenEnabled:` runs
    /// only when `!supportsPluginForward`, so a `plugin=shadow-tls` node
    /// never arms TCP Fast Open even when `pluginParam.tfo` is set. This
    /// is the socket-level value; Hysteria's session reads `supportsTFO`
    /// ungated (`flags & 0x200`).
    pub fn socket_fast_open(&self) -> bool {
        self.plugin != "shadow-tls" && self.supports_tfo()
    }

    /// `-[DLWServer fails]` — the failure-streak counter.
    pub fn fails(&self) -> u32 {
        self.feedback.lock().unwrap().fails
    }

    /// `-[DLWServer setFails:]` — `0` on every success arm
    /// (`PolicyFeedback success`, handshake-complete, connect/read
    /// callbacks); `+1` on a probe miss.
    pub fn set_fails(&self, n: u32) {
        self.feedback.lock().unwrap().fails = n;
    }

    /// `-[DLWServer supportsFallback]` (0x10006551c): under `_lock`,
    /// `ok = (mark & 0x30)==0 || fails==0`; a granted absorb writes
    /// `mark = (mark & 0xCF) | 0x10` and `fails` increments either way.
    /// Net effect: the first failure after a success is always absorbed
    /// (log-only in `PolicyFeedback fallback`); a second failure in the
    /// same streak falls through to the group-rotation arm.
    pub fn supports_fallback(&self) -> bool {
        let mut fb = self.feedback.lock().unwrap();
        let ok = (fb.mark & 0x30) == 0 || fb.fails == 0;
        if ok {
            fb.mark = (fb.mark & 0xCF) | 0x10;
        }
        fb.fails += 1;
        ok
    }

    /// `-[DLWServer supportsUdpOnly]` (0x100065f08) — datagram-only
    /// transports: kcptun plugin, `obfs=quic`, v2ray-plugin `mode=quic`,
    /// or a native-QUIC/UDP type. (No in-binary callers — kept for parity;
    /// cached in `support` bits 26–27 upstream.)
    pub fn supports_udp_only(&self) -> bool {
        if self.plugin == "kcptun" || self.obfs == "quic" {
            return true;
        }
        if self.plugin == "v2ray-plugin"
            && self
                .plugin_param_raw("mode")
                .map(|v| v == "quic")
                .unwrap_or(false)
        {
            return true;
        }
        let k = self.kind.as_str();
        k.starts_with("Hysteria") || k == "TUIC" || k == "Juicity" || k == "WireGuard"
    }

    /// `-[DLWServer supportsDatagram]` (0x100066168) — the native-datagram
    /// types; upstream it picks `doReadDatagram:` over `doReadData:` inside
    /// `DLWMuxSocket`'s read pump. Here sessions are protocol-framed, so
    /// the read shape is inherent — kept for parity.
    pub fn supports_datagram(&self) -> bool {
        let k = self.kind.as_str();
        k.starts_with("Hysteria") || matches!(k, "TUIC" | "Mieru" | "Juicity" | "WireGuard")
    }

    /// `-[DLWServer supportsIPOnly]` (0x100065774) — `type == "TrustTunnel"`.
    /// The relay connect resolves `finalHost` to an IP first when this holds
    /// and the host doesn't already look like an IP literal.
    pub fn supports_ip_only(&self) -> bool {
        self.kind == "TrustTunnel"
    }

    /// `-[DLWServer maybeSupportTLS]` (0x100067df8) — `supportsBackendTLS`
    /// (self-TLS or pluginTLS) OR `pluginParam["tls"].boolValue` — the
    /// `fragment`/`GCDSSLFragment` gate among others. Cached in `support`
    /// bits 6–7 upstream.
    pub fn maybe_supports_tls(&self) -> bool {
        self.supports_self_tls()
            || self.supports_plugin_tls()
            || self
                .plugin_param_raw("tls")
                .map(|v| boolish(&v))
                .unwrap_or(false)
    }

    /// `-[DLWServer supportsHTTP2]` (0x10006854c) — type HTTP2, a plugin
    /// `mode` of http2/grpc, or obfs h2/grpc.
    pub fn supports_http2(&self) -> bool {
        self.kind == "HTTP2"
            || matches!(
                self.plugin_param_get("mode").as_deref(),
                Some("http2") | Some("grpc")
            )
            || matches!(self.obfs.as_str(), "h2" | "grpc")
    }

    /// `-[DLWServer maybeSupportsHTTP2]` (0x100068758) — the `h2` upgrade
    /// flag: set, not already HTTP2, a non-ws obfs, backend TLS armed, and
    /// no websocket-plugin route → `switchToHTTP2` promotes the node to
    /// `obfs=h2` on the connected socket (`socketDidConnectOrSecure`).
    pub fn maybe_supports_http2(&self) -> bool {
        if self.supports_http2() || !self.h2 {
            return false;
        }
        if matches!(self.obfs.as_str(), "websocket" | "ws" | "wss") {
            return false;
        }
        (self.supports_self_tls() || self.supports_plugin_tls())
            && self.supports_websocket_tls().is_none()
    }

    /// `-[DLWServer switchToHTTP2]` (0x1000688b4) — the mutation:
    /// `obfs = "h2"` plus `support` bits `0x8002` (the armed markers);
    /// here the predicates recompute from `obfs`, so the flag and the
    /// `h2_switched` marker carry the equivalent state.
    pub fn switch_to_http2(&mut self) {
        self.obfs = "h2".into();
        self.h2_switched = true;
    }

    /// `-[DLWBackend canSwitchToHTTP2]` — the generic socket-layer hook the
    /// binary fires from every `tcpSocket:didConnectToHost:` arm
    /// (`DLWTcpRelaySocket`, `DLWTcpStream`, `DLWProxyStream`,
    /// `DLWChainTransport`): `maybeSupportsHTTP2`, then `switchToHTTP2` and
    /// the backend re-connects on the promoted node. Build-time equivalent:
    /// returns the promoted clone (sticky `obfs=h2` + switched marker) or
    /// `None` when the predicate does not hold.
    pub fn promote_http2(&self) -> Option<Server> {
        if !self.maybe_supports_http2() {
            return None;
        }
        let mut promoted = self.clone();
        promoted.switch_to_http2();
        Some(promoted)
    }

    /// `-[DLWServer supportsPluginMux]` (0x100065b6c): kcptun and cloak
    /// always; gost when `route` starts with `m` or is `quic`; v2ray-plugin
    /// when `mux` is absent entirely, or set truthy, or `mode=quic`.
    pub fn supports_plugin_mux(&self) -> bool {
        match self.plugin.as_str() {
            "kcptun" | "cloak" => true,
            "gost" => match self.plugin_param_get("route") {
                Some(r) => r.starts_with('m') || r == "quic",
                None => false,
            },
            "v2ray-plugin" => match self.plugin_param_raw("mux") {
                None => true,
                Some(v) => boolish(&v) || self.plugin_param_get("mode").as_deref() == Some("quic"),
            },
            _ => false,
        }
    }

    /// `-[DLWServer supportsWebsocketTLS:]` (0x100067354) — `Some(tls)` means
    /// the built backend gets the `websocketChainWithBackend:usingTLS:`
    /// wrap: TCP → (TLS when `tls`) → plugin-mode WS → the backend.
    ///
    /// `plugin=gost` fires on `route=ws`/`wss` (the non-mux routes — the `m*`
    /// routes take `DLWGostSession` instead). `v2ray-plugin` fires only for
    /// `mode=websocket` with a present-but-falsy `mux` (absent/truthy goes
    /// to the mux session); the `tls` flag comes from `pluginParam.tls`.
    pub fn supports_websocket_tls(&self) -> Option<bool> {
        match self.plugin.as_str() {
            "gost" => match self.plugin_param_get("route").as_deref() {
                Some("wss") => Some(true),
                Some("ws") => Some(false),
                _ => None,
            },
            "v2ray-plugin" => {
                if self.plugin_param_get("mode").as_deref() != Some("websocket") {
                    return None;
                }
                match self.plugin_param_raw("mux") {
                    Some(v) if !boolish(&v) => Some(
                        self.plugin_param_raw("tls")
                            .map(|v| boolish(&v))
                            .unwrap_or(false),
                    ),
                    _ => None,
                }
            }
            _ => None,
        }
    }

    /// `-[DLWServer supportsPluginTLS]` (0x100067ee0) — cached in `support`
    /// bits 8–9 upstream. YES when `plugin=shadow-tls`, or `pluginParam`
    /// exists with `mode=quic` or `route=tls`/`wss`. On a plain socket it
    /// makes `backendTlsSettings` non-nil, so the exit connection arms TLS
    /// with the plugin peer.
    pub fn supports_plugin_tls(&self) -> bool {
        if self.plugin == "shadow-tls" {
            return true;
        }
        // `pluginParam == nil` → NO: the dictionary itself must exist.
        let has_param = !self.plugin_param.is_empty()
            && serde_json::from_str::<serde_json::Value>(&self.plugin_param)
                .ok()
                .is_some_and(|v| v.is_object());
        if !has_param {
            return false;
        }
        self.plugin_param_get("mode").is_some_and(|v| v == "quic")
            || self
                .plugin_param_get("route")
                .is_some_and(|v| v == "tls" || v == "wss")
    }

    /// `-[DLWServer supportsBackendTLS]` (0x100067ea8) —
    /// `supportsSelfTLS || supportsPluginTLS`. The promotion gate
    /// (`maybeSupportsHTTP2`) and most backends' `backendTlsSettings`
    /// arm on it.
    pub fn supports_backend_tls(&self) -> bool {
        self.supports_self_tls() || self.supports_plugin_tls()
    }

    /// `tlsSettingsWithPeer:`'s ALPN arm (0x1000ae764) evaluated for an
    /// HTTP2-session socket. `pre_switch` selects the `!supportsHTTP2`
    /// arm — the handshake that ran while the node still answered
    /// non-h2 (the socket `switchToHTTP2` re-parented, or a
    /// promotion-pending leg's wrap): the `alpns` accessor result passes
    /// verbatim, empty → none. On a post-switch or configured-h2
    /// handshake the accessor result wins only when it already carries
    /// `h2` (`containsObject:`); otherwise the binary forces
    /// `[h2, http/1.1]`. The `obfs=xhttp` arm is the XHTTP sockets' own
    /// path and does not reach this helper.
    pub fn h2_session_alpn(&self, pre_switch: bool) -> Vec<Vec<u8>> {
        let cfg = self.alpns();
        if pre_switch || !self.supports_http2() {
            return cfg;
        }
        if cfg.iter().any(|a| a.as_slice() == b"h2") {
            cfg
        } else {
            vec![b"h2".to_vec(), b"http/1.1".to_vec()]
        }
    }

    /// `-[DLWServer alpns]` (0x100061fe4) — the raw accessor:
    /// `obfs=websocket` on VLESS/Vmess/Trojan → `[http/1.1]`; a configured
    /// `alpn=` splits on `[, \t\n\r]` (`dlw_componentsSeparatedByCharactersInSet`
    /// drops empty runs) with an all-empty parse still defaulting a
    /// TrustTunnel node to `[h2, http/1.1]`; an unset `alpn=` on
    /// TrustTunnel/`obfs=xhttp` → `[h2, http/1.1]`; else empty. The h2
    /// override on top of this is `h2_session_alpn`.
    pub fn alpns(&self) -> Vec<Vec<u8>> {
        if self.obfs == "websocket" && matches!(self.kind.as_str(), "VLESS" | "Vmess" | "Trojan") {
            return vec![b"http/1.1".to_vec()];
        }
        if !self.alpn.is_empty() {
            let v: Vec<Vec<u8>> = self
                .alpn
                .split([',', ' ', '\t', '\n', '\r'])
                .filter(|s| !s.is_empty())
                .map(|s| s.as_bytes().to_vec())
                .collect();
            return if v.is_empty() && self.kind == "TrustTunnel" {
                vec![b"h2".to_vec(), b"http/1.1".to_vec()]
            } else {
                v
            };
        }
        if self.kind == "TrustTunnel" || self.obfs == "xhttp" {
            return vec![b"h2".to_vec(), b"http/1.1".to_vec()];
        }
        Vec::new()
    }

    /// The leg socket's TLS arm for this node as a chain leg —
    /// `maybeStartTLS`/`startTLSIfNeeded` ask the leg backend's
    /// `backendTlsSettings`, whose gate is per-class:
    ///
    ///   - `DLWSSBackend`: `flags&0x80` (`obfs` `ssl`/`wss`) or
    ///     `supportsBackendTLS`.
    ///   - SSR/Snell/Socks5/HTTP/Gost/GFWPress: `supportsBackendTLS`.
    ///   - `DLWVmessBackend`: `flags&0x1000` — `tls && !mux`, except the
    ///     `obfs=h2|grpc` arm clears it at connect; a `h2_switched`
    ///     node set the bit on its pre-switch server (`obfs` wasn't
    ///     `h2` yet).
    ///   - `DLWTrojanBackend`: `!mux` — near-unconditional.
    ///   - `DLWBrookBackend`: `flags&2` — `obfs=wss` only.
    ///
    /// A `needsTLSWrapBackend && supportsPluginMux` node is wrapped in
    /// a `DLWTLSBackend`; `DLWChainBackend backendTlsSettings` defers to
    /// that forward which lacks the selector → the leg socket arms
    /// nothing (the wrap speaks TLS on the inner stream itself).
    pub fn chain_leg_tls(&self) -> bool {
        if self.needs_tls_wrap() && self.supports_plugin_mux() {
            return false;
        }
        match self.kind.as_str() {
            "Vmess" | "VLESS" => {
                self.tls
                    && !self.mux
                    && (self.h2_switched || !matches!(self.obfs.as_str(), "h2" | "grpc"))
            }
            "Trojan" => !self.mux,
            "Brook" => self.obfs == "wss",
            "Shadowsocks" => {
                matches!(self.obfs.as_str(), "ssl" | "wss") || self.supports_backend_tls()
            }
            _ => self.supports_backend_tls(),
        }
    }

    /// `-[DLWServer serverECH]` → `parseServerECH` +
    /// `-[DLWServerECH initWithString:]` — parses the `ech` server
    /// field into the binary's mode model:
    ///
    ///   - empty → mode 0.
    ///   - `auto` (case-insensitive) → mode 1 (`supportsECH` — the TLS
    ///     ECH config comes from the HTTPS RR of the TLS peer host).
    ///   - `<host>.<tld>` (contains `.`, no `://`) → mode 3 remote —
    ///     `lookupHost = lowercase(raw)`, `resolver = ""`,
    ///     `cacheKey = "ech::<host>"`.
    ///   - `[host+]<scheme>://…` → mode 3 remote with an explicit
    ///     resolver URL; `scheme` must be in the binary's whitelist
    ///     `{https,tls,dot,udp,doq,h2,h3}`. Without a `host+` prefix the
    ///     object is `needsHost` — `parseServerECH` fills `lookupHost`
    ///     from the TLS peer (`pluginTLSPeer` when the plugin supplies
    ///     TLS, else `tlsPeer`), lowercased; a non-empty fill flips the
    ///     mode to 3 and stamps `cacheKey = "ech:<resolver>:<host>"`.
    ///     An empty `host+` prefix leaves mode 0.
    ///   - otherwise `dataWithBase64String:` — success → mode 2 with
    ///     `staticConfig` bytes; failure → mode 0.
    ///
    /// Mode 2 is additionally gated at the `rawECH` read site by
    /// `ech.length >= 0x46`; mode 3 at `supportsRemoteECH` by
    /// `ech.length >= 3`. The mode-1/mode-3 lookup consumes the DNS
    /// context's cached HTTPS-RR `ech` and stamps
    /// `GCDAsyncSocketSSLECHConfig/TTL/LookupKey`; actually feeding the
    /// config to the TLS client is pending an ECH-capable stack.
    pub fn server_ech(&self) -> ServerEch {
        ServerEch::parse(self)
    }

    /// `-[DLWServer supportsECH]` — `serverECH.mode == 1`.
    pub fn supports_ech(&self) -> bool {
        self.server_ech().mode == 1
    }

    /// `-[DLWServer supportsRemoteECH]` — `ech.length >= 3 &&
    /// serverECH.mode == 3`.
    pub fn supports_remote_ech(&self) -> bool {
        self.ech.len() >= 3 && self.server_ech().mode == 3
    }

    /// `-[DLWServer rawECH]` — `ech.length >= 0x46 && mode == 2` → the
    /// base64-decoded ECHConfigList bytes.
    pub fn raw_ech(&self) -> Option<Vec<u8>> {
        if self.ech.len() < 0x46 {
            return None;
        }
        let e = self.server_ech();
        (e.mode == 2).then_some(e.static_config).flatten()
    }

    /// `-[DLWServer supportsUdp]` (0x1000669cc) — the UDP-capable type
    /// table: SS/SSR/Vmess/VLESS/Socks5/SSocks5/Brook/Trojan/AnyTLS/
    /// Sudoku/TUIC/Mieru/Juicity/WireGuard/OpenConnect/TrustTunnel/
    /// MASQUE/SSH/Relay, `Hysteria*` by prefix, and Snell only when
    /// `proto.intValue > 2`.
    pub fn supports_udp(&self) -> bool {
        match self.kind.as_str() {
            "Shadowsocks" | "ShadowsocksR" | "Vmess" | "VLESS" | "Socks5" | "SSocks5" | "Brook"
            | "Trojan" | "AnyTLS" | "Sudoku" | "TUIC" | "Mieru" | "Juicity" | "WireGuard"
            | "OpenConnect" | "TrustTunnel" | "MASQUE" | "SSH" | "Relay" => true,
            "Snell" => ns_int_value(&self.proto) > 2,
            k => k.starts_with("Hysteria"),
        }
    }

    /// `-[DLWServer initWithDictionary]`'s `udp` default — when the key is
    /// absent entirely (`v20 == nil`) the flag is set to 1 for a
    /// `supportsUdp` type; a present `udp=0`/`false` stays off. Parsers
    /// report whether the key was spelled at all.
    pub fn apply_udp_default(&mut self, udp_seen: bool) {
        if !udp_seen && self.supports_udp() {
            self.udp = 1;
        }
    }

    /// `-[DLWServer supportsOverUdp]` (0x1000667f0) — the hop carries UDP
    /// as native datagrams: Shadowsocks/ShadowsocksR always, Brook only
    /// while its `obfs` does **not** start with `ws` (`hasPrefix:@"ws"` —
    /// a websocket-carried Brook has no native-UDP socket to relay over).
    pub fn supports_over_udp(&self) -> bool {
        matches!(self.kind.as_str(), "Shadowsocks" | "ShadowsocksR")
            || (self.kind == "Brook" && !self.obfs.starts_with("ws"))
    }

    /// `-[DLWServer supportsPlugin]` (0x1000671e8) — the transport-plugin
    /// membership list, cached in `support` bits 4–5 upstream.
    pub fn supports_plugin(&self) -> bool {
        matches!(
            self.plugin.as_str(),
            "kcptun" | "cloak" | "gost" | "shadow-tls" | "v2ray-plugin"
        )
    }

    /// `-[DLWServer canAddPlugin]` (0x100066ed8) — a plugin can only wrap a
    /// plain stream: not `mux`, not type HTTP2, and `obfs` not already a
    /// framing transport (`h2`/`xhttp`/`grpc`/`mkcp`). Cached in `support`
    /// bits 20–21 upstream.
    pub fn can_add_plugin(&self) -> bool {
        !self.mux
            && self.kind != "HTTP2"
            && !matches!(self.obfs.as_str(), "h2" | "xhttp" | "grpc" | "mkcp")
    }

    /// `-[DLWServer upgrade]` (0x10005efc0) — the normalization tail
    /// `initWithDictionary:`/`initWithCoder:` run on every ingested node,
    /// mirrored for the wire-visible arms only, in the binary's order:
    /// `mux` clears unless the type is Vmess/VLESS/Trojan/Sudoku/Snell;
    /// `Masque` renames to `MASQUE`; Brook spells websocket `ws` while every
    /// other type spells it `websocket`; a plugin the socket shape can't
    /// carry resets to `none`; a supported plugin with empty `pluginParam`
    /// gets v2ray-plugin's `{tls:0,host:"cloudfront.com",mode:"websocket"}`
    /// defaults; `mux` on `obfs=grpc` clears last.
    ///
    /// Not mirrored: uuid/chain uppercase (every lookup is already
    /// case-insensitive), the cert-string parse (`certs()` gates on
    /// `supports_cert` + non-empty at the use site), the `Subscribe` data
    /// trim and `forward` re-resolve (UI/persistence surfaces), and the
    /// xhttp `reserved`→`mode` move (handled at `XhttpConfig`'s read site).
    pub fn upgrade(&mut self) {
        // `safeSetValue:forKey:`'s `host` arm — every ` ` is stripped and
        // a `[v6]` literal loses its brackets (all ingest paths run
        // `initWithDictionary` → here).
        if self.host.contains(' ') {
            self.host = self.host.replace(' ', "");
        }
        if self.host.len() >= 2 && self.host.starts_with('[') && self.host.ends_with(']') {
            self.host = self.host[1..self.host.len() - 1].to_string();
        }
        if self.mux
            && !matches!(
                self.kind.as_str(),
                "Vmess" | "VLESS" | "Trojan" | "Sudoku" | "Snell"
            )
        {
            self.mux = false;
        }
        if self.kind == "Masque" {
            self.kind = "MASQUE".into();
        }
        if self.kind == "Brook" {
            if self.obfs == "websocket" {
                self.obfs = "ws".into();
            }
        } else if self.obfs == "ws" {
            self.obfs = "websocket".into();
        }
        if !self.plugin.is_empty() && self.plugin != "none" {
            if !self.can_add_plugin() {
                self.plugin = "none".into();
            } else if self.supports_plugin()
                && serde_json::from_str::<serde_json::Value>(&self.plugin_param)
                    .ok()
                    .and_then(|v| v.as_object().map(|m| m.is_empty()))
                    .unwrap_or(true)
                && self.plugin == "v2ray-plugin"
            {
                // `setPluginParam:` — non-v2ray plugins get the empty object,
                // which `pluginParam` reads already treat as absent.
                self.plugin_param =
                    r#"{"tls":false,"host":"cloudfront.com","mode":"websocket"}"#.into();
            }
        }
        if self.mux && self.obfs == "grpc" {
            self.mux = false;
        }
    }

    /// `-[DLWServer supportsRelay]` (0x100066674) — the node can carry a
    /// relay hop's UDP: `udp && supportsUdp`, or `uot` on the
    /// HTTP2/HTTP3/Sudoku types. Cached in `support` bits 2–3 upstream.
    pub fn supports_relay(&self) -> bool {
        if self.udp != 0 && self.supports_udp() {
            return true;
        }
        self.uot != 0 && matches!(self.kind.as_str(), "HTTP2" | "HTTP3" | "Sudoku")
    }

    /// `-[DLWServer hasOtherPluginAddress]` (0x10006705c) — the pluginParam
    /// dial target differs from the shown `host:port`: `address`/`port`
    /// fall back to the server's own values (empty strings included), then
    /// a plain equality check. `pluginParam` absent or empty → NO.
    pub fn has_other_plugin_address(&self) -> bool {
        let present = !self.plugin_param.is_empty()
            && serde_json::from_str::<serde_json::Value>(&self.plugin_param)
                .ok()
                .is_some_and(|v| v.as_object().is_some_and(|m| !m.is_empty()));
        if !present {
            return false;
        }
        let addr = self
            .plugin_param_get("address")
            .filter(|s| !s.is_empty())
            .unwrap_or_else(|| self.host.clone());
        if addr != self.host {
            return true;
        }
        // `pluginParam.port` is compared as an NSString against the server's
        // own port string; both spellings of equality count.
        let port = self
            .plugin_param_get("port")
            .filter(|s| !s.is_empty())
            .unwrap_or_else(|| self.port.to_string());
        port != self.port.to_string() && ns_int_value(&port) != self.port as i64
    }

    /// `-[DLWServer supportsFinalRelay]` (0x1000667a0) — the UDP-tunnel and
    /// proxy-stream gate: `supportsRelay` AND (`uot` set, or no plugin, or
    /// the plugin dials a different `host:port` than shown). A plugin that
    /// keeps the displayed endpoint can't be asked to relay twice.
    pub fn supports_final_relay(&self) -> bool {
        self.supports_relay()
            && (self.uot != 0 || !self.supports_plugin() || self.has_other_plugin_address())
    }

    /// `-[DLWServer supportsTrojan]` (0x1000684ac) — `mux && type=="Trojan"`,
    /// which routes the connection through `DLWGostSession`.
    pub fn supports_trojan(&self) -> bool {
        self.mux && self.kind == "Trojan"
    }

    /// `-[DLWServer isSingleQuic]` (0x10006654c) — obfs `quic`, or
    /// v2ray-plugin with `mode=quic`.
    pub fn is_single_quic(&self) -> bool {
        self.obfs == "quic"
            || (self.plugin == "v2ray-plugin"
                && self.plugin_param_get("mode").as_deref() == Some("quic"))
    }

    /// `-[GCDSSLSessionCache resolvedTLSProfileOpts:]` + `sub_100232428` —
    /// the ClientHello impersonation profile table. The binary composes the
    /// ClientHello itself (OpenSSL + `composeClientHello`); our rustls
    /// stack cannot emit arbitrary ClientHello bytes, so this resolves the
    /// profile *name* exactly and the byte-shaping stays deferred. Alias
    /// arms and the `random` pick mirror the lookup's match table:
    /// `safari`/`safari15_5`-prefix → safari15_5, `firefox*` → firefox148,
    /// `edge*`/`chrome`/`chromeNN`/`chrome99_android` → chrome100,
    /// `random` → uniform pick over the 12 entries, unknown/empty →
    /// `TLS_PROFILES[0]` (safari15_5).
    pub fn resolved_tls_profile(&self) -> &'static str {
        let p = self.tls_profile.to_lowercase();
        let p = p.as_str();
        // The lookup matches on the lowercased name's exact length:
        // len-6 {safari→safari15_5, random→pick, edge99→chrome100,
        // chrome→chrome100}, len-7 {firefox→firefox148, edge101→chrome100},
        // len-8 chrome99→chrome100, len-9 chrome10{1,4,7}→chrome100,
        // len-16 chrome99_android→chrome100; else the 12-name table scan.
        match p {
            "safari" => "safari15_5",
            "firefox" => "firefox148",
            "edge99" | "edge101" | "chrome" | "chrome99" | "chrome99_android" | "chrome101"
            | "chrome104" | "chrome107" => "chrome100",
            "random" => TLS_PROFILES[(getrandom::u32().unwrap_or(0) % 12) as usize],
            _ => TLS_PROFILES
                .iter()
                .copied()
                .find(|&n| n == p)
                .unwrap_or(TLS_PROFILES[0]),
        }
    }

    /// `-[DLWServer isSingleMux]` (0x1000662e8) — servers whose group keeps a
    /// single shared session (kcptun/mkcp/xhttp/Hysteria*/HTTP2/TUIC/SSH/
    /// Juicity/v2ray-plugin).
    pub fn is_single_mux(&self) -> bool {
        self.plugin == "kcptun"
            || matches!(self.obfs.as_str(), "mkcp" | "xhttp")
            || self.kind.starts_with("Hysteria")
            || matches!(self.kind.as_str(), "HTTP2" | "TUIC" | "SSH" | "Juicity")
            || self.plugin == "v2ray-plugin"
    }

    /// `-[DLWServer supportsMux]` (0x1000657bc), the gate for socket type 2.
    ///
    /// `mux=1` accepts everything except xtls and Snell v<4 — but Snell v2 is
    /// accepted anyway. `mux=0` accepts Snell v2 plus the type/obfs/plugin
    /// list below. The binary's `proto.integerValue` is our `version` field
    /// (the Snell dialect); for non-Snell types `is_snell` makes it dead.
    pub fn supports_mux(&self) -> bool {
        let is_snell = self.kind == "Snell";
        // `proto.integerValue` in the original — the reader copies
        // `version` into `proto` for Snell; `version` is the fallback for
        // JSON-ingested nodes.
        let version = if is_snell && !self.proto.is_empty() {
            ns_int_value(&self.proto)
        } else {
            self.version as i64
        };
        if self.mux {
            let gated = if self.xtls != 0 {
                true
            } else {
                is_snell && version < 4
            };
            if !gated || (is_snell && version == 2) {
                return true;
            }
        } else if is_snell && version == 2 {
            return true;
        }
        self.kind.starts_with("Hysteria")
            || matches!(
                self.kind.as_str(),
                "TUIC" | "Mieru" | "SSH" | "AnyTLS" | "Juicity" | "HTTP3" | "TrustTunnel"
            )
            || matches!(self.obfs.as_str(), "mkcp" | "quic" | "xhttp")
            || self.supports_plugin_mux()
            || self.supports_http2()
    }

    /// `+[DLWSudokuConfig usesNativeMuxForServer:]` (0x1001144f8) — Sudoku's
    /// own stream dialect, gated out by every other mux capability.
    fn sudoku_native_mux(&self) -> bool {
        self.kind == "Sudoku"
            && self.mux
            && self.xtls == 0
            && !self.is_single_mux()
            && !self.is_single_quic()
            && !self.supports_plugin_mux()
            && !self.supports_http2()
    }

    /// `-[DLWServer sessionClass]` (0x1000bb1e8) — the mux dialect dispatch.
    pub fn mux_session_kind(&self) -> MuxSessionKind {
        use MuxSessionKind::*;
        if self.supports_http2() {
            Http2
        } else if self.plugin == "kcptun" {
            Kcp
        } else if self.plugin == "cloak" {
            Cloak
        } else if self.plugin == "gost" || self.supports_trojan() {
            Gost
        } else if self.kind.starts_with("Hysteria") {
            Hysteria
        } else if self.kind == "HTTP3" {
            Http3
        } else if self.kind == "TUIC" || self.kind == "Juicity" {
            Tuic
        } else if self.kind == "Mieru" {
            Mieru
        } else if self.kind == "SSH" {
            Ssh
        } else if self.kind == "AnyTLS" {
            AnyTls
        } else if self.sudoku_native_mux() {
            Sudoku
        } else if self.kind == "Snell" {
            Snell
        } else if self.kind == "TrustTunnel" {
            // `sessionClass` — `alpns` (the charset-split accessor) holds
            // `h3` → `DLWTrustTunnel3Session`, else `DLWTrustTunnelSession`.
            if self.alpns().iter().any(|a| a.as_slice() == b"h3") {
                TrustTunnel3
            } else {
                TrustTunnel
            }
        } else if self.obfs == "xhttp" {
            Xhttp
        } else {
            V2ray
        }
    }

    /// `-[DLWChainSocket setServer:]` (0x100082f58) — the socket-type switch:
    /// L3 first, Sudoku datagrams exempted, single QUIC, then mux (never for
    /// a Snell datagram), else a plain socket.
    pub fn socket_kind(&self, is_datagram: bool) -> SocketKind {
        if self.supports_l3() {
            return SocketKind::L3;
        }
        if !(is_datagram && self.kind == "Sudoku") {
            if self.is_single_quic() {
                return SocketKind::SingleQuic;
            }
            if self.supports_mux() && (!is_datagram || self.kind != "Snell") {
                return SocketKind::Mux;
            }
        }
        SocketKind::Plain
    }

    /// One string value out of the `pluginParam` JSON dict; missing or
    /// non-string becomes `None`.
    pub fn plugin_param_get(&self, key: &str) -> Option<String> {
        match self.plugin_param_raw(key)? {
            serde_json::Value::String(s) => Some(s),
            v => Some(v.to_string().trim_matches('"').to_string()),
        }
    }

    /// `-[DLWServer parseObfsParam]` — `obfsParameters.host` feeds
    /// `randomHosts`: a `{...}` dict contributes its `host` key as a single
    /// entry; a bare string splits on `;,\n\r\t `. An explicit
    /// `randomhosts` list wins over the derivation.
    pub(crate) fn derive_random_hosts(&mut self) {
        if !self.random_hosts.is_empty() {
            return;
        }
        // `parseObfsParam` shapes on the raw string (`hasPrefix:`/`Suffix:`
        // see whitespace too) and the bare arm splits the SANITIZED host —
        // `normalizedStringDictionary` already stripped newlines, so `\n`
        // never survives to be a separator.
        let json = self.obfs_param.starts_with('{') && self.obfs_param.ends_with('}');
        let host = if json {
            self.obfs_host()
        } else {
            obfs_str_raw(&self.obfs_param)
        };
        if host.is_empty() {
            // `-[DLWServer upgrade]`'s tail: a Vmess/VLESS `obfs=http` node
            // whose `randomHosts` is still empty gets `@[""]` — the pick
            // yields an empty host for the `Host:` line.
            if self.obfs == "http" && matches!(self.kind.as_str(), "Vmess" | "VLESS") {
                self.random_hosts = vec![String::new()];
            }
            return;
        }
        self.random_hosts = if json {
            vec![host]
        } else {
            host.split([';', ',', '\n', '\r', '\t', ' '])
                .filter(|h| !h.is_empty())
                .map(str::to_string)
                .collect()
        };
    }

    /// A `pluginParam` object value — `pluginParam["headers"]` in the
    /// `asPlugin` WebSocket handshake enumerates as an NSDictionary.
    pub(crate) fn plugin_param_map(
        &self,
        key: &str,
    ) -> Option<serde_json::Map<String, serde_json::Value>> {
        self.plugin_param_raw(key)?.as_object().cloned()
    }

    /// The raw JSON value for a `pluginParam` key (`mux` arrives as a bool,
    /// not a string).
    fn plugin_param_raw(&self, key: &str) -> Option<serde_json::Value> {
        self.plugin_param_dict()?.remove(key)
    }

    /// `-[DLWServer parsePluginParam:]` — the JSON dict plus the plugin
    /// fixups the binary applies at parse time: `kcptun` forces
    /// `nocomp=1` when the key is absent; `cloak` rewrites a comma-joined
    /// `alternativeNames` string into the trimmed/nonempty array (any other
    /// value becomes `[]`).
    pub(crate) fn plugin_param_dict(&self) -> Option<serde_json::Map<String, serde_json::Value>> {
        if self.plugin_param.is_empty() {
            return None;
        }
        let mut d = serde_json::from_str::<serde_json::Value>(&self.plugin_param)
            .ok()?
            .as_object()
            .cloned()?;
        if self.plugin == "kcptun" && !d.contains_key("nocomp") {
            d.insert("nocomp".into(), serde_json::Value::from(1));
        }
        if self.plugin == "cloak" {
            let names = match d.get("alternativeNames") {
                Some(serde_json::Value::String(s)) if s.contains(',') => s
                    .split(',')
                    .map(|p| p.trim())
                    .filter(|p| !p.is_empty())
                    .map(|p| serde_json::Value::String(p.to_string()))
                    .collect::<Vec<_>>(),
                _ => Vec::new(),
            };
            if !matches!(d.get("alternativeNames"), Some(serde_json::Value::Array(_))) {
                d.insert("alternativeNames".into(), serde_json::Value::Array(names));
            }
        }
        Some(d)
    }
}

/// NSString/NSNumber `boolValue` — "true"/"yes"/"1" or any nonzero number;
/// used by the pluginParam `mux`/`tls` switches.
fn boolish(v: &serde_json::Value) -> bool {
    match v {
        serde_json::Value::Bool(b) => *b,
        serde_json::Value::String(s) => ns_bool_value(s),
        serde_json::Value::Number(n) => n.as_f64().unwrap_or(0.0) != 0.0,
        _ => false,
    }
}

/// `sub_1000289F4` — the obfs-param stringify: `description` (NSString passes
/// through, NSNumber prints its value, nil/NSNull → ""), trimmed of leading
/// and trailing `whitespaceAndNewlineCharacterSet`, then every interior
/// `newlineCharacterSet` member removed.
fn obfs_str(v: &serde_json::Value) -> String {
    let s = match v {
        serde_json::Value::String(s) => s.as_str(),
        serde_json::Value::Null => "",
        serde_json::Value::Bool(b) => {
            if *b {
                "1"
            } else {
                "0"
            }
        }
        serde_json::Value::Number(n) => return obfs_str_raw(&n.to_string()),
        other => return obfs_str_raw(&other.to_string()),
    };
    obfs_str_raw(s)
}

/// The string arm of `sub_1000289F4` — trim whitespace+newlines at both ends,
/// then drop every newline character (`\n`, `\r`, `\x0b`, `\x0c`, NEL,
/// LS, PS) anywhere in what remains.
fn obfs_str_raw(s: &str) -> String {
    s.trim_matches(|c: char| c.is_whitespace())
        .chars()
        .filter(|c| {
            !matches!(
                c,
                '\n' | '\r' | '\x0b' | '\x0c' | '\u{85}' | '\u{2028}' | '\u{2029}'
            )
        })
        .collect()
}

/// NSString `boolValue` — the receiver is scanned past leading whitespace;
/// a first char of `y`/`Y`/`t`/`T` or a nonzero `intValue` prefix is YES.
/// `strtol`-style: "-5" and "1abc" are YES, "0"/"false"/"abc" are NO.
pub(crate) fn ns_bool_value(s: &str) -> bool {
    match s.trim_start().chars().next() {
        Some('t' | 'T' | 'y' | 'Y') => true,
        _ => ns_int_value(s) != 0,
    }
}

/// JSON `alterId` arrives as a number or string; the binary stores the
/// string form (`stringValue`).
fn de_stringish<'de, D: serde::Deserializer<'de>>(d: D) -> Result<String, D::Error> {
    match <serde_json::Value as serde::Deserialize>::deserialize(d)? {
        serde_json::Value::String(s) => Ok(s),
        serde_json::Value::Number(n) => Ok(n.to_string()),
        serde_json::Value::Bool(b) => Ok(if b { "true" } else { "false" }.to_string()),
        _ => Ok(String::new()),
    }
}

/// `port` accepts a JSON number or a string — `safeSetValue:` stores both
/// (`NSNumber` → `stringValue`, `NSString` verbatim). The intValue'd value
/// is what the port property reports; `finalPort` re-reads `pluginParam`
/// `port` for ranges.
fn de_port<'de, D: serde::Deserializer<'de>>(d: D) -> Result<u16, D::Error> {
    match <serde_json::Value as serde::Deserialize>::deserialize(d)? {
        serde_json::Value::Number(n) => Ok(n.as_u64().unwrap_or(0) as u16),
        serde_json::Value::String(s) => Ok(ns_int_value(&s).clamp(0, u16::MAX as i64) as u16),
        _ => Ok(0),
    }
}

/// `-[NSString intValue]` — leading whitespace then an optional sign and
/// digits; anything else (or empty) reads 0. Ports are unsigned, so a
/// negative result is clamped to 0 by the range check anyway.
pub(crate) fn ns_int_value(s: &str) -> i64 {
    let s = s.trim_start();
    let (s, neg) = match s.strip_prefix('-') {
        Some(r) => (r, true),
        None => (s.strip_prefix('+').unwrap_or(s), false),
    };
    let digits: String = s.chars().take_while(|c| c.is_ascii_digit()).collect();
    let v = digits.parse::<i64>().unwrap_or(0);
    if neg {
        -v
    } else {
        v
    }
}

/// `arc4random_uniform` — rejection-samples the top residues instead of a
/// bare `%` so the pick is unbiased like Darwin's.
fn rand_below(bound: u32) -> u32 {
    if bound == 0 {
        return 0;
    }
    let min = ((1u64 << 32) % bound as u64) as u32;
    loop {
        let r = getrandom::u32().unwrap_or(0);
        if r >= min {
            return r % bound;
        }
    }
}

/// `finalPort`'s pick over an already-parsed range list — one
/// `arc4random_uniform` for the entry, one for the offset inside it.
fn pick_port(ranges: &[(u16, u16)]) -> u16 {
    if ranges.is_empty() {
        return 0;
    }
    let (lo, hi) = ranges[rand_below(ranges.len() as u32) as usize];
    let (lo, hi) = (lo.min(hi), lo.max(hi));
    lo + rand_below(hi as u32 - lo as u32 + 1) as u16
}

/// `DLWServerECH` — the parsed `ech` server field (see
/// `Server::server_ech` for the grammar). `mode` mirrors `_mode`:
/// 0 off, 1 `auto`, 2 static config, 3 remote lookup.
#[derive(Clone, Debug, Default)]
pub struct ServerEch {
    pub mode: u8,
    /// `rawValue` — the trimmed `ech` string.
    pub raw_value: String,
    /// `lookupHost` — lowercased remote ECH lookup host.
    pub lookup_host: String,
    /// `resolver` — the `[scheme]://…` resolver URL ("" for a bare host).
    pub resolver: String,
    /// `cacheKey` — `"ech:<resolver>:<lookupHost>"` for the DNS
    /// context's result cache.
    pub cache_key: String,
    /// `staticConfig` — the base64-decoded ECHConfigList (mode 2).
    pub static_config: Option<Vec<u8>>,
}

impl ServerEch {
    /// `+[DLWServerECH supportsResolverScheme:]`'s static set —
    /// `{https, tls, dot, udp, doq, h2, h3}`.
    const RESOLVER_SCHEMES: [&'static str; 7] = ["https", "tls", "dot", "udp", "doq", "h2", "h3"];

    fn parse(srv: &Server) -> Self {
        let raw = srv.ech.trim().to_string();
        let mut out = ServerEch {
            raw_value: raw.clone(),
            ..Default::default()
        };
        if raw.is_empty() {
            return out;
        }
        if raw.eq_ignore_ascii_case("auto") {
            out.mode = 1;
            return out;
        }
        match raw.find("://") {
            None => {
                if raw.contains('.') {
                    out.lookup_host = raw.to_lowercase();
                    out.mode = 3;
                    out.cache_key = format!("ech:{}:{}", out.resolver, out.lookup_host);
                } else if let Some(data) = crate::ssr::base64_decode(&raw) {
                    out.static_config = Some(data);
                    out.mode = 2;
                }
                out
            }
            Some(sep) => {
                // `v26` — index past a `+` that precedes `://`, else 0.
                let plus = raw.find('+').filter(|&p| p < sep);
                let v26 = plus.map(|p| p + 1).unwrap_or(0);
                let scheme = raw[v26..sep].trim().to_lowercase();
                if !Self::RESOLVER_SCHEMES.contains(&scheme.as_str()) {
                    return out;
                }
                let mut needs_host = true;
                if let Some(p) = plus {
                    let host_part = raw[..p].trim();
                    if host_part.is_empty() {
                        return out;
                    }
                    out.lookup_host = host_part.to_lowercase();
                    needs_host = false;
                }
                out.resolver = raw[v26..].trim().to_string();
                if needs_host {
                    // `parseServerECH` fills the deferred lookup host
                    // from the node's TLS peer; a non-empty fill flips
                    // the mode to 3 and stamps the cache key.
                    let peer = if srv.supports_plugin_tls() && !srv.supports_self_tls() {
                        srv.plugin_tls_peer().0
                    } else {
                        srv.tls_peer().0
                    };
                    let peer = peer.trim();
                    if peer.is_empty() {
                        return out;
                    }
                    out.lookup_host = peer.to_lowercase();
                }
                out.cache_key = format!("ech:{}:{}", out.resolver, out.lookup_host);
                out.mode = 3;
                out
            }
        }
    }
}

/// The `finalHost`/`finalPort` pair a backend carries — `pluginParam`
/// `address`/`port` are static post-parse, so the ranges are resolved at
/// construction and the port re-picks on every `port()`/`addr()` call,
/// exactly like the binary re-evaluating `finalPort` per connect.
#[derive(Clone, Debug)]
pub struct DialAddr {
    host: String,
    ranges: Vec<(u16, u16)>,
}

impl DialAddr {
    /// The resolved connect host (`finalHost`).
    pub fn host(&self) -> &str {
        &self.host
    }

    /// A fresh `finalPort` pick — uniform over entries, then within
    /// `[min,max]`; empty list reads 0.
    pub fn port(&self) -> u16 {
        pick_port(&self.ranges)
    }

    /// `"host:port"` with a fresh port pick — the connect funnels' shape.
    pub fn addr(&self) -> String {
        format!("{}:{}", self.host, self.port())
    }

    /// `-[DLWServer hasMultiPort]` (0x100067dbc) — the parsed range list
    /// can yield more than one port: >1 entry, or one entry with
    /// `max > min`. Upstream it arms the Hysteria/TUIC hop timers and
    /// `DLWMuxSession nextAddress`'s per-channel repick.
    pub fn has_multi_port(&self) -> bool {
        self.ranges.len() > 1
            || self
                .ranges
                .first()
                .map(|(min, max)| max > min)
                .unwrap_or(false)
    }

    /// The pre-TLS chain's unused slot — its forward dials `target`, never
    /// this address.
    fn empty() -> DialAddr {
        DialAddr {
            host: String::new(),
            ranges: Vec::new(),
        }
    }

    /// A single-port target for test-built backends.
    #[cfg(test)]
    pub(crate) fn fixed(host: &str, port: u16) -> DialAddr {
        DialAddr {
            host: host.into(),
            ranges: vec![(port, port)],
        }
    }
}

/// The DLWBackend contract collapsed to one call; handshake rides in Dial.
pub trait Backend: Send + Sync {
    fn name(&self) -> &str;
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>>;
    /// `-[DLWChainBackend backendConnectWithHost:onPort:]`'s second leg —
    /// run this node's handshake for `target` over `transport`, a stream the
    /// forward hop already opened to this node's address. Backends whose
    /// transport is not a byte pipe (QUIC, raw packet) refuse.
    fn dial_over(&self, _transport: Box<dyn Stream>, _target: &str) -> io::Result<Box<dyn Stream>> {
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "backend cannot ride a chained transport",
        ))
    }
    /// `-[DLWBackend tlsWrap]` — set by `initWithPreTLSWrapBackend:` on the
    /// inner `DLWTLSBackend`. When the chain's *inner* carries it, the
    /// forward hop dials the requested target directly and this backend
    /// terminates TLS to it over that pipe.
    fn tls_wrap(&self) -> bool {
        false
    }
    /// Whether `dial_udp` can produce a channel at all. The associate path
    /// refuses up front when this is false, rather than dropping every
    /// datagram after claiming success.
    fn udp_capable(&self) -> bool {
        false
    }
    /// Open the datagram path to one destination - the original's
    /// `relaySockets` entry keyed `host:port`. `atyp` is the address type the
    /// client spelled the destination with, so a backend that carries domains
    /// forwards them unresolved while a direct channel resolves locally.
    /// `quic_matched` is the meta's sniffed-QUIC flag, stamped on the relay
    /// socket at creation (`setQuicMatched:`) — backends with a QUIC proxy
    /// mode (Snell's `usesQUICProxy`) read it to pick the transport.
    fn dial_udp(
        &self,
        _host: &str,
        _port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "backend carries no UDP",
        ))
    }
    /// `dial_udp` for a chain inner — the forward hop's transport already
    /// reached the node, so the datagram member runs its head/framing on it
    /// (the binary's UoT/UDP-over members ride `server.backend`'s stream,
    /// which for a ws-chain is the framed transport). Backends opt in via
    /// `udp_over_transport`; the default drops the transport and delegates.
    /// `hop` is the forward backend: an association whose handshake learns a
    /// UDP endpoint (the `backendReadData:` `*state == 8` arm) binds it
    /// through `hop.dial_udp` — the binary's `socketWithServer:` on
    /// `backend.forward.server` — not a bare socket. `None` binds direct.
    fn dial_udp_over(
        &self,
        _transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        atyp: u8,
        quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        self.dial_udp(host, port, atyp, quic_matched)
    }
    /// Whether `dial_udp_over` consumes the forward hop's transport — gates
    /// the chain's UDP wrap so inners without an impl keep their own path
    /// (and skip a wasted connect).
    fn udp_over_transport(&self) -> bool {
        false
    }
}

/// One datagram channel to one destination: a per-association UDP relay
/// socket (the original's `DLWUdpRelaySocket`/`writePayload:host:port:`).
/// The destination is fixed at open time, so `send`/`recv` move bare payload.
pub trait Datagrams: Send {
    /// Queue one payload for this channel's destination.
    fn send(&mut self, data: &[u8]) -> io::Result<()>;
    /// Read one inbound payload into `buf`, returning its length.
    /// `WouldBlock` means nothing arrived yet.
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize>;
    /// The primary payload descriptor, when the channel has one. Drivers
    /// use `poll_set` to include control and forwarding-hop descriptors too.
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        None
    }
    /// Whether the channel holds queued output a poll loop should wake for —
    /// the datagram equivalent of `Stream::wants_write`. A real datagram
    /// socket queues in the kernel and never needs this; a channel that is a
    /// stream underneath (Trojan's UDP associate, VMess's chunk stream) does.
    fn wants_write(&self) -> bool {
        false
    }

    /// Append every readiness source owned by this association. A SOCKS UDP
    /// relay also has a control stream, including those of forwarding hops.
    /// `write` means the caller still has a payload the channel did not accept.
    fn poll_set(&self, out: &mut Vec<crate::poller::PollFd>, write: bool) {
        use crate::poller::{PollFd, POLLIN, POLLOUT};
        if let Some(fd) = self.poll_socket() {
            out.push(PollFd::new(
                fd,
                POLLIN
                    | if write || self.wants_write() {
                        POLLOUT
                    } else {
                        0
                    },
            ));
        }
    }

    /// Service an observed event before sending or receiving more payloads.
    /// Ordinary datagrams need no work here. Control-stream closure is a
    /// terminal association error and must reach the owner even without UDP.
    fn on_ready(&mut self, _event: &crate::poller::PollFd) -> io::Result<()> {
        Ok(())
    }
}

/// `DLWRelayProtocol` — one hop's per-datagram cipher layer for the native
/// UDP relay socket (`+[DLWRelay relayWithServer:]`). A standalone node's
/// channel has a single layer; a chained flow stacks one per
/// `supportsOverUdp` forward hop, onion-style.
pub trait UdpRelay: Send {
    /// `encryptData:host:port:` — `cipher(addr(host,port) ‖ data)`.
    fn encrypt(&mut self, data: &[u8], host: &str, port: u16) -> io::Result<Vec<u8>>;
    /// `decryptData:host:port:` — `cipher_open` then strip the embedded
    /// address block (the `host`/`port` outs are unused by the socket).
    /// `None` is the binary's nil return — the socket drops the datagram.
    fn decrypt(&mut self, data: &[u8]) -> Option<Vec<u8>>;
}

/// `+[DLWRelay relayWithServer:]` — the per-datagram relay layer a node
/// contributes to `DLWUdpRelaySocket`. The binary maps Shadowsocks,
/// ShadowsocksR and Brook here; anything else yields `nil` (the socket then
/// behaves as a plain NAT to `server.last`, but `socketWithServer:` never
/// sends non-relay heads down this arm).
pub fn udp_relay_for(srv: &Server) -> Option<Box<dyn UdpRelay>> {
    match srv.kind.as_str() {
        "Shadowsocks" => ss::udp_layer(srv),
        "ShadowsocksR" => ssr::udp_layer(srv),
        "Brook" => brook::udp_layer(srv),
        _ => None,
    }
}

/// `DLWUdpRelaySocket` — a connected UDP socket plus the `DLWRelayProtocol`
/// onion. `layers[0]` is the node's own relay and wraps toward the client's
/// destination; `layers[i]` for `i >= 1` is forward hop `i`'s relay and
/// wraps toward hop `i-1`'s `finalHost:finalPort` — exactly the
/// `DLWChainRelay` recursion `forward.encrypt(relay.encrypt(d, dst), prevSrv)`.
/// Replies peel outermost-first.
pub struct RelayUdp {
    udp: UdpSocket,
    layers: Vec<Box<dyn UdpRelay>>,
    dest: (String, u16),
    /// `wrap_srvs[i]` is the server layer `i + 1` encrypts toward — hop `i`'s
    /// `finalHost:finalPort`, re-picked per datagram like `-[DLWServer finalPort]`.
    wrap_srvs: Vec<Server>,
}

impl RelayUdp {
    /// `-[DLWUdpRelaySocket initWithServer:socketId:transport:delegate:queue:]`
    /// — connect to `last`'s UDP endpoint (`supportsPlugin` ⇒ raw `host:port`,
    /// else `finalHost:finalPort`) and stack `layers`.
    pub fn new(
        layers: Vec<Box<dyn UdpRelay>>,
        dest: (String, u16),
        wrap_srvs: Vec<Server>,
        last: &Server,
    ) -> io::Result<RelayUdp> {
        let (host, port) = if last.supports_plugin() {
            (last.raw_dial_host(), last.port)
        } else {
            (last.dial_host(), last.final_port())
        };
        // `lookupHost:port:` — the connect resolves through the tunnel;
        // `GCDAsyncUdpSocket` then connects the IPv4-preferred family only.
        let addr = crate::dns_tunnel::resolve_udp_dial(&host, port)?;
        let udp = UdpSocket::bind(if addr.is_ipv4() {
            std::net::SocketAddr::V4(std::net::SocketAddrV4::new(
                std::net::Ipv4Addr::UNSPECIFIED,
                0,
            ))
        } else {
            std::net::SocketAddr::V6(std::net::SocketAddrV6::new(
                std::net::Ipv6Addr::UNSPECIFIED,
                0,
                0,
                0,
            ))
        })?;
        udp.connect(addr)?;
        crate::poller::udp_no_connreset(&udp);
        udp.set_nonblocking(true)?;
        Ok(RelayUdp {
            udp,
            layers,
            dest,
            wrap_srvs,
        })
    }
}

impl Datagrams for RelayUdp {
    /// `-[DLWUdpRelaySocket writePayload:host:port:]` — inner relay first,
    /// then each forward layer wraps the ciphered result toward the
    /// previous hop's address.
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        if self.layers.is_empty() {
            return self.udp.send(data).map(|_| ());
        }
        let mut d = self.layers[0].encrypt(data, &self.dest.0, self.dest.1)?;
        for (i, layer) in self.layers.iter_mut().enumerate().skip(1) {
            let s = &self.wrap_srvs[i - 1];
            let host = s.final_host();
            d = layer.encrypt(&d, &host, s.final_port())?;
        }
        self.udp.send(&d).map(|_| ())
    }

    /// `udpSocket:didReceiveData:` — peel the forward layers first, then
    /// the exit's own relay (`-[DLWChainRelay decryptData:host:port:]` order).
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let n = match self.udp.recv(buf) {
            Ok(n) => n,
            Err(e) => return Err(e),
        };
        if self.layers.is_empty() {
            return Ok(n);
        }
        let mut d = buf[..n].to_vec();
        for layer in self.layers.iter_mut().rev() {
            let Some(p) = layer.decrypt(&d) else {
                // `decryptData:host:port:` → nil — the datagram is dropped.
                return Ok(0);
            };
            d = p;
        }
        if d.len() > buf.len() {
            return Err(io::Error::new(io::ErrorKind::InvalidData, "relay oversize"));
        }
        buf[..d.len()].copy_from_slice(&d);
        Ok(d.len())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.udp))
    }
}

/// `-[DLWServer sessionClass]`'s TrustTunnel arm: `h3` in the server's ALPN
/// list selects `DLWTrustTunnel3Session` — the HTTP/3 engine — while any
/// other list is `DLWTrustTunnelSession` on HTTP/2.
fn trust_tunnel(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.alpns().iter().any(|a| a.as_slice() == b"h3") {
        http3::new(srv)
    } else {
        http2::new(srv)
    }
}

/// Builds a backend from its server description.
pub type Builder = fn(&Server) -> Result<Box<dyn Backend>, String>;

/// Chains may nest this deep before the factory refuses (§2.7).
pub const MAX_DEPTH: u8 = 9;

/// `tls_impersonations` (0x10071e6b8) — the 12-entry ClientHello profile
/// table `resolvedTLSProfileOpts:`/the name lookup selects from, in binary
/// order (index 0 is the default for an empty/unknown name).
pub const TLS_PROFILES: [&'static str; 12] = [
    "safari15_5",
    "chrome140",
    "chrome100",
    "chrome110",
    "chrome120",
    "safari15_3",
    "firefox117",
    "firefox109",
    "firefox148",
    "firefox120",
    "safari16_0",
    "safari26_3",
];

/// One registry row.
#[derive(Clone)]
pub struct Entry {
    /// The type string a config uses.
    pub kind: &'static str,
    /// Implementation class in the binary. Types sharing a class share a
    /// builder, which is how Vmess/VLESS or TUIC/Juicity are aliased.
    pub class: &'static str,
    /// `None` while the implementation has not landed, so the error can say
    /// "known type, not implemented" instead of "unknown type".
    pub build: Option<Builder>,
}

/// type string -> implementation, mirroring the author's static dictionary.
static BUILTIN: &[Entry] = &[
    Entry {
        kind: "direct",
        class: "direct",
        build: Some(direct::new),
    },
    Entry {
        kind: "DIRECT",
        class: "direct",
        build: Some(direct::new),
    },
    Entry {
        kind: "Shadowsocks",
        class: "DLWSSBackend",
        build: Some(ss::new),
    },
    Entry {
        kind: "ShadowsocksR",
        class: "DLWSSRBackend",
        build: Some(ssr::new),
    },
    Entry {
        kind: "Vmess",
        class: "DLWVmessBackend",
        build: Some(vmess::new),
    },
    Entry {
        kind: "VLESS",
        class: "DLWVmessBackend",
        build: Some(vmess::new),
    },
    Entry {
        kind: "HTTP",
        class: "DLWHTTPBackend",
        build: Some(http::new),
    },
    Entry {
        kind: "HTTPS",
        class: "DLWHTTPBackend",
        build: Some(http::new),
    },
    Entry {
        kind: "HTTP2",
        class: "DLWHTTP2Backend",
        build: Some(http2::new),
    },
    Entry {
        kind: "HTTP3",
        class: "DLWHTTP2Backend",
        build: Some(http3::new),
    },
    Entry {
        kind: "Socks5",
        class: "DLWSocksBackend",
        build: Some(socks5::new),
    },
    Entry {
        kind: "SSocks5",
        class: "DLWSocksBackend",
        build: Some(socks5::new),
    },
    Entry {
        kind: "Trojan",
        class: "DLWTrojanBackend",
        build: Some(trojan::new),
    },
    Entry {
        kind: "GFW.Press",
        class: "DLWGFWPressBackend",
        build: Some(gfwpress::new),
    },
    Entry {
        kind: "Lua",
        class: "DLWLuaBackend",
        build: Some(lua::new),
    },
    Entry {
        kind: "Snell",
        class: "DLWSnellBackend",
        build: Some(snell::new),
    },
    Entry {
        kind: "Relay",
        class: "DLWGostBackend",
        build: Some(gost::new),
    },
    Entry {
        kind: "Brook",
        class: "DLWBrookBackend",
        build: Some(brook::new),
    },
    Entry {
        kind: "Hysteria",
        class: "DLWHysteriaBackend",
        build: Some(hysteria::new),
    },
    Entry {
        kind: "Hysteria2",
        class: "DLWHysteria2Backend",
        build: Some(hysteria::new),
    },
    Entry {
        kind: "TUIC",
        class: "DLWTUICBackend",
        build: Some(tuic::new),
    },
    Entry {
        kind: "Juicity",
        class: "DLWTUICBackend",
        build: Some(tuic::new),
    },
    Entry {
        kind: "Mieru",
        class: "DLWMieruBackend",
        build: Some(mieru::new),
    },
    Entry {
        kind: "WireGuard",
        class: "DLWWireGuardBackend",
        build: Some(wireguard::new),
    },
    Entry {
        kind: "SSH",
        class: "DLWSSHBackend",
        build: Some(ssh::new),
    },
    Entry {
        kind: "AnyTLS",
        class: "DLWAnyTLSBackend",
        build: Some(anytls::new),
    },
    Entry {
        kind: "OpenConnect",
        class: "DLWOpenConnectBackend",
        build: Some(openconnect::new),
    },
    Entry {
        kind: "TrustTunnel",
        class: "DLWTrustTunnelBackend",
        build: Some(trust_tunnel),
    },
    Entry {
        kind: "MASQUE",
        class: "DLWMasqueBackend",
        build: Some(masque::new),
    },
    Entry {
        kind: "Sudoku",
        class: "DLWSudokuBackend",
        build: Some(sudoku::new),
    },
];

/// A backend table. Tests and embedders can extend it, which is what makes
/// "adding a backend touches no core code" checkable rather than a claim.
pub struct Registry {
    entries: Vec<Entry>,
}

impl Registry {
    /// The author's 28 types plus our name for the plain path.
    pub fn builtin() -> Registry {
        Registry {
            entries: BUILTIN.to_vec(),
        }
    }

    /// Add or replace a type. The extension point.
    pub fn register(&mut self, kind: &'static str, class: &'static str, build: Builder) {
        if let Some(e) = self.entries.iter_mut().find(|e| e.kind == kind) {
            e.class = class;
            e.build = Some(build);
        } else {
            self.entries.push(Entry {
                kind,
                class,
                build: Some(build),
            });
        }
    }

    pub fn entry(&self, kind: &str) -> Option<&Entry> {
        self.entries.iter().find(|e| e.kind == kind)
    }

    pub fn kinds(&self) -> impl Iterator<Item = &'static str> + '_ {
        self.entries.iter().map(|e| e.kind)
    }

    /// Build the backend for one node.
    pub fn build(&self, srv: &Server) -> Result<Box<dyn Backend>, String> {
        match self.entry(&srv.kind) {
            None => Err(format!("backend type {:?} is not supported", srv.kind)),
            Some(Entry {
                build: None, kind, ..
            }) => Err(format!(
                "backend type {kind:?} is known but not implemented yet"
            )),
            Some(Entry { build: Some(f), .. }) => f(srv),
        }
    }

    /// Build for a node, honouring the chain depth cap and the forward flag.
    pub fn build_chain(&self, srv: &Server, depth: u8) -> Result<Box<dyn Backend>, String> {
        if depth >= MAX_DEPTH {
            return Err(format!(
                "chain depth {depth} exceeds the cap of {MAX_DEPTH}"
            ));
        }
        let inner = self.build(srv)?;
        if srv.forward {
            Ok(Box::new(Chain {
                inner,
                forward: None,
                server_addr: srv.dial_addr(),
                udp_bypasses_forward: false,
                srv: Some(srv.clone()),
                fwd_servers: Vec::new(),
                depth: depth + 1,
            }))
        } else {
            Ok(inner)
        }
    }

    /// `+[DLWBackend backendWithServer:group:delegate:]` — the
    /// stream-facing funnel. Builds the node's backend (honouring its own
    /// `forward` flag), then applies the standalone wrap: a
    /// `needsTLSWrapBackend && supportsPluginMux` node is lifted into
    /// `initWithNextTLSWrapBackend:` — `Chain{inner: exit, forward:
    /// TlsBackend}` — where the TLS backend dials the node and the
    /// protocol handshake rides inside TLS. Non-pluginMux self-TLS
    /// backends keep their own TLS stage, unwrapped.
    pub fn build_stream(&self, srv: &Server, depth: u8) -> Result<Box<dyn Backend>, String> {
        let b = self.build_chain(srv, depth)?;
        if srv.needs_tls_wrap() && srv.supports_plugin_mux() {
            return Ok(Box::new(Chain {
                inner: b,
                forward: Some(Box::new(TlsBackend::next_wrap(srv))),
                server_addr: srv.dial_addr(),
                udp_bypasses_forward: false,
                srv: Some(srv.clone()),
                fwd_servers: Vec::new(),
                depth: depth + 1,
            }));
        }
        // `supportsWebsocketTLS` → `websocketChainWithBackend:usingTLS:` —
        // `plugin=gost` `route=ws|wss` and `v2ray-plugin` `mode=websocket`
        // (mux present-and-falsy) wrap the backend in a plugin-mode WS leg.
        // A mux socket bypasses `backendWithServer` entirely (`sessionClass`
        // picks `DLWGostSession` even for `route=ws` + `mux`), so the wrap
        // only applies while the stream backend owns the dial.
        let ws_tls = if srv.socket_kind(false) == SocketKind::Mux {
            None
        } else {
            srv.supports_websocket_tls()
        };
        if let Some(tls) = ws_tls {
            return Ok(Box::new(Chain {
                inner: b,
                forward: Some(Box::new(ws::WsPluginBackend::new(srv, tls))),
                server_addr: srv.dial_addr(),
                udp_bypasses_forward: false,
                srv: Some(srv.clone()),
                fwd_servers: Vec::new(),
                depth: depth + 1,
            }));
        }
        // `supportsPluginTLS` on a plain socket — `route=tls` (or a
        // `mode=quic` pluginParam the socket classifier left plain) makes
        // `backendTlsSettings` non-nil, so the exit connection arms TLS
        // with the plugin peer. `shadow-tls` is excluded: its mimic runs
        // at the socket level (`supportsPluginForward`), not as a backend
        // TLS leg; `route=wss` was already consumed by the ws arm above
        // and mux sockets own the session.
        if srv.socket_kind(false) == SocketKind::Plain
            && srv.plugin != "shadow-tls"
            && srv.supports_plugin_tls()
        {
            return Ok(Box::new(Chain {
                inner: b,
                forward: Some(Box::new(TlsBackend::plugin(srv))),
                server_addr: srv.dial_addr(),
                udp_bypasses_forward: false,
                srv: Some(srv.clone()),
                fwd_servers: Vec::new(),
                depth: depth + 1,
            }));
        }
        Ok(b)
    }

    /// `-[DLWChainBackend initWithNextTLSWrapBackend:]` applied atop an
    /// already-built backend — the standalone funnel's third arm in
    /// `backendWithServer:group:delegate:`: TLS becomes the *forward*
    /// (dials `srv` and wraps the transport) and `inner`'s handshake rides
    /// inside it. `DLWDobSocket`'s build stacks this over the preTLS wrap.
    pub fn build_next_tls(&self, inner: Box<dyn Backend>, srv: &Server) -> Box<dyn Backend> {
        Box::new(Chain {
            inner,
            forward: Some(Box::new(TlsBackend::next_wrap(srv))),
            server_addr: srv.dial_addr(),
            udp_bypasses_forward: false,
            srv: Some(srv.clone()),
            fwd_servers: Vec::new(),
            depth: 1,
        })
    }

    /// `-[DLWChainBackend initWithPreTLSWrapBackend:]` — the delegate
    /// (`isPreTLSBackendRequired`, e.g. a DoT socket through a proxy) needs
    /// TLS terminated to the *target* before its payload: the forward
    /// dials `target` directly and the inner is a `tlsWrap` `DLWTLSBackend`
    /// whose SNI is the connect host. `forward` is the resolved hop chain.
    pub fn build_pre_tls(&self, forward: Box<dyn Backend>) -> Box<dyn Backend> {
        self.build_pre_tls_with(forward, TlsBackend::tls_wrap())
    }

    /// The same wrap carrying the delegate's `backendPreTlsSettings` —
    /// the `v12` arm of `backendConnect` when the delegate answers
    /// `backendPreTlsSettings`.
    pub fn build_pre_tls_with(
        &self,
        forward: Box<dyn Backend>,
        wrap: TlsBackend,
    ) -> Box<dyn Backend> {
        Box::new(Chain {
            inner: Box::new(wrap),
            forward: Some(forward),
            server_addr: DialAddr::empty(),
            udp_bypasses_forward: false,
            srv: None,
            fwd_servers: Vec::new(),
            depth: 0,
        })
    }

    /// Build a named chain — `+[DLWBackend backendWithServer:delegate:depth:]`
    /// `hops[0]` is the exit node, `hops[1..]` the forward hops in order.
    /// Each link's `forward` backend is the next hop's own chain backend.
    /// The exit's `supportsMux` selects the binary's walk: mux exits use
    /// `muxForward` (mux mid-hops keep their links), plain exits use
    /// `rawForward` (a mux-capable mid-hop reports no `forward` and ends
    /// the link), and an L3 hop always reports `forward` nil.
    pub fn build_named_chain(
        &self,
        hops: &[&Server],
        depth: u8,
    ) -> Result<Box<dyn Backend>, String> {
        let allowing_mux = hops.first().is_some_and(|s| s.supports_mux());
        self.build_named_chain_at(hops, depth, allowing_mux)
    }

    fn build_named_chain_at(
        &self,
        hops: &[&Server],
        depth: u8,
        allowing_mux: bool,
    ) -> Result<Box<dyn Backend>, String> {
        if depth >= MAX_DEPTH {
            return Err(format!(
                "chain depth {depth} exceeds the cap of {MAX_DEPTH}"
            ));
        }
        let Some((srv, rest)) = hops.split_first() else {
            return Err("empty chain".to_string());
        };
        let inner = self.build(srv)?;
        // `forwardAllowingMux:` — `forward` is nil at an L3 hop, at a
        // mux-capable hop under a non-mux walk, and unconditionally for
        // `xtls && type==Trojan` (the binary's first test, before `a3`).
        if rest.is_empty() || forward_nil(srv, allowing_mux) {
            return Ok(inner);
        }
        let forward = self.build_named_chain_at(rest, depth + 1, allowing_mux)?;
        let server_addr = srv.dial_addr();
        // `initWithServer:forward:` — when the exit node reports
        // `needsTLSWrapBackend`, the forward link is itself a chain: a
        // `DLWTLSBackend` speaking TLS to the exit node rides the relay,
        // and the exit backend's own handshake runs inside that session.
        let forward: Box<dyn Backend> = if srv.needs_tls_wrap() {
            Box::new(Chain {
                inner: Box::new(TlsBackend::next_wrap(srv)),
                forward: Some(forward),
                server_addr: server_addr.clone(),
                udp_bypasses_forward: false,
                srv: Some((*srv).clone()),
                fwd_servers: Vec::new(),
                depth: depth + 1,
            })
        } else {
            forward
        };
        // The `forward`-linked tail — every hop the recursion consumed up
        // to (and including) the first whose own `forward` is nil. `last`
        // and `hasUdpOverTcp` walk this list.
        let fwd_end = rest
            .iter()
            .position(|s| forward_nil(s, allowing_mux))
            .map_or(rest.len(), |j| j + 1);
        let fwd_servers = rest[..fwd_end].iter().map(|s| (*s).clone()).collect();
        Ok(Box::new(Chain {
            inner,
            forward: Some(forward),
            server_addr,
            // `-[DLWServer forward]` is nil for a mux exit — its UDP flow
            // goes straight to the node while the mux transport walks
            // `muxForward`; `Chain::dial` already carries that traversal.
            udp_bypasses_forward: allowing_mux,
            srv: Some((*srv).clone()),
            fwd_servers,
            depth: depth + 1,
        }))
    }
}

/// `serverWithName:group:`'s answer — the resolved server (`nil` for a
/// `DIRECT`/`REJECT` terminal), the chased group out-param, and the
/// terminal name `maybeVpnWithHost:` stores on the result.
pub struct BoundAnswer {
    /// The bound server — `nil` for a `DIRECT`/`REJECT` terminal.
    pub server: Option<Server>,
    /// `serverWithName:group:`'s out-param — the last group the chase
    /// went through, reported even when no server comes back.
    pub group: Option<String>,
    /// The terminal name `maybeVpnWithHost:` stores on the result —
    /// `None` leaves the decision's existing `name` alone.
    pub name: Option<String>,
}

/// `DLWServerManager`'s per-flow backend table: `maybeVpnWithHost:` binds a
/// decision's server and the stream builds its backend through
/// `backendWithServer:depth:`. Backends are built once per node and cached —
/// mux and session pools live on the backend object, so rebuilding per flow
/// would sever them; `current`'s backend is the one the caller already made.
pub struct Dispatch {
    cfg: Arc<crate::config::Config>,
    registry: Registry,
    /// The running node — `serverOrGroup`/`current` collapse to it.
    current: Server,
    /// The policy name `PROXY` stands for — the running node's title. When
    /// it collides with a `policyGroups` entry the PROXY arm chases the
    /// group per flow, the way `proxyNameAtIndex(-1)` → `serverOrGroup`
    /// consults `policyWithHost:` on a selected group.
    default_policy: String,
    /// The backend already built for `current`.
    default: Arc<dyn Backend>,
    cache: Mutex<std::collections::HashMap<String, Arc<dyn Backend>>>,
}

impl Dispatch {
    pub fn new(
        cfg: Arc<crate::config::Config>,
        current: Server,
        default: Arc<dyn Backend>,
    ) -> Dispatch {
        let default_policy = if current.title.is_empty() {
            "PROXY".to_string()
        } else {
            current.title.clone()
        };
        Dispatch {
            cfg,
            registry: Registry::builtin(),
            current,
            default_policy,
            default,
            cache: Mutex::new(std::collections::HashMap::new()),
        }
    }

    /// `serverWithName:group:` — the server a policy name binds. `PROXY`
    /// seeds the default policy; a group name (either way) is chased
    /// through `_proxyServerResultWithGroup:speedTest:depth:` per flow
    /// with the destination host, so a `load-balance`/`url-test`
    /// selection rotates live. The `group` field is the out-param — the
    /// last group the chase went through — which `PolicyFeedback` needs
    /// to rotate on failure; it is reported even when the terminal is
    /// `DIRECT`/`REJECT` and no server comes back.
    pub fn bound(
        &self,
        name: &str,
        host: Option<&str>,
        rules: &crate::rules::Rules,
    ) -> Option<BoundAnswer> {
        // The binary returns nil for an empty name or an empty server
        // table before ever touching the group chase.
        if name.is_empty() || self.cfg.servers.is_empty() {
            return None;
        }
        let seed = if name.eq_ignore_ascii_case("PROXY") {
            self.default_policy.as_str()
        } else {
            name
        };
        let (terminal, group) = rules.resolve_policy_with_host(seed, host);
        let group = group.map(|g| g.name.clone());
        // `serverWithName:` answers nil for DIRECT/REJECT terminals —
        // `maybeVpnWithHost:` still stores the chased group and the
        // terminal name on the result.
        let server = if terminal.eq_ignore_ascii_case("DIRECT")
            || terminal.eq_ignore_ascii_case("REJECT")
            || terminal.to_ascii_uppercase().starts_with("REJECT-")
        {
            None
        } else {
            Some(
                self.cfg
                    .server_named(&terminal)
                    .cloned()
                    .unwrap_or_else(|| self.current.clone()),
            )
        };
        Some(BoundAnswer {
            server,
            group,
            name: Some(terminal),
        })
    }

    /// The backend a bound server carries on. `current` returns the running
    /// backend itself; other nodes build once — `chain` resolved through
    /// `build_named_chain`, the standalone `nextTLS` wrap through
    /// `build_stream` — and cache under their title (or `host:port` when
    /// untitled).
    pub fn backend_for(
        &self,
        srv: &Server,
        rules: &crate::rules::Rules,
    ) -> Option<Arc<dyn Backend>> {
        let same_node = (!srv.title.is_empty() && srv.title == self.current.title)
            || (srv.host == self.current.host && srv.port == self.current.port);
        if same_node {
            return Some(Arc::clone(&self.default));
        }
        let key = if srv.title.is_empty() {
            format!("{}:{}", srv.host, srv.port)
        } else {
            srv.title.clone()
        };
        if let Some(b) = self.cache.lock().unwrap().get(&key) {
            return Some(Arc::clone(b));
        }
        let built = match self.cfg.chain_path(srv, rules) {
            Ok(hops) if hops.len() > 1 => self.registry.build_named_chain(&hops, 0),
            _ => self.registry.build_stream(srv, 0),
        }
        .ok()?;
        let arc: Arc<dyn Backend> = Arc::from(built);
        self.cache.lock().unwrap().insert(key, Arc::clone(&arc));
        Some(arc)
    }

    /// `supportsFinalRelay` on the resolved server — the gate both
    /// `-[DLWUdpTunnel forwardPacket:withRuleMeta:]` and
    /// `-[DLWProxyStream socks5SendHost:…]` apply before a UDP packet
    /// rides a proxy node. A `None` server rides the running node, so its
    /// eligibility is `current`'s.
    pub fn udp_relay_ok(&self, srv: Option<&Server>) -> bool {
        srv.unwrap_or(&self.current).supports_final_relay()
    }

    /// The running node `backend.policyFeedback` is built on — the
    /// default backend's own `(server, nil-group)` pair for flows that
    /// never consulted `serverWithName:`.
    pub fn current_server(&self) -> &Server {
        &self.current
    }
}

/// The `DLWHTTP2Session` group one node keeps — `sessionForConnection:`'s
/// reuse rule (`mux_pick`) plus the one bit of state the h2 promotion
/// needs: the first session a `switchToHTTP2` node opens was negotiated on
/// the *pre-switch* server, so its TLS handshake carried no h2 ALPN.
/// Every TCP-family backend can promote (`canSwitchToHTTP2` is the generic
/// socket hook), so the pool lives here rather than per-file.
pub(crate) struct H2Pool {
    sessions: Mutex<Vec<Arc<crate::h2mux::H2MuxSession>>>,
    promoted_first: std::sync::atomic::AtomicBool,
}

impl H2Pool {
    pub fn new(srv: &Server) -> Self {
        H2Pool {
            sessions: Mutex::new(Vec::new()),
            promoted_first: std::sync::atomic::AtomicBool::new(srv.h2_switched),
        }
    }

    /// Pick a live pooled session or connect a fresh one
    /// (`addHTTP2SessionWithSocket:`).
    pub fn conn(&self, srv: &Server) -> io::Result<Arc<crate::h2mux::H2MuxSession>> {
        let mut g = self.sessions.lock().unwrap();
        if let Some(s) = vmess::mux_pick(&mut g, vmess::mux_idle_timeout(srv)) {
            return Ok(s);
        }
        let suppress = self
            .promoted_first
            .swap(false, std::sync::atomic::Ordering::SeqCst);
        let s = if suppress {
            crate::h2mux::H2MuxSession::connect_promoted(srv)?
        } else {
            crate::h2mux::H2MuxSession::connect(srv)?
        };
        g.push(s.clone());
        Ok(s)
    }

    /// `-[DLWChainSocket switchToHTTP2]` — a chain leg promotes by
    /// re-parenting its already-connected pipe into an h2 session. The
    /// session is NOT pooled: `sessionForConnection:` groups by the
    /// underlying connection, and every `dial_over` arrives on a fresh
    /// forward-pipe connect — pooling it would let a later *direct*
    /// `conn()` mux-pick a pipe that runs through the forward hop.
    ///
    /// The leg socket's own TLS (`maybeStartTLS` → the leg backend's
    /// `backendTlsSettings`, `Server::chain_leg_tls`) is armed here: the
    /// pipe the forward hop produced is plaintext to the node. A wrapped
    /// node (`needsTLSWrapBackend && supportsPluginMux`) answers false —
    /// its leg socket has no settings (`DLWChainBackend` defers to the
    /// `DLWTLSBackend` forward, which lacks the selector) and the wrap
    /// TLSs the inner stream. `promoted_first` is consumed either way:
    /// this socket is the one the promotion fired on.
    pub fn attach(
        &self,
        io: Box<dyn Stream>,
        srv: &Server,
    ) -> io::Result<Arc<crate::h2mux::H2MuxSession>> {
        let pre_switch = self
            .promoted_first
            .swap(false, std::sync::atomic::Ordering::SeqCst);
        let io = if srv.chain_leg_tls() && !io.is_tls() {
            // `backendTlsSettings` → `tlsSettingsWithPeer` on
            // `tlsPeerWithAllowInsecure:` — except `plugin=shadow-tls` on
            // a non-selfTLS kind takes `_backendPluginTlsSettings`.
            let (peer, insecure) = if srv.plugin == "shadow-tls" && !srv.supports_self_tls() {
                srv.plugin_tls_peer()
            } else {
                srv.tls_peer()
            };
            Box::new(crate::tls::connect_over_resolved(
                io,
                &peer,
                &srv.host,
                Arc::new(crate::tls::public_roots()),
                &srv.h2_session_alpn(pre_switch),
                insecure,
                &srv.fragment_cfg(),
                srv.pin_sha256(),
                srv.client_auth(),
            )?) as Box<dyn Stream>
        } else {
            io
        };
        crate::h2mux::H2MuxSession::attach(io, srv)
    }

    #[cfg(test)]
    pub fn len(&self) -> usize {
        self.sessions.lock().unwrap().len()
    }

    /// Test hook for the flag-consuming ALPN `attach` applies internally:
    /// `h2_session_alpn(pre_switch)` with `pre_switch` read-and-cleared from
    /// `promoted_first`.
    #[cfg(test)]
    pub fn alpn(&self, srv: &Server) -> Vec<Vec<u8>> {
        srv.h2_session_alpn(
            self.promoted_first
                .swap(false, std::sync::atomic::Ordering::SeqCst),
        )
    }
}

/// `DLWTLSBackend` — the TLS wrap `initWithTLSServer:forward:` inserts
/// between a relay hop and a `needsTLSWrapBackend` exit. It owns no
/// protocol handshake: `dial_over` runs TLS over whatever transport the
/// forward hop produced, SNI'd at the exit server (`sni` fallback `host`,
/// the settings `backendTlsSettings` produces).
pub struct TlsBackend {
    /// `finalHost:finalPort` — the node address the TLS leg dials.
    dial: DialAddr,
    sni: String,
    allow_insecure: bool,
    /// `GCDAsyncSocketSSLALPNProtocols` — the delegate's
    /// `backendPreTlsSettings` ALPN list on a `tlsWrap` backend
    /// (`["dot"]` from a `DLWDotSocket`); empty elsewhere.
    alpn: Vec<Vec<u8>>,
    /// `tlsWrap` ivar — set by `initWithPreTLSWrapBackend:`. The backend
    /// dials nothing itself; its `dial_over` TLS terminates the *connect
    /// host* (SNI = `host` arg, minimal settings) rather than the node.
    tls_wrap: bool,
    /// `socket_kind != Plain` — the node dial bypasses the global chain
    /// proxy when the server classified mux/L3.
    exempt: bool,
    /// `supportsTFO` — the `setFastOpenEnabled:` the dial's socket takes.
    tfo: bool,
    /// `GCDAsyncSocketSSLFragment` — the server's parsed `fragment` spec.
    frag: crate::fragment::FragCfg,
    /// `GCDAsyncSocketSSLPinSHA256` — `pinSHA256` (hpkp hex → 32 bytes).
    pin: Option<[u8; 32]>,
    /// `kCFStreamSSLCertificates` — parsed `cert` client-auth identity
    /// (`-[DLWServer certs]`; only `supportsCert` backends ever have one).
    client: Option<crate::tls::ClientAuth>,
    /// `plugin=shadow-tls` — `supportsPluginForward`'s socket-level wrap
    /// under the backend's own TLS stage.
    stls: Option<crate::shadowtls::ShadowTlsCfg>,
}

impl TlsBackend {
    /// `tlsSettingsWithPeer:`'s ALPN arm for the wrap's TLS leg —
    /// `Server::h2_session_alpn(false)`: an already-h2 node defaults to
    /// `[h2, http/1.1]` unless its configured list already carries `h2`;
    /// a promotion-pending or ordinary node offers `alpn=` verbatim (or
    /// nothing when unset).
    fn wrap_alpn(srv: &Server) -> Vec<Vec<u8>> {
        srv.h2_session_alpn(false)
    }

    pub fn new(srv: &Server) -> Self {
        // `backendTlsSettings` — `tlsSettingsWithPeer:` on
        // `tlsPeerWithAllowInsecure:`'s result; the plugin arm's own
        // `allowInsecure` wins when it applies.
        let (sni, allow_insecure) = srv.tls_peer();
        // `tlsSettingsWithPeer:` re-reads `server.alpns` on every connect —
        // under our build-time promotion the exit leg already ran
        // `switchToHTTP2`, so the wrap offers the switched list too;
        // everything else stays snapshot from the pre-switch record.
        let promoted = srv.promote_http2();
        TlsBackend {
            dial: srv.dial_addr(),
            sni,
            allow_insecure,
            alpn: Self::wrap_alpn(promoted.as_ref().unwrap_or(srv)),
            tls_wrap: false,
            exempt: srv.socket_kind(false) != SocketKind::Plain,
            tfo: srv.socket_fast_open(),
            frag: srv.fragment_cfg(),
            pin: srv.pin_sha256(),
            client: srv.client_auth(),
            stls: srv.shadow_tls_cfg(),
        }
    }

    /// `-[DLWServer _backendPluginTlsSettings]` — the `plugin:YES` settings
    /// surface: peer/insecure resolve through
    /// `pluginTLSPeerWithAllowInsecure:`, everything else is identical to
    /// `backendTlsSettings`.
    pub fn plugin(srv: &Server) -> Self {
        let (sni, allow_insecure) = srv.plugin_tls_peer();
        TlsBackend {
            sni,
            allow_insecure,
            ..Self::new(srv)
        }
    }

    /// The `tlsWrap=0` wrap's settings source —
    /// `-[DLWTLSBackend backendConnectWithHost:onPort:isConnect:]` picks
    /// `_backendPluginTlsSettings` when `supportsPlugin` (any transport
    /// plugin: kcptun/cloak/gost/shadow-tls/v2ray-plugin), else
    /// `_backendTlsSettings`. Shared by `initWithNextTLSWrapBackend:` and
    /// the `initWithTLSServer:forward:` named-chain leg.
    pub fn next_wrap(srv: &Server) -> Self {
        if srv.supports_plugin() {
            Self::plugin(srv)
        } else {
            Self::new(srv)
        }
    }

    /// The `tlsWrap=1` form — `backendConnect`'s bare-`ossl` arm:
    /// `skipServerCertVerify` from the global switch, `idna_sni(host)` on
    /// the connect host; no pin, no server settings.
    pub fn tls_wrap() -> Self {
        TlsBackend {
            dial: DialAddr::empty(),
            sni: String::new(),
            allow_insecure: false,
            alpn: Vec::new(),
            tls_wrap: true,
            exempt: false,
            tfo: false,
            frag: crate::fragment::FragCfg::default(),
            pin: None,
            client: None,
            stls: None,
        }
    }

    /// The `tlsWrap=1` form with the delegate's `backendPreTlsSettings`
    /// — `-[DLWDotSocket backendPreTlsSettings]` hands the *DNS server's*
    /// `{peerName, allowInsecure, ALPN:["dot"]}` to the wrap, so the TLS
    /// session names `peer`, verifies per `skip_cert_verify`, and offers
    /// `alpn`; an empty `peer` keeps the bare arm's connect-host SNI.
    pub fn tls_wrap_with(peer: &str, alpn: Vec<Vec<u8>>, allow_insecure: bool) -> Self {
        TlsBackend {
            sni: peer.to_string(),
            alpn,
            allow_insecure,
            ..Self::tls_wrap()
        }
    }

    /// `SSL_set_tlsext_idna_sni` + verify mode: `pinSHA256` when `hpkp` is
    /// configured, else the public root set, with `skip-cert-verify`
    /// honoured. The `tlsWrap`
    /// form takes SNI from the delegate's `peerName` (empty → the connect
    /// host) and its ALPN list, verifying against the public roots.
    fn session(&self, io: Box<dyn Stream>, target: &str) -> io::Result<crate::tls::TlsStream> {
        let roots = crate::tls::public_roots();
        let sni = if self.tls_wrap && self.sni.is_empty() {
            target.split(':').next().unwrap_or(target)
        } else {
            self.sni.as_str()
        };
        crate::tls::connect_over_resolved(
            io,
            sni,
            self.dial.host(),
            Arc::new(roots),
            &self.alpn,
            self.allow_insecure,
            &self.frag,
            self.pin,
            self.client.clone(),
        )
    }
}

impl Backend for TlsBackend {
    fn name(&self) -> &str {
        "TLS"
    }

    fn dial(&self, _target: &str) -> io::Result<Box<dyn Stream>> {
        let tcp = crate::chain_proxy::connect_gated_tfo(
            self.dial.host(),
            self.dial.port(),
            self.exempt,
            self.tfo,
        )?;
        let io: Box<dyn Stream> = match &self.stls {
            Some(cfg) => Box::new(crate::shadowtls::connect(tcp, cfg)?),
            None => Box::new(crate::io_util::TcpStreamBox::new(tcp)),
        };
        Ok(Box::new(self.session(io, &self.sni)?))
    }

    /// The `tlsWrap` connect leg — `backendConnectWithHost:onPort:`'s
    /// `startTLS:` on the socket the forward hop already opened. For the
    /// pre-TLS form the SNI is the *connect host* (`target`), not the
    /// node's configured peer.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(self.session(transport, target)?))
    }

    fn tls_wrap(&self) -> bool {
        self.tls_wrap
    }
}

/// `DLWChainBackend` — the exit node's backend plus the entry node's
/// `forward` backend. Connect orders the forward leg first: the forward
/// dials the exit node's address (`server.finalHost:finalPort`), then the
/// exit backend's handshake rides the forward's transport (`dial_over`).
/// `-[DLWServer forwardAllowingMux:]`'s nil arms — whether hop `s` reports
/// a `forward` link at all. The binary tests `xtls && type==Trojan` first
/// (always nil, either walk), then — only when the walk is not allowing
/// mux — `supportsMux`; an L3 hop has no `forward` either (`muxForward`
/// checks `supportsL3` up front, `forward` inherits it from `rawForward`'s
/// caller).
fn forward_nil(s: &Server, allowing_mux: bool) -> bool {
    (s.xtls != 0 && s.kind == "Trojan") || (!allowing_mux && s.supports_mux()) || s.supports_l3()
}

pub struct Chain {
    inner: Box<dyn Backend>,
    forward: Option<Box<dyn Backend>>,
    /// `{exit host}:{exit port}` — the address the forward hop CONNECTs to.
    server_addr: DialAddr,
    /// `-[DLWServer forward]` is `supportsL3 ? nil : rawForward` and
    /// `rawForward` is nil for `supportsMux` nodes — a mux/L3 exit's named
    /// chain lives on the mux transport (`muxForward`), so a UDP flow on
    /// such a node goes straight to it instead of riding `forward`.
    udp_bypasses_forward: bool,
    /// This link's `DLWServer` — `socketWithServer:`'s UDP dispatch and
    /// `hasUdpOverTcp`/`relayWithServer:` read the server, not the backend.
    /// `None` on wraps whose inner isn't a node backend (preTLS delegates).
    srv: Option<Server>,
    /// The `forward`-linked hop servers after `srv` — `fwd_servers[i]` is
    /// hop `i+1`, ending at the first hop whose own `forward` is nil
    /// (`forwardAllowingMux:` cut: L3, mux under a non-mux walk, or
    /// `xtls && type==Trojan`). `last` is `fwd_servers.last()`.
    fwd_servers: Vec<Server>,
    /// How deep this chain sits; carried so a nested build can enforce the cap.
    pub depth: u8,
}

impl Backend for Chain {
    fn name(&self) -> &str {
        self.inner.name()
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        match &self.forward {
            Some(forward) => {
                // `backendConnectWithHost:onPort:isConnect:` — when the
                // inner backend is a `tlsWrap` terminator the forward
                // dials the *requested target*; otherwise it dials the
                // exit node (`server.finalHost:finalPort`) and the inner's
                // handshake for `target` rides that transport.
                let transport = if self.inner.tls_wrap() {
                    forward.dial(target)?
                } else {
                    forward.dial(&self.server_addr.addr())?
                };
                self.inner.dial_over(transport, target)
            }
            None => self.inner.dial(target),
        }
    }

    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        // A chain backend nested under another forward just delegates the
        // transport down — the innermost backend consumes it.
        self.inner.dial_over(transport, target)
    }

    fn udp_capable(&self) -> bool {
        self.inner.udp_capable()
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        atyp: u8,
        quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        match &self.forward {
            Some(forward) if !self.udp_bypasses_forward => {
                // `socketWithServer:` — TcpRelaySocket arm: the head asked
                // for UoT (SS/SSR `uot`), Brook's `obfs` is `ws*`, or
                // `hasUdpOverTcp` demotes a native head to UoT; other
                // relay-capable kinds always TcpRelay.
                let s = self.srv.as_ref();
                let tcp_relay = match s.map(|x| x.kind.as_str()) {
                    Some("Brook") => s.unwrap().obfs.starts_with("ws") || self.has_udp_over_tcp(),
                    Some(k) if k.starts_with("Shadowsocks") => {
                        s.unwrap().uot != 0 || self.has_udp_over_tcp()
                    }
                    _ => self.inner.udp_over_transport(),
                };
                if tcp_relay && self.inner.udp_over_transport() {
                    let transport = forward.dial(&self.server_addr.addr())?;
                    return self.inner.dial_udp_over(
                        transport,
                        host,
                        port,
                        atyp,
                        quic_matched,
                        Some(&**forward),
                    );
                }
                // `DLWUdpRelaySocket` + `relayWithServer:` — the native
                // per-datagram onion (SS/SSR/Brook heads).
                if let Some(dg) = self.dial_udp_onion(host, port)? {
                    return Ok(dg);
                }
                self.inner.dial_udp(host, port, atyp, quic_matched)
            }
            _ => self.inner.dial_udp(host, port, atyp, quic_matched),
        }
    }
}

impl Chain {
    /// `-[DLWServer hasUdpOverTcp]` — walk the `forward` chain: every hop
    /// must `supportsRelay`; the first hop that can't carry native UDP
    /// demotes the whole flow to UoT. No forward → false.
    fn has_udp_over_tcp(&self) -> bool {
        if self.fwd_servers.is_empty() {
            return false;
        }
        for hop in &self.fwd_servers {
            if !hop.supports_relay() {
                return false;
            }
            if !hop.supports_over_udp() {
                return true;
            }
        }
        false
    }

    /// `+[DLWRelay relayWithServer:]` + `DLWUdpRelaySocket` — the native-UDP
    /// onion. Returns `None` when the head has no relay layer (non-SS/SSR/
    /// Brook kinds never reach this arm in the binary's dispatch).
    fn dial_udp_onion(&self, host: &str, port: u16) -> io::Result<Option<Box<dyn Datagrams>>> {
        let Some(srv) = self.srv.as_ref() else {
            return Ok(None);
        };
        let Some(head) = udp_relay_for(srv) else {
            return Ok(None);
        };
        let mut layers: Vec<Box<dyn UdpRelay>> = vec![head];
        let mut hops: Vec<&Server> = vec![srv];
        for hop in &self.fwd_servers {
            // `relayWithServer:` recurses only while the *next* hop
            // supportsOverUdp — the first that can't ends the onion here
            // (the socket dispatch already demotes via hasUdpOverTcp).
            if !hop.supports_over_udp() {
                break;
            }
            let Some(layer) = udp_relay_for(hop) else {
                break;
            };
            layers.push(layer);
            hops.push(hop);
        }
        // Layer `i` wraps toward hop `i-1`'s `finalHost:finalPort`.
        let wrap_srvs = hops[..layers.len() - 1]
            .iter()
            .map(|s| (*s).clone())
            .collect();
        // The socket connects to `server.last` — the first `supportsMux`
        // forward hop or, absent one, the deepest linked hop.
        let last = self.fwd_servers.last().unwrap_or(srv);
        Ok(Some(Box::new(RelayUdp::new(
            layers,
            (host.to_string(), port),
            wrap_srvs,
            last,
        )?)))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn srv(kind: &str) -> Server {
        Server {
            kind: kind.into(),
            ..Server::default()
        }
    }

    /// `resolvedTLSProfileOpts:`/`sub_100232428` — the alias arms all land on
    /// table entries, an unknown or empty name falls to the table head, and
    /// `random` picks a table member.
    #[test]
    fn tls_profile_resolution_mirrors_the_lookup() {
        let mut s = srv("Vmess");
        // Empty and unknown names → entry 0 (safari15_5).
        assert_eq!(s.resolved_tls_profile(), "safari15_5");
        s.tls_profile = "not-a-profile".into();
        assert_eq!(s.resolved_tls_profile(), "safari15_5");
        // Table names pass through (case-insensitive input).
        for name in TLS_PROFILES {
            s.tls_profile = name.to_uppercase();
            assert_eq!(s.resolved_tls_profile(), name);
        }
        // Alias arms.
        for (alias, want) in [
            ("safari", "safari15_5"),
            ("firefox", "firefox148"),
            ("edge99", "chrome100"),
            ("edge101", "chrome100"),
            ("chrome", "chrome100"),
            ("chrome99", "chrome100"),
            ("chrome99_android", "chrome100"),
            ("chrome101", "chrome100"),
            ("chrome104", "chrome100"),
            ("chrome107", "chrome100"),
        ] {
            s.tls_profile = alias.into();
            assert_eq!(s.resolved_tls_profile(), want, "{alias}");
        }
        // `random` returns a table member.
        s.tls_profile = "random".into();
        let picked = s.resolved_tls_profile();
        assert!(TLS_PROFILES.contains(&picked), "{picked}");
    }

    /// Every type string the binary registers must be recognised, or a config
    /// naming a real backend would be rejected as a typo.
    #[test]
    fn the_registry_lists_every_type_the_binary_knows() {
        let r = Registry::builtin();
        let spec = [
            "Shadowsocks",
            "ShadowsocksR",
            "Vmess",
            "VLESS",
            "HTTP",
            "HTTPS",
            "HTTP2",
            "HTTP3",
            "Socks5",
            "SSocks5",
            "Trojan",
            "GFW.Press",
            "Lua",
            "Snell",
            "Relay",
            "Brook",
            "Hysteria",
            "Hysteria2",
            "TUIC",
            "Juicity",
            "Mieru",
            "WireGuard",
            "SSH",
            "AnyTLS",
            "OpenConnect",
            "TrustTunnel",
            "MASQUE",
            "Sudoku",
        ];
        assert_eq!(spec.len(), 28, "the dictionary holds 28 types");
        for kind in spec {
            assert!(r.entry(kind).is_some(), "missing type {kind}");
        }
    }

    /// Types that share a class must share a builder, or the aliasing is a
    /// documentation claim rather than a fact.
    #[test]
    fn types_sharing_a_class_are_aliased() {
        let r = Registry::builtin();
        let pairs = [
            ("Vmess", "VLESS"),
            ("HTTP", "HTTPS"),
            ("Socks5", "SSocks5"),
            ("TUIC", "Juicity"),
        ];
        for (a, b) in pairs {
            let (ea, eb) = (r.entry(a).unwrap(), r.entry(b).unwrap());
            assert_eq!(ea.class, eb.class, "{a}/{b} should share a class");
            assert_eq!(
                ea.build.map(|f| f as usize),
                eb.build.map(|f| f as usize),
                "{a}/{b} should share a builder"
            );
        }
        // HTTP2/HTTP3 share the `DLWHTTP2Backend` class — the binary has no
        // `DLWHTTP3Backend` — but the session classes differ: HTTP/2 over
        // TCP vs `DLWHTTP3Session`'s CONNECT over QUIC/HTTP3.
        let (ea, eb) = (r.entry("HTTP2").unwrap(), r.entry("HTTP3").unwrap());
        assert_eq!(ea.class, eb.class, "HTTP2/HTTP3 share DLWHTTP2Backend");
        assert_ne!(
            ea.build.map(|f| f as usize),
            eb.build.map(|f| f as usize),
            "HTTP3 routes to the QUIC/H3 engine, not h2/TCP"
        );
        // And a type that does not share must differ.
        assert_ne!(
            r.entry("Vmess").unwrap().class,
            r.entry("Trojan").unwrap().class
        );
    }

    #[test]
    fn unknown_and_pending_types_are_told_apart() {
        let r = Registry::builtin();
        assert!(r.build(&srv("direct")).is_ok());
        assert_eq!(r.build(&srv("DIRECT")).unwrap().name(), "direct");

        let unknown = r.build(&srv("Nonesuch")).err().expect("unknown type");
        assert!(unknown.contains("not supported"), "got: {unknown}");
        // Lua builds whenever a script path is configured; an empty path is
        // the config error the binary surfaces as "lua needs a script".
        assert!(r.build(&srv("Lua")).is_err());
        let mut lu = srv("Lua");
        lu.path = "nosuch-script".into();
        assert_eq!(r.build(&lu).unwrap().name(), "DLWLuaBackend");
        let mut ss = srv("Sudoku");
        ss.password = "pw".into();
        let sudoku = r.build(&ss).expect("sudoku builds");
        assert_eq!(sudoku.name(), "sudoku");
    }

    #[test]
    fn chaining_respects_the_depth_cap() {
        let r = Registry::builtin();
        let mut s = srv("direct");
        s.forward = true;
        for depth in 0..MAX_DEPTH {
            assert!(r.build_chain(&s, depth).is_ok(), "depth {depth} allowed");
        }
        let e = r.build_chain(&s, MAX_DEPTH).err().expect("past the cap");
        assert!(e.contains("exceeds the cap"), "got: {e}");
    }

    #[test]
    fn forwarding_wraps_the_backend() {
        let r = Registry::builtin();
        let mut s = srv("direct");
        assert!(!s.forward);
        // Not forwarding: the backend is used as-is.
        assert!(r.build_chain(&s, 0).unwrap().name() == "direct");
        // Forwarding: a chain sits in front of it, and still dials through.
        s.forward = true;
        let chained = r.build_chain(&s, 0).unwrap();
        assert_eq!(chained.name(), "direct");
        assert!(
            chained.dial("127.0.0.1:1").is_err(),
            "dial still reaches direct"
        );
    }

    /// The F7 acceptance for backends: a new one is a row, registered from
    /// outside this module, and the core is untouched.
    #[test]
    fn a_new_backend_is_one_registration() {
        struct Echo;
        impl Backend for Echo {
            fn name(&self) -> &str {
                "echo"
            }
            fn dial(&self, _target: &str) -> io::Result<Box<dyn Stream>> {
                Err(io::Error::new(io::ErrorKind::Unsupported, "test backend"))
            }
        }
        fn echo_new(_s: &Server) -> Result<Box<dyn Backend>, String> {
            Ok(Box::new(Echo))
        }

        let mut r = Registry::builtin();
        r.register("Echo", "TestEcho", echo_new);
        let built = r.build(&srv("Echo")).unwrap();
        assert_eq!(built.name(), "echo");
        assert_eq!(r.entry("Echo").unwrap().class, "TestEcho");
    }

    struct StubBackend;
    impl Backend for StubBackend {
        fn name(&self) -> &str {
            "stub"
        }
        fn dial(&self, _: &str) -> io::Result<Box<dyn Stream>> {
            Err(io::Error::from(io::ErrorKind::Unsupported))
        }
    }

    fn udp_chain(head: Server, fwd: Vec<Server>) -> Chain {
        Chain {
            inner: Box::new(StubBackend),
            forward: Some(Box::new(StubBackend)),
            server_addr: DialAddr::empty(),
            udp_bypasses_forward: false,
            srv: Some(head),
            fwd_servers: fwd,
            depth: 1,
        }
    }

    /// `-[DLWServer hasUdpOverTcp]` — a forward hop that can relay but not
    /// natively demotes the flow to UoT; a hop that can't relay at all
    /// ends the walk without demoting.
    #[test]
    fn has_udp_over_tcp_walks_the_forward_chain() {
        let head = srv("Shadowsocks");
        // HTTP2 mid-hop carrying `uot` → supportsRelay yes,
        // supportsOverUdp no → the whole flow is UDP-over-TCP.
        let mut uot_hop = srv("HTTP2");
        uot_hop.uot = 1;
        assert!(udp_chain(head.clone(), vec![uot_hop.clone()]).has_udp_over_tcp());
        // Deepest-hop demotion too — a native relay before it doesn't help.
        let mut native_hop = srv("Shadowsocks");
        native_hop.udp = 1; // `supportsRelay` needs the configured flag.
        assert!(udp_chain(head.clone(), vec![native_hop, uot_hop]).has_udp_over_tcp());
        // An all-native chain stays native UDP.
        assert!(!udp_chain(head.clone(), vec![srv("Shadowsocks")]).has_udp_over_tcp());
        // A hop that can't relay at all is not a demotion.
        assert!(!udp_chain(head.clone(), vec![srv("Direct")]).has_udp_over_tcp());
        // No forward → never.
        assert!(!udp_chain(head, Vec::new()).has_udp_over_tcp());
    }

    /// `forwardAllowingMux:`'s nil arms — `xtls && Trojan` always, `mux`
    /// under a non-mux walk, L3 under either.
    #[test]
    fn forward_nil_matches_the_binary_cut_arms() {
        let mut t = srv("Trojan");
        t.xtls = 1;
        assert!(forward_nil(&t, false));
        assert!(forward_nil(&t, true));
        // TUIC reports mux by kind — linked under `allowingMux`, cut under
        // the plain `forward`/`rawForward` walk.
        let m = srv("TUIC");
        assert!(m.supports_mux());
        assert!(forward_nil(&m, false));
        assert!(!forward_nil(&m, true));
        // L3 types never forward.
        assert!(forward_nil(&srv("WireGuard"), false));
        assert!(forward_nil(&srv("WireGuard"), true));
    }

    /// `DLWChainRelay` — `forward.encrypt(relay.encrypt(d, dest), prevHop)`.
    /// The wire bytes at the deepest hop must decrypt as B's cipher over
    /// `addr(A.finalHost) ‖ A_cipher(addr(dest) ‖ payload)`.
    #[test]
    fn chained_native_udp_onion_wraps_inner_first() {
        let b_udp = UdpSocket::bind(("127.0.0.1", 0)).unwrap();
        b_udp
            .set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let b_port = b_udp.local_addr().unwrap().port();
        let mut a = srv("Shadowsocks");
        a.host = "127.0.0.1".into();
        a.port = 4444;
        a.method = "aes-256-gcm".into();
        a.password = "pw-a".into();
        let mut b = srv("Shadowsocks");
        b.host = "127.0.0.1".into();
        b.port = b_port;
        b.method = "aes-256-gcm".into();
        b.password = "pw-b".into();
        let chain = udp_chain(a.clone(), vec![b.clone()]);
        let mut dg = chain.dial_udp("1.2.3.4", 53, 1, false).unwrap();
        dg.send(b"payload!").unwrap();

        let mut pkt = [0u8; 2048];
        let n = b_udp.recv(&mut pkt).unwrap();
        // Outermost: B's cipher; the plaintext leads with the hop B relays
        // toward — A's `finalHost:finalPort`.
        let mut dec_b = crate::ssr::cipher::Decryptor::new("aes-256-gcm", b"pw-b").unwrap();
        let pb = dec_b.decrypt_udp(&pkt[..n]).unwrap();
        let (bh, bp, _, bused) = crate::socks::decode_addr(&pb).expect("hop addr");
        assert_eq!((bh.as_str(), bp), ("127.0.0.1", 4444));
        // Innermost: A's cipher over `addr(dest) ‖ payload`.
        let mut dec_a = crate::ssr::cipher::Decryptor::new("aes-256-gcm", b"pw-a").unwrap();
        let pa = dec_a.decrypt_udp(&pb[bused..]).unwrap();
        let (dh, dp, _, dused) = crate::socks::decode_addr(&pa).expect("dest addr");
        assert_eq!((dh.as_str(), dp), ("1.2.3.4", 53));
        assert_eq!(&pa[dused..], b"payload!");
    }

    /// `socketWithServer:`'s third arm — a `supportsRelay` head that is not
    /// SS/SSR/Brook/WG is `DLWTcpRelaySocket`: the backend's association
    /// rides the forward hop's pipe (`forward.dial` → `dial_udp_over`),
    /// never its own `dial_udp`.
    #[test]
    fn chained_stream_associate_udp_rides_the_forward_pipe() {
        use std::sync::atomic::{AtomicBool, Ordering};
        use std::sync::Arc;

        struct InnerSpy {
            over_called: Arc<AtomicBool>,
        }
        impl Backend for InnerSpy {
            fn name(&self) -> &str {
                "inner-spy"
            }
            fn dial(&self, _: &str) -> io::Result<Box<dyn Stream>> {
                Err(io::Error::from(io::ErrorKind::Unsupported))
            }
            fn dial_udp(
                &self,
                _host: &str,
                _port: u16,
                _atyp: u8,
                _quic_matched: bool,
            ) -> io::Result<Box<dyn Datagrams>> {
                Err(io::Error::new(io::ErrorKind::Other, "native path taken"))
            }
            fn udp_over_transport(&self) -> bool {
                true
            }
            fn dial_udp_over(
                &self,
                _transport: Box<dyn Stream>,
                _host: &str,
                _port: u16,
                _atyp: u8,
                _quic_matched: bool,
                _hop: Option<&dyn Backend>,
            ) -> io::Result<Box<dyn Datagrams>> {
                self.over_called.store(true, Ordering::Relaxed);
                Err(io::Error::new(io::ErrorKind::Other, "over-arm reached"))
            }
        }
        struct FwdSpy {
            dialed: Arc<AtomicBool>,
            pipe: std::net::TcpStream,
        }
        impl Backend for FwdSpy {
            fn name(&self) -> &str {
                "fwd-spy"
            }
            fn dial(&self, _: &str) -> io::Result<Box<dyn Stream>> {
                self.dialed.store(true, Ordering::Relaxed);
                Ok(Box::new(crate::io_util::TcpStreamBox::new(
                    self.pipe.try_clone()?,
                )))
            }
        }
        let over = Arc::new(AtomicBool::new(false));
        let dialed = Arc::new(AtomicBool::new(false));
        let mut head = srv("AnyTLS");
        head.udp = 1;
        let lst = std::net::TcpListener::bind(("127.0.0.1", 0)).unwrap();
        let laddr = lst.local_addr().unwrap();
        let pipe = std::net::TcpStream::connect(laddr).unwrap();
        std::mem::drop(lst.accept());
        let chain = Chain {
            inner: Box::new(InnerSpy {
                over_called: Arc::clone(&over),
            }),
            forward: Some(Box::new(FwdSpy {
                dialed: Arc::clone(&dialed),
                pipe,
            })),
            server_addr: DialAddr::empty(),
            udp_bypasses_forward: false,
            srv: Some(head),
            fwd_servers: Vec::new(),
            depth: 1,
        };
        let err = match chain.dial_udp("1.2.3.4", 53, 1, false) {
            Ok(_) => panic!("dial_udp must take the over arm"),
            Err(e) => e,
        };
        assert!(
            dialed.load(Ordering::Relaxed),
            "forward pipe must be dialed"
        );
        assert!(over.load(Ordering::Relaxed), "the over-arm must run");
        assert_eq!(err.to_string(), "over-arm reached");
    }

    /// `tcpSocket:didReadData:`'s `*state == 8` arm — a chain-headed socks5
    /// associate's learned bound endpoint is re-dispatched through
    /// `socketWithServer:` on `backend.forward.server` (the forward hop's own
    /// `dial_udp`), never a bare socket; each datagram still carries the
    /// inner `00 00 00 atyp addr port` frame toward the real destination.
    #[test]
    fn chained_socks5_udp_binds_via_the_forward_relay() {
        use std::io::{Read, Write};
        use std::net::TcpListener;
        use std::sync::{Arc, Mutex};

        // Mock socks5 peer: no-auth method pick, then an associate reply
        // claiming bound endpoint 127.0.0.1:0x4321.
        let lst = TcpListener::bind(("127.0.0.1", 0)).unwrap();
        let laddr = lst.local_addr().unwrap();
        std::thread::spawn(move || {
            let (mut s, _) = lst.accept().unwrap();
            let mut head = [0u8; 2];
            s.read_exact(&mut head).unwrap();
            assert_eq!(head[0], 5);
            let mut methods = vec![0u8; head[1] as usize];
            s.read_exact(&mut methods).unwrap();
            s.write_all(&[5, 0]).unwrap();
            let mut req = [0u8; 4];
            s.read_exact(&mut req).unwrap();
            assert_eq!(&req[..3], &[5, 3, 0]);
            let alen = match req[3] {
                1 => 4,
                4 => 16,
                3 => {
                    let mut l = [0u8; 1];
                    s.read_exact(&mut l).unwrap();
                    l[0] as usize
                }
                _ => panic!("bad atyp"),
            };
            let mut tail = vec![0u8; alen + 2];
            s.read_exact(&mut tail).unwrap();
            // A bound host the binary deliberately ignores — it dials
            // `server.finalHost` at the learned port, so 192.0.2.77 must
            // never reach `forward.dial_udp`.
            s.write_all(&[5, 0, 0, 1, 192, 0, 2, 77, 0x43, 0x21])
                .unwrap();
            // The association lives as long as the control stream does.
            let mut sink = [0u8; 64];
            while s.read(&mut sink).unwrap_or(0) > 0 {}
        });

        struct SpyUdp {
            sent: Arc<Mutex<Vec<Vec<u8>>>>,
        }
        impl Datagrams for SpyUdp {
            fn send(&mut self, data: &[u8]) -> io::Result<()> {
                self.sent.lock().unwrap().push(data.to_vec());
                Ok(())
            }
            fn recv(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::Error::from(io::ErrorKind::WouldBlock))
            }
        }
        struct FwdSpy {
            laddr: std::net::SocketAddr,
            learned: Arc<Mutex<Vec<(String, u16, u8)>>>,
            sent: Arc<Mutex<Vec<Vec<u8>>>>,
        }
        impl Backend for FwdSpy {
            fn name(&self) -> &str {
                "fwd-spy"
            }
            fn dial(&self, _: &str) -> io::Result<Box<dyn Stream>> {
                let s = std::net::TcpStream::connect(self.laddr)?;
                Ok(Box::new(crate::io_util::TcpStreamBox::new(s)))
            }
            fn dial_udp(
                &self,
                host: &str,
                port: u16,
                atyp: u8,
                _quic_matched: bool,
            ) -> io::Result<Box<dyn Datagrams>> {
                self.learned
                    .lock()
                    .unwrap()
                    .push((host.to_string(), port, atyp));
                Ok(Box::new(SpyUdp {
                    sent: Arc::clone(&self.sent),
                }))
            }
        }

        let learned = Arc::new(Mutex::new(Vec::new()));
        let sent = Arc::new(Mutex::new(Vec::new()));
        let mut head = srv("Socks5");
        head.host = "127.0.0.1".into();
        head.port = laddr.port();
        head.udp = 1;
        let inner = crate::backend::socks5::new(&head).expect("socks5 backend");
        let chain = Chain {
            inner,
            forward: Some(Box::new(FwdSpy {
                laddr,
                learned: Arc::clone(&learned),
                sent: Arc::clone(&sent),
            })),
            server_addr: DialAddr::empty(),
            udp_bypasses_forward: false,
            srv: Some(head),
            fwd_servers: Vec::new(),
            depth: 1,
        };
        let mut chan = chain.dial_udp("1.2.3.4", 53, 1, false).expect("dial_udp");
        // The bound endpoint went through the forward hop's own dispatch —
        // the `socketWithServer:` re-dispatch on `backend.forward.server` —
        // and the target is the node's finalHost + learned port; the
        // answered bound host (192.0.2.77) is logged but never dialed.
        assert_eq!(
            learned.lock().unwrap().as_slice(),
            &[("127.0.0.1".to_string(), 0x4321, 1)]
        );
        chan.send(b"hi").unwrap();
        // The nested channel gets the socks5 UDP frame (`00 00 00` + atyp
        // dest + payload), which the forward cipher wraps toward the learned
        // endpoint on the wire.
        assert_eq!(
            sent.lock().unwrap().as_slice(),
            &[b"\x00\x00\x00\x01\x01\x02\x03\x04\x005hi".to_vec()]
        );
    }
}

/// `DLWChainBackend` legs over real loopback transports — the forward hop's
/// pipe carries the exit backend's handshake, and a `needsTLSWrapBackend`
/// exit gets its TLS from the wrap rather than speaking it twice.
#[cfg(test)]
pub(crate) mod chain_tests {
    use super::*;
    use std::io::{Read, Write};
    use std::net::{TcpListener, TcpStream};

    pub(crate) fn node(kind: &str, port: u16) -> Server {
        Server {
            kind: kind.into(),
            host: "127.0.0.1".into(),
            port,
            ..Server::default()
        }
    }

    /// A one-shot SOCKS5 relay: greeting, CONNECT, then bytes piped both
    /// ways. Returns the address the client CONNECT'd to — proving the
    /// forward hop dialed the exit node's address, not the target's.
    pub(crate) fn socks5_relay() -> (u16, std::thread::JoinHandle<(String, u16)>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let h = std::thread::spawn(move || {
            let (mut c, _) = l.accept().unwrap();
            c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .unwrap();
            let mut g = [0u8; 2];
            c.read_exact(&mut g).unwrap();
            assert_eq!(g[0], 5, "socks version");
            let mut m = vec![0u8; g[1] as usize];
            c.read_exact(&mut m).unwrap();
            c.write_all(&[5, 0]).unwrap();
            let mut req = [0u8; 4];
            c.read_exact(&mut req).unwrap();
            assert_eq!(&req[..3], &[5, 1, 0], "CONNECT request");
            let (host, port) = match req[3] {
                1 => {
                    let mut a = [0u8; 4];
                    c.read_exact(&mut a).unwrap();
                    let mut p = [0u8; 2];
                    c.read_exact(&mut p).unwrap();
                    (
                        std::net::Ipv4Addr::from(a).to_string(),
                        u16::from_be_bytes(p),
                    )
                }
                3 => {
                    let mut len = [0u8; 1];
                    c.read_exact(&mut len).unwrap();
                    let mut d = vec![0u8; len[0] as usize];
                    c.read_exact(&mut d).unwrap();
                    let mut p = [0u8; 2];
                    c.read_exact(&mut p).unwrap();
                    (String::from_utf8(d).unwrap(), u16::from_be_bytes(p))
                }
                t => panic!("atyp {t}"),
            };
            let Ok(mut target) = TcpStream::connect((host.as_str(), port)) else {
                // An unreachable CONNECT still proves what the forward
                // asked for — answer refusal and report the request.
                let _ = c.write_all(&[5, 5, 0, 1, 0, 0, 0, 0, 0, 0]);
                return (host, port);
            };
            c.write_all(&[5, 0, 0, 1, 0, 0, 0, 0, 0, 0]).unwrap();
            let mut c2 = c.try_clone().unwrap();
            let mut t2 = target.try_clone().unwrap();
            let up = std::thread::spawn(move || {
                let _ = std::io::copy(&mut c2, &mut t2);
                // Half-close propagation: without this the target never
                // learns the client hung up and a drain-until-EOF peer
                // waits on a wire that is silently open forever.
                let _ = t2.shutdown(std::net::Shutdown::Write);
            });
            let _ = std::io::copy(&mut target, &mut c);
            // Target half done — releasing the reader thread too: a pooled
            // client may return its socket to the pool instead of closing,
            // so `up`'s copy would otherwise sit in a read until timeout.
            let _ = c.shutdown(std::net::Shutdown::Both);
            let _ = up.join();
            (host, port)
        });
        (port, h)
    }

    /// A one-shot echo peer.
    fn echo_peer() -> (u16, std::thread::JoinHandle<()>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let h = std::thread::spawn(move || {
            let (mut c, _) = l.accept().unwrap();
            c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .unwrap();
            let mut b = [0u8; 64];
            while let Ok(n) = c.read(&mut b) {
                if n == 0 || c.write_all(&b[..n]).is_err() {
                    break;
                }
            }
        });
        (port, h)
    }

    /// `backendConnectWithHost:` — the forward CONNECTs the exit node's
    /// address, then `direct`'s no-handshake `dial_over` hands the pipe
    /// straight through.
    #[test]
    fn chain_rides_the_forward_hops_transport() {
        let (exit_port, _echo) = echo_peer();
        let (relay_port, reached) = chain_tests::socks5_relay();
        let mut exit = node("direct", exit_port);
        exit.chain = "relay".into();
        let fwd = node("Socks5", relay_port);

        let r = Registry::builtin();
        let chain = r
            .build_named_chain(&[&exit, &fwd], 0)
            .expect("chain builds");
        let mut s = chain.dial("app.test:443").expect("dial");
        s.write_all(b"ping").unwrap();
        let mut out = [0u8; 4];
        s.read_exact(&mut out).unwrap();
        assert_eq!(&out, b"ping");
        drop(s);
        let (host, port) = reached.join().unwrap();
        assert_eq!((host.as_str(), port), ("127.0.0.1", exit_port));
    }

    /// `forwardAllowingMux:` — `muxForward` keeps a mux exit's chain on
    /// TCP (the mux transport walks it), but `-[DLWServer forward]` —
    /// `supportsL3 ? nil : rawForward` — is nil for a mux-capable exit,
    /// so its UDP flow dials the node directly instead of riding the
    /// named hops.
    #[test]
    fn mux_exit_chains_tcp_but_bypasses_udp() {
        let (exit_port, _echo) = echo_peer();
        let (relay_port, reached) = chain_tests::socks5_relay();
        let mut exit = node("Shadowsocks", exit_port);
        exit.mux = true;
        let fwd = node("Socks5", relay_port);
        assert!(exit.supports_mux(), "mux=1 ss exit");

        let chain = Registry::builtin()
            .build_named_chain(&[&exit, &fwd], 0)
            .expect("chain builds");
        // TCP still traverses: the forward hop CONNECTs the exit's addr.
        let s = chain.dial("app.test:443").expect("dial");
        drop(s);
        let (host, port) = reached.join().unwrap();
        assert_eq!((host.as_str(), port), ("127.0.0.1", exit_port));

        // UDP on the same node: `forward` is nil — no relay dial.
        let relay_l = TcpListener::bind("127.0.0.1:0").unwrap();
        let silent = relay_l.local_addr().unwrap().port();
        let fwd2 = node("Socks5", silent);
        let (exit2, _echo2) = echo_peer();
        let mut exit2 = node("Shadowsocks", exit2);
        exit2.mux = true;
        exit2.method = "aes-256-gcm".into();
        exit2.password = "p".into();
        let chain = Registry::builtin()
            .build_named_chain(&[&exit2, &fwd2], 0)
            .expect("chain builds");
        let _d = chain
            .dial_udp("1.2.3.4", 53, 1, false)
            .expect("udp dials the node directly");
        relay_l.set_nonblocking(true).unwrap();
        assert!(
            matches!(
                relay_l.accept(),
                Err(e) if e.kind() == std::io::ErrorKind::WouldBlock
            ),
            "rawForward is nil for a mux exit — the relay must stay undialed"
        );
    }

    /// `rawForward` mid-chain: a forward hop that is itself mux-capable
    /// reports `forward` nil, ending the link — hops past it are never
    /// built. A mux exit keeps them because its socket uses `muxForward`.
    #[test]
    fn raw_forward_truncates_at_a_mux_capable_mid_hop() {
        let r = Registry::builtin();
        let (exit_port, _echo) = echo_peer();
        let mid = {
            let mut m = node("Shadowsocks", 9);
            m.mux = true;
            m
        };
        // An unbuildable tail proves the hop list was dropped: reaching it
        // would fail the build, truncating before it never sees it.
        let bogus = node("TotallyBogus", 1);
        let exit = node("Shadowsocks", exit_port);

        assert!(
            r.build_named_chain(&[&exit, &mid, &bogus], 0).is_ok(),
            "mux mid-hop has no `forward` — the tail is dropped"
        );
        let mut mux_exit = node("Shadowsocks", exit_port);
        mux_exit.mux = true;
        assert!(
            r.build_named_chain(&[&mux_exit, &mid, &bogus], 0).is_err(),
            "muxForward walks the whole list — building the tail errors"
        );
    }

    /// `switchToHTTP2IfPossible` — an `h2`-flagged Vmess+TLS node promotes
    /// to `obfs=h2`, so `dial` opens the h2 session's TLS handshake (a
    /// ClientHello lands on the listener) rather than the plain vmess head.
    #[test]
    fn h2_flagged_tls_vmess_promotes_to_the_h2_session() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let accept = std::thread::spawn(move || {
            let (mut c, _) = l.accept().unwrap();
            c.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
                .unwrap();
            let mut first = [0u8; 1];
            c.read_exact(&mut first).unwrap();
            first[0]
        });
        let mut srv = node("Vmess", port);
        srv.password = "00000000-0000-4000-8000-000000000000".into();
        srv.tls = true;
        srv.h2 = true;
        assert!(srv.maybe_supports_http2());
        let b = Registry::builtin()
            .build_stream(&srv, 0)
            .expect("backend builds");
        // The dial dies at the fake peer's non-TLS response — the point is
        // it opened with TLS at all (the h2 session's transport).
        let _ = b.dial("app.test:443");
        assert_eq!(
            accept.join().unwrap(),
            0x16,
            "TLS ClientHello — the promoted h2 session armed TLS"
        );
    }

    /// `initWithTLSServer:forward:` — a Trojan exit (self-TLS by type) puts
    /// the wrap's `DLWTLSBackend` inside the forward link: TLS is spoken to
    /// the exit over the relay's pipe, then the Trojan head rides inside it.
    #[test]
    fn chain_tls_exit_wraps_tls_over_the_forward() {
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};

        // The exit node: a TLS server presenting the `quic.test` leaf that
        // answers the Trojan head with a payload echo.
        let exit_l = TcpListener::bind("127.0.0.1:0").unwrap();
        let exit_port = exit_l.local_addr().unwrap().port();
        let exit = std::thread::spawn(move || {
            let cfg = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(crate::doq::tests::pem_der(
                            crate::doq::tests::LEAF_PEM,
                        )),
                        CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                        .expect("key"),
                )
                .expect("tls cfg");
            let (sock, _) = exit_l.accept().unwrap();
            let conn = rustls::ServerConnection::new(Arc::new(cfg)).unwrap();
            let mut owned = rustls::StreamOwned::new(conn, sock);
            while owned.conn.is_handshaking() {
                owned.conn.complete_io(&mut owned.sock).unwrap();
            }
            // Read the head — `password_hash || CRLF || cmd || addr || CRLF`.
            let want = trojan::request_head("pw", trojan::CMD_CONNECT, "app.test:443").unwrap();
            let mut got = vec![0u8; want.len()];
            owned.read_exact(&mut got).unwrap();
            assert_eq!(got, want, "the Trojan head arrives intact over the wrap");
            owned.write_all(b"pong").unwrap();
            owned.flush().unwrap();
        });
        let (relay_port, reached) = chain_tests::socks5_relay();

        let ca_path = std::env::temp_dir().join("shadowcore-chain-test-ca.der");
        std::fs::write(
            &ca_path,
            crate::doq::tests::pem_der(crate::doq::tests::CA_PEM),
        )
        .unwrap();

        let mut exit_srv = node("Trojan", exit_port);
        exit_srv.chain = "relay".into();
        exit_srv.password = "pw".into();
        exit_srv.sni = "quic.test".into();
        exit_srv.hpkp = crate::tls::pin_hex_of_file(ca_path.to_str().unwrap()).expect("pin");
        let fwd = node("Socks5", relay_port);

        let r = Registry::builtin();
        let chain = r
            .build_named_chain(&[&exit_srv, &fwd], 0)
            .expect("chain builds");
        let mut s = chain.dial("app.test:443").expect("dial");
        let mut out = [0u8; 4];
        s.read_exact(&mut out).unwrap();
        assert_eq!(&out, b"pong");
        drop(s);
        exit.join().unwrap();
        let (host, port) = reached.join().unwrap();
        assert_eq!((host.as_str(), port), ("127.0.0.1", exit_port));
    }

    /// A transport that cannot carry a byte pipe refuses `dial_over` — the
    /// default arm the QUIC backends keep.
    #[test]
    fn datagram_backends_refuse_a_forwarded_transport() {
        let (echo_port, _e) = echo_peer();
        let io: Box<dyn Stream> = Box::new(crate::io_util::TcpStreamBox::new(
            TcpStream::connect(("127.0.0.1", echo_port)).unwrap(),
        ));
        let mut h = node("Hysteria", 1);
        h.password = "x".into();
        if let Ok(b) = Registry::builtin().build(&h) {
            let e = b
                .dial_over(io, "app.test:443")
                .err()
                .expect("dial_over refused");
            assert_eq!(e.kind(), io::ErrorKind::Unsupported);
        }
    }

    /// The cap: `backendWithServer:delegate:depth:` refuses depth ≥ 9 — the
    /// hop list mirrors that bound.
    #[test]
    fn named_chain_respects_the_depth_cap() {
        let r = Registry::builtin();
        let hops: Vec<Server> = (0..MAX_DEPTH).map(|_| node("direct", 1)).collect();
        let refs: Vec<&Server> = hops.iter().collect();
        assert!(
            r.build_named_chain(&refs, 0).is_ok(),
            "{MAX_DEPTH} hops build"
        );
        let hops: Vec<Server> = (0..=MAX_DEPTH).map(|_| node("direct", 1)).collect();
        let refs: Vec<&Server> = hops.iter().collect();
        assert!(r.build_named_chain(&refs, 0).is_err(), "past the cap fails");
    }

    /// `-[DLWServer supportsSelfTLS]`/`needsTLSWrapBackend` — the decoded
    /// type/obfs/tls table.
    #[test]
    fn tls_wrap_membership_matches_the_binary() {
        let s = node("Trojan", 1);
        assert!(s.needs_tls_wrap(), "Trojan is self-TLS by type");
        for kind in [
            "HTTP2",
            "HTTPS",
            "SSocks5",
            "Hysteria",
            "Hysteria2",
            "TUIC",
            "Juicity",
            "AnyTLS",
            "OpenConnect",
            "TrustTunnel",
        ] {
            let s = node(kind, 1);
            assert!(s.supports_self_tls(), "{kind} self-TLS");
        }
        let s = node("Shadowsocks", 1);
        assert!(!s.needs_tls_wrap(), "plain ss is not self-TLS");
        let mut wss = node("Shadowsocks", 1);
        wss.obfs = "wss".into();
        assert!(wss.needs_tls_wrap(), "obfs=wss wraps");
        let mut q = node("Vmess", 1);
        q.obfs = "quic".into();
        assert!(q.needs_tls_wrap(), "obfs=quic wraps");
        // VLESS's arm: tls && (!xtls || encryption non-empty).
        let mut v = node("VLESS", 1);
        assert!(!v.needs_tls_wrap(), "no tls, no wrap");
        v.tls = true;
        assert!(v.needs_tls_wrap(), "tls without xtls wraps");
        v.xtls = 1;
        assert!(!v.needs_tls_wrap(), "xtls vision keeps its own TLS");
        v.encryption = "aes128".into();
        assert!(v.needs_tls_wrap(), "xtls+encryption wraps");
        let mut t = node("Shadowsocks", 1);
        t.tls = true;
        assert!(t.needs_tls_wrap(), "tls= wraps");
    }

    /// `-[DLWServer tlsPeerWithAllowInsecure:]` — the SNI precedence table.
    #[test]
    fn tls_peer_follows_the_decoded_precedence() {
        // peer field wins outright.
        let mut s = node("Trojan", 1);
        s.sni = "peer.test".into();
        s.obfs_param = "{\"host\":\"obfs.test\"}".into();
        assert_eq!(s.tls_peer().0, "peer.test");
        // Trojan falls to obfsHost, then host.
        s.sni.clear();
        assert_eq!(s.tls_peer().0, "obfs.test");
        s.obfs_param.clear();
        assert_eq!(s.tls_peer().0, s.host);
        // Vmess with obfs h2 keeps the empty peer → host (obfsHost skipped).
        let mut v = node("Vmess", 1);
        v.host = "v.test".into();
        v.obfs = "h2".into();
        v.obfs_param = "{\"host\":\"obfs.test\"}".into();
        assert_eq!(v.tls_peer().0, "v.test");
        v.obfs = "websocket".into();
        assert_eq!(v.tls_peer().0, "obfs.test");
        // A quic-route plugin's own peer chain + allowInsecure override.
        let mut ss = node("Shadowsocks", 1);
        ss.host = "ss.test".into();
        ss.plugin = "v2ray-plugin".into();
        ss.plugin_param = "{\"mode\":\"quic\",\"host\":\"plg.test\",\"allowInsecure\":true}".into();
        let (p, insecure) = ss.tls_peer();
        assert_eq!((p.as_str(), insecure), ("plg.test", true));
        // Plugin peer empty + Shadowsocks → obfsHost.
        ss.plugin_param = "{\"mode\":\"quic\"}".into();
        ss.obfs_param = "obfs.test".into();
        assert_eq!(ss.tls_peer().0, "obfs.test");
        // `*a3 = [pluginParam[@"allowInsecure"] boolValue]` is unconditional:
        // with the key absent the flag is NO even when the server allows
        // insecure, and NSString boolValue takes a numeric-prefix (strtol).
        ss.allow_insecure = true;
        assert_eq!(ss.tls_peer().1, false, "absent key → NO, not allowInsecure");
        ss.plugin_param = "{\"mode\":\"quic\",\"allowInsecure\":\"1xyz\"}".into();
        assert_eq!(ss.tls_peer().1, true, "strtol prefix 1 → YES");
        ss.allow_insecure = false;
        // Untyped/default → bare host.
        let d = node("SSocks5", 1);
        assert_eq!(d.tls_peer().0, d.host);
    }

    /// `-[DLWServerObfsParameters parseDictionary:]` — the two arms: a dict
    /// carrying `headers`/`options` reads structured fields (with the `Host`
    /// header promoting to `obfsHost` when `host` is empty); a flat dict is
    /// legacy — `Host` (any case) is the host, every other key lands in
    /// `headers` on HTTP-family obfs or `options` elsewhere.
    #[test]
    fn obfs_params_follow_the_parse_dictionary_arms() {
        // Bare string → host verbatim (whitespace/newlines sanitized).
        let mut s = node("Vmess", 1);
        s.obfs_param = " obfs.test \n".into();
        assert_eq!(s.obfs_host(), "obfs.test");
        // Structured dict: host key + headers' Host promotes only when host empty.
        s.obfs_param =
            r#"{"host":"h.test","headers":{"Host":"ignored.test","X-A":"1"},"options":{"k":1}}"#
                .into();
        assert_eq!(s.obfs_host(), "h.test");
        assert_eq!(s.obfs_headers(), vec![("X-A".to_string(), "1".to_string())]);
        assert_eq!(s.obfs_options().get("k"), Some(&serde_json::json!(1)));
        s.obfs_param = r#"{"headers":{"Host":"promoted.test"}}"#.into();
        assert_eq!(s.obfs_host(), "promoted.test");
        assert!(s.obfs_headers().is_empty(), "Host promoted out of headers");
        // Legacy flat dict on an HTTP-family obfs → headers; Host → obfsHost.
        s.obfs = "websocket".into();
        s.obfs_param = r#"{"Host":"legacy.test","X-Mark":"9","Skip":null}"#.into();
        assert_eq!(s.obfs_host(), "legacy.test");
        assert_eq!(
            s.obfs_headers(),
            vec![("X-Mark".to_string(), "9".to_string())]
        );
        assert!(
            s.obfs_options().is_empty(),
            "HTTP-family flat dict → headers only"
        );
        // Legacy flat dict on a non-HTTP obfs → options, verbatim values.
        s.obfs = "mkcp".into();
        s.obfs_param = r#"{"host":"mkcp.test","header":"utp","mtu":1350,"drop":null}"#.into();
        assert_eq!(s.obfs_host(), "mkcp.test");
        assert!(s.obfs_headers().is_empty());
        let o = s.obfs_options();
        assert_eq!(o.get("header").and_then(|v| v.as_str()), Some("utp"));
        assert_eq!(o.get("mtu").and_then(|v| v.as_u64()), Some(1350));
        assert!(!o.contains_key("drop"), "NSNull values dropped");
        assert!(!o.contains_key("host"), "Host promoted out of options");
        // xhttp quirk: a ""-keyed dict merges its entries into options even
        // though xhttp is HTTP-family.
        s.obfs = "xhttp".into();
        s.obfs_param = r#"{"":{"extra":"1"},"X-A":"2"}"#.into();
        assert_eq!(
            s.obfs_options().get("extra").and_then(|v| v.as_str()),
            Some("1")
        );
        assert_eq!(s.obfs_headers(), vec![("X-A".to_string(), "2".to_string())]);
        // "{}" is empty; a brace-shaped string whose JSON fails keeps host
        // empty; a non-brace string — even JSON — IS the bare host.
        s.obfs_param = "{}".into();
        assert!(s.obfs_host().is_empty() && s.obfs_options().is_empty());
        s.obfs_param = "{bad json}".into();
        assert!(s.obfs_host().is_empty(), "brace shape + bad JSON → nothing");
        s.obfs_param = "[1,2]".into();
        assert_eq!(s.obfs_host(), "[1,2]", "no braces → bare-string arm");
    }

    /// `-[DLWServer supportsPluginMux]` — the decoded plugin table.
    #[test]
    fn plugin_mux_membership_matches_the_binary() {
        let mut s = node("Shadowsocks", 1);
        assert!(!s.supports_plugin_mux(), "no plugin → no plugin mux");
        s.plugin = "kcptun".into();
        assert!(s.supports_plugin_mux());
        s.plugin = "cloak".into();
        assert!(s.supports_plugin_mux());
        s.plugin = "gost".into();
        s.plugin_param = "{\"route\":\"mws\"}".into();
        assert!(s.supports_plugin_mux(), "gost m* route");
        s.plugin_param = "{\"route\":\"quic\"}".into();
        assert!(s.supports_plugin_mux(), "gost quic route");
        s.plugin_param = "{\"route\":\"ws\"}".into();
        assert!(!s.supports_plugin_mux(), "gost plain ws");
        s.plugin = "v2ray-plugin".into();
        s.plugin_param = "{}".into();
        assert!(s.supports_plugin_mux(), "mux key missing → YES arm");
        s.plugin_param = "{\"mux\":false}".into();
        assert!(!s.supports_plugin_mux(), "mux false, non-quic mode");
        s.plugin_param = "{\"mux\":false,\"mode\":\"quic\"}".into();
        assert!(s.supports_plugin_mux(), "mux false but quic mode");
        s.plugin_param = "{\"mux\":true}".into();
        assert!(s.supports_plugin_mux());
        s.plugin_param = "{\"mux\":\"true\"}".into();
        assert!(s.supports_plugin_mux(), "NSString boolValue truthiness");
    }

    /// `backendWithServer:group:delegate:` — the standalone funnel wraps a
    /// `needsTLSWrapBackend && supportsPluginMux` node in the TLS-forward
    /// chain; a plain node stays unwrapped.
    #[test]
    fn standalone_plugin_mux_node_gets_the_next_tls_wrap() {
        let r = Registry::builtin();
        // kcptun plugin on a self-TLS type: HTTP2 + kcptun.
        let mut s = node("HTTP2", 8443);
        s.plugin = "kcptun".into();
        let b = r.build_stream(&s, 0).expect("builds");
        let _ = b; // a Chain{HTTP2, TlsBackend}; refuses to dial without a peer.
                   // Plain ss with no plugin: no wrap, a bare backend.
        let plain = node("Shadowsocks", 8388);
        let b = r.build_stream(&plain, 0).expect("builds");
        assert_eq!(b.name(), "Shadowsocks");
        // Self-TLS without pluginMux (Trojan): the backend keeps its own
        // TLS — the funnel does not wrap it.
        let mut t = node("Trojan", 443);
        t.password = "pw".into();
        let b = r.build_stream(&t, 0).expect("builds");
        assert_eq!(b.name(), "Trojan");
    }

    /// `initWithPreTLSWrapBackend:` — the forward CONNECTs the requested
    /// target itself; the `tlsWrap` inner terminates TLS to it.
    #[test]
    fn pre_tls_chain_forwards_dial_the_target() {
        let (relay_port, reached) = chain_tests::socks5_relay();
        let fwd = node("Socks5", relay_port);
        let r = Registry::builtin();
        let forward = r.build(&fwd).expect("forward backend");
        let chain = r.build_pre_tls(forward);
        // Without a TLS peer the handshake fails, but the relay's CONNECT
        // record still proves the forward dialled the *target*, not a node.
        let _ = chain.dial("target.test:443");
        let (host, port) = reached.join().unwrap();
        assert_eq!((host.as_str(), port), ("target.test", 443));
    }

    /// `-[DLWServer finalHost]`/`finalPort`/`parsePort` — the connect
    /// target resolution `backendConnectWithHost:` performs per dial.
    #[test]
    fn final_host_and_port_follow_parseport() {
        let mut srv = node("Shadowsocks", 8443);
        srv.host = "exit.test".into();
        assert_eq!(srv.final_host(), "exit.test");
        assert_eq!(srv.final_port(), 8443);
        assert_eq!(srv.port_ranges(), vec![(8443, 8443)]);

        // `pluginParam.address` wins only as a non-empty string.
        srv.plugin_param = r#"{"address":"hop.test"}"#.into();
        assert_eq!(srv.final_host(), "hop.test");
        srv.plugin_param = r#"{"address":123}"#.into();
        assert_eq!(srv.final_host(), "exit.test");
        srv.plugin_param = r#"{"address":""}"#.into();
        assert_eq!(srv.final_host(), "exit.test");

        // `pluginParam.port` overrides the node port; same string gate.
        srv.plugin_param = r#"{"port":"9000-9002"}"#.into();
        assert_eq!(srv.port_ranges(), vec![(9000, 9002)]);
        for _ in 0..64 {
            assert!((9000..=9002).contains(&srv.final_port()));
        }
        srv.plugin_param = r#"{"port":9000}"#.into();
        assert_eq!(srv.port_ranges(), vec![(8443, 8443)], "number falls back");

        // Comma lists, reversed bounds, `intValue` prefixes, invalid drops.
        srv.plugin_param = r#"{"port":"7000,0,9005-9003,abc,99999,80x"}"#.into();
        assert_eq!(
            srv.port_ranges(),
            // `(lo,hi)` verbatim — reversed bounds stay reversed; `finalPort`'s
            // pick normalizes `[min,max]` like `v6 <= v10` in the binary.
            vec![(7000, 7000), (9005, 9003), (80, 80)],
        );
        for _ in 0..128 {
            let p = srv.final_port();
            assert!(p == 7000 || p == 80 || (9003..=9005).contains(&p));
        }

        // No valid entries → the binary's zeroed `v6`.
        srv.plugin_param = r#"{"port":"0,abc"}"#.into();
        assert_eq!(srv.final_port(), 0);
        srv.plugin_param.clear();
        srv.port = 0;
        assert_eq!(srv.final_port(), 0);
    }

    /// `resolvePtrWithDomain:` inside `lookupHost:port:` — the connect host
    /// is the `[Host]`-rewritten `finalHost`, so `dial_host` (and
    /// `dial_addr`, `connect_server`, the UDP relay target) prefers a
    /// stashed rewrite while `final_host` stays raw for SNI/wrap headers.
    #[test]
    fn dial_host_prefers_the_ptr_rewrite() {
        let mut srv = node("Shadowsocks", 8443);
        srv.host = "exit.test".into();
        assert_eq!(srv.dial_host(), "exit.test");
        srv.plugin_param = r#"{"address":"hop.test"}"#.into();
        assert_eq!(srv.dial_host(), "hop.test");
        srv.ptr_host = Some("mapped.test".into());
        assert_eq!(srv.dial_host(), "mapped.test");
        assert_eq!(srv.final_host(), "hop.test", "raw form unchanged");
        assert_eq!(srv.dial_addr().host, "mapped.test");
    }

    /// `intValue` — leading whitespace/sign/digits, else 0.
    #[test]
    fn ns_int_value_is_nsfoundation_intvalue() {
        assert_eq!(ns_int_value("8443"), 8443);
        assert_eq!(ns_int_value("  8080 "), 8080);
        assert_eq!(ns_int_value("+53"), 53);
        assert_eq!(ns_int_value("-7"), -7);
        assert_eq!(ns_int_value("8000-8100"), 8000);
        assert_eq!(ns_int_value("abc"), 0);
        assert_eq!(ns_int_value(""), 0);
        assert_eq!(ns_int_value("12x9"), 12);
    }

    /// `build_stream`'s plugin-TLS arm: `plugin=gost route=tls` on a plain
    /// socket lifts the exit connection into `TlsBackend::plugin` — the
    /// wire opens with a TLS ClientHello to the plugin peer, not the
    /// Shadowsocks salt. `route=ws` keeps the plugin WS chain's GET.
    #[test]
    fn plugin_tls_route_arms_the_forward_tls_leg() {
        for (route, tls) in [("tls", true), ("ws", false)] {
            let l = TcpListener::bind("127.0.0.1:0").unwrap();
            let port = l.local_addr().unwrap().port();
            let seen = std::thread::spawn(move || {
                let (mut c, _) = l.accept().unwrap();
                c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                    .unwrap();
                let mut b = [0u8; 3];
                c.read_exact(&mut b).unwrap();
                b
            });
            let mut srv = node("Shadowsocks", port);
            srv.plugin = "gost".into();
            srv.plugin_param = format!(r#"{{"route":"{route}"}}"#);
            let b = Registry::builtin().build_stream(&srv, 0).unwrap();
            // The dial rides a detached thread: for `tls` the handshake
            // stalls awaiting a ServerHello the probe never sends — the
            // wire bytes are the assertion, not dial's return.
            std::thread::spawn(move || drop(b.dial("app.test:443")));
            let head = seen.join().unwrap();
            if tls {
                assert_eq!(&head[..2], &[0x16, 0x03], "route={route}: TLS record");
            } else {
                // `route=ws` takes the plugin WS chain — the upgrade GET.
                assert_eq!(head[0], b'G', "route={route}: HTTP GET");
            }
        }
    }
}

#[cfg(test)]
mod mux_dispatch_tests {
    use super::*;

    fn s(kind: &str) -> Server {
        Server {
            kind: kind.into(),
            ..Server::default()
        }
    }

    /// `-[DLWServer supportsMux]` — the mux=1 gate: everything except xtls
    /// and Snell v<4 (v2 exempted); mux=0 → the type/obfs/plugin list only.
    #[test]
    fn supports_mux_matches_the_binary_gate() {
        // mux=1: every type is mux-capable...
        for kind in ["Vmess", "VLESS", "Shadowsocks", "Brook", "Trojan", "HTTP"] {
            let mut srv = s(kind);
            srv.mux = true;
            assert!(srv.supports_mux(), "{kind} mux=1");
        }
        // ...except xtls...
        let mut srv = s("VLESS");
        srv.mux = true;
        srv.xtls = 1;
        assert!(!srv.supports_mux(), "xtls gates mux off");
        // ...and Snell v<4 — except v2 which is exempted.
        for (v, want) in [(1, false), (2, true), (3, false), (4, true), (5, true)] {
            let mut srv = s("Snell");
            srv.mux = true;
            srv.version = v;
            assert_eq!(srv.supports_mux(), want, "snell v{v} mux=1");
        }
        // mux=0: only Snell v2 and the fixed type list.
        let mut srv = s("Snell");
        srv.version = 2;
        assert!(srv.supports_mux(), "snell v2 muxes without reuse");
        for v in [1, 3, 4, 5] {
            let mut srv = s("Snell");
            srv.version = v;
            assert!(!srv.supports_mux(), "snell v{v} without reuse");
        }
        for kind in [
            "TUIC",
            "Mieru",
            "SSH",
            "AnyTLS",
            "Juicity",
            "HTTP3",
            "TrustTunnel",
        ] {
            assert!(s(kind).supports_mux(), "{kind} is always mux-capable");
        }
        let mut srv = s("Hysteria2");
        assert!(srv.supports_mux(), "Hysteria* prefix");
        srv = s("Hysteria");
        assert!(srv.supports_mux());
        // mux=0 on a non-listed type → no.
        assert!(!s("Vmess").supports_mux());
        assert!(!s("Shadowsocks").supports_mux());
        // obfs list entries qualify even with mux=0.
        for obfs in ["mkcp", "quic", "xhttp"] {
            let mut srv = s("Vmess");
            srv.obfs = obfs.into();
            assert!(srv.supports_mux(), "obfs={obfs}");
        }
        let mut srv = s("Vmess");
        srv.obfs = "h2".into();
        assert!(srv.supports_mux(), "obfs=h2 via supportsHTTP2");
        // plugin mux: kcptun/cloak unconditionally; v2ray-plugin's rules.
        for plugin in ["kcptun", "cloak"] {
            let mut srv = s("Shadowsocks");
            srv.plugin = plugin.into();
            assert!(srv.supports_mux(), "plugin={plugin}");
        }
        let mut srv = s("Shadowsocks");
        srv.plugin = "v2ray-plugin".into();
        assert!(srv.supports_mux(), "v2ray-plugin without a mux key");
        srv.plugin_param = r#"{"mux":false}"#.into();
        assert!(!srv.supports_mux(), "explicit mux=0 disables it");
        srv.plugin_param = r#"{"mux":false,"mode":"quic"}"#.into();
        assert!(srv.supports_mux(), "mode=quic still qualifies");
        // gost: route m* or quic.
        let mut srv = s("Shadowsocks");
        srv.plugin = "gost".into();
        srv.plugin_param = r#"{"route":"mwss"}"#.into();
        assert!(srv.supports_mux());
        srv.plugin_param = r#"{"route":"tls"}"#.into();
        assert!(!srv.supports_mux());
    }

    /// `-[DLWServer supportsWebsocketTLS:]` — gost `route=ws|wss` arms the
    /// chain wrap with the wss TLS flag; v2ray-plugin only wraps for
    /// `mode=websocket` with a present-but-falsy `mux`.
    #[test]
    fn websocket_tls_wraps_only_the_plugin_routes_the_binary_wraps() {
        let mut srv = s("Shadowsocks");
        srv.plugin = "gost".into();
        srv.plugin_param = r#"{"route":"ws"}"#.into();
        assert_eq!(srv.supports_websocket_tls(), Some(false));
        srv.plugin_param = r#"{"route":"wss"}"#.into();
        assert_eq!(srv.supports_websocket_tls(), Some(true));
        // The m* routes are `DLWGostSession` mux, never the WS chain.
        for route in ["mws", "mwss", "mtls", "quic", "tls"] {
            srv.plugin_param = format!(r#"{{"route":"{route}"}}"#);
            assert_eq!(srv.supports_websocket_tls(), None, "route={route}");
        }
        srv.plugin_param.clear();
        assert_eq!(srv.supports_websocket_tls(), None, "bare gost");

        let mut srv = s("Shadowsocks");
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = r#"{"mode":"websocket","mux":false}"#.into();
        assert_eq!(srv.supports_websocket_tls(), Some(false));
        srv.plugin_param = r#"{"mode":"websocket","mux":false,"tls":true}"#.into();
        assert_eq!(srv.supports_websocket_tls(), Some(true));
        srv.plugin_param = r#"{"mode":"websocket","mux":"0","tls":"1"}"#.into();
        assert_eq!(srv.supports_websocket_tls(), Some(true));
        // mux absent → the mux session owns it; truthy → same.
        srv.plugin_param = r#"{"mode":"websocket"}"#.into();
        assert_eq!(srv.supports_websocket_tls(), None);
        srv.plugin_param = r#"{"mode":"websocket","mux":true}"#.into();
        assert_eq!(srv.supports_websocket_tls(), None);
        srv.plugin_param = r#"{"mode":"quic","mux":false}"#.into();
        assert_eq!(srv.supports_websocket_tls(), None);

        srv.plugin = "obfs-local".into();
        assert_eq!(srv.supports_websocket_tls(), None);

        // `route=ws` under a mux flag takes the mux socket — `sessionClass`
        // picks `DLWGostSession` (which reads no `ws`/`wss` arm), so
        // `build_stream`'s callsite gate suppresses the WS wrap.
        srv.plugin = "gost".into();
        srv.mux = true;
        srv.plugin_param = r#"{"route":"ws"}"#.into();
        assert_eq!(srv.supports_websocket_tls(), Some(false));
        assert_eq!(srv.socket_kind(false), SocketKind::Mux);
        srv.mux = false;
        assert_eq!(srv.socket_kind(false), SocketKind::Plain);
    }

    /// `-[DLWServer supportsPluginTLS]` — `plugin=shadow-tls`, or a
    /// `pluginParam` dict carrying `mode=quic`/`route=tls`/`route=wss`.
    /// Anything else (no dict, other routes) leaves it NO.
    #[test]
    fn plugin_tls_matches_the_binary_predicate() {
        let mut srv = s("Shadowsocks");
        assert!(!srv.supports_plugin_tls(), "no plugin → NO");
        srv.plugin = "shadow-tls".into();
        assert!(srv.supports_plugin_tls(), "shadow-tls unconditionally");
        srv.plugin = "gost".into();
        assert!(!srv.supports_plugin_tls(), "no pluginParam → NO");
        srv.plugin_param = r#"{"route":"tls"}"#.into();
        assert!(srv.supports_plugin_tls(), "route=tls");
        srv.plugin_param = r#"{"route":"wss"}"#.into();
        assert!(srv.supports_plugin_tls(), "route=wss");
        srv.plugin_param = r#"{"route":"ws"}"#.into();
        assert!(!srv.supports_plugin_tls(), "route=ws is not TLS");
        srv.plugin_param = r#"{"route":"mws"}"#.into();
        assert!(!srv.supports_plugin_tls(), "mux route is not TLS");
        srv.plugin_param = "garbage".into();
        assert!(!srv.supports_plugin_tls(), "unparsable dict → NO");
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = r#"{"mode":"quic"}"#.into();
        assert!(srv.supports_plugin_tls(), "mode=quic");
        srv.plugin_param = r#"{"mode":"websocket"}"#.into();
        assert!(!srv.supports_plugin_tls(), "websocket mode → NO");
    }

    /// `supportsUdp`/`supportsOverUdp`/`supportsRelay`/`supportsFinalRelay`
    /// — the type tables and the plugin/other-address gating the UDP
    /// tunnel consults before relaying.
    #[test]
    fn udp_relay_eligibility_matches_the_binary() {
        for kind in [
            "Shadowsocks",
            "ShadowsocksR",
            "Vmess",
            "VLESS",
            "Socks5",
            "SSocks5",
            "Brook",
            "Trojan",
            "AnyTLS",
            "Sudoku",
            "TUIC",
            "Mieru",
            "Juicity",
            "WireGuard",
            "OpenConnect",
            "TrustTunnel",
            "MASQUE",
            "SSH",
            "Relay",
            "Hysteria",
            "Hysteria2",
        ] {
            assert!(s(kind).supports_udp(), "{kind}");
        }
        for kind in ["HTTP", "HTTP2", "HTTP3", "DIRECT"] {
            assert!(!s(kind).supports_udp(), "{kind}");
        }
        let mut snell = s("Snell");
        snell.proto = "2".into();
        assert!(!snell.supports_udp(), "Snell proto<=2");
        snell.proto = "3".into();
        assert!(snell.supports_udp(), "Snell proto>2");

        assert!(s("Shadowsocks").supports_over_udp());
        assert!(s("ShadowsocksR").supports_over_udp());
        assert!(!s("Vmess").supports_over_udp());
        // Brook carries native UDP only while `obfs` doesn't start with
        // `ws` — a websocket Brook relays UDP over its TCP carrier.
        let mut brook = s("Brook");
        assert!(brook.supports_over_udp());
        brook.obfs = "wss".into();
        assert!(!brook.supports_over_udp(), "Brook ws*");
        // `upgrade` spells Brook's websocket obfs `ws` — the spelling the
        // `hasPrefix:@"ws"` gate actually sees on an ingested node.
        brook.obfs = "ws".into();
        assert!(!brook.supports_over_udp(), "Brook ws");

        // supportsRelay — `udp && supportsUdp`, or `uot` on h2/h3/Sudoku.
        let mut ss = s("Shadowsocks");
        assert!(!ss.supports_relay(), "no udp flag");
        ss.udp = 1;
        assert!(ss.supports_relay());
        let mut h2 = s("HTTP2");
        h2.uot = 1;
        assert!(h2.supports_relay(), "uot on HTTP2");
        let mut vmess = s("Vmess");
        vmess.uot = 1;
        assert!(!vmess.supports_relay(), "uot on Vmess is not listed");
        assert!(!s("HTTP").supports_relay(), "uot unset, udp unset");

        // supportsFinalRelay — plugin membership gates a plain endpoint.
        let mut g = s("Shadowsocks");
        g.udp = 1;
        assert!(g.supports_final_relay(), "no plugin → yes");
        g.plugin = "gost".into();
        assert!(!g.supports_final_relay(), "plugin, same endpoint → no");
        g.plugin_param = r#"{"address":"cdn.test"}"#.into();
        assert!(g.supports_final_relay(), "plugin other-address → yes");
        g.plugin_param = r#"{"port":"9000"}"#.into();
        assert!(g.supports_final_relay(), "plugin other-port → yes");
        g.plugin_param.clear();
        g.uot = 1;
        assert!(g.supports_final_relay(), "uot plugin → yes");
        g.uot = 0;
        g.plugin = "obfs-local".into();
        assert!(g.supports_final_relay(), "non-listed plugin → yes");

        // hasOtherPluginAddress — string compare on both axes.
        let mut h = s("Shadowsocks");
        h.port = 8388;
        h.host = "n.test".into();
        assert!(!h.has_other_plugin_address(), "no pluginParam");
        h.plugin_param = "{}".into();
        assert!(!h.has_other_plugin_address(), "empty dict");
        h.plugin_param = r#"{"port":"8388"}"#.into();
        assert!(!h.has_other_plugin_address(), "same port");
        h.plugin_param = r#"{"address":"n.test","port":"8388"}"#.into();
        assert!(!h.has_other_plugin_address(), "same endpoint verbatim");
        h.plugin_param = r#"{"address":"other.test"}"#.into();
        assert!(h.has_other_plugin_address());
    }

    /// `-[DLWServer supportsTFO]` — `tfo` counts only on `plugin=none`;
    /// otherwise `pluginParam["tfo"].boolValue` answers (absent → NO).
    #[test]
    fn supports_tfo_matches_the_binary_gate() {
        let mut srv = s("Shadowsocks");
        srv.tfo = 1;
        assert!(!srv.supports_tfo(), "tfo without plugin=none falls through");
        srv.plugin = "none".into();
        assert!(srv.supports_tfo(), "tfo=1 + plugin=none");
        srv.tfo = 0;
        assert!(!srv.supports_tfo(), "tfo unset");
        srv.plugin_param = r#"{"tfo":true}"#.into();
        assert!(srv.supports_tfo(), "pluginParam override");
        srv.plugin_param = r#"{"tfo":"yes"}"#.into();
        assert!(srv.supports_tfo(), "NSString boolValue");
        srv.plugin_param = "{}".into();
        assert!(!srv.supports_tfo(), "absent key → NO");
    }

    /// `-[DLWChainSocket setServer:]`'s tail — `setFastOpenEnabled:` is
    /// skipped when `supportsPluginForward` (`plugin=shadow-tls`), so the
    /// socket-level TFO verdict is forced NO there even when
    /// `pluginParam.tfo` would otherwise answer YES.
    #[test]
    fn socket_fast_open_suppressed_for_plugin_forward() {
        let mut srv = s("Shadowsocks");
        srv.plugin_param = r#"{"tfo":true}"#.into();
        assert!(
            srv.socket_fast_open(),
            "ordinary plugin keeps pluginParam.tfo"
        );
        srv.plugin = "shadow-tls".into();
        assert!(!srv.socket_fast_open(), "shadow-tls never arms TFO");
        srv.plugin = "none".into();
        srv.plugin_param.clear();
        srv.tfo = 1;
        assert!(srv.socket_fast_open(), "plugin=none + tfo=1");
    }

    /// `supportsUdpOnly`/`supportsDatagram`/`supportsIPOnly` type lists.
    #[test]
    fn udp_only_datagram_ip_only_type_lists() {
        for kind in ["Hysteria", "Hysteria2", "TUIC", "Juicity", "WireGuard"] {
            let srv = s(kind);
            assert!(srv.supports_udp_only(), "{kind} udp-only");
            assert!(srv.supports_datagram(), "{kind} datagram");
        }
        let mut srv = s("Shadowsocks");
        assert!(!srv.supports_udp_only() && !srv.supports_datagram());
        srv.plugin = "kcptun".into();
        assert!(srv.supports_udp_only(), "kcptun plugin");
        srv.plugin = "none".into();
        srv.obfs = "quic".into();
        assert!(srv.supports_udp_only(), "obfs=quic");
        srv.obfs.clear();
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = r#"{"mode":"quic"}"#.into();
        assert!(srv.supports_udp_only(), "v2ray mode=quic");
        srv.plugin_param = r#"{"mode":"websocket"}"#.into();
        assert!(!srv.supports_udp_only(), "v2ray ws is not udp-only");
        // Mieru is datagram-capable but NOT udp-only (it speaks TCP too).
        let m = s("Mieru");
        assert!(m.supports_datagram() && !m.supports_udp_only());
        assert!(s("TrustTunnel").supports_ip_only());
        assert!(!s("Trojan").supports_ip_only());
    }

    /// `-[DLWServer parseFragment]` — the spec rides `reserved`, gated on
    /// `maybeSupportTLS`; a non-TLS node's spec parses to disabled.
    #[test]
    fn fragment_cfg_follows_reserved_and_the_tls_gate() {
        let mut srv = s("Shadowsocks");
        srv.reserved = "1,10-20,30-40".into();
        assert!(
            !srv.fragment_cfg().enabled,
            "no TLS capability → fragment nil"
        );
        srv.tls = true;
        let c = srv.fragment_cfg();
        assert!(c.enabled && c.length_min == 10 && c.length_max == 20);
        assert_eq!((c.interval_min, c.interval_max), (30, 40));
        // `pluginParam.tls` alone arms it too (`maybeSupportTLS`).
        let mut p = s("Shadowsocks");
        p.plugin_param = r#"{"tls":true}"#.into();
        p.reserved = "1,10-20,30-40".into();
        assert!(p.fragment_cfg().enabled, "plugin tls flag");
        // `fragment=` remains an ingest alias when `reserved` is empty.
        let mut a = s("Trojan");
        a.fragment = "1,10-20,30-40".into();
        assert!(a.fragment_cfg().enabled, "fragment alias");
        a.reserved = "0,1-2,3-4".into();
        assert!(
            !a.fragment_cfg().enabled,
            "reserved wins over the alias (binary reads reserved)"
        );
    }

    /// `-[DLWServer maybeSupportsHTTP2]` — `h2` set, not already HTTP2,
    /// non-ws obfs, backend TLS armed, no websocket-plugin route.
    #[test]
    fn maybe_supports_http2_matches_the_binary_gate() {
        let mut srv = s("Vmess");
        srv.h2 = true;
        assert!(!srv.maybe_supports_http2(), "no backend TLS");
        srv.tls = true;
        assert!(srv.maybe_supports_http2());
        // Already-HTTP2 kinds can't switch.
        let mut h2 = s("HTTP2");
        h2.h2 = true;
        assert!(!h2.maybe_supports_http2());
        // ws-family obfs stays out.
        for obfs in ["websocket", "ws", "wss"] {
            let mut w = s("Vmess");
            w.h2 = true;
            w.tls = true;
            w.obfs = obfs.into();
            assert!(!w.maybe_supports_http2(), "{obfs}");
        }
        // A websocket-plugin route keeps the ws backend.
        let mut p = s("Vmess");
        p.h2 = true;
        p.tls = true;
        p.plugin = "gost".into();
        p.plugin_param = r#"{"route":"ws"}"#.into();
        assert!(!p.maybe_supports_http2(), "gost route=ws");
        p.plugin_param = r#"{"route":"tls"}"#.into();
        assert!(
            p.maybe_supports_http2(),
            "route=tls is pluginTLS, not the ws arm"
        );
        // `h2` unset → never.
        let mut off = s("Vmess");
        off.tls = true;
        assert!(!off.maybe_supports_http2());
    }

    /// `-[DLWBackend canSwitchToHTTP2]` — `promote_http2` produces the
    /// switched clone (`obfs=h2`, `h2_switched`, `supportsHTTP2` armed on
    /// the copy) and leaves the original untouched; the predicate-false
    /// cases return `None`.
    #[test]
    fn promote_http2_returns_the_switched_clone() {
        let mut srv = s("Shadowsocks");
        srv.h2 = true;
        srv.tls = true;
        let promoted = srv.promote_http2().expect("promotable");
        assert_eq!(promoted.obfs, "h2");
        assert!(promoted.h2_switched);
        assert!(promoted.supports_http2());
        // The original is unmutated — the binary mutates the live socket's
        // server, not the config entry.
        assert!(!srv.supports_http2());
        assert!(!srv.h2_switched);
        // The switched clone is itself `supportsHTTP2` → no re-promotion.
        assert!(promoted.promote_http2().is_none());
        // Every predicate-false shape stays `None`. Vmess is the kind that
        // needs the `tls` flag — `Trojan` is a self-TLS type by kind alone.
        let mut n = s("Vmess");
        assert!(n.promote_http2().is_none(), "h2 flag unset");
        n.h2 = true;
        assert!(n.promote_http2().is_none(), "no backend TLS");
        n.obfs = "websocket".into();
        n.tls = true;
        assert!(n.promote_http2().is_none(), "ws obfs excluded");
        // A self-TLS kind promotes on `h2` alone — no `tls` flag needed.
        let mut n = s("Trojan");
        n.h2 = true;
        assert!(n.promote_http2().is_some(), "Trojan is backendTLS by kind");
    }

    /// `tlsSettingsWithPeer` through `H2Pool::alpn` — the promoted node's
    /// first connection suppresses the `[h2, http/1.1]` default (its TLS
    /// handshake ran pre-switch); later connections offer it, and a
    /// configured `alpn=` list always wins verbatim.
    #[test]
    fn h2_pool_alpn_suppresses_only_the_first_promoted_connect() {
        let mut srv = s("Trojan");
        srv.h2 = true;
        // Trojan is a self-TLS kind — `h2` alone promotes.
        let promoted = srv.promote_http2().expect("promotable");
        let pool = H2Pool::new(&promoted);
        assert!(
            pool.alpn(&promoted).is_empty(),
            "first connect negotiated pre-switch — no h2 default"
        );
        assert_eq!(
            pool.alpn(&promoted),
            vec![b"h2".to_vec(), b"http/1.1".to_vec()],
            "later connects carry the supportsHTTP2 default"
        );
        // A configured `alpn=` list wins on every connect.
        let mut srv = promoted.clone();
        srv.alpn = "h2, h3".into();
        let pool = H2Pool::new(&srv);
        assert_eq!(
            pool.alpn(&srv),
            vec![b"h2".to_vec(), b"h3".to_vec()],
            "configured alpn on the first connect"
        );
        // A configured (never-promoted) h2 node offers the default from the
        // start — `h2_switched` is unset so no suppression exists.
        let mut srv = s("Vmess");
        srv.obfs = "h2".into();
        let pool = H2Pool::new(&srv);
        assert_eq!(
            pool.alpn(&srv),
            vec![b"h2".to_vec(), b"http/1.1".to_vec()],
            "configured h2 never suppressed"
        );
        // `plugin mode=grpc` is the same configured state — predicate true,
        // obfs empty, no suppression.
        let mut srv = s("Vmess");
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = r#"{"mode":"grpc"}"#.into();
        assert!(srv.supports_http2());
        let pool = H2Pool::new(&srv);
        assert_eq!(pool.alpn(&srv).len(), 2, "plugin-mode default alpn");
    }

    /// `TlsBackend::wrap_alpn` — the wrap-leg `alpns`: configured `alpn=`
    /// verbatim, already-h2 nodes default `[h2, http/1.1]`, a
    /// promotion-pending `h2`-flagged node carries none (its TLS ran
    /// pre-switch), and ordinary nodes carry none.
    #[test]
    fn tls_wrap_alpn_follows_the_server_state() {
        let mut srv = s("Vmess");
        srv.obfs = "h2".into();
        assert_eq!(
            TlsBackend::wrap_alpn(&srv),
            vec![b"h2".to_vec(), b"http/1.1".to_vec()]
        );
        let mut srv = s("Vmess");
        srv.h2 = true;
        srv.tls = true;
        assert!(srv.maybe_supports_http2());
        assert!(
            TlsBackend::wrap_alpn(&srv).is_empty(),
            "promotion pending — pre-switch TLS offered no h2"
        );
        let mut srv = s("Vmess");
        srv.tls = true;
        srv.alpn = "x , y".into();
        assert_eq!(
            TlsBackend::wrap_alpn(&srv),
            vec![b"x".to_vec(), b"y".to_vec()],
            "configured alpn verbatim"
        );
        assert!(TlsBackend::wrap_alpn(&s("Vmess")).is_empty());
    }

    /// `tlsSettingsWithPeer:` evaluates `server.alpns` per connect; a
    /// promotion-pending node's *wrap* therefore sees the post-switch
    /// list (the exit leg's `didConnectToHost:` already ran
    /// `switchToHTTP2` under our build-time model). `next_wrap`'s plugin
    /// and plain arms share the fix.
    #[test]
    fn tls_wrap_alpn_observes_the_promoted_state() {
        let mut srv = s("Vmess");
        srv.h2 = true;
        srv.tls = true;
        let w = TlsBackend::next_wrap(&srv);
        assert_eq!(
            w.alpn,
            vec![b"h2".to_vec(), b"http/1.1".to_vec()],
            "promotion-pending wrap offers the post-switch list"
        );
        // A non-promotable node is untouched.
        let w = TlsBackend::next_wrap(&s("Vmess"));
        assert!(w.alpn.is_empty());
        // Configured `alpn=` still wins verbatim on the promoted view.
        let mut srv = s("Vmess");
        srv.h2 = true;
        srv.tls = true;
        srv.alpn = "h2, dot".into();
        let w = TlsBackend::new(&srv);
        assert_eq!(w.alpn, vec![b"h2".to_vec(), b"dot".to_vec()]);
    }

    /// `tlsSettingsWithPeer`'s `supportsHTTP2` arm (0x1000ae764:242) — a
    /// configured `alpn=` wins only while it already lists `h2`; anything
    /// else is replaced by `[h2, http/1.1]`. On a pre-switch handshake
    /// (`supportsHTTP2` false) the list passes verbatim.
    #[test]
    fn h2_session_alpn_obeys_the_contains_h2_gate() {
        // Configured h2 node + h2-less `alpn=` → forced default.
        let mut srv = s("Vmess");
        srv.obfs = "h2".into();
        srv.alpn = "dot".into();
        assert_eq!(
            srv.h2_session_alpn(false),
            vec![b"h2".to_vec(), b"http/1.1".to_vec()],
            "supportsHTTP2 forces the default over a non-h2 list"
        );
        // Same list verbatim once `h2` is among the entries.
        srv.alpn = "h2, dot".into();
        assert_eq!(
            srv.h2_session_alpn(false),
            vec![b"h2".to_vec(), b"dot".to_vec()]
        );
        // Pre-switch (`connect_promoted` / pending wrap): the
        // `!supportsHTTP2` arm — the configured list rides verbatim.
        srv.alpn = "dot".into();
        assert_eq!(srv.h2_session_alpn(true), vec![b"dot".to_vec()]);
        srv.alpn = String::new();
        assert!(srv.h2_session_alpn(true).is_empty());
        // Ordinary node — `!supportsHTTP2` arm unconditionally.
        let mut srv = s("Vmess");
        srv.alpn = "h2".into();
        assert_eq!(srv.h2_session_alpn(false), vec![b"h2".to_vec()]);
    }

    /// `-[DLWServer alpns]` (0x100061fe4) — `obfs=websocket` forces
    /// `[http/1.1]` on VLESS/Vmess/Trojan even over a configured `alpn=`;
    /// the configured string splits on `[, \t\n\r]` dropping empty runs;
    /// an unset (or all-empty) parse on TrustTunnel / `obfs=xhttp`
    /// defaults `[h2, http/1.1]`; anything else is empty.
    #[test]
    fn alpns_accessor_mirrors_the_binary_arms() {
        for kind in ["VLESS", "Vmess", "Trojan"] {
            let mut srv = s(kind);
            srv.obfs = "websocket".into();
            srv.alpn = "h2".into();
            assert_eq!(
                srv.alpns(),
                vec![b"http/1.1".to_vec()],
                "websocket {kind} forces http/1.1 over configured alpn"
            );
        }
        // Websocket on a kind outside the trio does not fire.
        let mut srv = s("VLESS");
        srv.obfs = "websocket".into();
        assert_eq!(srv.alpns(), vec![b"http/1.1".to_vec()]);
        let mut srv = s("SS");
        srv.obfs = "websocket".into();
        assert!(srv.alpns().is_empty(), "SS+websocket is not in the arm");

        // Charset split — commas, spaces, tabs, newlines; empty runs drop.
        let mut srv = s("Vmess");
        srv.alpn = "h2, http/1.1\th3\n\rdot".into();
        assert_eq!(
            srv.alpns(),
            vec![
                b"h2".to_vec(),
                b"http/1.1".to_vec(),
                b"h3".to_vec(),
                b"dot".to_vec()
            ]
        );
        // All-empty parse on a plain kind → empty (no ALPN extension).
        srv.alpn = " , ".into();
        assert!(srv.alpns().is_empty());
        // …but a TrustTunnel still falls back to the h2 default.
        let mut srv = s("TrustTunnel");
        srv.alpn = " , ".into();
        assert_eq!(
            srv.alpns(),
            vec![b"h2".to_vec(), b"http/1.1".to_vec()],
            "all-empty parse keeps the TrustTunnel default"
        );
        // Unset `alpn=` defaults: TrustTunnel and `obfs=xhttp`.
        let srv = s("TrustTunnel");
        assert_eq!(srv.alpns(), vec![b"h2".to_vec(), b"http/1.1".to_vec()]);
        let mut srv = s("VLESS");
        srv.obfs = "xhttp".into();
        assert_eq!(srv.alpns(), vec![b"h2".to_vec(), b"http/1.1".to_vec()]);
        // Ordinary node → empty.
        assert!(s("Vmess").alpns().is_empty());
    }

    /// `maybeStartTLS`/`startTLSIfNeeded` — the chain leg socket arms TLS
    /// per the leg backend's `backendTlsSettings` gate, not the session's
    /// unconditional answer.
    #[test]
    fn chain_leg_tls_mirrors_the_per_backend_gate() {
        // Trojan legs arm unless `mux` — `backendTlsSettings` has no flag
        // gate for this class.
        let mut srv = s("Trojan");
        srv.obfs = "h2".into();
        assert!(srv.chain_leg_tls());
        srv.mux = true;
        assert!(!srv.chain_leg_tls());
        // Vmess/VLESS: `tls && !mux` with the `obfs=h2|grpc` connect-time
        // clear — a configured h2 leg stays plaintext, a *switched* one
        // keeps the bit its pre-switch server set.
        let mut srv = s("Vmess");
        srv.obfs = "h2".into();
        srv.tls = true;
        assert!(!srv.chain_leg_tls(), "configured h2 cleared the flag");
        srv.h2_switched = true;
        assert!(srv.chain_leg_tls(), "promoted node armed pre-switch");
        // SS: `ssl`/`wss` obfs (flag 0x80) or `supportsBackendTLS` —
        // `tls` alone arms it through `supportsSelfTLS`.
        let mut srv = s("Shadowsocks");
        srv.obfs = "h2".into();
        assert!(!srv.chain_leg_tls());
        srv.tls = true;
        assert!(srv.chain_leg_tls(), "tls flag → supportsBackendTLS");
        // The wrap exclusion: `needsTLSWrapBackend && supportsPluginMux`
        // hands TLS to the `DLWTLSBackend` forward — no leg TLS.
        let mut srv = s("Trojan");
        srv.tls = true;
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = "{}".into();
        assert!(srv.needs_tls_wrap() && srv.supports_plugin_mux());
        assert!(!srv.chain_leg_tls(), "wrapped node — the forward owns TLS");
    }

    /// `-[DLWTLSBackend backendConnectWithHost:onPort:isConnect:]`'s
    /// `!tlsWrap` arm — the next-TLS wrap resolves peer/insecure through
    /// `_backendPluginTlsSettings` when `supportsPlugin`, else
    /// `_backendTlsSettings`.
    #[test]
    fn next_wrap_tls_picks_the_plugin_peer_for_plugin_nodes() {
        // No transport plugin → `backendTlsSettings` (`sni` then `host`).
        let mut srv = s("Vmess");
        srv.tls = true;
        srv.sni = "sni.example".into();
        let w = TlsBackend::next_wrap(&srv);
        assert_eq!(w.sni, "sni.example");
        // A transport plugin → `backendPluginTlsSettings`
        // (`pluginTLSPeerWithAllowInsecure:` — `peer`, then `host`, then
        // `address`; `sni` never participates).
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = r#"{"mode":"websocket","peer":"plugin.example"}"#.into();
        let w = TlsBackend::next_wrap(&srv);
        assert_eq!(w.sni, "plugin.example");
    }

    /// `-[DLWServerECH initWithString:]` + `parseServerECH` — the `ech`
    /// field's mode grammar and the read-site length gates
    /// (`supportsECH`/`supportsRemoteECH`/`rawECH`).
    #[test]
    fn server_ech_follows_init_with_string() {
        // empty → mode 0.
        let e = s("Trojan").server_ech();
        assert_eq!(e.mode, 0);
        // `auto` (case-insensitive) → mode 1 = `supportsECH`.
        let mut srv = s("Trojan");
        srv.ech = " AUTO ".into();
        let e = srv.server_ech();
        assert_eq!(e.mode, 1);
        assert!(srv.supports_ech());
        assert!(!srv.supports_remote_ech());
        // Bare `<host>` with a dot → mode 3, empty resolver.
        let mut srv = s("Trojan");
        srv.ech = "ECH.Example.COM".into();
        let e = srv.server_ech();
        assert_eq!(e.mode, 3);
        assert_eq!(e.lookup_host, "ech.example.com");
        assert_eq!(e.resolver, "");
        assert_eq!(e.cache_key, "ech::ech.example.com");
        assert!(srv.supports_remote_ech());
        // `<host>+<resolver>` URL → mode 3 with the resolver URL kept.
        let mut srv = s("Trojan");
        srv.ech = "Hint.COM+doq://1.2.3.4".into();
        let e = srv.server_ech();
        assert_eq!(e.mode, 3);
        assert_eq!(e.lookup_host, "hint.com");
        assert_eq!(e.resolver, "doq://1.2.3.4");
        assert_eq!(e.cache_key, "ech:doq://1.2.3.4:hint.com");
        // `<resolver>` alone → needsHost → `parseServerECH` fills the
        // TLS peer (here plain `host` — no sni/plugin overrides).
        let mut srv = s("Trojan");
        srv.host = "PEER.example.com".into();
        srv.ech = "https://dns.example/resolve".into();
        let e = srv.server_ech();
        assert_eq!(e.mode, 3);
        assert_eq!(e.lookup_host, "peer.example.com");
        assert_eq!(e.resolver, "https://dns.example/resolve");
        assert_eq!(
            e.cache_key,
            "ech:https://dns.example/resolve:peer.example.com"
        );
        // …and the plugin TLS peer wins when the plugin owns TLS.
        let mut srv = s("Shadowsocks");
        srv.host = "node.example".into();
        srv.plugin = "v2ray-plugin".into();
        srv.plugin_param = "{\"host\":\"PLUGIN.example\",\"route\":\"tls\"}".into();
        srv.ech = "doq://1.2.3.4".into();
        assert!(srv.supports_plugin_tls() && !srv.supports_self_tls());
        let e = srv.server_ech();
        assert_eq!(e.mode, 3);
        assert_eq!(e.lookup_host, "plugin.example");
        // A scheme outside `{https,tls,dot,udp,doq,h2,h3}` → mode 0.
        let mut srv = s("Trojan");
        srv.ech = "ftp://x".into();
        assert_eq!(srv.server_ech().mode, 0);
        // `+` with an empty host part → mode 0.
        let mut srv = s("Trojan");
        srv.ech = " +doq://x".into();
        assert_eq!(srv.server_ech().mode, 0);
        // No `://`, no `.`, valid base64 → mode 2 static config.
        let mut srv = s("Trojan");
        srv.ech = "QUJD".into(); // "ABC"
        let e = srv.server_ech();
        assert_eq!(e.mode, 2);
        assert_eq!(e.static_config.as_deref(), Some(b"ABC".as_ref()));
        // …but `rawECH` requires `ech.length >= 0x46`.
        assert!(srv.raw_ech().is_none(), "short ech field → no rawECH");
        let mut srv = s("Trojan");
        srv.ech = "QUJD".repeat(24); // 96 chars → decodes, length gate passes
        assert_eq!(srv.raw_ech().as_deref(), Some(b"ABC".repeat(24).as_slice()));
        // Invalid base64 → `dataWithBase64String:` nil → mode 0.
        let mut srv = s("Trojan");
        srv.ech = "%%%!!!".into();
        assert_eq!(srv.server_ech().mode, 0);
        // `supportsRemoteECH`'s own `ech.length >= 3` floor.
        let mut srv = s("Trojan");
        srv.ech = "a.".into();
        assert_eq!(srv.server_ech().mode, 3);
        assert!(!srv.supports_remote_ech(), "len 2 < 3 → gate fails");
    }

    /// `-[DLWChainSocket setServer:]` — the socket-type precedence.
    #[test]
    fn socket_kind_follows_set_server() {
        // L3 wins outright.
        for kind in ["WireGuard", "OpenConnect", "MASQUE", "Tailscale"] {
            let mut srv = s(kind);
            srv.mux = true;
            assert_eq!(srv.socket_kind(false), SocketKind::L3, "{kind}");
        }
        // Sudoku datagrams are carved out of both QUIC and mux.
        let mut srv = s("Sudoku");
        srv.mux = true;
        srv.obfs = "quic".into();
        assert_eq!(srv.socket_kind(true), SocketKind::Plain);
        assert_eq!(srv.socket_kind(false), SocketKind::SingleQuic);
        // single QUIC beats mux.
        let mut srv = s("Vmess");
        srv.mux = true;
        srv.obfs = "quic".into();
        assert_eq!(srv.socket_kind(false), SocketKind::SingleQuic);
        // mux — but never for a Snell datagram.
        let mut srv = s("Vmess");
        srv.mux = true;
        assert_eq!(srv.socket_kind(false), SocketKind::Mux);
        assert_eq!(srv.socket_kind(true), SocketKind::Mux);
        let mut srv = s("Snell");
        srv.mux = true;
        srv.version = 4;
        assert_eq!(srv.socket_kind(false), SocketKind::Mux);
        assert_eq!(srv.socket_kind(true), SocketKind::Plain, "snell udp no mux");
        // Plain fallback: no mux support at all.
        assert_eq!(s("Vmess").socket_kind(false), SocketKind::Plain);
        let mut srv = s("VLESS");
        srv.mux = true;
        srv.xtls = 1;
        assert_eq!(srv.socket_kind(false), SocketKind::Plain);
    }

    /// `-[DLWServer sessionClass]` — the dialect each mux socket spawns.
    #[test]
    fn mux_session_kind_matches_session_class() {
        use MuxSessionKind::*;
        let mut srv = s("Vmess");
        srv.mux = true;
        assert_eq!(srv.mux_session_kind(), V2ray);
        srv.plugin = "kcptun".into();
        assert_eq!(srv.mux_session_kind(), Kcp);
        srv.plugin = "cloak".into();
        assert_eq!(srv.mux_session_kind(), Cloak);
        srv.plugin = "gost".into();
        srv.plugin_param = r#"{"route":"mws"}"#.into();
        assert_eq!(srv.mux_session_kind(), Gost);
        let mut srv = s("Trojan");
        srv.mux = true;
        assert_eq!(srv.mux_session_kind(), Gost);
        assert_eq!(s("TUIC").mux_session_kind(), Tuic);
        assert_eq!(s("Juicity").mux_session_kind(), Tuic);
        assert_eq!(s("Mieru").mux_session_kind(), Mieru);
        assert_eq!(s("SSH").mux_session_kind(), Ssh);
        assert_eq!(s("AnyTLS").mux_session_kind(), AnyTls);
        assert_eq!(s("Hysteria2").mux_session_kind(), Hysteria);
        assert_eq!(s("HTTP3").mux_session_kind(), Http3);
        let mut srv = s("Snell");
        srv.mux = true;
        srv.version = 4;
        assert_eq!(srv.mux_session_kind(), Snell);
        // TrustTunnel splits on the h3 ALPN.
        let mut srv = s("TrustTunnel");
        assert_eq!(srv.mux_session_kind(), TrustTunnel);
        srv.alpn = "h3,h2".into();
        assert_eq!(srv.mux_session_kind(), TrustTunnel3);
        // obfs=xhttp overrides the V2ray default; h2 picks HTTP2 first.
        let mut srv = s("Shadowsocks");
        srv.mux = true;
        srv.obfs = "xhttp".into();
        assert_eq!(srv.mux_session_kind(), Xhttp);
        srv.obfs = "h2".into();
        assert_eq!(srv.mux_session_kind(), Http2);
        // Sudoku's native dialect needs the supportsMux path too.
        let mut srv = s("Sudoku");
        srv.mux = true;
        assert_eq!(srv.mux_session_kind(), Sudoku);
        srv.xtls = 1;
        assert_eq!(srv.mux_session_kind(), V2ray, "xtls defeats native mux");
    }

    /// `supportsXudp` is `udp=3` on VLESS/Vmess only.
    #[test]
    fn xudp_gate_is_udp3_on_v2_types() {
        let mut srv = s("VLESS");
        srv.udp = 3;
        assert!(srv.supports_xudp());
        let mut srv = s("Vmess");
        srv.udp = 3;
        assert!(srv.supports_xudp());
        let mut srv = s("Trojan");
        srv.udp = 3;
        assert!(!srv.supports_xudp());
        let mut srv = s("VLESS");
        srv.udp = 2;
        assert!(!srv.supports_xudp());
    }

    /// `serverWithName:` + `backendWithServer:` — the dispatch binds the
    /// running node's backend for `current`, builds and caches the rest,
    /// and a named node carries flows on its own carrier: a CONNECT for the
    /// target arrives at the bound node's relay, not the running one's.
    #[test]
    fn dispatch_binds_per_server_backends() {
        let (relay_port, reached) = chain_tests::socks5_relay();
        let mut cfg = crate::config::Config::default();
        let mut node_b = chain_tests::node("Socks5", relay_port);
        node_b.title = "NODE-B".into();
        let mut current = chain_tests::node("direct", 0);
        current.title = "CURRENT".into();
        cfg.servers = vec![node_b, current.clone()];
        let default = crate::backend::direct::new(&current).unwrap();
        let default: Arc<dyn Backend> = Arc::from(default);
        let dispatch = Dispatch::new(Arc::new(cfg), current, Arc::clone(&default));
        let rules = crate::rules::load("FINAL,PROXY\n").unwrap();
        // The running node answers with the built backend itself.
        let bound = dispatch
            .bound("PROXY", None, &rules)
            .unwrap()
            .server
            .unwrap();
        let picked = dispatch.backend_for(&bound, &rules).unwrap();
        assert!(Arc::ptr_eq(&picked, &default));
        // A named node builds its own backend — a socks5 one here — and a
        // dial through it lands at that node's relay (the CONNECT itself is
        // refused for the unresolvable target, but the request proves which
        // node was asked).
        let bound = dispatch
            .bound("NODE-B", None, &rules)
            .unwrap()
            .server
            .unwrap();
        let picked = dispatch.backend_for(&bound, &rules).unwrap();
        assert_eq!(picked.name(), "socks5");
        let _ = picked.dial("probe.test:443");
        assert_eq!(reached.join().unwrap(), ("probe.test".to_string(), 443));
        // Built once — the cache returns the same object.
        let bound = dispatch
            .bound("NODE-B", None, &rules)
            .unwrap()
            .server
            .unwrap();
        let again = dispatch.backend_for(&bound, &rules).unwrap();
        assert!(Arc::ptr_eq(&picked, &again));
        // A miss binds the running node, group names included.
        let bound = dispatch
            .bound("GROUP-A", None, &rules)
            .unwrap()
            .server
            .unwrap();
        let picked = dispatch.backend_for(&bound, &rules).unwrap();
        assert!(Arc::ptr_eq(&picked, &default));
    }

    /// `proxyNameAtIndex(-1)` → `serverOrGroup` — when the running
    /// selection's name is itself a policy group, `PROXY` is chased through
    /// the group's `policyWithHost:` per flow: a load-balance default
    /// rotates the bound member per destination host.
    #[test]
    fn proxy_binds_through_a_group_default() {
        let mut cfg = crate::config::Config::default();
        let mut a = chain_tests::node("direct", 0);
        a.title = "NODE-A".into();
        let mut b = chain_tests::node("direct", 0);
        b.title = "NODE-B".into();
        // The running node's title is the group name — the binary's
        // `serverOrGroup` being a selected group.
        let mut current = chain_tests::node("direct", 0);
        current.title = "lb".into();
        cfg.servers = vec![a, b, current.clone()];
        let default = crate::backend::direct::new(&current).unwrap();
        let dispatch = Dispatch::new(Arc::new(cfg), current, Arc::from(default));
        let rules =
            crate::rules::load("[Proxy Group]\nlb = load-balance, node-a, node-b\n").unwrap();
        // Distinct hosts rotate through the group's members.
        let first = dispatch
            .bound("PROXY", Some("h1"), &rules)
            .unwrap()
            .server
            .unwrap()
            .title;
        let second = dispatch
            .bound("PROXY", Some("h2"), &rules)
            .unwrap()
            .server
            .unwrap()
            .title;
        assert_eq!(first, "NODE-A");
        assert_eq!(second, "NODE-B");
        // A host that already bound stays bound (the LRU-sticky arm).
        assert_eq!(
            dispatch
                .bound("PROXY", Some("h1"), &rules)
                .unwrap()
                .server
                .unwrap()
                .title,
            "NODE-A"
        );
    }

    /// `serverWithName:group:` answers `nil` for a `DIRECT`/`REJECT`
    /// terminal — but the chased group still reports through the
    /// out-param and the result settles as direct/reject, not on the
    /// running node (`-[DLWScriptStream closeRemoteSocket:withError:]`
    /// then builds its `PolicyFeedback` from `lastResult.group`).
    #[test]
    fn group_chase_to_direct_binds_no_server_but_reports_the_group() {
        let mut cfg = crate::config::Config::default();
        let mut current = chain_tests::node("direct", 0);
        current.title = "CURRENT".into();
        cfg.servers = vec![current.clone()];
        let default = crate::backend::direct::new(&current).unwrap();
        let dispatch = Dispatch::new(Arc::new(cfg), current, Arc::from(default));
        let rules = crate::rules::load("[Proxy Group]\nd = select, DIRECT, node-a\n").unwrap();
        let ans = dispatch.bound("d", None, &rules).unwrap();
        assert!(ans.server.is_none(), "a DIRECT terminal binds no server");
        assert_eq!(ans.group.as_deref(), Some("d"));
        assert_eq!(ans.name.as_deref(), Some("DIRECT"));
        // The same chase fires for the running default policy's name.
        let ans = dispatch.bound("PROXY", None, &rules).unwrap();
        assert!(ans.server.is_some(), "CURRENT's own name binds itself");
    }

    /// `maybeVpnWithHost:` settles a group-chased `REJECT-DROP` terminal
    /// as reject (flag 0x20) with the terminal name on the result —
    /// `isRejectDrop` reads that name.
    #[test]
    fn group_chase_to_reject_drop_settles_with_the_terminal_name() {
        let mut cfg = crate::config::Config::default();
        let mut current = chain_tests::node("direct", 0);
        current.title = "CURRENT".into();
        cfg.servers = vec![current.clone()];
        let default = crate::backend::direct::new(&current).unwrap();
        let dispatch = Dispatch::new(Arc::new(cfg), current, Arc::from(default));
        let rules =
            crate::rules::load("DOMAIN,x.test,r\n[Proxy Group]\nr = select, REJECT-DROP, node-a\n")
                .unwrap();
        let ans = dispatch.bound("r", None, &rules).unwrap();
        assert!(ans.server.is_none());
        assert_eq!(ans.name.as_deref(), Some("REJECT-DROP"));
        let mut d = rules.routing_rule_of_domain_ip_port(Some("x.test"), None, 443);
        rules.settle_server_with_group(&mut d, Some(ans));
        assert!(d.is_reject(), "nil server + REJECT-DROP terminal rejects");
        assert!(d.is_reject_drop(), "the terminal name rides the result");
        assert_eq!(d.group.as_deref(), Some("r"));
    }
}
