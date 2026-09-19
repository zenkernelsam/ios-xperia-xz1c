//! ShadowCore v2 (Rust) - foundation-first learning kernel.
//! F1: workspace skeleton + backend registry + SOCKS5/HTTP inbound + CLI.

mod backend;
mod config;
mod inbound;
mod io_util;
mod net;
mod socks;
mod stream;
mod tun;

use std::net::TcpListener;
use std::sync::Arc;

const VERSION: &str = "0.2.0 (Rust, foundation)";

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
                let sample = "# shadowcore simple config\nlisten=127.0.0.1:1080\nserver=direct\n";
                match std::fs::write("config.txt", sample) {
                    Ok(_) => println!("wrote config.txt"),
                    Err(e) => eprintln!("gen-config: {e}"),
                }
                return;
            }
            "-config" | "--config" => {
                i += 1;
                cfg_path = args.get(i).cloned().unwrap_or_default();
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

    let srv = cfg.servers.first().cloned().unwrap_or_default();
    let bserver = backend::Server {
        kind: srv.kind.clone(),
        host: srv.host.clone(),
        port: srv.port,
        password: srv.password.clone(),
        method: srv.method.clone(),
    };
    let backend: Arc<dyn backend::Backend> = match backend::build(&bserver) {
        Ok(b) => Arc::from(b),
        Err(e) => {
            eprintln!("backend: {e}");
            return;
        }
    };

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
