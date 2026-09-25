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

pub mod direct;
pub mod front;
/// mKCP as a transport: the node connection is a datagram socket (`Server.kcp`, Xray's `network: "kcp"`).
pub mod kcptun;
pub mod lua_backend;
pub mod mkcp;
/// The mux backend: one node connection, every flow a stream on it (`DLWServer mux`, `mux_pool`).
#[cfg(unix)]
pub mod mux;
pub mod snell;
/// Snell's obfuscation (`obfs=http|tls`), which is a transport wrapper rather than a record layer.
pub(crate) mod snell_obfs;
pub mod socks5;
pub mod ss;
pub mod trojan;
pub mod vless_enc;
pub mod vmess;

use crate::io_util::Stream;
use std::io;
use std::net::TcpStream;
use std::time::Duration;

/// Outbound node description (subset of DLWServer).
///
/// Field names follow the JSON a Shadowrocket config uses, so a real node
/// config deserialises into this directly.
#[derive(Clone, Debug, serde::Serialize, serde::Deserialize)]
pub struct Server {
    #[serde(rename = "type")]
    pub kind: String,
    /// What a config calls this node. Empty is an unnamed node, which a group's member cannot refer to.
    ///
    /// The engine's members are `serverId`s into its own store (§6.20) and a node here carries its name
    /// with it instead, because this kernel's nodes come from one config rather than from a database.
    #[serde(default)]
    pub name: String,
    #[serde(default)]
    pub host: String,
    #[serde(default)]
    pub port: u16,
    /// The user half of a credential pair. The engine's own server object carries one - §3.5 injects
    /// `settings={user,password,method}` into a Lua script and §6.5 reads `server.user` for TUIC - and
    /// a backend that authenticates with a pair (SOCKS5's RFC 1929) needs it as much as a password.
    #[serde(default)]
    pub user: String,
    #[serde(default)]
    pub password: String,
    /// The version a node speaks where the protocol has several (`proto=`, as the engine's own client
    /// reads it: a *string*, and it defaults to `"1"` for Snell). Empty means the node said nothing,
    /// which a backend whose versions are not interchangeable has to refuse rather than guess - Snell's
    /// v1-v3 path is a different cipher stack from v4's, and `backend::snell` says so by name.
    #[serde(default)]
    pub proto: String,
    /// The mode a v6 node runs in (`v6_mode=`, the engine's `-[DLWSnellBackend v6Mode]`): `unshaped`
    /// and `unsafe-raw` are the two that do not shape, and the shaped default is refused by name - an
    /// empty value is that default, so it is refused with the reason rather than guessed at.
    #[serde(default)]
    pub v6_mode: String,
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
    /// The connection's obfuscation (§2.8's keyword table): `ws`/`wss` today. Empty is none, and a
    /// keyword that is recorded but not built is refused rather than ignored.
    #[serde(default)]
    pub obfs: String,
    /// The name the obfuscation presents, which is the spec's `obfsHost`: a node behind a CDN is
    /// reached by a name that is not the one it dials.
    #[serde(default, alias = "obfsHost")]
    pub obfs_host: String,
    /// The path the obfuscation asks for, which is the spec's `path`.
    #[serde(default)]
    pub path: String,
    /// The ECH config list to ask with, base64, exactly as an HTTPS record carries it (RFC 9460 §7.5).
    ///
    /// The engine's node dictionary has the same field (`ech`/`rawECH`); empty means the handshake is
    /// an ordinary one, and a value that does not parse is refused at build time rather than dropped.
    #[serde(default)]
    pub ech: String,
    /// The front proxy to reach this node through (`front::Front`), when the configuration names one.
    ///
    /// The engine's chain proxy is one setting that applies to every node (`ChainProxy` in its app
    /// group), and multi-hop is that hop nested - which is why this travels on the node description
    /// rather than being a layer each backend knows about: a backend asks for the node, and the front is
    /// what makes it reachable. `direct` ignores it, because a direct connection has no node to reach.
    #[serde(default)]
    pub front: Option<front::Front>,
    /// Which UDP-over-TCP framing the node wants (`uot=1|2`; the engine's `server.uot`).
    ///
    /// Zero means the node is not asked for datagrams at all: the two framing are not compatible
    /// (`isUoTVersion2` is `isDatagram && uot == 2`), so a caller that guessed would send frames the
    /// node reads as something else. `analysis/FORMATS_RECOVERED.md` §8 has both layouts.
    #[serde(default)]
    pub uot: u8,
    /// VLESS Encryption (`encryption=`, §6.2 corrected), for a node that expects it.
    ///
    /// A node is asked in the clear or encrypted, never both: the value is the whole setting
    /// (`mlkem768x25519plus.<mode>.<rtt>.<key>`), empty means a plain VLESS head, and anything else
    /// is refused where the backend is built rather than at the first byte of a flow.
    #[serde(default)]
    pub encryption: String,
    /// Which datagram framing the node was asked for (`udp=3` is XUDP, the engine's `supportsXudp`).
    ///
    /// Zero means it was never asked for datagrams at all: the framings are not interchangeable, so a
    /// caller that guessed would write bytes the node reads as something else.
    #[serde(default)]
    pub udp: u8,
    /// The Lua script that implements this node's protocol (`script=`, `type=Lua`).
    ///
    /// The engine keeps the same thing on its own node description and reaches `DLWLuaBackend` through
    /// it; here it is a path, and the file is what writes the handshake and decides what to do with the
    /// bytes in each direction. Empty means this is not a Lua node, and a `Lua` node without one is
    /// refused where it is built.
    #[serde(default)]
    pub script: String,
    /// Whether every flow through this node is a stream on one shared mux connection (`mux=`, the
    /// engine's `-[DLWServer mux]`).
    ///
    /// How a mux node is reached, and which types report the capability: a `Snell` whose `proto` is 2
    /// without `xtls` is the one the engine excludes, and `xtls` is not a field this kernel's node
    /// carries, so the refusal is stated per type here instead.
    #[serde(default)]
    pub mux: bool,
    /// Whether this node is reached over mKCP (`kcp=1`, Xray's `network: "kcp"`).
    ///
    /// A datagram transport: the node is a UDP address, and what runs above it is
    /// `backend::mkcp`'s stream. It takes the place of the TCP connect entirely, so a node that asks
    /// for both mKCP and TLS is refused by name (`vmess.rs`'s `open_socket`) rather than having one
    /// of the two quietly dropped.
    #[serde(default)]
    pub kcp: bool,
    /// The node's mKCP settings, in the engine's own JSON keys - `DLWMkcpConfig`'s `kcpSettings`:
    /// `mtu`, `tti`, `uplinkCapacity`, `downlinkCapacity` and `congestion` - which is what the KCP
    /// connection under an mKCP node is tuned with. Absent is the engine's own defaults.
    #[serde(default)]
    pub kcp_tune: crate::mkcp_conn::Tune,
    /// mKCP's forward error correction, as the engine's `DLWKcpConfig` carries it: `datashard` and
    /// `parityshard`. Zero means off, which is the engine's own gate (`parityShards > 0`), and with it
    /// on every datagram is one FEC packet rather than a bare KCP segment.
    #[serde(default)]
    pub datashard: u32,
    #[serde(default)]
    pub parityshard: u32,
    /// Whether this node keeps **one** mux session rather than a group of them - the engine's
    /// `-[DLWServer isSingleMux]`, and the first thing `-[DLWMuxSessionGroup initWithServer:manager:]`
    /// reads.
    ///
    /// With it set, `crate::mux_pool::Mode::Single` is what a pool is built in: one session's slot,
    /// replaced rather than added to, and no order for `bringSessionToHead:` to move anything in.
    ///
    /// Read under this name only: the engine's own JSON spelling for it is `isSingleMux`, and what that
    /// key is called on the wire was not taken, so no alias is invented for it.
    #[serde(default)]
    pub single_mux: bool,
    /// The idle option string a mux group is built with - the engine's `keepalive`, which that same
    /// method passes straight to `setIdleOptionWithString:`.
    ///
    /// `"check,timeout,min"` in seconds, read with the engine's own normalisation (a check under five
    /// seconds becomes a random fifteen to twenty-nine, the timeout falls back to the check, the floor
    /// to one). Empty means the same as an absent one: that default.
    #[serde(default)]
    pub keepalive: String,
}

impl Default for Server {
    fn default() -> Self {
        Server {
            kind: "direct".into(),
            name: String::new(),
            host: String::new(),
            port: 0,
            user: String::new(),
            password: String::new(),
            proto: String::new(),
            v6_mode: String::new(),
            method: String::new(),
            forward: false,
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
            kcp_tune: crate::mkcp_conn::Tune::default(),
            datashard: 0,
            parityshard: 0,
            single_mux: false,
            keepalive: String::new(),
        }
    }
}

/// The DLWBackend contract collapsed to one call; handshake rides in Dial.
///
/// `dial` takes a timeout because the engine's does: its `connectToHost:onPort:withTimeout:error:` (§2.9)
/// has one, and what it is for is the case that matters here - a node that accepts a connection and then
/// says nothing must not pin a flow, or a group's probe, for as long as the operating system's own patience
/// lasts. The timeout bounds the connect and the handshake; a name the *system* resolver has to look up is
/// still the system's own block, which the engine's dial shares.
pub trait Backend: Send + Sync {
    fn name(&self) -> &str;
    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>>;
}

/// Builds a backend from its server description.
pub type Builder = fn(&Server) -> Result<Box<dyn Backend>, String>;

/// Connect to a node, through the front proxy when the configuration names one.
///
/// Every backend that reaches a *node* dials through here, so a configured front is used by all of them
/// rather than by whichever one remembered. The engine's shape is the same: the chain proxy is a
/// property of how nodes are reached, and `DLWChainBackend` nests one hop per level.
pub fn connect_to_node(
    front: Option<&front::Front>,
    host: &str,
    port: u16,
    timeout: Duration,
) -> io::Result<TcpStream> {
    match front {
        Some(front) => Ok(front.dial(host, port, timeout)?.0),
        None => connect_within(&format!("{host}:{port}"), timeout),
    }
}

/// Connect to `host:port`, giving up after `timeout`.
///
/// `TcpStream::connect_timeout` wants an address, so a literal is parsed and anything else is resolved and
/// tried in turn. The resolution itself is the system's, which is what the engine's own dial does too: the
/// timeout bounds the connect and the handshake, not the lookup.
pub fn connect_within(target: &str, timeout: Duration) -> io::Result<TcpStream> {
    use std::net::ToSocketAddrs;
    let mut last = io::Error::new(
        io::ErrorKind::InvalidInput,
        format!("{target} is not something to connect to"),
    );
    for addr in target.to_socket_addrs()? {
        match TcpStream::connect_timeout(&addr, timeout) {
            Ok(stream) => return Ok(stream),
            Err(e) => last = e,
        }
    }
    Err(last)
}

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
        // A node whose protocol is a Lua script (the engine's `DLWLuaBackend`): `script=` names it, and
        // `analysis/FORMATS_RECOVERED.md` §9 plus the appex's own scripts define the contract it keeps.
        kind: "Lua",
        class: "DLWLuaBackend",
        build: Some(lua_backend::new),
    },
    Entry {
        kind: "Shadowsocks",
        class: "DLWSSBackend",
        build: Some(ss::new),
    },
    Entry {
        kind: "ShadowsocksR",
        class: "DLWSSRBackend",
        build: None,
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
        build: None,
    },
    Entry {
        kind: "HTTPS",
        class: "DLWHTTPBackend",
        build: None,
    },
    Entry {
        kind: "HTTP2",
        class: "DLWHTTP2Backend",
        build: None,
    },
    Entry {
        kind: "HTTP3",
        class: "DLWHTTP2Backend",
        build: None,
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
        build: None,
    },
    Entry {
        kind: "Lua",
        class: "DLWLuaBackend",
        build: None,
    },
    Entry {
        kind: "Snell",
        class: "DLWSnellBackend",
        build: Some(snell::new),
    },
    Entry {
        kind: "Relay",
        class: "DLWGostBackend",
        build: None,
    },
    Entry {
        kind: "Brook",
        class: "DLWBrookBackend",
        build: None,
    },
    Entry {
        kind: "Hysteria",
        class: "DLWHysteriaBackend",
        build: None,
    },
    Entry {
        kind: "Hysteria2",
        class: "DLWHysteria2Backend",
        build: None,
    },
    Entry {
        kind: "TUIC",
        class: "DLWTUICBackend",
        build: None,
    },
    Entry {
        kind: "Juicity",
        class: "DLWTUICBackend",
        build: None,
    },
    Entry {
        kind: "Mieru",
        class: "DLWMieruBackend",
        build: None,
    },
    Entry {
        kind: "WireGuard",
        class: "DLWWireGuardBackend",
        build: None,
    },
    Entry {
        kind: "SSH",
        class: "DLWSSHBackend",
        build: None,
    },
    Entry {
        kind: "AnyTLS",
        class: "DLWAnyTLSBackend",
        build: None,
    },
    Entry {
        kind: "OpenConnect",
        class: "DLWOpenConnectBackend",
        build: None,
    },
    Entry {
        kind: "TrustTunnel",
        class: "DLWTrustTunnelBackend",
        build: None,
    },
    Entry {
        kind: "MASQUE",
        class: "DLWMasqueBackend",
        build: None,
    },
    Entry {
        kind: "Sudoku",
        class: "DLWSudokuBackend",
        build: None,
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
            Some(Entry { build: Some(f), .. }) => {
                let backend = f(srv)?;
                // A mux node is one connection carrying every flow, which is a property of how the node
                // is reached rather than of the protocol: the wrapper dials the magic address through the
                // backend underneath and hands each flow a stream on the session it gets back.
                if !srv.mux {
                    return Ok(backend);
                }
                if !mux::supports_mux(&srv.kind) {
                    return Err(mux::not_here(&srv.kind));
                }
                Ok(Box::new(mux::Mux::new(backend, mux::pool_for(srv))))
            }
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

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        self.inner.dial(target, timeout)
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
        let pending = r.build(&srv("Mieru")).err().expect("pending type");
        assert!(pending.contains("not implemented"), "got: {pending}");
    }

    /// The two SOCKS5 type strings are wired to the SOCKS5 backend, and each keeps the name the config
    /// used: a refusal from an `SSocks5` node should not read as if it came from an `Socks5` one.
    #[test]
    fn both_socks5_type_strings_build_it() {
        let r = Registry::builtin();
        for kind in ["Socks5", "SSocks5"] {
            let mut s = srv(kind);
            s.host = "127.0.0.1".into();
            s.port = 1080;
            assert_eq!(r.build(&s).expect("builds").name(), kind);
        }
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
            chained.dial("127.0.0.1:1", Duration::from_secs(1)).is_err(),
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
            fn dial(&self, _target: &str, _timeout: Duration) -> io::Result<Box<dyn Stream>> {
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
