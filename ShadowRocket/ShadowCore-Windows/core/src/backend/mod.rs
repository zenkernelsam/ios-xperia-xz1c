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
pub mod direct;
pub mod gfwpress;
pub mod gost;
pub mod http;
pub mod http2;
pub mod http3;
pub mod hysteria;
pub mod lua;
pub mod masque;
pub mod mieru;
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
    #[serde(default)]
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
    /// DER certificate pinned as the trust anchor, for a self-signed node.
    /// Empty means no pin, which is refused rather than silently made insecure.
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
    pub xtls: bool,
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
    /// peer's base64 x25519 public key.
    #[serde(default)]
    pub public_key: String,
    /// `privateKey` in the original's server description — our base64 x25519
    /// static private key.
    #[serde(default)]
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
    /// `hpkp` in the original's server description — the SSH host-key pin:
    /// base64 of the expected SHA-256 fingerprint of the wire host-key blob.
    /// Only checked when the decoded length is exactly 32 bytes.
    #[serde(default)]
    pub hpkp: String,
    /// `uuid` in the original's server description — the per-node identifier
    /// OpenConnect sends as `<device-id unique-id>` in config-auth bodies.
    #[serde(default)]
    pub uuid: String,
    /// `h2` in the original's server description — MASQUE's transport
    /// selector: unset rides HTTP/3 over QUIC, set rides HTTP/2 over TCP+TLS.
    #[serde(default)]
    pub h2: bool,
    /// `link` in the original's server description — MASQUE's CONNECT-IP
    /// request URI (`https://cloudflareaccess.com` when empty).
    #[serde(default)]
    pub link: String,
    /// `allowInsecure` in the original's server description — skips the
    /// peer public-key pin check (MASQUE) or certificate validation.
    #[serde(default, rename = "allowInsecure")]
    pub allow_insecure: bool,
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
            xtls: false,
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
            h2: false,
            link: String::new(),
            allow_insecure: false,
            title: String::new(),
            chain: String::new(),
            mport: String::new(),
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
                Some(v) => {
                    v.as_bool().unwrap_or(false)
                        || self.plugin_param_get("mode").as_deref() == Some("quic")
                }
            },
            _ => false,
        }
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
        let version = self.version as i64;
        if self.mux {
            let gated = if self.xtls {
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
            && !self.xtls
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
            if self.alpn.split(',').any(|a| a.trim() == "h3") {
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
        let json = self.obfs_param.starts_with('{') && self.obfs_param.ends_with('}');
        let host = if json {
            serde_json::from_str::<serde_json::Value>(&self.obfs_param)
                .ok()
                .and_then(|v| v.get("host")?.as_str().map(str::to_string))
                .unwrap_or_default()
        } else {
            self.obfs_param.clone()
        };
        if host.is_empty() {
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

    /// The raw JSON value for a `pluginParam` key (`mux` arrives as a bool,
    /// not a string).
    fn plugin_param_raw(&self, key: &str) -> Option<serde_json::Value> {
        if self.plugin_param.is_empty() {
            return None;
        }
        serde_json::from_str::<serde_json::Value>(&self.plugin_param)
            .ok()?
            .get(key)
            .cloned()
    }
}

/// The DLWBackend contract collapsed to one call; handshake rides in Dial.
pub trait Backend: Send + Sync {
    fn name(&self) -> &str;
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>>;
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
    /// The descriptor a poll loop watches, when the channel has one.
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
}

/// `-[DLWServer sessionClass]`'s TrustTunnel arm: `h3` in the server's ALPN
/// list selects `DLWTrustTunnel3Session` — the HTTP/3 engine — while any
/// other list is `DLWTrustTunnelSession` on HTTP/2.
fn trust_tunnel(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.alpn.split(',').any(|a| a.trim() == "h3") {
        http3::new(srv)
    } else {
        http2::new(srv)
    }
}

/// Builds a backend from its server description.
pub type Builder = fn(&Server) -> Result<Box<dyn Backend>, String>;

/// Chains may nest this deep before the factory refuses (§2.7).
pub const MAX_DEPTH: u8 = 9;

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
                depth: depth + 1,
            }))
        } else {
            Ok(inner)
        }
    }
}

/// Wraps a backend so the next hop goes through this node's outbound
/// (`DLWChainBackend`). Dispatch still reaches the wrapped backend, so the
/// chain change is transparent to callers.
pub struct Chain {
    inner: Box<dyn Backend>,
    /// How deep this chain sits; carried so a nested build can enforce the cap.
    pub depth: u8,
}

impl Backend for Chain {
    fn name(&self) -> &str {
        self.inner.name()
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        self.inner.dial(target)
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
        self.inner.dial_udp(host, port, atyp, quic_matched)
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
        srv.xtls = true;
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
        srv.xtls = true;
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
        srv.xtls = true;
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
}
