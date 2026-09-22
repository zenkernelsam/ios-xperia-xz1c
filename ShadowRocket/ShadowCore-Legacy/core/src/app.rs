//! The application layer: a parsed configuration, turned into a running kernel.
//!
//! This is the part of starting up that is the *same* for every frontend, and it lives here rather
//! than inside one of them because of what the alternative cost. These decisions - which node a
//! `server=` line builds, what a config's own rule lines and the files it names add up to, which
//! transport the DNS hijack asks over, where the control channel's key lives - used to be private
//! functions inside the command line (`cli.rs`), so a second frontend (an iOS framework behind
//! `NEPacketTunnelProvider`, a Windows service, a GUI) could only reach them by copying them, or by
//! driving the binary's command line and reading its output back. They are a library call now, and
//! the frontends that exist are callers of it: `cli/` is the one that ships today.
//!
//! The seam is drawn at the two things a frontend owns, and both are parameters rather than
//! assumptions:
//!
//! - **the device.** [`start`] takes a `TunDevice`, not a unit number, because how a platform gets
//!   one is the platform's business: this kernel's own frontend calls `tun::open`, and a mobile one
//!   calls `tun::from_fd` on the descriptor its `VpnService` or `NEPacketTunnelProvider` was handed.
//! - **the loop and the log.** Nothing here prints and nothing here loops. Every line the kernel
//!   decides goes to the caller's sink *as it is decided*, so a start that fails halfway still has
//!   the lines that explain it, and the caller drives `Tunnel::poll`/`wait` on its own run loop - a
//!   mobile frontend has one already, and it is not this one.
//!
//! A note is a whole line, indentation included: the text is what the kernel decided should be read,
//! and the frontend's only choice is where it goes (a terminal, `os_log`, a ring buffer). That is
//! why the levels are two rather than a formatting decision: a caller that routes them differently
//! is the reason the level is carried at all.
//!
//! What is deliberately *not* here: listening on a socket (`inbound::serve`, the other way this
//! kernel can be entered) and reading the configuration file's bytes (`config::load`, which is where
//! the file format lives).

use std::sync::Arc;

use crate::backend;
use crate::config;
use crate::control;
use crate::dns_tunnel;
use crate::group::Group;
use crate::mmdb;
use crate::rules;
use crate::tun::TunDevice;
use crate::tunnel::Tunnel;

/// The file the control channel's key lives in when the config does not name one. It sits beside the
/// configuration, which is where a device that carries both keeps it.
const CONTROL_KEY_FILE: &str = "control.key";

/// The port the DNS hijack answers on, which is also the port a client queries.
const DNS_PORT: u16 = 53;

/// Whether a line is something that happened or something that went wrong but did not stop the run.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Level {
    Info,
    Warning,
}

/// One line the kernel decided while starting up, for the frontend to log where it logs.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Note {
    pub level: Level,
    /// The line as it should read, indentation included - see this module's note on why.
    pub text: String,
}

impl Note {
    fn info(text: impl Into<String>) -> Note {
        Note {
            level: Level::Info,
            text: text.into(),
        }
    }

    fn warning(text: impl Into<String>) -> Note {
        Note {
            level: Level::Warning,
            text: text.into(),
        }
    }
}

/// A start that did not finish, and which decision it was.
///
/// The step is kept apart from the reason because the frontend decides how the two are written down
/// while the kernel is the one that knows *which* step it was: this frontend's line reads
/// `dns: <why>`, and another one may put the step in a field of its own.
#[derive(Clone, Debug)]
pub struct Failed {
    /// The step, named as a log line names it: `dns`, `groups`, `rules`.
    pub what: &'static str,
    pub why: String,
}

impl std::fmt::Display for Failed {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        // `what: why`, which is the shape every startup failure in this kernel has had.
        write!(f, "{}: {}", self.what, self.why)
    }
}

/// Load the rules: what the config carried, then the files it names, in that order.
///
/// Both halves come from the spec: the terse format carries rule lines, and the engine loads
/// rule documents on top of them (`loadWithFileName:`). The merge order is defined here because
/// the spec does not define it, and a file that cannot be read - or a line that is malformed -
/// stops the run with the file named: a device that started anyway would be running with fewer
/// rules than its config asked for, which is the failure that looks like success.
pub fn load_rules(
    tun_cfg: &config::TunConfig,
    cfg_path: &str,
    log: &mut dyn FnMut(Note),
) -> Result<rules::Rules, String> {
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
        log(Note::info(format!(
            "  rule_file {}: {} rule(s)",
            at.display(),
            from_file.len()
        )));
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
                log(Note::info(format!("  geoip: {}", country.describe())));
                log(Note::info(format!("  geoip: {}", asn.describe())));
                rules.set_geo(rules::Geo { country, asn });
            }
            // One of the two: what loaded still answers for the lines that ask for it, and the
            // others are reported below by name.
            (country, asn) => {
                for db in country.iter().chain(asn.iter()) {
                    log(Note::info(format!("  geoip: {}", db.describe())));
                }
            }
        }
    }
    Ok(rules)
}

/// Install the DNS hijack when the config carries an upstream, and say which way it went.
///
/// Split out of the frontend's run loop so it can be exercised without root: creating the interface
/// is the only part that needs privileges, and this is the part that decides whether the fake-IP
/// path - answering names locally and dialling the name that an address stands for - is
/// reachable at all.
///
/// It stays off unless asked for, and that is deliberate: fake-IP mode without a resolver
/// answers every name with an address nothing can reach, which is worse than leaving DNS
/// alone (`tunnel::intercept_udp` documents the same reasoning).
pub fn install_dns<D: TunDevice>(
    tunnel: &mut Tunnel<D>,
    dns: Option<std::net::SocketAddr>,
    transport: config::DnsTransport,
    sni: Option<&str>,
    cert: Option<&str>,
    log: &mut dyn FnMut(Note),
) -> Result<(), String> {
    let line = match dns {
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
            format!("dns hijack on: upstream {upstream} over {how}, fake-IP {base}/{prefix_len}")
        }
        None => "dns hijack off: set tun_dns=<host:port> to answer names locally".to_string(),
    };
    log(Note::info(format!("  {line}")));
    Ok(())
}

/// One run, as a frontend hands it over: the configuration's device section, where that
/// configuration came from, and the node traffic leaves through.
///
/// A struct rather than nine positional arguments, for a reason that is not style: the two datagram
/// framings (`uot` and `udp`) are both `u8`, so swapping them at a call site would mis-frame
/// datagrams rather than fail to compile. It is also the whole list of what a platform adapter has
/// to come up with, which is worth being able to read in one place.
pub struct Run<'a> {
    /// The configuration's `tun=` section: the device's unit, address and port to intercept.
    pub tun: &'a config::TunConfig,
    /// The configuration file's own path. Relative paths in it (rule files, databases) and the
    /// control channel's key are resolved against this.
    pub config_path: &'a str,
    /// The policy groups, which go in before the rules that name them.
    pub groups: Vec<Group>,
    /// The nodes a group's members refer to, by name.
    pub nodes: &'a [(String, backend::Server)],
    /// The node this run leaves through.
    pub backend: Arc<dyn backend::Backend>,
    /// The node's UDP-over-TCP framing, which a datagram a rule sends to the proxy is wrapped in.
    pub uot: u8,
    /// And its XUDP setting, the other framing a VMess or VLESS node can be asked for.
    pub udp: u8,
}

/// Build a running tunnel from a configuration: the node, the groups, the DNS hijack, the control
/// channel's key, the node's UDP framing and the rules, in the order they depend on each other.
///
/// The order is the part that is not obvious and is therefore the part worth having in one place: a
/// rule can name a group, so the groups go in before the rules are loaded; the DNS entry is
/// installed before either, because a resolution has to be answered the moment packets can flow; and
/// a node that cannot be built stops the run rather than starting with a group that lost a member.
///
/// On success the caller owns a `Tunnel` with all of that in place - and a device whose packets it
/// is now responsible for pumping, which is what [`Tunnel::poll`] and [`Tunnel::wait`] are for.
pub fn start<D: TunDevice>(
    dev: D,
    run: Run<'_>,
    log: &mut dyn FnMut(Note),
) -> Result<Tunnel<D>, Failed> {
    let tun_cfg = run.tun;
    let mut tunnel = Tunnel::new(
        dev,
        tun_cfg.address,
        tun_cfg.prefix,
        run.backend,
        tun_cfg.port,
    );

    // Names are answered locally with a fake address, and the *name* behind that address is what an
    // outbound flow is dialled with, so the exit node does the resolving.
    install_dns(
        &mut tunnel,
        tun_cfg.dns,
        tun_cfg.dns_transport,
        tun_cfg.dns_sni.as_deref(),
        tun_cfg.dns_cert.as_deref(),
        log,
    )
    .map_err(|why| Failed { what: "dns", why })?;

    // The policy groups decide which node a rule that names one ends up at (§6.20), so they go in
    // before the rules are loaded - a rule can name a group, and the group has to be there to be
    // named.
    if !run.groups.is_empty() {
        tunnel
            .set_groups(run.groups, run.nodes)
            .map_err(|why| Failed {
                what: "groups",
                why,
            })?;
        for group in tunnel.groups().iter() {
            log(Note::info(format!(
                "  group {}: {} over {} member(s) ({})",
                group.name,
                group.strategy.name(),
                group.members.len(),
                group.members.join(", ")
            )));
        }
    }

    // The control channel's key: the engine makes one the first time it is needed and keeps it, and
    // this is where the same value lives here (see `control::load_or_create_key` for why it is a file
    // rather than a preferences suite). Without one an encrypted control message is refused with that
    // as the reason, which is the honest outcome: the alternative is answering a message this device
    // cannot read.
    let key_path = match tun_cfg.control_key.as_deref() {
        Some(p) => std::path::PathBuf::from(p),
        None => std::path::Path::new(run.config_path).with_file_name(CONTROL_KEY_FILE),
    };
    match control::load_or_create_key(&key_path) {
        Ok(key) => {
            tunnel.set_control_key(Some(key));
            log(Note::info(format!(
                "  control channel: key {}",
                key_path.display()
            )));
        }
        // A warning rather than a failure: the device runs, and says what will not work.
        Err(e) => log(Note::warning(format!(
            "control key {}: {e} - encrypted control messages will be refused",
            key_path.display()
        ))),
    }

    // The node's UDP-over-TCP framing: what a datagram a rule sends to the proxy is wrapped in
    // (`Server.uot`, and the layouts are in `analysis/FORMATS_RECOVERED.md` §8). Zero means the node
    // was never asked for datagrams, and a proxied datagram is refused with that as the reason.
    tunnel.set_uot(run.uot, run.udp);
    if run.uot != 0 {
        log(Note::info(format!("  udp over tcp: version {}", run.uot)));
    }

    if tun_cfg.control_plain {
        tunnel.set_plain_control(true);
        log(Note::info(
            "  control channel: plain messages accepted (this kernel's own switch; the engine's \
             channel puts every message in its envelope)",
        ));
    }

    // The rules decide direct / proxy / reject per connection. A line this kernel cannot honour is
    // printed rather than dropped, because a config that leans on one of them must not look like it
    // was applied - and a line that is malformed stops the run instead of quietly leaving the device
    // ruleless.
    let rules =
        load_rules(run.tun, run.config_path, log).map_err(|why| Failed { what: "rules", why })?;
    log(Note::info(format!("  rules: {} loaded", rules.len())));
    for line in rules.unsupported() {
        log(Note::info(format!("    cannot be honoured - {line}")));
    }
    tunnel.set_rules(rules);

    Ok(tunnel)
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
        let mut notes: Vec<Note> = Vec::new();
        let rules =
            load_rules(&tun, &cfg_path.to_string_lossy(), &mut |n| notes.push(n)).expect("loaded");
        assert_eq!(rules.len(), 2, "one from the config, one from the file");
        assert!(
            notes.iter().any(|n| n.text.contains("extra.conf")),
            "the file that was read is named in the log: {notes:?}"
        );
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
        let e = load_rules(
            &cfg.tun.expect("tun"),
            &cfg_path.to_string_lossy(),
            &mut |_n| {},
        )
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
            &mut |_n| {},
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
    fn tunnel_with(port: u16) -> (loopback::Endpoint, Tunnel<loopback::Endpoint>) {
        let backend: Arc<dyn backend::Backend> = Arc::from(
            backend::Registry::builtin()
                .build(&backend::Server {
                    kind: "direct".into(),
                    ..backend::Server::default()
                })
                .expect("direct backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        let tunnel = Tunnel::new(
            kernel_dev,
            std::net::Ipv4Addr::new(10, 9, 0, 2),
            24,
            backend,
            port,
        );
        (host_dev, tunnel)
    }

    /// What a wiring call logged, in order: the frontend's sink, as a list.
    fn lines(
        f: impl FnOnce(&mut dyn FnMut(Note)) -> Result<(), String>,
    ) -> Result<Vec<Note>, String> {
        let mut notes: Vec<Note> = Vec::new();
        f(&mut |n| notes.push(n))?;
        Ok(notes)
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
        let notes = lines(|log| {
            install_dns(
                &mut tunnel,
                Some("1.1.1.1:53".parse().expect("an address")),
                config::DnsTransport::Udp,
                None,
                None,
                log,
            )
        })
        .expect("installed");
        let line = &notes[0].text;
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
        let notes = lines(|log| {
            install_dns(
                &mut tunnel,
                Some("1.1.1.1:53".parse().expect("an address")),
                config::DnsTransport::Tcp,
                None,
                None,
                log,
            )
        })
        .expect("installed");
        let line = &notes[0].text;
        assert!(line.contains("tcp"), "the line says which way: {line}");

        // DoT without the two things a TLS upstream needs is refused here, rather than the
        // device sending queries it cannot verify.
        let (_host, mut tunnel) = tunnel_with(80);
        let e = lines(|log| {
            install_dns(
                &mut tunnel,
                Some("1.1.1.1:853".parse().expect("an address")),
                config::DnsTransport::Dot,
                None,
                None,
                log,
            )
        })
        .expect_err("refused");
        assert!(e.contains("tun_dns_sni"), "got: {e}");
        assert!(tunnel.udp().is_none(), "and nothing was installed");

        let (_host, mut tunnel) = tunnel_with(80);
        let notes = lines(|log| {
            install_dns(
                &mut tunnel,
                Some("127.0.0.1:853".parse().expect("an address")),
                config::DnsTransport::Dot,
                Some("dot.example"),
                Some("/tmp/ca.der"),
                log,
            )
        })
        .expect("installed");
        let line = &notes[0].text;
        assert!(
            line.contains("dot (sni dot.example"),
            "the line says how: {line}"
        );
        assert!(
            line.contains("pinned /tmp/ca.der"),
            "and what it pins: {line}"
        );

        let (_host, mut tunnel) = tunnel_with(80);
        let notes = lines(|log| {
            install_dns(
                &mut tunnel,
                None,
                config::DnsTransport::Udp,
                None,
                None,
                log,
            )
        })
        .expect("nothing to install");
        let line = &notes[0].text;
        assert!(tunnel.udp().is_none(), "no resolver, no pool, no hijack");
        assert!(
            line.contains("off") && line.contains("tun_dns"),
            "and the line says how to turn it on: {line}"
        );
    }
}
