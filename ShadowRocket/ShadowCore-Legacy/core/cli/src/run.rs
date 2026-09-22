//! TUN mode: the loop this frontend drives a device in.
//!
//! `shadowcore_legacy::app::start` builds the tunnel - node, groups, DNS hijack, control key, framing,
//! rules - and what is left is the part that belongs to a *process*: opening the device the kernel
//! will read from, saying what it opened, pumping it, and turning a refusal into an exit code.
//!
//! This file is what a mobile frontend replaces. It is handed a device (`tun::from_fd`, from the
//! descriptor `VpnService` or `NEPacketTunnelProvider` gave it) instead of opening one, and its run
//! loop is the platform's - which is why `app::start` takes a device and stops before the loop.

use shadowcore_legacy::app::{self, Level, Note};
use shadowcore_legacy::tun;

use crate::VERSION;

/// Run as a TUN proxy: packets arrive on the device, smoltcp terminates TCP, and each flow is
/// relayed through the configured backend.
///
/// Never returns: the loop owns the device until the process is stopped.
pub(crate) fn tun_mode(run: app::Run<'_>) -> ! {
    let dev = match tun::open(run.tun.unit) {
        Ok(d) => d,
        Err(e) => {
            eprintln!("tun-selftest: open failed: {e}");
            eprintln!(
                "hint: creating a TUN interface requires root (or a VpnService fd), retry with sudo"
            );
            std::process::exit(1);
        }
    };
    println!(
        "shadowcore {VERSION} tun {} = {}/{} intercepting port {} -> backend {}",
        dev.name(),
        run.tun.address,
        run.tun.prefix,
        run.tun.port,
        run.backend.name()
    );
    let mut tunnel = match app::start(dev, run, &mut |note: Note| log(note)) {
        Ok(tunnel) => tunnel,
        Err(e) => {
            eprintln!("{e}");
            std::process::exit(1);
        }
    };
    loop {
        tunnel.poll();
        // Wait on the device *and* every flow's far side. Waiting on the device
        // alone would leave flow events to be discovered by the timeout, which
        // would put the timeout under every response's latency. The bound is
        // still there for the timers.
        tunnel.wait(10);
    }
}

/// Where a note goes in this frontend: an informational line on stdout, a warning on stderr. That
/// choice is the whole reason the kernel hands out a level instead of printing.
fn log(note: Note) {
    match note.level {
        Level::Info => println!("{}", note.text),
        Level::Warning => eprintln!("{}", note.text),
    }
}
