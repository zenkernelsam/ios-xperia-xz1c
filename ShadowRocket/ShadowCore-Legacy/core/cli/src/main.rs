//! The command line: one frontend over the `shadowcore-legacy` kernel.
//!
//! What is here is only what a *process* owns: the argument list, the exit codes, where the lines go,
//! and the two device checks that report through a terminal. Every decision about the tunnel - which
//! node, which rules, which DNS transport, where the control key lives - is `shadowcore_legacy::app`,
//! which is the same code every other frontend calls.
//!
//! It is a crate of its own rather than a module of the kernel on purpose, and it is the shape the
//! kernel is aiming at (v2ray-core, Xray-core, sing-box and mihomo all keep their command line out of
//! the thing a platform links): a library that carried `main`, `--version` and `process::exit` would
//! make every platform frontend compile a command line it does not have. A platform adapter is the
//! next member, not a `#[cfg]` in this one.

mod run;
mod selftest;

use std::net::TcpListener;
use std::sync::Arc;

use shadowcore_legacy::config;
use shadowcore_legacy::{app, backend, inbound};

/// What `-version` prints, and what every startup banner carries. It is the frontend's own string
/// because it is the frontend that has a `-version`.
pub(crate) const VERSION: &str = "0.2.0 (Rust, foundation)";

/// What the command line asked for.
#[derive(Debug, PartialEq, Eq)]
enum Command {
    /// Print the version and stop.
    Version,
    /// Write a default configuration beside the working directory and stop.
    GenConfig,
    /// Run: on a device if the config carries a `tun=` section, on a listening socket otherwise.
    Run { config: Option<String> },
    /// Bring a TUN device up, read one packet, take it down again.
    TunSelftest,
    /// Drive the in-memory device pair, which needs no privileges.
    TunLoopback,
}

/// Read the arguments into a `Command`.
///
/// Separate from `main`, and pure, because a command line's contract is a thing that can be wrong:
/// which spellings are accepted, which one wins when two appear, and what `-config` with nothing
/// after it means are answers this returns, rather than things a reader has to infer from a loop
/// that also opens devices.
fn parse(args: &[String]) -> Result<Command, String> {
    // `argv[0]` is the program's own name.
    let mut config = None;
    let mut i = 1;
    while i < args.len() {
        match args[i].as_str() {
            // A command that acts and stops wins wherever it appears: it is answered as soon as it is
            // seen, so `-config a -version` prints the version rather than loading `a`.
            "-version" | "--version" => return Ok(Command::Version),
            "-gen-config" | "--gen-config" => return Ok(Command::GenConfig),
            "-tun-selftest" | "--tun-selftest" => return Ok(Command::TunSelftest),
            "-tun-loopback" | "--tun-loopback" => return Ok(Command::TunLoopback),
            "-config" | "--config" => {
                // The last one wins, and nothing after it is `None` rather than an error: a shell
                // whose variable was empty passes that, and the kernel has always answered it with
                // the default configuration.
                i += 1;
                config = args.get(i).cloned();
            }
            other => return Err(format!("unknown arg: {other}")),
        }
        i += 1;
    }
    Ok(Command::Run { config })
}

fn main() {
    // Run-time lines from the kernel - a refusal for one connection, a relay trace, a script's
    // `print` - reach this process's terminal through the sink installed here; the kernel itself
    // prints nothing (`shadowcore_legacy::log`). Startup lines go to `app::start` directly and land
    // in the same `print_note`, so a line reads the same however it was decided.
    shadowcore_legacy::log::install(print_note);
    let args: Vec<String> = std::env::args().collect();
    match parse(&args) {
        Ok(Command::Version) => println!("shadowcore-legacy {VERSION}"),
        Ok(Command::GenConfig) => gen_config(),
        Ok(Command::TunSelftest) => selftest::device(),
        Ok(Command::TunLoopback) => selftest::loopback(),
        Ok(Command::Run { config }) => serve(config.as_deref()),
        Err(e) => eprintln!("{e}"),
    }
}

/// Where a line goes in this frontend: an informational line on stdout, a warning on stderr. That
/// choice is the whole reason the kernel hands out a level instead of printing, and it is made in
/// one place: this frontend installs it as the run-time sink in `main`, and `run.rs` reuses it for
/// the startup lines `app::start` emits.
pub(crate) fn print_note(note: shadowcore_legacy::log::Note) {
    match note.level {
        shadowcore_legacy::log::Level::Info => println!("{}", note.text),
        shadowcore_legacy::log::Level::Warning => eprintln!("{}", note.text),
    }
}

/// Write a sample configuration beside the working directory, which is what `-gen-config` is for.
fn gen_config() {
    match config::to_json(&config::Config::default()) {
        Ok(text) => match std::fs::write("config.json", text) {
            Ok(_) => println!("wrote config.json"),
            Err(e) => eprintln!("gen-config: {e}"),
        },
        Err(e) => eprintln!("gen-config: {e}"),
    }
}

/// Run without a device: the mixed inbound on a socket.
fn serve(config_path: Option<&str>) {
    // An empty path is what `-config` with nothing after it produces, and it means "no file": the
    // default configuration, which is what this frontend has always done with it.
    let cfg_path = config_path.unwrap_or("");
    let cfg = if cfg_path.is_empty() {
        config::Config::default()
    } else {
        match config::load(cfg_path) {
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
        let nodes = cfg.named_servers();
        let groups = cfg.groups().unwrap_or_else(|e| {
            eprintln!("groups: {e}");
            std::process::exit(1);
        });
        run::tun_mode(app::Run {
            tun: &tun_cfg,
            config_path: cfg_path,
            groups,
            nodes: &nodes,
            backend,
            uot: srv.uot,
            udp: srv.udp,
        });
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

#[cfg(test)]
mod tests {
    use super::*;

    /// A command line, as `argv`: the program's own name first.
    fn args(line: &str) -> Vec<String> {
        std::iter::once("shadowcore".to_string())
            .chain(line.split_whitespace().map(str::to_string))
            .collect()
    }

    /// Every spelling that means something, and the default when nothing is said: no arguments is a
    /// run with the default configuration, which is what a shell with no flags gives.
    #[test]
    fn the_arguments_that_do_something_are_the_ones_this_frontend_answers() {
        assert_eq!(
            parse(&args("")).expect("no arguments"),
            Command::Run { config: None }
        );
        assert_eq!(parse(&args("-version")).expect("version"), Command::Version);
        assert_eq!(
            parse(&args("--version")).expect("version"),
            Command::Version
        );
        assert_eq!(
            parse(&args("-gen-config")).expect("gen"),
            Command::GenConfig
        );
        assert_eq!(
            parse(&args("-tun-selftest")).expect("selftest"),
            Command::TunSelftest
        );
        assert_eq!(
            parse(&args("-tun-loopback")).expect("loopback"),
            Command::TunLoopback
        );
        assert_eq!(
            parse(&args("-config /tmp/a.txt")).expect("a config"),
            Command::Run {
                config: Some("/tmp/a.txt".into())
            }
        );
    }

    /// `-config` with nothing after it is not a refusal: an empty shell variable passes exactly that,
    /// and the answer has always been the default configuration.
    #[test]
    fn a_config_flag_with_no_path_is_the_default_configuration() {
        assert_eq!(
            parse(&args("-config")).expect("accepted"),
            Command::Run { config: None }
        );
    }

    /// The two orderings that are defined: the last `-config` wins, and a command that acts and stops
    /// wins wherever it appears.
    #[test]
    fn later_arguments_win_where_that_is_defined() {
        assert_eq!(
            parse(&args("-config a -config b")).expect("accepted"),
            Command::Run {
                config: Some("b".into())
            }
        );
        assert_eq!(
            parse(&args("-config a -version")).expect("accepted"),
            Command::Version
        );
    }

    /// An argument this frontend does not know is reported on stderr rather than ignored - and the
    /// process still exits 0, which is what it has always done and is written down here rather than
    /// changed quietly (`scripts/tun.sh` and `scripts/smoke.sh` are written against it).
    #[test]
    fn an_unknown_argument_is_reported() {
        let e = parse(&args("-nope")).expect_err("refused");
        assert_eq!(e, "unknown arg: -nope");
    }
}
