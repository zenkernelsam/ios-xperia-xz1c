//! ShadowCore v2 (Rust) - foundation-first learning kernel.
//! F1: workspace skeleton + backend registry + SOCKS5/HTTP inbound + CLI.

// The foundation is built ahead of its users: the cipher dispatch helpers, the
// serial queue and its timer, the pool's statistics and the host-app entry
// points all land in F1-F9 and are covered by their tests, but the layers that
// call them in the binary arrive with U2-U8. Allowing dead code here keeps a
// *real* one visible; delete this attribute once those layers are wired.
#![allow(dead_code)]

mod backend;
mod buf;
mod cipher;
mod config;
mod control;
mod dastrie;
mod dns;
mod dns_tunnel;
mod fakeip;
mod group;
mod h2;
mod inbound;
mod io_util;
mod kcp;
mod lua;
/// mKCP's segments: v2ray's KCP wire format, which is not ikcp's (`crate::kcp`).
mod mkcp;
mod mmdb;
mod mux;
#[cfg(unix)]
mod mux_pool;
mod mux_session;
mod net;
mod queue;
mod quic;
#[cfg(unix)]
mod relay_pool;
mod rules;
mod snappy;
mod socks;
mod stream;
mod tls;
mod tun;
mod tunnel;
mod udp;
mod udp_entry;
mod udp_packet;
mod udp_relay;
mod uot;
mod usage;
mod vless;
mod vmess;
mod ws;
mod xudp;

use std::net::TcpListener;
use std::sync::Arc;

/// The file the control channel's key lives in when the config does not name one. It sits beside the
/// configuration, which is where a device that carries both keeps it.
const CONTROL_KEY_FILE: &str = "control.key";

const VERSION: &str = "0.2.0 (Rust, foundation)";

/// The port the DNS hijack answers on, which is also the port a client queries.
const DNS_PORT: u16 = 53;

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

    let cfg = if cfg_path.is_empty() {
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

    let mut srv = cfg.servers.first().cloned().unwrap_or_default();
    // The front hop travels on the node description, which is where every backend looks for it: the
    // engine's chain proxy is one setting for all nodes, and this is that shape.
    srv.front = cfg.front.clone();
    let backend: Arc<dyn backend::Backend> = match backend::Registry::builtin().build_chain(&srv, 0)
    {
        Ok(b) => Arc::from(b),
        Err(e) => {
            eprintln!("backend: {e}");
            return;
        }
    };

    // TUN mode: intercept a port on a device instead of listening on a socket.
    if let Some(tun_cfg) = cfg.tun.clone() {
        run_tun(
            &tun_cfg,
            &cfg_path,
            cfg.groups().unwrap_or_else(|e| {
                eprintln!("groups: {e}");
                std::process::exit(1);
            }),
            &cfg.named_servers(),
            backend,
            srv.uot,
            srv.udp,
        );
    }

    let mode = inbound::Mode::Mixed;
    let listener = match TcpListener::bind(&cfg.listen) {
        Ok(l) => l,
        Err(e) => {
            eprintln!("listen {}: {e}", cfg.listen);
            return;
        }
    };
    println!(
        "shadowcore {VERSION} listening on {} -> backend {}",
        cfg.listen,
        backend.name()
    );
    inbound::serve(listener, backend, mode);
}

/// Run as a TUN proxy: packets arrive on the device, smoltcp terminates TCP,
/// and each flow is relayed through the configured backend. `uot` is the node's UDP-over-TCP
/// framing, which a datagram a rule sends to the proxy is wrapped in.
///
/// Never returns: the loop owns the device until the process is stopped.
fn run_tun(
    tun_cfg: &config::TunConfig,
    cfg_path: &str,
    groups: Vec<crate::group::Group>,
    nodes: &[(String, backend::Server)],
    backend: Arc<dyn backend::Backend>,
    // The node's UDP-over-TCP framing, which a datagram a rule sends to the proxy is wrapped in.
    uot: u8,
    // And its XUDP setting, which is the other framing a VMess or VLESS node can be asked for.
    udp: u8,
) -> ! {
    let dev = match tun::open(tun_cfg.unit) {
        Ok(d) => d,
        Err(e) => {
            eprintln!("tun-selftest: open failed: {e}");
            eprintln!("hint: creating a TUN interface requires root (or a VpnService fd), retry with sudo");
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
    let mut tunnel =
        tunnel::Tunnel::new(dev, tun_cfg.address, tun_cfg.prefix, backend, tun_cfg.port);
    // Names are answered locally with a fake address, and the *name* behind that address is
    // what an outbound flow is dialled with, so the exit node does the resolving.
    match install_dns(
        &mut tunnel,
        tun_cfg.dns,
        tun_cfg.dns_transport,
        tun_cfg.dns_sni.as_deref(),
        tun_cfg.dns_cert.as_deref(),
    ) {
        Ok(line) => println!("  {line}"),
        // A config that asks for a transport it has not given the parameters for is refused here,
        // rather than the device sending queries it cannot verify.
        Err(e) => {
            eprintln!("dns: {e}");
            std::process::exit(1);
        }
    }
    // The policy groups decide which node a rule that names one ends up at (§6.20), so they go in before
    // the rules are loaded - a rule can name a group, and the group has to be there to be named. A node
    // that cannot be built stops the run rather than starting with a group that lost a member.
    if !groups.is_empty() {
        match tunnel.set_groups(groups, nodes) {
            Ok(()) => {
                for group in tunnel.groups().iter() {
                    println!(
                        "  group {}: {} over {} member(s) ({})",
                        group.name,
                        group.strategy.name(),
                        group.members.len(),
                        group.members.join(", ")
                    );
                }
            }
            Err(e) => {
                eprintln!("groups: {e}");
                std::process::exit(1);
            }
        }
    }

    // The control channel's key: the engine makes one the first time it is needed and keeps it, and
    // this is where the same value lives here (see `control::load_or_create_key` for why it is a file
    // rather than a preferences suite). Without one an encrypted control message is refused with that
    // as the reason, which is the honest outcome: the alternative is answering a message this device
    // cannot read.
    let key_path = match tun_cfg.control_key.as_deref() {
        Some(p) => std::path::PathBuf::from(p),
        None => std::path::Path::new(cfg_path).with_file_name(CONTROL_KEY_FILE),
    };
    match control::load_or_create_key(&key_path) {
        Ok(key) => {
            tunnel.set_control_key(Some(key));
            println!("  control channel: key {}", key_path.display());
        }
        Err(e) => eprintln!(
            "control key {}: {e} - encrypted control messages will be refused",
            key_path.display()
        ),
    }

    // The node's UDP-over-TCP framing: what a datagram a rule sends to the proxy is wrapped in
    // (`Server.uot`, and the layouts are in `analysis/FORMATS_RECOVERED.md` §8). Zero means the node
    // was never asked for datagrams, and a proxied datagram is refused with that as the reason.
    tunnel.set_uot(uot, udp);
    if uot != 0 {
        println!("  udp over tcp: version {uot}");
    }

    if tun_cfg.control_plain {
        tunnel.set_plain_control(true);
        println!(
            "  control channel: plain messages accepted (this kernel's own switch; the engine's \
             channel puts every message in its envelope)"
        );
    }

    // The rules decide direct / proxy / reject per connection. A line this kernel cannot
    // honour is printed rather than dropped, because a config that leans on one of them must
    // not look like it was applied - and a line that is malformed stops the run instead of
    // quietly leaving the device ruleless.
    match load_rules(tun_cfg, cfg_path) {
        Ok(rules) => {
            println!("  rules: {} loaded", rules.len());
            for line in rules.unsupported() {
                println!("    cannot be honoured - {line}");
            }
            tunnel.set_rules(rules);
        }
        Err(e) => {
            eprintln!("rules: {e}");
            std::process::exit(1);
        }
    }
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
/// Creating an interface needs root, so report the exact remedy when it fails.
fn tun_selftest() {
    let mut dev = match tun::open(0) {
        Ok(d) => d,
        Err(e) => {
            eprintln!("tun-selftest: open failed: {e}");
            if e.kind() == std::io::ErrorKind::PermissionDenied {
                eprintln!("hint: creating a TUN interface requires root, retry with sudo");
            }
            std::process::exit(1);
        }
    };
    let ifname = dev.name().to_string();
    println!("tun-selftest: {} is up", ifname);

    // Point-to-point /30 so the peer address exists to ping at.
    let (local, peer) = ("10.9.0.1", "10.9.0.2");
    if !run("ifconfig", &[&ifname, "inet", local, peer, "up"]) {
        eprintln!("hint: configure it manually, then rerun:");
        eprintln!("  sudo ifconfig {ifname} inet {local} {peer} up");
        std::process::exit(1);
    }
    println!("tun-selftest: {ifname} = {local} -> {peer}, generating traffic");

    // The ping leaves through the tun, so we should read its echo request.
    let _ping = std::process::Command::new("ping")
        .args(["-c", "1", "-t", "3", peer])
        .stdout(std::process::Stdio::null())
        .stderr(std::process::Stdio::null())
        .spawn();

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
    run("ifconfig", &[&ifname, "down"]);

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

/// Load the rules: what the config carried, then the files it names, in that order.
///
/// Both halves come from the spec: the terse format carries rule lines, and the engine loads
/// rule documents on top of them (`loadWithFileName:`). The merge order is defined here because
/// the spec does not define it, and a file that cannot be read - or a line that is malformed -
/// stops the run with the file named: a device that started anyway would be running with fewer
/// rules than its config asked for, which is the failure that looks like success.
fn load_rules(tun_cfg: &config::TunConfig, cfg_path: &str) -> Result<rules::Rules, String> {
    // Relative to the config, because that is where a path in the config is read from.
    let dir = std::path::Path::new(cfg_path)
        .parent()
        .map(|p| p.to_path_buf())
        .unwrap_or_default();
    // `RULE-SET`/`DOMAIN-SET` are pulled in **before** parsing, in place: the rules a set holds take
    // the position of the line that names it, because in this list order is the semantics. Paths are
    // relative to the config, like `rule_file=` above.
    let read_set = |path: &str| -> Result<String, String> {
        let at = dir.join(path);
        std::fs::read_to_string(&at).map_err(|e| format!("{e}"))
    };
    let mut read_for_rules = read_set;
    let explicit = rules::Rules::expand_sets(&tun_cfg.rules.join("\n"), &mut read_for_rules)?;
    let mut rules = rules::Rules::parse(&explicit)?;
    for file in &tun_cfg.rule_file {
        let at = dir.join(file);
        let text = std::fs::read_to_string(&at).map_err(|e| format!("{}: {e}", at.display()))?;
        let mut read_for_file = read_set;
        let expanded = rules::Rules::expand_sets(&text, &mut read_for_file)
            .map_err(|e| format!("{}: {e}", at.display()))?;
        let from_file =
            rules::Rules::parse(&expanded).map_err(|e| format!("{}: {e}", at.display()))?;
        println!("  rule_file {}: {} rule(s)", at.display(), from_file.len());
        // A document that cannot be planned is a document that cannot be loaded, and half a rule list
        // is worse than a refusal: say which file, and stop.
        rules
            .append(from_file)
            .map_err(|e| format!("{}: {e}", at.display()))?;
    }

    // The two databases `GEOIP` and `IP-ASN` match against, and only when a line asks for them:
    // they are ten megabytes each, and mapping one nobody asks about is a cost with no answer.
    if rules.needs_geo() {
        // The engine looks a database up *by name* (`+[MMDB mmdbWithName:]` asks the framework for
        // the resource and falls back to the packet tunnel's directory), so a config that names no
        // path gets the same search: the name, next to the config.
        let load =
            |named: &Option<String>, default: &str| -> Result<Option<mmdb::Database>, String> {
                let at = match named {
                    Some(path) => dir.join(path),
                    None => dir.join(default),
                };
                if !at.exists() {
                    // A path that was written down has to be there; a default name is a convenience,
                    // and its absence is reported by `rules.unsupported()` below with the line that
                    // wants it - which is the honest answer, because a `GEOIP` rule that cannot look
                    // anything up matches nothing at all.
                    return match named {
                        Some(_) => Err(format!("{}: not found", at.display())),
                        None => Ok(None),
                    };
                }
                mmdb::Database::open(&at).map(Some)
            };
        let country = load(&tun_cfg.geoip, "GeoLite2-Country.mmdb")?;
        let asn = load(&tun_cfg.asn, "GeoLite2-ASN.mmdb")?;
        match (country, asn) {
            (Some(country), Some(asn)) => {
                println!("  geoip: {}", country.describe());
                println!("  geoip: {}", asn.describe());
                rules.set_geo(rules::Geo { country, asn });
            }
            // One of the two: what loaded still answers for the lines that ask for it, and the
            // others are reported below by name.
            (country, asn) => {
                for db in country.iter().chain(asn.iter()) {
                    println!("  geoip: {}", db.describe());
                }
            }
        }
    }
    Ok(rules)
}

/// Install the DNS hijack when the config carries an upstream, and say which way it went.
///
/// Split out of `run_tun` so it can be exercised without root: creating the interface is the
/// only part that needs privileges, and this is the part that decides whether the fake-IP
/// path - answering names locally and dialling the name that an address stands for - is
/// reachable from the binary at all.
///
/// It stays off unless asked for, and that is deliberate: fake-IP mode without a resolver
/// answers every name with an address nothing can reach, which is worse than leaving DNS
/// alone (`tunnel::intercept_udp` documents the same reasoning).
fn install_dns<D: tun::TunDevice>(
    tunnel: &mut tunnel::Tunnel<D>,
    dns: Option<std::net::SocketAddr>,
    transport: config::DnsTransport,
    sni: Option<&str>,
    cert: Option<&str>,
) -> Result<String, String> {
    match dns {
        Some(upstream) => {
            let how = match transport {
                config::DnsTransport::Udp => {
                    tunnel.intercept_udp_over(upstream, DNS_PORT, dns_tunnel::Transport::Udp);
                    "udp".to_string()
                }
                config::DnsTransport::Tcp => {
                    tunnel.intercept_udp_over(upstream, DNS_PORT, dns_tunnel::Transport::Tcp);
                    "tcp".to_string()
                }
                config::DnsTransport::Dot => {
                    let sni = sni.ok_or("tun_dns_transport=dot needs tun_dns_sni")?;
                    let cert =
                        cert.ok_or("tun_dns_transport=dot needs tun_dns_cert, the CA to pin")?;
                    tunnel.intercept_dot(upstream, DNS_PORT, sni, cert);
                    format!("dot (sni {sni}, pinned {cert})")
                }
                config::DnsTransport::Doh => {
                    let sni = sni.ok_or("tun_dns_transport=doh needs tun_dns_sni")?;
                    let cert =
                        cert.ok_or("tun_dns_transport=doh needs tun_dns_cert, the CA to pin")?;
                    tunnel.intercept_doh(upstream, DNS_PORT, sni, cert);
                    format!("doh (sni {sni}, pinned {cert})")
                }
                config::DnsTransport::Doq => {
                    let sni = sni.ok_or("tun_dns_transport=doq needs tun_dns_sni")?;
                    let cert =
                        cert.ok_or("tun_dns_transport=doq needs tun_dns_cert, the CA to pin")?;
                    tunnel.intercept_doq(upstream, DNS_PORT, sni, cert);
                    format!("doq (sni {sni}, pinned {cert})")
                }
            };
            let (base, prefix_len) = {
                let entry = tunnel.udp().expect("just installed").lock().expect("lock");
                (entry.pool().base(), entry.pool().prefix_len())
            };
            Ok(format!(
                "dns hijack on: upstream {upstream} over {how}, fake-IP {base}/{prefix_len}"
            ))
        }
        None => Ok("dns hijack off: set tun_dns=<host:port> to answer names locally".to_string()),
    }
}

#[cfg(test)]
mod rules_wiring {
    use super::*;

    fn named(host: &str) -> rules::Request<'_> {
        rules::Request {
            domain: Some(host),
            ip: None,
            src: None,
            port: 443,
            network: rules::Network::Tcp,
        }
    }

    /// A config's own rules and the rule files it names are both loaded, and a file that cannot
    /// be read is named rather than quietly skipped.
    #[test]
    fn the_configs_rules_and_its_files_are_both_loaded() {
        let dir = std::env::temp_dir().join(format!("shadowcore-rules-{}", std::process::id()));
        std::fs::create_dir_all(&dir).expect("a temp dir");
        std::fs::write(dir.join("extra.conf"), "DOMAIN,from.file,DIRECT\n").expect("write");
        let cfg_path = dir.join("rules.txt");
        std::fs::write(
            &cfg_path,
            "tun=10.9.0.2/24\nrule=DOMAIN,from.config,PROXY\nrule_file=extra.conf\n",
        )
        .expect("write");

        let cfg = config::load(&cfg_path.to_string_lossy()).expect("the config parses");
        let tun = cfg.tun.expect("a tun section");
        let rules = load_rules(&tun, &cfg_path.to_string_lossy()).expect("loaded");
        assert_eq!(rules.len(), 2, "one from the config, one from the file");
        assert!(
            rules.decide(&named("from.config")).is_some(),
            "the config's own rule is there"
        );
        assert!(
            rules.decide(&named("from.file")).is_some(),
            "and so is the file's"
        );

        // A file that is not there names itself in the error.
        std::fs::write(&cfg_path, "tun=10.9.0.2/24\nrule_file=absent.conf\n").expect("write");
        let cfg = config::load(&cfg_path.to_string_lossy()).expect("parses");
        let e = load_rules(&cfg.tun.expect("tun"), &cfg_path.to_string_lossy())
            .err()
            .expect("refused");
        assert!(e.contains("absent.conf"), "got: {e}");
    }

    /// The shipping path installs the store: this is the same code `-config` runs, so a rule set large
    /// enough to be stored is a thing the binary can actually reach, not one only the unit tests can.
    ///
    /// Two files each under the threshold and together past it also say that the merge re-decides the
    /// source, which is the case a config with `rule_file=` hits in the wild.
    #[test]
    fn a_large_rule_file_is_stored_when_the_config_is_loaded() {
        let dir = std::env::temp_dir().join(format!("shadowcore-bigrules-{}", std::process::id()));
        std::fs::create_dir_all(&dir).expect("a temp dir");

        let half = rules::IN_MEMORY_HOSTS / 2 + 1;
        for (file, prefix, policy) in [("a.conf", "a", "DIRECT"), ("b.conf", "b", "REJECT")] {
            let mut text = String::new();
            for k in 0..half {
                text.push_str(&format!("DOMAIN-SUFFIX,{prefix}{k}.example,{policy}\n"));
            }
            std::fs::write(dir.join(file), text).expect("write");
        }
        let cfg_path = dir.join("big.txt");
        std::fs::write(
            &cfg_path,
            "tun=10.9.0.2/24\nrule_file=a.conf\nrule_file=b.conf\n",
        )
        .expect("write");

        let cfg = config::load(&cfg_path.to_string_lossy()).expect("the config parses");
        let rules = load_rules(
            &cfg.tun.expect("a tun section"),
            &cfg_path.to_string_lossy(),
        )
        .expect("loaded");
        assert_eq!(rules.len(), half * 2);
        assert!(
            rules.uses_store(),
            "{} host rules from two files is past the threshold",
            half * 2
        );
        assert_eq!(
            rules
                .decide(&named("x.a0.example"))
                .map(|rule| rule.line.clone()),
            Some("DOMAIN-SUFFIX,a0.example,DIRECT".to_string())
        );
        assert_eq!(
            rules
                .decide(&named("x.b0.example"))
                .map(|rule| rule.line.clone()),
            Some("DOMAIN-SUFFIX,b0.example,REJECT".to_string())
        );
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
        let line = install_dns(
            &mut tunnel,
            Some("1.1.1.1:53".parse().expect("an address")),
            config::DnsTransport::Udp,
            None,
            None,
        )
        .expect("installed");
        assert!(tunnel.udp().is_some(), "the entry is installed: {line}");
        assert!(
            line.contains("1.1.1.1:53"),
            "and the line names the upstream: {line}"
        );
        assert!(
            line.contains("198.18.0.0/15"),
            "and the range it answers from: {line}"
        );
        assert!(line.contains("udp"), "and the transport: {line}");

        // The chosen transport reaches the pool rather than being decoration: it is the
        // one the first query goes out on (interop.sh is what proves the wire part).
        let (_host, mut tunnel) = tunnel_with(80);
        let line = install_dns(
            &mut tunnel,
            Some("1.1.1.1:53".parse().expect("an address")),
            config::DnsTransport::Tcp,
            None,
            None,
        )
        .expect("installed");
        assert!(line.contains("tcp"), "the line says which way: {line}");

        // DoT without the two things a TLS upstream needs is refused here, rather than the
        // device sending queries it cannot verify.
        let (_host, mut tunnel) = tunnel_with(80);
        let e = install_dns(
            &mut tunnel,
            Some("1.1.1.1:853".parse().expect("an address")),
            config::DnsTransport::Dot,
            None,
            None,
        )
        .expect_err("refused");
        assert!(e.contains("tun_dns_sni"), "got: {e}");
        assert!(tunnel.udp().is_none(), "and nothing was installed");

        let (_host, mut tunnel) = tunnel_with(80);
        let line = install_dns(
            &mut tunnel,
            Some("127.0.0.1:853".parse().expect("an address")),
            config::DnsTransport::Dot,
            Some("dot.example"),
            Some("/tmp/ca.der"),
        )
        .expect("installed");
        assert!(
            line.contains("dot (sni dot.example"),
            "the line says how: {line}"
        );
        assert!(
            line.contains("pinned /tmp/ca.der"),
            "and what it pins: {line}"
        );

        let (_host, mut tunnel) = tunnel_with(80);
        let line = install_dns(&mut tunnel, None, config::DnsTransport::Udp, None, None)
            .expect("nothing to install");
        assert!(tunnel.udp().is_none(), "no resolver, no pool, no hijack");
        assert!(
            line.contains("off") && line.contains("tun_dns"),
            "and the line says how to turn it on: {line}"
        );
    }
}
