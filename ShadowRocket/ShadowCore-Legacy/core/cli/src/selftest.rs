//! The two device checks this frontend can run, which is what makes F2 checkable by hand.
//!
//! Both are process concerns rather than kernel ones: they print a verdict, set an exit code, and the
//! privileged one drives `ifconfig` and `ping`. `scripts/tun.sh` runs them, and a device that cannot
//! be opened has to say why on a terminal - which is a thing a library cannot decide.

use shadowcore_legacy::tun;

/// F2 acceptance: bring up a TUN device and read one IP packet.
/// Creating an interface needs root, so report the exact remedy when it fails.
pub(crate) fn device() {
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
pub(crate) fn loopback() {
    use shadowcore_legacy::tun::TunDevice;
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

/// Run a helper program, and answer whether it succeeded. Its own output goes where it always did.
fn run(prog: &str, args: &[&str]) -> bool {
    std::process::Command::new(prog)
        .args(args)
        .status()
        .map(|s| s.success())
        .unwrap_or(false)
}
