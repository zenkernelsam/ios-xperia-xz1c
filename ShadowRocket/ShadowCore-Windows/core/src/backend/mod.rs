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
    /// session streams on v2 always and on v4–v6 when set.
    #[serde(default)]
    pub mux: bool,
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
        }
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
        build: Some(http2::new),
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
        build: Some(http2::new),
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
            ("HTTP2", "HTTP3"),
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
