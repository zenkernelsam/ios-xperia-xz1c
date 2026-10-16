//! ShadowCore v2 (Rust) - foundation-first learning kernel.
//! F1: workspace skeleton + backend registry + SOCKS5/HTTP inbound + CLI.

// The foundation is built ahead of its users: the cipher dispatch helpers, the
// serial queue and its timer, the pool's statistics and the host-app entry
// points all land in F1-F9 and are covered by their tests, but the layers that
// call them in the binary arrive with U2-U8. Allowing dead code here keeps a
// *real* one visible; delete this attribute once those layers are wired.
#![allow(dead_code)]

mod aegis;
mod aez;
mod backend;
mod bench;
mod buf;
mod chain_proxy;
mod cipher;
mod cloak;
mod config;
mod control;
mod deoxys;
mod dns;
mod dns_server;
mod dns_tunnel;
mod dnscrypt;
mod doh;
mod doq;
mod ecs;
mod fakeip;
mod fragment;
mod gostmux;
mod group_test;
mod h2;
mod h2mux;
mod h3;
mod httpmsg;
mod icmp;
mod ifaddr;
mod inbound;
mod io_util;
mod jq;
mod lea;
mod mux_cool;
mod net;
mod pkcs12;
mod poller;
mod queue;
mod quic;
mod quic_sni;
mod rabbit;
mod reject;
#[cfg(unix)]
mod relay_pool;
mod rules;
mod shadowtls;
mod snell;
mod socks;
mod ssr;
mod stream;
mod sysdns;
mod tcp_reject;
mod tcp_sniff;
mod tls;
mod tun;
mod tun_route;
mod tunnel;
mod udp;
mod udp_entry;
mod udp_packet;
mod udp_relay;
mod vless;
mod vless_enc;
mod vless_stream;
mod vmess;
mod xhttp;
mod xhttp2;
mod xhttp3;
mod xtls;

use std::net::TcpListener;
use std::sync::Arc;

const VERSION: &str = "0.2.0 (Rust, foundation)";

/// The port the DNS hijack answers on, which is also the port a client queries.
const DNS_PORT: u16 = 53;

#[cfg(windows)]
fn bind_proxy_listener(address: &str) -> std::io::Result<TcpListener> {
    use socket2::{Domain, Protocol, Socket, Type};
    use std::net::ToSocketAddrs;
    let mut last_error = std::io::Error::new(std::io::ErrorKind::InvalidInput, "no listen address");
    for address in address.to_socket_addrs()? {
        let attempt = || -> std::io::Result<TcpListener> {
            let socket = Socket::new(
                Domain::for_address(address),
                Type::STREAM,
                Some(Protocol::TCP),
            )?;
            socket.bind(&address.into())?;
            // Native listen at 0x1002119e8 requests 1024. Windows requires
            // SOMAXCONN_HINT(1024), and this must be the first listen call:
            // calling listen again on TcpListener succeeds without updating
            // its backlog. The existing 512-active-stream gate is unchanged.
            socket.listen(-1024)?;
            Ok(socket.into())
        };
        match attempt() {
            Ok(listener) => return Ok(listener),
            Err(error) => last_error = error,
        }
    }
    Err(last_error)
}

#[cfg(not(windows))]
fn bind_proxy_listener(address: &str) -> std::io::Result<TcpListener> {
    TcpListener::bind(address)
}

/// Test-only allocation counter. The F4 gate is "the zero-copy path performs
/// no extra allocation", which can only be checked by counting allocations
/// rather than by reading the code.
///
/// The count is per-thread: the test harness runs tests in parallel, so a
/// process-wide counter would attribute other tests' allocations to the
/// measurement.
#[cfg(test)]
mod alloc_count {
    use std::alloc::{GlobalAlloc, Layout, System};
    use std::cell::Cell;

    thread_local! {
        static COUNT: Cell<usize> = const { Cell::new(0) };
    }

    struct Counting;

    unsafe impl GlobalAlloc for Counting {
        unsafe fn alloc(&self, l: Layout) -> *mut u8 {
            bump();
            System.alloc(l)
        }
        unsafe fn dealloc(&self, p: *mut u8, l: Layout) {
            System.dealloc(p, l)
        }
        unsafe fn realloc(&self, p: *mut u8, l: Layout, new: usize) -> *mut u8 {
            bump();
            System.realloc(p, l, new)
        }
    }

    /// Never panics: an allocator must not unwind, and TLS access can fail
    /// while a thread is being torn down.
    fn bump() {
        let _ = COUNT.try_with(|c| c.set(c.get() + 1));
    }

    #[global_allocator]
    static ALLOCATOR: Counting = Counting;

    /// Allocations made by the calling thread.
    pub fn count() -> usize {
        COUNT.try_with(|c| c.get()).unwrap_or(0)
    }
}

/// Test-only wait scaling: every harness "wait for the stub/peer" deadline
/// is sized for an idle machine. Under the 70% CPU gate the suite runs 14
/// test threads at BelowNormal, so a stub thread can be starved for
/// seconds — waits then time out even though nothing is wrong.
/// `SHADOWCORE_TEST_SCALE` (set by `scripts/gate70.ps1`, default 1.0)
/// multiplies every wait bound; sleeps and protocol durations stay exact.
#[cfg(test)]
pub(crate) mod testscale {
    use std::sync::OnceLock;
    use std::time::Duration;

    fn factor() -> f64 {
        static F: OnceLock<f64> = OnceLock::new();
        *F.get_or_init(|| {
            std::env::var("SHADOWCORE_TEST_SCALE")
                .ok()
                .and_then(|v| v.parse::<f64>().ok())
                .filter(|f| f.is_finite() && *f > 0.0)
                .unwrap_or(1.0)
        })
    }

    pub(crate) fn dur_ms(ms: u64) -> Duration {
        Duration::from_secs_f64(ms as f64 * factor() / 1000.0)
    }

    pub(crate) fn dur_secs(secs: u64) -> Duration {
        Duration::from_secs_f64(secs as f64 * factor())
    }

    pub(crate) fn scaled(d: Duration) -> Duration {
        Duration::from_secs_f64(d.as_secs_f64() * factor())
    }

    std::thread_local! {
        static IDLE_SPINS: std::cell::Cell<u32> = const { std::cell::Cell::new(0) };
    }

    /// Cadence for test wait/drive loops. Under the 70% gate the suite
    /// fills every affinitized core; a wait loop that `yield_now`s on each
    /// pass spins at ~100% CPU and starves the helper threads/processes
    /// (echo servers, quinn pumps, the quic-go peer) that must produce the
    /// awaited data. Spin hot for the first 64 passes so sub-10ms sniff
    /// windows stay reachable, then park 1ms per pass. `idle_progress`
    /// resets the backoff when the loop observed real work.
    pub(crate) fn idle_pause() {
        let n = IDLE_SPINS.with(|c| {
            let n = c.get();
            c.set(n.saturating_add(1));
            n
        });
        if n < 64 {
            std::thread::yield_now();
        } else {
            std::thread::sleep(Duration::from_millis(1));
        }
    }

    /// Reset the `idle_pause` backoff after the loop did observable work
    /// (bytes moved, a datagram arrived, a connection advanced).
    pub(crate) fn idle_progress() {
        IDLE_SPINS.with(|c| c.set(0));
    }
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let mut cfg_path = String::new();
    let mut i = 1;
    while i < args.len() {
        match args[i].as_str() {
            "-version" | "--version" => {
                println!("shadowcore {VERSION}");
                return;
            }
            "-gen-config" | "--gen-config" => {
                match config::to_json(&config::Config::default()) {
                    Ok(text) => match std::fs::write("config.json", text) {
                        Ok(_) => println!("wrote config.json"),
                        Err(e) => eprintln!("gen-config: {e}"),
                    },
                    Err(e) => eprintln!("gen-config: {e}"),
                }
                return;
            }
            "-config" | "--config" => {
                i += 1;
                cfg_path = args.get(i).cloned().unwrap_or_default();
            }
            "-tun-selftest" | "--tun-selftest" => {
                tun_selftest();
                return;
            }
            "-tun-loopback" | "--tun-loopback" => {
                tun_loopback_check();
                return;
            }
            other => {
                eprintln!("unknown arg: {other}");
                return;
            }
        }
        i += 1;
    }

    let mut cfg = if cfg_path.is_empty() {
        config::Config::default()
    } else {
        match config::load(&cfg_path) {
            Ok(c) => c,
            Err(e) => {
                eprintln!("config: {e}");
                return;
            }
        }
    };

    // The decision engine's rule set: inline text plus the rule file, loaded
    // once and shared with the tunnel when it runs. It comes before the
    // backend build because `use-local-host-item-for-proxy` rewrites the
    // node's own hostname through `[Host]`.
    let rule_set = match load_rules(&cfg) {
        Ok(r) => r,
        Err(e) => {
            eprintln!("rules: {e}");
            return;
        }
    };

    // `resolvePtrWithDomain:` — every relay socket's `lookupHost:port:`
    // runs the connect host — `finalHost`, `pluginParam["address"]`
    // included — through the `[Host]` table before DNS when
    // `use-local-host-item-for-proxy` is set. The table is static after
    // load, so rewriting each configured node's dial host here reproduces
    // the per-connect lookup on every hop a chain can name; `finalHost`
    // itself stays raw for SNI and wrap-header readers.
    if let Some(rules) = &rule_set {
        for s in &mut cfg.servers {
            s.ptr_host = rules.resolve_ptr(&s.final_host()).map(str::to_string);
            // The UDP relay's supportsPlugin arm PTRs the raw `host`.
            s.ptr_raw_host = rules.resolve_ptr(&s.host).map(str::to_string);
        }
    }

    let srv = cfg.servers.first().cloned().unwrap_or_default();
    // `-[DLWChainServer reload]` — the global chain-proxy upstream every
    // non-mux TCP socket dials through when enabled. A shared instance in
    // the binary; installed once here before any flow dials. Its own
    // connect host takes the same `[Host]` rewrite.
    chain_proxy::install(
        cfg.chain_proxy_enabled,
        rule_set
            .as_ref()
            .and_then(|r| r.resolve_ptr(&cfg.chain_proxy_address).map(str::to_string))
            .unwrap_or_else(|| cfg.chain_proxy_address.clone()),
        cfg.chain_proxy_port,
        cfg.chain_proxy_socks5,
        cfg.chain_proxy_user.clone(),
        cfg.chain_proxy_password.clone(),
    );
    if let Some(rules) = &rule_set {
        // `shouldCloseOnChainMissing` — a server whose `chain` resolves to
        // nothing (or to itself) closes at connect when the general switch
        // is set. With the single-backend model the connect surface is the
        // startup build, so the refusal lands here.
        if cfg.should_close_on_chain_missing(&srv, rules) {
            eprintln!(
                "backend: {} chain {:?} is missing",
                if srv.title.is_empty() {
                    srv.host.as_str()
                } else {
                    srv.title.as_str()
                },
                srv.chain
            );
            return;
        }
    }
    // `forwardAllowingMux:` + `backendWithServer:delegate:depth:` — a
    // resolved `chain` builds the nested `DLWChainBackend`; an unresolvable
    // one (close switch off) falls back to the bare backend, the way a nil
    // `forward` leaves the target backend unwrapped.
    let registry = backend::Registry::builtin();
    let backend = match rule_set.as_deref().map(|rules| cfg.chain_path(&srv, rules)) {
        Some(Ok(hops)) if hops.len() > 1 => registry.build_named_chain(&hops, 0),
        // `backendWithServer:group:delegate:` — the standalone funnel wraps
        // `needsTLSWrapBackend && supportsPluginMux` nodes in the
        // `initWithNextTLSWrapBackend:` TLS-forward chain.
        _ => registry.build_stream(&srv, 0),
    };
    let backend: Arc<dyn backend::Backend> = match backend {
        Ok(b) => Arc::from(b),
        Err(e) => {
            eprintln!("backend: {e}");
            return;
        }
    };

    // `DLWServerManager` — the per-flow server table `maybeVpnWithHost:`
    // binds against: a vpn decision's policy name resolves to a node and
    // its backend carries the flow.
    let cfg_shared = Arc::new(cfg.clone());
    let dispatch = Arc::new(backend::Dispatch::new(
        Arc::clone(&cfg_shared),
        srv.clone(),
        Arc::clone(&backend),
    ));

    // `DLWGroupTester` — every `speedTest` proxy group owns a tester that
    // the policy consults re-arm; the engine resolves group items through
    // `serversWithNames:` and runs the `DLWTestStream` HEAD probes.
    if let Some(rules) = rule_set.clone() {
        if rules.policy_groups.values().any(|g| g.speed_test()) {
            group_test::spawn(rules, Arc::clone(&cfg_shared));
        }
    }

    // The fake-IP pool is process-global in the original (`DLWDNSContext
    // sharedInstance`): the DNS hijack assigns names from it and the SOCKS5
    // associate reverse-looks-up the same table.
    let pool: udp_entry::SharedPool = Arc::new(std::sync::Mutex::new(
        fakeip::FakeIp::default_range().expect("the default fake-IP range parses"),
    ));

    // TUN mode runs *alongside* the listener — `startAllTunnels` brings the
    // proxy and the packet tunnels up together, so the packet side gets a
    // thread and the listener keeps this one.
    if let Some(tun_cfg) = cfg.tun.clone() {
        let backend = Arc::clone(&backend);
        let rule_set = rule_set.clone();
        let pool = Arc::clone(&pool);
        let control_key = cfg.control_key.clone();
        let dispatch = Arc::clone(&dispatch);
        std::thread::spawn(move || {
            run_tun(tun_cfg, backend, rule_set, pool, control_key, dispatch)
        });
    }

    let mode = inbound::Mode::Mixed;
    // `bindListeners`: a failed `bindSockets` arms the retry timer instead
    // of dying — `increaseRetryDelay` walks 0→1→2→5→30s and the timer
    // re-runs the bind forever.
    let mut retry_delay = 0.0f64;
    let listener = loop {
        match bind_proxy_listener(&cfg.listen) {
            Ok(l) => break l,
            Err(e) => {
                eprintln!("listen {}: {e}", cfg.listen);
                retry_delay = if retry_delay >= 5.0 {
                    30.0
                } else if retry_delay >= 2.0 {
                    5.0
                } else if retry_delay >= 1.0 {
                    2.0
                } else {
                    1.0
                };
                std::thread::sleep(std::time::Duration::from_secs_f64(retry_delay));
            }
        }
    };
    println!(
        "shadowcore {VERSION} listening on {} -> backend {}",
        cfg.listen,
        backend.name()
    );
    // The proxy stream's rule surface: the manager, the resolver a
    // `needsResolve` answer sends a name through (`dns-server`), and the
    // direct backend a DIRECT decision is carried on.
    let consult = rule_set.map(|rules| {
        let resolver = {
            let mut upstreams = dns_tunnel::Upstreams::new();
            // `DLWNetworkPath.systemDNSServers` — the OS-reported resolvers a
            // `system` entry expands into. Read once for all four pools.
            let system_dns = crate::sysdns::system_dns_servers();
            // `mergeDNSServers:` per pool: dns-server is the main list, the
            // rest are the named pools the engine falls back through.
            for (pool, list) in [
                (dns_tunnel::Pool::System, &cfg.dns_server),
                (dns_tunnel::Pool::Direct, &cfg.direct_dns_server),
                (dns_tunnel::Pool::Fallback, &cfg.fallback_dns_server),
                (dns_tunnel::Pool::Proxy, &cfg.proxy_dns_server),
            ] {
                let mut added = 0usize;
                for entry in crate::dns_server::merge_list(&list.join(","), &system_dns, true) {
                    match entry {
                        Ok(server) => {
                            upstreams.push(pool, server);
                            added += 1;
                        }
                        Err(why) => eprintln!("dns server skipped: {why}"),
                    }
                }
                // The type-0 arm: an empty `dns-server` is every OS resolver.
                if pool == dns_tunnel::Pool::System && added == 0 {
                    for server in crate::dns_server::system_servers(&system_dns) {
                        upstreams.push(pool, server);
                    }
                }
            }
            (!upstreams.is_empty()).then(|| {
                let mut resolver = dns_tunnel::Resolver::new(upstreams)
                    .with_dns_direct_system(cfg.dns_direct_system)
                    .with_allow_dns_probe(cfg.allow_dns_probe)
                    // The `serverWithName:` registry `isProxyOverHost`
                    // consults — a node's host names it here, so a
                    // `proxy=<host>` policy resolves to that host.
                    .with_proxy_servers({
                        // `serverWithName:` — `PROXY` answers the running
                        // node; named servers register by host.
                        let mut map: std::collections::HashMap<String, String> = cfg
                            .servers
                            .iter()
                            .map(|s| (s.host.clone(), s.host.clone()))
                            .collect();
                        map.insert("PROXY".to_string(), srv.host.clone());
                        map
                    })
                    // `-[DLWDNSRulePolicy server]` — the `proxy=` DNS
                    // policy's hop list per named server, `chain` resolved
                    // ahead so the DobSocket build is a lookup. The
                    // built-in `PROXY` policy names the running node.
                    .with_shared_proxy_paths({
                        let mut paths =
                            std::collections::HashMap::<String, Arc<[backend::Server]>>::new();
                        for server in &cfg.servers {
                            if let Ok(hops) = cfg.chain_path(server, rules.as_ref()) {
                                let path: Arc<[backend::Server]> =
                                    hops.into_iter().cloned().collect::<Vec<_>>().into();
                                paths.insert(server.host.clone(), Arc::clone(&path));
                                if !server.title.is_empty() {
                                    paths.insert(server.title.clone(), path);
                                }
                            }
                        }
                        if let Ok(hops) = cfg.chain_path(&srv, rules.as_ref()) {
                            paths.insert(
                                "PROXY".to_string(),
                                hops.into_iter().cloned().collect::<Vec<_>>().into(),
                            );
                        }
                        paths
                    })
                    // The shared `DLWRuleManager` — `resolve:`'s
                    // `lookupAddrressWithDomain:` consult.
                    .with_rules(rules.clone());
                // `updateInterfaceWithPath:` — the OS network path feeds the
                // probe-key tuple and the composed capability flags, then
                // `ipv6-pober-server` → `DLWDNSIPv6Probe`; the probe runs at
                // construction the way `updateIPv6Preference` does on the
                // binary's config load.
                let path = crate::sysdns::network_path();
                resolver.update_interface(
                    path.name,
                    path.index,
                    path.supports_ipv4,
                    path.supports_ipv6,
                    path.dns4,
                    cfg.ipv6,
                    cfg.ipv6_only_if_no_ipv4_dns,
                );
                // `parseGeneral` — `ipv6-pober-server` absent or empty stores
                // the factory default, so the probe always has a target.
                let pober = cfg
                    .ipv6_pober_server
                    .clone()
                    .filter(|h| !h.is_empty())
                    .unwrap_or_else(|| "gateway.icloud.com".to_string());
                resolver = resolver.with_ipv6_probe_server(pober);
                if resolver.probe.host.is_some() {
                    // `now` is the resolver clock's epoch — the verdict cache
                    // stamps `now + 30` against the same base `Entry::now`
                    // reports.
                    resolver.update_ipv6_preference(0);
                }
                resolver
            })
        };
        // `+[DLWDNSTunnel sharedInstance]` — the dial paths' `lookupHost:`
        // consult reads the same resolver the rule engine holds.
        let resolver = resolver.map(crate::dns_tunnel::install_shared);
        let direct = crate::backend::direct::new(&crate::backend::Server::default())
            .expect("the direct backend builds");
        Arc::new(
            inbound::Consult::new(
                rules,
                resolver,
                Some(Arc::from(direct) as Arc<dyn backend::Backend>),
            )
            .with_pool(pool)
            .with_dispatch(Arc::clone(&dispatch)),
        )
    });
    // `reloadSettings` — `ProxyShareEnabled` opens the listener to
    // non-loopback clients at all (`config & 0x18`); `ProxyShareAuthentication`
    // then arms credential checks for them.
    let share = cfg
        .proxy_share_authentication
        .then(|| inbound::ShareAuth::new(&cfg.proxy_share_user, &cfg.proxy_share_password))
        .map(Arc::new);
    // `config & 0x18` — ProxyShareEnabled (0x30) or DebugHTTPEnabled
    // (0x68) both arm the share-socket bits that keep a non-loopback
    // client connected.
    inbound::serve(
        listener,
        backend,
        mode,
        consult,
        cfg.proxy_share_enabled || cfg.debug_http_enabled,
        share,
    );
}

/// Compile the config's rule set: inline text first, the rule file appended,
/// so one engine sees one ordered list. `None` means no rules were configured
/// at all, which is a different thing from an empty file - the original's
/// routing types make that distinction load-bearing.
fn load_rules(cfg: &config::Config) -> Result<Option<Arc<rules::Rules>>, String> {
    let mut text = String::new();
    if let Some(inline) = &cfg.rules {
        text.push_str(inline);
        text.push('\n');
    }
    if let Some(path) = &cfg.rule_file {
        let body = std::fs::read_to_string(path).map_err(|e| format!("read {path}: {e}"))?;
        text.push_str(&body);
    }
    if text.trim().is_empty() {
        return Ok(None);
    }
    let mut rules = rules::load(&text)?;
    // `mmdbWithName:` searches the rules directory first — the two fixed
    // names beside `rule_file` bind their tiers when present; explicit
    // `geoip-mmdb`/`asn-mmdb` keys override either.
    if let Some(dir) = cfg
        .rule_file
        .as_deref()
        .and_then(|p| std::path::Path::new(p).parent())
    {
        rules.load_mmdb_dir(dir);
    }
    if let Some(p) = &cfg.geoip_mmdb {
        rules.set_geoip_mmdb(std::path::Path::new(p))?;
    }
    if let Some(p) = &cfg.asn_mmdb {
        rules.set_asn_mmdb(std::path::Path::new(p))?;
    }
    Ok(Some(Arc::new(rules)))
}

/// Windows `setupIPSettings`: give the Wintun adapter its /24 address and
/// install the included/excluded route lists the rule manager composes.
/// Interface-scoped routes die with the adapter; `store=active` keeps the
/// excluded (via-gateway) entries from persisting.
#[cfg(windows)]
fn configure_tun_routes(ifname: &str, rules: Option<&rules::Rules>, pool: &udp_entry::SharedPool) {
    let default_rules;
    let rules = match rules {
        Some(r) => r,
        None => {
            default_rules = rules::Rules::default();
            &default_rules
        }
    };
    let (base, prefix) = {
        let p = pool.lock().unwrap();
        (p.base(), p.prefix_len())
    };
    let plan = tun_route::plan(
        rules,
        (base, prefix),
        sysdns::network_path().supports_ipv6,
        false,
    );
    // `initWithAddresses:subnetMasks:` — pool base + 1 under /24.
    let ipv4 = plan.ipv4_address.to_string();
    if !set_addr_verified(ifname, &ipv4, 24) {
        eprintln!("tun: interface address assign failed (needs elevation)");
        return;
    }
    if let Some((addr, len)) = plan.ipv6 {
        if let Err(e) = ifaddr::add_v6_addr(ifname, addr, len) {
            eprintln!("tun: ipv6 address assign failed: {e}");
        }
    }
    // Excluded prefixes ride the physical gateway so they beat the tunnel's
    // synthetic default; everything else is an on-link route on the adapter.
    // The gateway must be resolved before the default route lands, same as
    // the netsh version.
    let gateway = ifaddr::default_v4_gateway();
    for r in &plan.v4_included {
        if let Err(e) = ifaddr::add_route(ifname, std::net::IpAddr::V4(r.addr), r.prefix, None) {
            eprintln!("tun: route install failed: {}/{}: {e}", r.addr, r.prefix);
        }
    }
    for r in &plan.v4_excluded {
        if let Err(e) = ifaddr::add_route(ifname, std::net::IpAddr::V4(r.addr), r.prefix, gateway) {
            eprintln!("tun: route install failed: {}/{}: {e}", r.addr, r.prefix);
        }
    }
    for r in plan.v6_included.iter().chain(plan.v6_excluded.iter()) {
        if let Err(e) = ifaddr::add_route(ifname, std::net::IpAddr::V6(r.addr), r.prefix, None) {
            eprintln!("tun: route install failed: {}/{}: {e}", r.addr, r.prefix);
        }
    }
}

/// The pre-tunnel default gateway lives in `ifaddr::default_v4_gateway` —
/// a kernel route-table lookup, no subprocess.

/// Run as a TUN proxy: packets arrive on the device, smoltcp terminates TCP,
/// and each flow is relayed through the configured backend.
///
/// Never returns: the loop owns the device until the process is stopped.
fn run_tun(
    tun_cfg: config::TunConfig,
    backend: Arc<dyn backend::Backend>,
    rule_set: Option<Arc<rules::Rules>>,
    pool: udp_entry::SharedPool,
    control_key: Option<String>,
    dispatch: Arc<backend::Dispatch>,
) -> ! {
    let dev = match tun::open(tun_cfg.unit) {
        Ok(d) => d,
        Err(e) => {
            eprintln!("run-tun: open failed: {e}");
            #[cfg(unix)]
            eprintln!("hint: creating a TUN interface requires root (or a VpnService fd), retry with sudo");
            #[cfg(windows)]
            eprintln!("hint: run elevated, and place wintun.dll beside the executable");
            std::process::exit(1);
        }
    };
    println!(
        "shadowcore {VERSION} tun {} = {}/{} intercepting port {} -> backend {}",
        dev.name(),
        tun_cfg.address,
        tun_cfg.prefix,
        tun_cfg.port,
        backend.name()
    );
    // `setupIPSettings` — the Wintun adapter gets the pool's +1 address under
    // /24 and the included/excluded route lists the rule manager composes.
    #[cfg(windows)]
    configure_tun_routes(dev.name(), rule_set.as_deref(), &pool);
    let mut tunnel =
        tunnel::Tunnel::new(dev, tun_cfg.address, tun_cfg.prefix, backend, tun_cfg.port);
    tunnel.set_dispatch(dispatch);
    // `TcpMaxReadLength.v2` — 0 is the binary's unbounded default.
    tunnel.set_max_read_length(tun_cfg.tcp_max_read_length);
    // The rule set goes in before the DNS hijack so the entry it installs is
    // born matching rules too.
    if let Some(rules) = rule_set.clone() {
        tunnel.set_rules(rules);
    }
    // Names are answered locally with a fake address, and the *name* behind that address is
    // what an outbound flow is dialled with, so the exit node does the resolving.
    println!(
        "  {}",
        install_dns(
            &mut tunnel,
            &tun_cfg,
            rule_set.as_deref(),
            &pool,
            control_key
        )
    );
    loop {
        tunnel.poll();
        // Wait on the device *and* every flow's far side. Waiting on the device
        // alone would leave flow events to be discovered by the timeout, which
        // would put the timeout under every response's latency. The bound is
        // still there for the timers.
        tunnel.wait(10);
    }
}

/// F2 acceptance: bring up a TUN device and read one IP packet.
/// Creating an interface needs elevation, so report the exact remedy when it
/// fails.
fn tun_selftest() {
    let mut dev = match tun::open(0) {
        Ok(d) => d,
        Err(e) => {
            eprintln!("tun-selftest: open failed: {e}");
            #[cfg(unix)]
            if e.kind() == std::io::ErrorKind::PermissionDenied {
                eprintln!("hint: creating a TUN interface requires root, retry with sudo");
            }
            #[cfg(windows)]
            eprintln!("hint: run elevated, and place wintun.dll beside the executable");
            std::process::exit(1);
        }
    };
    let ifname = dev.name().to_string();
    println!("tun-selftest: {} is up", ifname);

    // Point-to-point /30 so the peer address exists to ping at.
    let (local, peer) = ("10.9.0.1", "10.9.0.2");
    selftest_configure(&ifname, local, peer);
    println!("tun-selftest: {ifname} = {local} -> {peer}, generating traffic");
    selftest_ping(peer);

    dev.set_nonblocking(true).ok();
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(5);
    let mut seen = None;
    while std::time::Instant::now() < deadline {
        match dev.recv() {
            Ok(pkt) => {
                seen = Some((pkt.len(), pkt[0] >> 4, pkt[9]));
                break;
            }
            Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                std::thread::sleep(std::time::Duration::from_millis(10));
            }
            Err(e) => {
                eprintln!("tun-selftest: recv failed: {e}");
                break;
            }
        }
    }
    selftest_teardown(&ifname);

    match seen {
        Some((len, ver, proto)) => {
            println!("tun-selftest: PASS - read {len} bytes (ipv{ver}, proto {proto})");
        }
        None => {
            eprintln!("tun-selftest: FAIL - no packet read before the deadline");
            std::process::exit(1);
        }
    }
}

/// Give the interface its test addresses. Wintun adapters have no address of
/// their own, so the /30 lands through `ifaddr`; on Unix the ifconfig call
/// both numbers the link and brings it up.
#[cfg(windows)]
fn selftest_configure(ifname: &str, local: &str, _peer: &str) {
    if !set_addr_verified(ifname, local, 30) {
        eprintln!("hint: configure it manually, then rerun:");
        eprintln!("  netsh interface ipv4 set address name=\"{ifname}\" source=static address={local} mask=255.255.255.252 gateway=none");
        std::process::exit(1);
    }
}

#[cfg(unix)]
fn selftest_configure(ifname: &str, local: &str, peer: &str) {
    if !run("ifconfig", &[ifname, "inet", local, peer, "up"]) {
        eprintln!("hint: configure it manually, then rerun:");
        eprintln!("  sudo ifconfig {ifname} inet {local} {peer} up");
        std::process::exit(1);
    }
}

/// One echo request towards the peer; it leaves through the tunnel so the
/// device should read it.
#[cfg(windows)]
fn selftest_ping(peer: &str) {
    let _ping = std::process::Command::new("ping")
        .args(["-n", "1", "-w", "3000", peer])
        .stdout(std::process::Stdio::null())
        .stderr(std::process::Stdio::null())
        .spawn();
}

#[cfg(unix)]
fn selftest_ping(peer: &str) {
    let _ping = std::process::Command::new("ping")
        .args(["-c", "1", "-t", "3", peer])
        .stdout(std::process::Stdio::null())
        .stderr(std::process::Stdio::null())
        .spawn();
}

/// Put the interface back. A Wintun adapter created without a GUID is
/// temporary - it disappears when our handle drops, so nothing else is owed.
#[cfg(windows)]
fn selftest_teardown(_ifname: &str) {}

#[cfg(unix)]
fn selftest_teardown(ifname: &str) {
    run("ifconfig", &[ifname, "down"]);
}

/// Root-free half of the F2 gate: exercises the same `TunDevice` contract
/// through the in-memory pair, including the framing handed to the stack.
fn tun_loopback_check() {
    use tun::TunDevice;
    let (mut kernel, mut stack) = tun::loopback::pair();
    // An ICMP echo request, as it would arrive from the OS.
    let mut pkt = vec![0u8; 28];
    pkt[0] = 0x45;
    pkt[9] = 1; // ICMP
    pkt[20] = 8; // echo request
    if kernel.send(&pkt).is_err() {
        eprintln!("tun-loopback: FAIL - send rejected");
        std::process::exit(1);
    }
    match stack.recv() {
        Ok(got) if got == &pkt[..] => {}
        Ok(got) => {
            eprintln!(
                "tun-loopback: FAIL - {} bytes came back, expected {}",
                got.len(),
                pkt.len()
            );
            std::process::exit(1);
        }
        Err(e) => {
            eprintln!("tun-loopback: FAIL - {e}");
            std::process::exit(1);
        }
    }
    // And the reverse direction, so the contract is symmetric.
    let reply = vec![0x45u8, 0, 0, 28];
    let ok = match stack.send(&reply) {
        Ok(()) => matches!(kernel.recv(), Ok(p) if p == reply.as_slice()),
        Err(_) => false,
    };
    if !ok {
        eprintln!("tun-loopback: FAIL - reverse direction");
        std::process::exit(1);
    }
    println!(
        "tun-loopback: PASS - {} <-> {}, packets framed as bare IP both ways",
        kernel.name(),
        stack.name()
    );
}

fn run(prog: &str, args: &[&str]) -> bool {
    std::process::Command::new(prog)
        .args(args)
        .status()
        .map(|s| s.success())
        .unwrap_or(false)
}

/// Assign a static /N to a fresh Wintun adapter and confirm it reads back.
/// The `netsh` subprocess it replaced could fail with zero diagnosable output
/// (and `set address` even exits 0 on some errors), so this is a direct
/// iphlpapi call - the reported `io::Error` carries the real Win32 code.
#[cfg(windows)]
fn set_addr_verified(ifname: &str, addr: &str, prefix_len: u8) -> bool {
    let parsed = match addr.parse::<std::net::Ipv4Addr>() {
        Ok(a) => a,
        Err(e) => {
            eprintln!("tun: bad interface address {addr}: {e}");
            return false;
        }
    };
    match ifaddr::set_v4_addr(ifname, parsed, prefix_len) {
        Ok(()) => true,
        Err(e) => {
            eprintln!("tun: set {ifname} {addr}/{prefix_len}: {e}");
            false
        }
    }
}

/// Install the DNS hijack when the config carries an upstream, and say which way it went.
///
/// Split out of `run_tun` so it can be exercised without elevation: creating the interface is
/// the only part that needs privileges, and this is the part that decides whether the fake-IP
/// path - answering names locally and dialling the name that an address stands for - is
/// reachable from the binary at all.
///
/// It stays off unless asked for, and that is deliberate: fake-IP mode without a resolver
/// answers every name with an address nothing can reach, which is worse than leaving DNS
/// alone (`tunnel::intercept_udp` documents the same reasoning).
fn install_dns<D: tun::TunDevice>(
    tunnel: &mut tunnel::Tunnel<D>,
    tun: &config::TunConfig,
    rule_set: Option<&rules::Rules>,
    pool: &udp_entry::SharedPool,
    control_key: Option<String>,
) -> String {
    match tun.dns {
        Some(upstream) => {
            // The demux reads the manager's `_stunResponseIp`/`_hijackDnsSet`,
            // so a loaded rule text's `[General]` keys overlay into the same
            // gates — the pairs fields keep priority as the explicit setting.
            let mut hijack_dns = tun.hijack_dns.clone();
            if let Some(r) = rule_set {
                hijack_dns.extend(&r.hijack_dns);
            }
            let gates = udp::Gates {
                stun_response: tun
                    .stun_response_ip
                    .or_else(|| rule_set.and_then(|r| r.stun_response_v4())),
                stun_response6: tun
                    .stun_response_ipv6
                    .or_else(|| rule_set.and_then(|r| r.stun_response_v6())),
                disable_stun: tun.disable_stun,
                block_quic: tun.block_quic || rule_set.is_some_and(|r| r.quic_blocking_policy == 2),
                hijack_dns,
                side_store_compat: tun.side_store_compat,
                tailscale_enabled: tun.tailscale_enabled,
                udp_relay: tun.udp_relay,
            };
            // `dlw_networkDataEncryptionKey`: the provisioned 32-byte key, or a
            // freshly generated one — the first-run path of an empty app-group
            // store. A generated key is printed so it can be provisioned next
            // run, the way the original's generated key is readable once.
            let (key, key_note) = match control_key {
                Some(text) => (
                    control::parse_key(&text).expect("config normalise validated the hex"),
                    "provisioned".to_string(),
                ),
                None => {
                    let mut key = [0u8; 32];
                    getrandom::fill(&mut key).expect("system randomness");
                    let hex: String = key.iter().map(|b| format!("{b:02x}")).collect();
                    (key, format!("generated {hex}"))
                }
            };
            tunnel.intercept_udp(upstream, DNS_PORT, gates, Some(Arc::clone(pool)), Some(key));
            let (base, prefix_len) = {
                let mut entry = tunnel.udp().expect("just installed").lock().expect("lock");
                // `setupOptions` — the app-group values land after the entry
                // exists: `UDPSocketMaxClients`, `UDPSocketActiveTimeout` and
                // the `UDPSocketAllowPorts` set `handlePacket:` gates on.
                entry.set_max_clients(tun.udp_max_clients as usize);
                entry.set_udp_timeout(tun.udp_timeout);
                entry.filter_mut().allow_ranges(&tun.udp_allow_ports);
                let pool = entry.pool();
                (pool.base(), pool.prefix_len())
            };
            format!(
                "dns hijack on: upstream {upstream}, fake-IP {base}/{prefix_len}, control channel key {key_note}"
            )
        }
        None => "dns hijack off: set tun_dns=<host:port> to answer names locally".to_string(),
    }
}

#[cfg(test)]
mod dns_wiring {
    use super::*;
    use crate::tun::loopback;

    /// A tunnel over the in-memory device pair, with a direct backend and no privileges:
    /// what is under test is the wiring, not the device.
    fn tunnel_with(port: u16) -> (loopback::Endpoint, tunnel::Tunnel<loopback::Endpoint>) {
        let backend: Arc<dyn backend::Backend> = Arc::from(
            backend::Registry::builtin()
                .build(&backend::Server {
                    kind: "direct".into(),
                    ..backend::Server::default()
                })
                .expect("direct backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        let tunnel = tunnel::Tunnel::new(
            kernel_dev,
            std::net::Ipv4Addr::new(10, 9, 0, 2),
            24,
            backend,
            port,
        );
        (host_dev, tunnel)
    }

    /// The hijack goes in exactly when the config asks for one, and the line says which way
    /// it went.
    ///
    /// This is the acceptance for a gap that nothing else could see: `intercept_udp` had no
    /// caller at all outside the tunnel's own tests, so the whole fake-IP path was unreachable
    /// from the binary while every gate stayed green.
    #[test]
    fn the_hijack_is_installed_only_when_a_resolver_is_configured() {
        let (_host, mut tunnel) = tunnel_with(80);
        let pool: udp_entry::SharedPool = Arc::new(std::sync::Mutex::new(
            fakeip::FakeIp::default_range().expect("the default range"),
        ));
        let mut tun = config::TunConfig {
            address: "10.9.0.2".parse().expect("an address"),
            prefix: 24,
            port: 80,
            unit: 0,
            dns: Some("1.1.1.1:53".parse().expect("an address")),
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
            hijack_dns: udp::HijackDns::default(),
        };
        let line = install_dns(&mut tunnel, &tun, None, &pool, None);
        assert!(tunnel.udp().is_some(), "the entry is installed: {line}");
        assert!(
            line.contains("1.1.1.1:53"),
            "and the line names the upstream: {line}"
        );
        assert!(
            line.contains("198.18.0.0/15"),
            "and the range it answers from: {line}"
        );

        tun.dns = None;
        let (_host, mut tunnel) = tunnel_with(80);
        let line = install_dns(&mut tunnel, &tun, None, &pool, None);
        assert!(tunnel.udp().is_none(), "no resolver, no pool, no hijack");
        assert!(
            line.contains("off") && line.contains("tun_dns"),
            "and the line says how to turn it on: {line}"
        );
    }
}
