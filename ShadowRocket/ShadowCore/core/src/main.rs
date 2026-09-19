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
mod inbound;
mod io_util;
mod net;
mod queue;
mod socks;
mod stream;
mod tls;
mod tun;
mod tunnel;

use std::net::TcpListener;
use std::sync::Arc;

const VERSION: &str = "0.2.0 (Rust, foundation)";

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

    let srv = cfg.servers.first().cloned().unwrap_or_default();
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
        run_tun(&tun_cfg, backend);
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
/// and each flow is relayed through the configured backend.
///
/// Never returns: the loop owns the device until the process is stopped.
fn run_tun(tun_cfg: &config::TunConfig, backend: Arc<dyn backend::Backend>) -> ! {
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
    let fd = dev.raw_fd();
    let mut tunnel =
        tunnel::Tunnel::new(dev, tun_cfg.address, tun_cfg.prefix, backend, tun_cfg.port);
    loop {
        tunnel.poll();
        // Block until the device has work, with a bound so timers and the far
        // side of each flow are serviced even when no packet arrives. Putting
        // the flow descriptors in the same poll set is the next step; today the
        // timeout is what keeps latency bounded.
        match fd {
            Some(fd) => wait_readable(fd, 10),
            None => std::thread::sleep(std::time::Duration::from_millis(1)),
        }
    }
}

/// Block until `fd` is readable or the timeout passes.
fn wait_readable(fd: std::os::fd::RawFd, timeout_ms: i32) {
    let mut p = libc::pollfd {
        fd,
        events: libc::POLLIN,
        revents: 0,
    };
    // A failure here just means the loop runs once more; it is not fatal.
    unsafe {
        libc::poll(&mut p, 1, timeout_ms);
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
