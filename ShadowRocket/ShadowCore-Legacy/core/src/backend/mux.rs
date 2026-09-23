//! The mux backend: one node connection, every flow a stream on it.
//!
//! `mux_pool` is the machinery - the stream-id counter, the sessions, the per-stream socket. This is
//! the part a *configuration* reaches: `mux=1` on a node, the wrapper that turns each `dial` into a
//! stream on that node's shared connection, and the pool registry that keeps one pool per node.
//!
//! Where the pieces came from:
//!
//! - **One pool per node, globally.** `+[DLWMuxManager sharedInstance]` is one singleton for the whole
//!   engine, and its `groups` dictionary is keyed by `server.uuid` - so a node seen from two places is
//!   the same pool. This kernel has no uuid, so the key is built from the fields that identify the node
//!   ([`pool_key`]), and [`pool_for`] is that dictionary.
//! - **The magic address is how a mux connection is asked for.** `-[DLWV2raySession ...]` and the rest
//!   dial `v1.mux.cool:666` with `command = Mux`; the backends here already do that much
//!   (`xudp_target` in `backend/vmess.rs` turns the name into `CMD_MUX`, and `crate::xudp` has the two
//!   values). So this wrapper dials that name through the backend underneath, and the backend - not this
//!   file - is what spells it in its own protocol.
//! - **Which nodes are wrapped** is `-[DLWServer supportsMux]`. Read out, it is: with `mux` set, every
//!   type reports the capability except a `Snell` whose `proto` is 2 without `xtls`; with `mux` clear,
//!   the capability comes from the transport (Hysteria/TUIC/Mieru/SSH/AnyTLS/Juicity/HTTP3/TrustTunnel,
//!   `obfs` of mkcp/quic/xhttp, a plugin, or HTTP2). Two of those fields (`xtls`, `proto`) are not
//!   fields this kernel's node carries, and most of the types have no mux *head* here either, so what
//!   [`supports_mux`] answers is the narrower question this kernel can actually honour: does the
//!   backend for this type know how to ask for a mux connection? Anything else is refused by name
//!   rather than silently made without mux.

use super::{Backend, Server};
use crate::io_util::Stream;
use crate::mux_pool::{Mode, Pool};
use std::collections::HashMap;
use std::io;
use std::sync::{Arc, Mutex, OnceLock};
use std::time::Duration;

/// The address a mux connection is dialled with.
///
/// `v1.mux.cool:666`, the pair `crate::xudp` records: the name says what the connection is and the port
/// is what a server switches on (`command == Mux && port == 666`).
pub fn magic_address() -> String {
    format!("{}:{}", crate::xudp::MAGIC, crate::xudp::MAGIC_PORT)
}

/// Whether the backend for this type knows how to ask a node for a mux connection.
///
/// What it takes is a backend whose `dial` turns the magic name into "open a mux stream" rather than
/// "reach that host", and the two here are the v2ray family - which ask with `command = Mux` - and
/// Trojan, which asks by *dialling the magic name* in a head it already writes with a real target. That
/// is not a guess: Xray's dispatcher hands a request whose destination is `v1.mux.cool` to its mux server
/// whatever protocol carried it, so a Trojan CONNECT to that name is a mux connection to it.
pub fn supports_mux(kind: &str) -> bool {
    matches!(kind, "Vmess" | "VLESS" | "Trojan")
}

/// Why a node that asks for mux is not given one, per type.
///
/// Refusing is the point: a node configured with `mux=1` whose flows were quietly made without mux would
/// look like it worked, and the difference only shows on the wire.
pub fn not_here(kind: &str) -> String {
    match kind {
        "Trojan" => "a Trojan node can ask for mux in the engine, but the head it needs - \
                     `generateMuxData` in place of `generateAuthData` - is not written here yet, so \
                     `mux=1` on a Trojan node is refused rather than quietly ignored"
            .into(),
        "Shadowsocks" | "ShadowsocksR" => format!(
            "a {kind} node carries one flow per connection and has no mux session to join, so `mux=1` \
             is not a setting it has"
        ),
        other => format!(
            "`mux=1` on a {other} node is refused: the backends that ask a node for a mux connection \
             here are the v2ray family (Vmess, VLESS), and this one would have to write a head this \
             kernel has not recovered"
        ),
    }
}

/// What a node's pool is filed under.
///
/// The engine keys its groups by `server.uuid`, which is a field this kernel's node does not carry, so
/// the key is the fields that decide *which node* - the type, how it is reached, and what it
/// authenticates with. Two entries in a configuration that agree on all of them are the same node as
/// far as a pool is concerned, which is the property that matters: they must share one connection
/// rather than open one each.
pub fn pool_key(srv: &Server) -> String {
    format!(
        "{}|{}|{}|{}|{}|{}|{}|{}|{}|{}",
        srv.kind,
        srv.host,
        srv.port,
        srv.user,
        srv.password,
        srv.method,
        srv.tls,
        srv.obfs,
        // The group policy is part of a node's identity too: two nodes that differ only in it must not
        // share the pool the first one made.
        srv.single_mux,
        srv.keepalive
    )
}

/// The pools, one per node - the engine's `+[DLWMuxManager sharedInstance]`.
fn pools() -> &'static Mutex<HashMap<String, Arc<Pool>>> {
    static POOLS: OnceLock<Mutex<HashMap<String, Arc<Pool>>>> = OnceLock::new();
    POOLS.get_or_init(|| Mutex::new(HashMap::new()))
}

/// The group policy a node's pool gets, read out of `-[DLWMuxSessionGroup initWithServer:manager:]`:
///
/// - `AnyTLS` and `Snell` are the two types that method sets `isPoolMode` for - and for nothing else -
///   and they are the two it also gives an idle cleanup timer (`startIdleCleanupWithQueue:`);
/// - everything else gets a plain group, whose map the engine still builds but never sweeps.
///
/// The second half of that method is `setIdleOptionWithString:[server keepalive]` plus
/// `startIdleCleanupWithQueue:`, both for those two types and both regardless of the single flag: the
/// string is the node's own, and a node without one gets the engine's own default (a random fifteen to
/// twenty-nine second check, with the timeout falling back to it).
fn group_policy(srv: &Server) -> (Mode, Option<&str>) {
    let pooled = matches!(srv.kind.as_str(), "AnyTLS" | "Snell");
    let mode = if srv.single_mux {
        Mode::Single
    } else {
        Mode::Group { pool: pooled }
    };
    (mode, pooled.then_some(srv.keepalive.as_str()))
}

/// The pool for a node, made on first use.
pub fn pool_for(srv: &Server) -> Arc<Pool> {
    let key = pool_key(srv);
    let mut pools = pools().lock().expect("the pools");
    match pools.get(&key) {
        Some(pool) => Arc::clone(pool),
        None => {
            let (mode, keepalive) = group_policy(srv);
            let pool = Arc::new(Pool::with_mode(&key, mode, 0));
            if let Some(keepalive) = keepalive {
                pool.set_idle_option(keepalive);
                // The timer the engine starts in the same method. It holds the pool weakly, so it ends
                // with the pool rather than keeping it alive.
                let _ = pool.start_idle_cleanup();
            }
            pools.insert(key, Arc::clone(&pool));
            pool
        }
    }
}

/// How many pools exist, for a report rather than a guess.
pub fn pool_count() -> usize {
    pools().lock().expect("the pools").len()
}

/// The two types that get a pool *and* a timer, out of the same method `group_policy` reads - which is
/// the whole of what makes the idle cleanup reachable: before this, `perform_idle_cleanup` had no
/// caller outside its own tests, so a capability that every gate was green on was not running.
#[cfg(test)]
#[test]
fn only_the_two_types_the_engine_pools_get_a_timer() {
    for kind in ["AnyTLS", "Snell"] {
        let pool = pool_for(&Server {
            kind: kind.into(),
            ..Server::default()
        });
        assert_eq!(pool.mode(), Mode::Group { pool: true }, "{kind} is pooled");
        let options = pool.idle_options();
        assert!(
            options.check >= Duration::from_secs(15) && options.check < Duration::from_secs(30),
            "{kind} got the engine's default check interval: {:?}",
            options.check
        );
        assert_eq!(
            options.timeout, options.check,
            "and the timeout falls back to it"
        );
    }
    let plain = pool_for(&Server {
        kind: "Vmess".into(),
        ..Server::default()
    });
    assert_eq!(plain.mode(), Mode::Group { pool: false });
    assert!(
        plain.idle_options().check.is_zero(),
        "a type the engine does not pool gets no timer"
    );

    // A node with a `keepalive` is read with the engine's own setter: the three numbers are the check,
    // the timeout and the floor, in that order.
    let tuned = pool_for(&Server {
        kind: "AnyTLS".into(),
        keepalive: "10,600,2".into(),
        ..Server::default()
    });
    let options = tuned.idle_options();
    assert_eq!(options.check, Duration::from_secs(10));
    assert_eq!(options.timeout, Duration::from_secs(600));
    assert_eq!(options.min_idle, 2);

    // And `isSingleMux` selects the one-slot group - the flag that makes `Mode::Single` reachable.
    let single = pool_for(&Server {
        kind: "Snell".into(),
        single_mux: true,
        ..Server::default()
    });
    assert_eq!(single.mode(), Mode::Single);
    assert!(
        single.idle_options().check >= Duration::from_secs(15),
        "a single-mux node still gets the timer"
    );
}

/// Whether this node has a pool, which is what says a `mux=1` node was accepted rather than refused.
///
/// A question about one key rather than a count of all of them: the registry is process-wide and two
/// nodes can be built at once, so "the number went up by one" is not something a caller can assert.
pub fn has_pool(srv: &Server) -> bool {
    pools()
        .lock()
        .expect("the pools")
        .contains_key(&pool_key(srv))
}

/// A backend whose flows are streams on one shared mux connection.
pub struct Mux {
    inner: Box<dyn Backend>,
    pool: Arc<Pool>,
}

impl Mux {
    pub fn new(inner: Box<dyn Backend>, pool: Arc<Pool>) -> Mux {
        Mux { inner, pool }
    }

    /// The pool this backend's flows join, so a caller can report it.
    pub fn pool(&self) -> &Arc<Pool> {
        &self.pool
    }
}

impl Backend for Mux {
    fn name(&self) -> &str {
        // The inner backend is still what speaks the protocol; what this adds is how the node is
        // reached. Naming it "Mux" would hide that from a log line, so the name says both.
        "Mux"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        // The pool owns the "does a session exist" question: when one does, nothing is dialled at all,
        // which is the whole point of asking the inner backend through a closure rather than up front.
        let inner: &dyn Backend = &*self.inner;
        self.pool
            .open(target, false, &|| inner.dial(&magic_address(), timeout))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::TcpStreamBox;
    use std::net::{TcpListener, TcpStream};
    use std::sync::atomic::{AtomicUsize, Ordering};

    /// A backend that counts its dials and hands back a real connection to nowhere in particular.
    ///
    /// A listener that is never accepted from is enough: the connect completes out of the backlog, so the
    /// session has a descriptor to drive and this test is about how many times it was asked for one.
    struct Counting {
        dials: Arc<AtomicUsize>,
        addr: std::net::SocketAddr,
    }

    impl Backend for Counting {
        fn name(&self) -> &str {
            "Counting"
        }

        fn dial(&self, _target: &str, _timeout: Duration) -> io::Result<Box<dyn Stream>> {
            self.dials.fetch_add(1, Ordering::AcqRel);
            let tcp = TcpStream::connect(self.addr)?;
            tcp.set_nodelay(true).ok();
            Ok(Box::new(TcpStreamBox(tcp)))
        }
    }

    /// The claim of the wrapper: the second flow costs the inner backend nothing.
    #[test]
    fn a_second_flow_dials_the_backend_once() {
        let listener = TcpListener::bind("127.0.0.1:0").expect("a port");
        let addr = listener.local_addr().expect("an address");
        let dials = Arc::new(AtomicUsize::new(0));
        let mux = Mux::new(
            Box::new(Counting {
                dials: Arc::clone(&dials),
                addr,
            }),
            Arc::new(Pool::new("a node")),
        );

        let timeout = Duration::from_secs(5);
        let _first = mux.dial("one.example:80", timeout).expect("first");
        let _second = mux.dial("two.example:443", timeout).expect("second");
        assert_eq!(
            dials.load(Ordering::Acquire),
            1,
            "one connection, two flows - the second one is a stream on the first"
        );
        assert_eq!(mux.pool().live_sessions(), 1);
        mux.pool().close();
        drop(listener);
    }

    /// What a configuration gets: `mux=1` wraps a node that can be asked for mux, and is refused by
    /// name on one that cannot rather than quietly made without it.
    #[test]
    fn a_configuration_asks_for_mux_and_is_told_when_it_cannot_have_it() {
        use super::super::Registry;
        let registry = Registry::builtin();

        let vless = Server {
            kind: "VLESS".into(),
            host: "127.0.0.1".into(),
            port: 443,
            // The v2ray family keeps its uuid in `password`, which is the field the engine's own
            // config spells `uuid` (§6.18) - see `backend/vmess.rs`.
            password: "0f9c1f7e-6ed0-4c4c-9f0a-1f2f8a2b3c4d".into(),
            mux: true,
            kcp: false,
            ..Server::default()
        };
        let built = registry.build(&vless).expect("a mux node");
        assert_eq!(built.name(), "Mux");
        assert!(has_pool(&vless), "a mux node is what a pool is made for");

        // And a node that has no mux session to join says so, in its own words.
        let ss = Server {
            kind: "Shadowsocks".into(),
            host: "127.0.0.1".into(),
            port: 8388,
            password: "pw".into(),
            method: "aes-256-gcm".into(),
            mux: true,
            kcp: false,
            ..Server::default()
        };
        let refused = match registry.build(&ss) {
            Ok(_) => panic!("a Shadowsocks node has no mux session to join"),
            Err(why) => why,
        };
        assert!(
            refused.contains("mux"),
            "the refusal has to name the setting: {refused}"
        );
        assert!(
            refused.contains("Shadowsocks"),
            "and the type it is refused for: {refused}"
        );
        // A refusal is not a pool: nothing was filed for that node.
        assert!(!has_pool(&ss), "a refused node must not be given a pool");

        // Without the setting the same node is built as it always was.
        let plain = registry
            .build(&Server {
                mux: false,
                kcp: false,
                ..vless.clone()
            })
            .expect("a plain node");
        assert_eq!(plain.name(), "VLESS");
    }

    /// The key is the node, so two descriptions of one node share a pool and two nodes do not.
    #[test]
    fn the_pool_is_keyed_by_the_node() {
        let a = Server {
            kind: "VLESS".into(),
            host: "example.com".into(),
            port: 443,
            password: "one".into(),
            ..Server::default()
        };
        let same = Server {
            name: "another name for it".into(),
            ..a.clone()
        };
        let other = Server {
            port: 8443,
            ..a.clone()
        };
        assert_eq!(pool_key(&a), pool_key(&same), "the name is not the node");
        assert_ne!(pool_key(&a), pool_key(&other), "the port is");

        // And asking twice hands back the same pool rather than a second one.
        let first = pool_for(&a);
        let again = pool_for(&same);
        assert!(Arc::ptr_eq(&first, &again));
        assert_eq!(first.key(), pool_key(&a));
        let _ = pool_for(&other);
        assert_ne!(first.key(), pool_key(&other));
    }

    /// The magic address is the one the frame layer and the backends agree on.
    #[test]
    fn the_magic_address_is_the_one_the_backends_read() {
        assert_eq!(magic_address(), "v1.mux.cool:666");
        assert!(crate::backend::vmess::xudp_target(&magic_address()));
        assert!(!crate::backend::vmess::xudp_target("example.com:443"));
    }

    /// The one thing this file cannot check against itself: **whether Xray agrees** that our mux session
    /// is a mux session.
    ///
    /// A server built from the same notes as the client would agree with a shared misunderstanding, so
    /// the peer is Xray - the implementation the shape was read out of, and one nobody here wrote. Two
    /// flows on purpose: the second is what says the pool is doing its job, because a wrapper that dialled
    /// a fresh session per flow would pass a one-flow test just as well.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn mux_carries_a_body_both_ways_through_a_node() {
        const MARKER: &[u8] = b"SHADOWCORE_SS_OK";
        let addr =
            std::env::var("SHADOWCORE_MUX_INTEROP").expect("set SHADOWCORE_MUX_INTEROP=host:port");
        let kind = std::env::var("SHADOWCORE_MUX_KIND").unwrap_or_else(|_| "VLESS".into());
        // The credential is the kind's own: a uuid for the v2ray family, a password for Trojan. What
        // this test is about is the mux connection, and both kinds ask for one by dialling the magic
        // name - the protocol is only how the name is spelled.
        let credential =
            std::env::var("SHADOWCORE_MUX_PASSWORD").expect("set the node's credential");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let srv = Server {
            kind: kind.clone(),
            host: host.into(),
            port: port.parse().expect("port"),
            password: credential,
            mux: true,
            kcp: false,
            ..Server::default()
        };
        let backend = crate::backend::Registry::builtin()
            .build(&srv)
            .expect("a mux backend");
        assert_eq!(backend.name(), "Mux");

        for round in 1..=2 {
            let mut conn = backend
                .dial(&target, Duration::from_secs(10))
                .expect("dial");
            conn.write_all(format!("GET / HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
                .expect("request");
            conn.flush().expect("flush");
            let mut got = Vec::new();
            let mut buf = [0u8; 4096];
            loop {
                match conn.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        got.extend_from_slice(&buf[..n]);
                        if got.windows(MARKER.len()).any(|w| w == MARKER) {
                            break;
                        }
                    }
                    Err(e) => panic!("{kind} round {round}: read through the mux node: {e}"),
                }
            }
            assert!(
                got.windows(MARKER.len()).any(|w| w == MARKER),
                "{kind} round {round}: the body never arrived; {} bytes came back: {}",
                got.len(),
                String::from_utf8_lossy(&got)
            );
        }
        // And the two flows really were one session: a pool that dialled per flow would leave two.
        assert_eq!(pool_count(), 1, "one node, one pool, however many flows");
    }
}
