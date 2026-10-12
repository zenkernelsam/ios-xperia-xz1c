//! W4-001 B0 — the loopback baseline harness. `#[ignore]` tests only;
//! run with `cargo test --release bench -- --ignored --nocapture`.
//!
//! Per W4: fixed rig before tuning. Real sockets end to end — a discard
//! or source origin, the real `serve` accept loop, `Mode::Socks5`, the
//! `Direct` backend — so every byte crosses handshake → consult → relay
//! threads exactly once. Reported cells: direction × concurrency, warm-
//! up then seven timed runs, raw values plus median. CPU comes from
//! GetProcessTimes, memory/handles from K32GetProcessMemoryInfo and
//! GetProcessHandleCount for this entire test process, including the client
//! and origin. These are harness costs, not isolated engine/competitor costs.
//! The resource window includes warmup, and its byte denominator must too.
//! Nothing here is a benchmark *result* — it is
//! the instrument; numbers land in artifacts/w4-b0/ when run.

#[cfg(test)]
mod tests {
    use crate::backend::Backend;
    use crate::inbound;
    use std::io::{Read, Write};
    use std::net::{TcpListener, TcpStream};
    use std::sync::Arc;
    use std::thread;
    use std::time::{Duration, Instant};

    const MIB: usize = 1 << 20;
    /// Total bytes per direction per run — well past the "don't infer
    /// sustained throughput from a 64KiB transfer" bar.
    const TOTAL: usize = 128 * MIB;
    /// Application write size — a typical client feed.
    const CHUNK: usize = 64 << 10;

    struct Proc {
        cpu_ms: f64,
        ws_kib: usize,
        peak_ws_kib: usize,
        handles: u32,
    }

    #[cfg(windows)]
    fn proc_stats() -> Proc {
        use windows_sys::Win32::System::ProcessStatus::{
            K32GetProcessMemoryInfo, PROCESS_MEMORY_COUNTERS,
        };
        use windows_sys::Win32::System::Threading::{
            GetCurrentProcess, GetProcessHandleCount, GetProcessTimes,
        };
        unsafe {
            let h = GetCurrentProcess();
            let (mut c, mut e, mut k, mut u) = (
                std::mem::zeroed(),
                std::mem::zeroed(),
                std::mem::zeroed(),
                std::mem::zeroed(),
            );
            GetProcessTimes(h, &mut c, &mut e, &mut k, &mut u);
            let ticks = |t: windows_sys::Win32::Foundation::FILETIME| {
                (t.dwHighDateTime as u64) << 32 | t.dwLowDateTime as u64
            };
            let mut mc: PROCESS_MEMORY_COUNTERS = std::mem::zeroed();
            mc.cb = std::mem::size_of::<PROCESS_MEMORY_COUNTERS>() as u32;
            K32GetProcessMemoryInfo(
                h,
                &mut mc,
                std::mem::size_of::<PROCESS_MEMORY_COUNTERS>() as u32,
            );
            let mut hc = 0u32;
            GetProcessHandleCount(h, &mut hc);
            Proc {
                cpu_ms: (ticks(k) + ticks(u)) as f64 / 10_000.0,
                ws_kib: mc.WorkingSetSize / 1024,
                peak_ws_kib: mc.PeakWorkingSetSize / 1024,
                handles: hc,
            }
        }
    }

    #[cfg(not(windows))]
    fn proc_stats() -> Proc {
        Proc {
            cpu_ms: 0.0,
            ws_kib: 0,
            peak_ws_kib: 0,
            handles: 0,
        }
    }

    /// A length-delimited sink: verifies the payload and acknowledges the
    /// bytes received. Successful socket writes alone do not prove delivery.
    fn sink_origin() -> (std::net::SocketAddr, Arc<std::sync::Mutex<u64>>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let n = Arc::new(std::sync::Mutex::new(0u64));
        let n2 = Arc::clone(&n);
        thread::spawn(move || {
            for s in l.incoming().flatten() {
                let n3 = Arc::clone(&n2);
                thread::spawn(move || {
                    let mut s = s;
                    s.set_read_timeout(Some(SOCK_OP_TIMEOUT)).unwrap();
                    s.set_write_timeout(Some(SOCK_OP_TIMEOUT)).unwrap();
                    let mut size = [0u8; 8];
                    s.read_exact(&mut size).expect("upload size");
                    let total = u64::from_be_bytes(size);
                    assert!(total <= TOTAL as u64, "upload exceeds the cell budget");
                    let mut b = vec![0u8; CHUNK];
                    let mut left = total;
                    while left > 0 {
                        let room = (left as usize).min(b.len());
                        let r = s.read(&mut b[..room]).expect("upload body");
                        assert!(r > 0, "upload truncated with {left} bytes missing");
                        assert!(b[..r].iter().all(|&x| x == 0xA5), "upload corruption");
                        left -= r as u64;
                    }
                    *n3.lock().unwrap() += total;
                    s.write_all(&size).expect("acknowledge verified upload");
                    s.shutdown(std::net::Shutdown::Write).unwrap();
                });
            }
        });
        (addr, n)
    }

    /// A source origin: writes the complete body, then FIN follows the data.
    fn source_origin(bytes: usize) -> std::net::SocketAddr {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        thread::spawn(move || {
            for s in l.incoming().flatten() {
                thread::spawn(move || {
                    let mut s = s;
                    let mut left = bytes;
                    let b = vec![0x5Au8; CHUNK];
                    while left > 0 {
                        let w = left.min(CHUNK);
                        if s.write_all(&b[..w]).is_err() {
                            break;
                        }
                        left -= w;
                    }
                    let _ = s.shutdown(std::net::Shutdown::Write);
                });
            }
        });
        addr
    }

    /// One `serve` accept loop with the Direct backend on a random port.
    fn spawn_proxy() -> std::net::SocketAddr {
        spawn_proxy_with(
            Arc::new(crate::backend::direct::Direct),
            inbound::Mode::Socks5,
        )
    }

    /// One `serve` accept loop over an arbitrary backend/inbound mode —
    /// the cipher cells ride Shadowsocks, the framing cell HTTP CONNECT.
    fn spawn_proxy_with(backend: Arc<dyn Backend>, mode: inbound::Mode) -> std::net::SocketAddr {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        thread::spawn(move || {
            inbound::serve(l, backend, mode, None, false, None);
        });
        addr
    }

    /// The independent Go interop peer as a Shadowsocks `-relay` node —
    /// every cipher byte is encrypted by us and decrypted by code we did
    /// not write, which is the whole point of a B0 cipher cell. Port 0
    /// reports back on stdout; `None` = SKIP (peer binary absent).
    fn spawn_ss_peer(method: &str) -> Option<(std::net::SocketAddr, std::process::Child)> {
        let exe = concat!(
            env!("CARGO_MANIFEST_DIR"),
            "\\scripts\\interop\\interop-peer.exe"
        );
        if !std::path::Path::new(exe).exists() {
            return None;
        }
        let mut child = std::process::Command::new(exe)
            .args(["-relay", "-method", method, "0"])
            .stdout(std::process::Stdio::piped())
            .stderr(std::process::Stdio::null())
            .spawn()
            .ok()?;
        let mut rdr = std::io::BufReader::new(child.stdout.take()?);
        // The listen line must arrive inside PEER_STARTUP_TIMEOUT — a
        // wedged child is killed and reported SKIP, never a matrix hang.
        // The reader thread stays on the pipe afterwards to keep it
        // drained so target lines never fill it and stall the peer.
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            use std::io::BufRead;
            let mut line = String::new();
            let first = rdr.read_line(&mut line).map(|_| line);
            let _ = tx.send(first);
            let mut sink = Vec::new();
            let _ = rdr.read_to_end(&mut sink);
        });
        let line = match rx.recv_timeout(PEER_STARTUP_TIMEOUT) {
            Ok(Ok(l)) => l,
            _ => {
                let _ = child.kill();
                let _ = child.wait();
                return None;
            }
        };
        // `listening 127.0.0.1:P shadowsocks method X`
        let addr = line
            .strip_prefix("listening ")
            .and_then(|s| s.split(' ').next())
            .and_then(|s| s.parse().ok());
        if addr.is_none() {
            let _ = child.kill();
            let _ = child.wait();
        }
        addr.map(|a| (a, child))
    }

    /// A competitor proxy: exe + JSON config, `listen_port` substituted
    /// in. Readiness is a bounded connect probe on the listen port —
    /// `None` = SKIP (binary absent or refused to start).
    fn spawn_json_peer(
        name: &str,
        exe: &std::path::Path,
        args: &[&str],
        config: &str,
    ) -> Option<(u16, std::process::Child)> {
        if !exe.exists() {
            return None;
        }
        // Reserve the listen port by probe-bind then release — a bench
        // never fights for ports in parallel.
        let port = TcpListener::bind("127.0.0.1:0")
            .ok()?
            .local_addr()
            .ok()?
            .port();
        let dir = std::env::temp_dir().join(format!("sc-bench-{name}-{port}"));
        std::fs::create_dir_all(&dir).ok()?;
        let cfg_path = dir.join("config.json");
        std::fs::write(&cfg_path, config.replace("__PORT__", &port.to_string())).ok()?;
        let mut child = std::process::Command::new(exe)
            .args(
                args.iter()
                    .map(|a| a.replace("__DIR__", &dir.to_string_lossy())),
            )
            .current_dir(exe.parent()?)
            .stdout(std::process::Stdio::null())
            .stderr(std::process::Stdio::null())
            .spawn()
            .ok()?;
        for _ in 0..100 {
            if TcpStream::connect(("127.0.0.1", port)).is_ok() {
                return Some((port, child));
            }
            if let Ok(Some(_)) = child.try_wait() {
                break;
            }
            thread::sleep(Duration::from_millis(50));
        }
        let _ = child.kill();
        None
    }

    /// sing-box 1.14 as a socks→shadowsocks proxy under the same rig.
    fn spawn_singbox(
        peer: std::net::SocketAddr,
        method: &str,
    ) -> Option<(u16, std::process::Child)> {
        let exe = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("..\\.tools\\peers\\sing-box-1.14.1-windows-amd64\\sing-box.exe");
        let cfg = format!(
            r#"{{"log":{{"level":"warn"}},"inbounds":[{{"type":"socks","tag":"in","listen":"127.0.0.1","listen_port":__PORT__}}],"outbounds":[{{"type":"shadowsocks","tag":"out","server":"{}","server_port":{},"method":"{}","password":"shadowcore-interop"}}]}}"#,
            peer.ip(),
            peer.port(),
            method
        );
        spawn_json_peer(
            "sing-box",
            &exe,
            &["run", "-c", "__DIR__\\config.json"],
            &cfg,
        )
    }

    /// Xray as the same shape: socks inbound, shadowsocks outbound.
    fn spawn_xray(peer: std::net::SocketAddr, method: &str) -> Option<(u16, std::process::Child)> {
        let exe = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("..\\.tools\\peers\\xray\\xray.exe");
        let cfg = format!(
            r#"{{"log":{{"loglevel":"warning"}},"inbounds":[{{"protocol":"socks","port":__PORT__,"listen":"127.0.0.1","settings":{{"auth":"noauth","udp":false}},"sniffing":{{"enabled":false}}}}],"outbounds":[{{"protocol":"shadowsocks","settings":{{"servers":[{{"address":"{}","port":{},"method":"{}","password":"shadowcore-interop"}}]}}}}]}}"#,
            peer.ip(),
            peer.port(),
            method
        );
        spawn_json_peer("xray", &exe, &["run", "-c", "__DIR__\\config.json"], &cfg)
    }

    /// SOCKS5 handshake + CONNECT to `target`; returns the open stream
    /// and the handshake wall-clock (TTFB proxy for the establish path).
    /// `watch` lands before the greeting so the handshake itself is
    /// cancellable/bounded — not just the payload phase after it.
    fn socks5_connect(
        cancel: &Arc<Cancel>,
        proxy: std::net::SocketAddr,
        target: std::net::SocketAddr,
    ) -> (TcpStream, Duration) {
        let t0 = Instant::now();
        let mut s = TcpStream::connect_timeout(&proxy, CONNECT_TIMEOUT).unwrap();
        cancel.watch(&s);
        s.write_all(b"\x05\x01\x00").unwrap();
        let mut m = [0u8; 2];
        s.read_exact(&mut m).unwrap();
        assert_eq!(&m, b"\x05\x00", "method selection");
        let ip = match target.ip() {
            std::net::IpAddr::V4(v4) => v4.octets(),
            _ => panic!("bench targets are v4"),
        };
        let mut req = vec![0x05, 0x01, 0x00, 0x01];
        req.extend_from_slice(&ip);
        req.extend_from_slice(&target.port().to_be_bytes());
        s.write_all(&req).unwrap();
        let mut rep = [0u8; 10];
        s.read_exact(&mut rep).unwrap();
        assert_eq!(rep[1], 0x00, "connect granted, got rep {:02x}", rep[1]);
        (s, t0.elapsed())
    }

    /// HTTP CONNECT handshake to `target` — the `Mode::Http` inbound's
    /// tunnel path. Waits out the `\r\n\r\n`, checks the 200 status.
    /// Cancellable from socket creation, same as `socks5_connect`.
    fn http_connect(
        cancel: &Arc<Cancel>,
        proxy: std::net::SocketAddr,
        target: std::net::SocketAddr,
    ) -> (TcpStream, Duration) {
        let t0 = Instant::now();
        let mut s = TcpStream::connect_timeout(&proxy, CONNECT_TIMEOUT).unwrap();
        cancel.watch(&s);
        let req = format!("CONNECT {target} HTTP/1.1\r\nHost: {target}\r\n\r\n");
        s.write_all(req.as_bytes()).unwrap();
        let mut head = Vec::with_capacity(256);
        let mut one = [0u8; 1];
        loop {
            let n = s.read(&mut one).unwrap();
            if n == 0 {
                panic!("CONNECT closed early");
            }
            head.push(one[0]);
            if head.ends_with(b"\r\n\r\n") {
                break;
            }
            assert!(head.len() < 8192, "CONNECT head unbounded");
        }
        let line_end = head.windows(2).position(|w| w == b"\r\n").unwrap_or(0);
        let status = String::from_utf8_lossy(&head[..line_end]);
        assert!(status.contains(" 200"), "CONNECT refused: {status}");
        (s, t0.elapsed())
    }

    /// Cancellation + forced wake for a cell's client sockets: the flag
    /// breaks per-chunk loops, `shutdown` wakes non-parked callers, and
    /// the per-op `SOCK_OP_TIMEOUT` bounds any parked blocking call.
    struct Cancel {
        stop: std::sync::atomic::AtomicBool,
        socks: std::sync::Mutex<Vec<TcpStream>>,
    }

    impl Cancel {
        fn new() -> Arc<Self> {
            Arc::new(Self {
                stop: std::sync::atomic::AtomicBool::new(false),
                socks: std::sync::Mutex::new(Vec::new()),
            })
        }
        /// Register a client socket so cancel can force it closed.
        fn watch(&self, s: &TcpStream) {
            let _ = s.set_read_timeout(Some(SOCK_OP_TIMEOUT));
            let _ = s.set_write_timeout(Some(SOCK_OP_TIMEOUT));
            if let Ok(d) = s.try_clone() {
                self.socks.lock().unwrap().push(d);
            }
        }
        fn fire(&self) {
            self.stop.store(true, std::sync::atomic::Ordering::Release);
            for s in self.socks.lock().unwrap().drain(..) {
                let _ = s.shutdown(std::net::Shutdown::Both);
            }
        }
        fn stopped(&self) -> bool {
            self.stop.load(std::sync::atomic::Ordering::Acquire)
        }
        /// Release each run's cancellation handles. Keeping all eight runs'
        /// cloned sockets alive inflated handles/RSS and delayed flow EOF.
        fn finish_run(&self) {
            for s in self.socks.lock().unwrap().drain(..) {
                let _ = s.shutdown(std::net::Shutdown::Both);
            }
        }
    }

    /// Any blocking client op parks at most this long — the wedge bound
    /// a cancelled cell is confirmed dead within.
    const SOCK_OP_TIMEOUT: Duration = Duration::from_secs(15);
    /// The TCP dial itself: a connect that never gets a SYN-ACK would
    /// otherwise out-live the cell watchdog inside the worker thread.
    const CONNECT_TIMEOUT: Duration = Duration::from_secs(10);
    /// Peer binaries must print their listen line inside this window —
    /// a wedged child becomes SKIP, never a matrix-hang.
    const PEER_STARTUP_TIMEOUT: Duration = Duration::from_secs(10);

    /// `concurrency` clients × `total` bytes each of upload, wall-timed.
    fn upload_run(
        proxy: std::net::SocketAddr,
        sink: std::net::SocketAddr,
        concurrency: usize,
        total: usize,
        connect: fn(
            &Arc<Cancel>,
            std::net::SocketAddr,
            std::net::SocketAddr,
        ) -> (TcpStream, Duration),
        cancel: &Arc<Cancel>,
    ) -> (f64, Duration) {
        let t0 = Instant::now();
        let mut hs = Vec::with_capacity(concurrency);
        for _ in 0..concurrency {
            let cancel = Arc::clone(cancel);
            hs.push(thread::spawn(move || {
                // `connect` is `connect_timeout`-bounded and `watch`es
                // the socket before its handshake — dial/handshake are
                // inside the cancel boundary, not before it.
                let (mut s, _) = connect(&cancel, proxy, sink);
                s.write_all(&(total as u64).to_be_bytes()).unwrap();
                let b = vec![0xA5u8; CHUNK];
                let mut left = total;
                while left > 0 && !cancel.stopped() {
                    let w = left.min(CHUNK);
                    match s.write_all(&b[..w]) {
                        Ok(()) => left -= w,
                        Err(e) if cancel.stopped() => {
                            eprintln!("B0 client-cancelled upload ({e})");
                            break;
                        }
                        Err(e) => panic!("client upload: {e}"),
                    }
                }
                if !cancel.stopped() {
                    assert_eq!(left, 0, "upload did not finish");
                    let mut ack = [0u8; 8];
                    s.read_exact(&mut ack)
                        .expect("origin upload acknowledgement");
                    assert_eq!(u64::from_be_bytes(ack), total as u64, "origin byte count");
                    let _ = s.shutdown(std::net::Shutdown::Both);
                }
            }));
        }
        for h in hs {
            h.join().unwrap();
        }
        let el = t0.elapsed();
        let mbps = (concurrency * total) as f64 / (1 << 20) as f64 / el.as_secs_f64();
        (mbps, el)
    }

    /// `concurrency` clients × `total` bytes each of download, wall-timed.
    /// Returns (MB/s, TTFB median).
    fn download_run(
        proxy: std::net::SocketAddr,
        source: std::net::SocketAddr,
        concurrency: usize,
        total: usize,
        connect: fn(
            &Arc<Cancel>,
            std::net::SocketAddr,
            std::net::SocketAddr,
        ) -> (TcpStream, Duration),
        cancel: &Arc<Cancel>,
    ) -> (f64, f64) {
        let t0 = Instant::now();
        let mut hs = Vec::with_capacity(concurrency);
        let ttfbs = Arc::new(std::sync::Mutex::new(Vec::new()));
        for _ in 0..concurrency {
            let ttfbs = Arc::clone(&ttfbs);
            let cancel = Arc::clone(&cancel);
            hs.push(thread::spawn(move || {
                let t_in = Instant::now();
                let (mut s, _) = connect(&cancel, proxy, source);
                let mut b = vec![0u8; CHUNK];
                let f0 = Instant::now();
                let room = total.min(b.len());
                let n = match s.read(&mut b[..room]) {
                    Ok(n) => n,
                    Err(_e) if cancel.stopped() => return,
                    Err(e) => panic!("client download: {e}"),
                };
                assert!(b[..n].iter().all(|&x| x == 0x5A), "download corruption");
                let ttfb = f0.elapsed().as_secs_f64() * 1000.0;
                let mut left = total - n;
                while left > 0 && !cancel.stopped() {
                    let room = left.min(b.len());
                    match s.read(&mut b[..room]) {
                        Ok(0) => break,
                        Ok(r) => {
                            assert!(b[..r].iter().all(|&x| x == 0x5A), "download corruption");
                            left -= r;
                        }
                        Err(_e) if cancel.stopped() => break,
                        Err(e) => panic!("client download: {e}"),
                    }
                }
                if !cancel.stopped() {
                    assert_eq!(left, 0, "download truncated");
                    let _ = s.shutdown(std::net::Shutdown::Both);
                }
                ttfbs.lock().unwrap().push((ttfb, t_in.elapsed()));
            }));
        }
        for h in hs {
            h.join().unwrap();
        }
        let el = t0.elapsed();
        {
            let done: Vec<f64> = ttfbs
                .lock()
                .unwrap()
                .iter()
                .map(|t| t.1.as_secs_f64())
                .collect();
            let mut w = done;
            w.sort_by(|a, b| a.partial_cmp(b).unwrap());
            let worst: Vec<String> = ttfbs
                .lock()
                .unwrap()
                .iter()
                .map(|t| format!("(ttfb={:.1}ms done={:.3}s)", t.0, t.1.as_secs_f64()))
                .collect();
            println!(
                "B0 dn detail: done_s first={:.3} med={:.3} last={:.3} worst={:?}",
                w.first().unwrap_or(&0.0),
                w[w.len() / 2],
                w.last().unwrap_or(&0.0),
                worst.iter().rev().take(3).collect::<Vec<_>>()
            );
        }
        let mut tv: Vec<f64> = ttfbs.lock().unwrap().iter().map(|t| t.0).collect();
        tv.sort_by(|a, b| a.partial_cmp(b).unwrap());
        let ttfb = tv[tv.len() / 2];
        let mbps = (concurrency * total) as f64 / (1 << 20) as f64 / el.as_secs_f64();
        (mbps, ttfb)
    }

    fn median(v: &[f64]) -> f64 {
        let mut w = v.to_vec();
        w.sort_by(|a, b| a.partial_cmp(b).unwrap());
        w[w.len() / 2]
    }

    fn percentile(v: &[f64], p: f64) -> f64 {
        let mut w = v.to_vec();
        w.sort_by(|a, b| a.partial_cmp(b).unwrap());
        let i = ((w.len() - 1) as f64 * p).ceil() as usize;
        w[i.min(w.len() - 1)]
    }

    /// `B0J` lines are the machine-readable record — appended to
    /// `artifacts/w4-b0/b0-<stamp>.jsonl` as well as printed, so a log
    /// never stands alone as the only sample store.
    fn jlog(v: serde_json::Value) {
        let line = v.to_string();
        println!("B0J {line}");
        let dir = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("artifacts/w4-b0");
        let _ = std::fs::create_dir_all(&dir);
        let path = dir.join(format!("b0-{}.jsonl", run_stamp()));
        if let Ok(mut f) = std::fs::OpenOptions::new()
            .create(true)
            .append(true)
            .open(&path)
        {
            let _ = writeln!(f, "{line}");
        }
    }

    /// One run-stamp per test binary launch — every B0J line of a run
    /// shares it so the jsonl is replayable as a unit.
    fn run_stamp() -> &'static str {
        static STAMP: std::sync::OnceLock<String> = std::sync::OnceLock::new();
        STAMP.get_or_init(|| {
            let t = std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map(|d| d.as_secs())
                .unwrap_or(0);
            format!("{t}-{}", std::process::id())
        })
    }

    /// Build identity for the record — the git HEAD the binary came
    /// from. `.git` may sit several directories up (the worktree is a
    /// shared monorepo checkout) or be a worktree pointer file, so walk
    /// ancestors instead of assuming a fixed depth.
    fn build_id() -> String {
        let mut dir = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .canonicalize()
            .unwrap_or_else(|_| env!("CARGO_MANIFEST_DIR").into());
        let git = loop {
            let cand = dir.join(".git");
            if cand.is_dir() {
                break Some(cand);
            }
            if cand.is_file() {
                // worktree/submodule pointer: "gitdir: <path>"
                if let Ok(t) = std::fs::read_to_string(&cand) {
                    if let Some(p) = t.trim().strip_prefix("gitdir: ") {
                        break Some(std::path::PathBuf::from(p.trim()));
                    }
                }
            }
            if !dir.pop() {
                break None;
            }
        };
        let Some(git) = git else {
            return "unknown".into();
        };
        let head = git.join("HEAD");
        if let Ok(h) = std::fs::read_to_string(&head) {
            if let Some(r) = h.trim().strip_prefix("ref: ") {
                if let Ok(c) = std::fs::read_to_string(git.join(r)) {
                    return c.trim().to_string();
                }
                if let Ok(pr) = std::fs::read_to_string(git.join("packed-refs")) {
                    for line in pr.lines() {
                        if line.ends_with(r) {
                            return line.split_whitespace().next().unwrap_or("?").into();
                        }
                    }
                }
            } else {
                return h.trim().to_string();
            }
        }
        "unknown".into()
    }

    /// The same source fingerprint `coordination/probe.py` publishes —
    /// sha256 over sorted (relpath, file-sha256) pairs for every file the
    /// probe counts — so a B0 record binds to the audited candidate.
    /// Mirrors probe.py exactly: walk `core/` minus
    /// {target,artifacts,.tools,.git,__pycache__,node_modules,.venv},
    /// drop {.pyc,.log,.exe,.dll,.zip}, then add `ShadowCore-Windows/
    /// .gitignore` + `scripts/bench.sh`; rel paths are posix-style
    /// against `ShadowCore-Windows`, file digests feed in RAW bytes.
    fn source_fingerprint() -> String {
        use sha2::Digest;
        fn sha256(b: &[u8]) -> [u8; 32] {
            let mut h = sha2::Sha256::new();
            h.update(b);
            h.finalize().into()
        }
        fn hex(b: &[u8]) -> String {
            b.iter().map(|b| format!("{b:02x}")).collect()
        }
        let core = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).to_path_buf();
        let root = core.parent().unwrap_or(&core).to_path_buf();
        const EXCLUDED: &[&str] = &[
            "target",
            "artifacts",
            ".tools",
            ".git",
            "__pycache__",
            "node_modules",
            ".venv",
        ];
        const SKIP_EXT: &[&str] = &["pyc", "log", "exe", "dll", "zip"];
        let mut paths: Vec<std::path::PathBuf> = Vec::new();
        let mut stack = vec![core.clone()];
        while let Some(d) = stack.pop() {
            let Ok(rd) = std::fs::read_dir(&d) else {
                continue;
            };
            for e in rd.flatten() {
                let p = e.path();
                if p.is_dir() {
                    let name = e.file_name().to_string_lossy().to_string();
                    if !EXCLUDED.contains(&name.as_str()) {
                        stack.push(p);
                    }
                } else {
                    let ext = p
                        .extension()
                        .map(|x| x.to_string_lossy().to_string())
                        .unwrap_or_default();
                    if !SKIP_EXT.contains(&ext.as_str()) && !p.is_symlink() {
                        paths.push(p);
                    }
                }
            }
        }
        paths.push(root.join(".gitignore"));
        paths.push(root.join("scripts/bench.sh"));
        let mut keyed: Vec<(String, std::path::PathBuf)> = Vec::new();
        for p in paths {
            if let Ok(r) = p.strip_prefix(&root) {
                keyed.push((r.to_string_lossy().replace('\\', "/"), p));
            }
        }
        keyed.sort_by(|a, b| a.0.cmp(&b.0));
        keyed.dedup_by(|a, b| a.0 == b.0);
        let mut h = sha2::Sha256::new();
        for (rel, p) in &keyed {
            if !p.is_file() {
                continue;
            }
            h.update(rel.as_bytes());
            h.update(b"\0");
            h.update(sha256(&std::fs::read(p).unwrap_or_default()));
        }
        hex(&h.finalize())
    }

    const TIMED_RUNS: usize = 7;
    /// A cell wedging must not hang the matrix — the watchdog returns the
    /// cell as a failure and the run continues.
    const CELL_DEADLINE: Duration = Duration::from_secs(240);

    struct CellOut {
        rates: Vec<f64>,
        ttfbs: Vec<f64>,
        /// Verified application bytes across the same window as proc_stats:
        /// warmup plus timed runs, not one nominal TOTAL-sized run.
        resource_bytes: u64,
    }

    /// The timed half of a cell: warm-up discarded, `TIMED_RUNS` recorded.
    fn cell_body(
        up: bool,
        proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
        conc: usize,
        per_client: usize,
        connect: fn(
            &Arc<Cancel>,
            std::net::SocketAddr,
            std::net::SocketAddr,
        ) -> (TcpStream, Duration),
        cancel: &Arc<Cancel>,
    ) -> CellOut {
        let mut out = CellOut {
            rates: Vec::new(),
            ttfbs: Vec::new(),
            resource_bytes: 0,
        };
        for run in 0..=TIMED_RUNS {
            if cancel.stopped() {
                break;
            }
            let (mbps, ttfb) = if up {
                let (m, _) = upload_run(proxy, origin, conc, per_client, connect, cancel);
                (m, 0.0)
            } else {
                download_run(proxy, origin, conc, per_client, connect, cancel)
            };
            cancel.finish_run();
            if cancel.stopped() {
                break;
            }
            out.resource_bytes += conc as u64 * per_client as u64;
            if run > 0 {
                out.rates.push(mbps);
                out.ttfbs.push(ttfb);
            }
        }
        out
    }

    /// After a deadline trip: cancel, then wait this long for the worker
    /// to confirm death before the cell is reported `leaked`.
    const CLEANUP_WAIT: Duration = Duration::from_secs(45);

    /// CSV twin of the JSONL — same record kinds, one fixed column set
    /// so a spreadsheet sees every metric the JSONL carries, not just
    /// throughput. `head`/`fingerprint` land on the run-header row and
    /// every row carries `stamp` for cross-file joins.
    const CSV_COLS: &str = "kind,cell,run,dir,concurrency,connections,mbps,ttfb_ms,\
median_mbps,p95_mbps,cpu_s,cpu_s_per_gib,gib,rss_steady_kib,peak_ws_kib,handles,\
handles_delta,worker_exit,cleanup,status,reason,head,fingerprint,suite,stamp,resource_scope";

    fn csv_path() -> std::path::PathBuf {
        let dir = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("artifacts/w4-b0");
        let _ = std::fs::create_dir_all(&dir);
        dir.join(format!("b0-{}.csv", run_stamp()))
    }

    /// 24 fixed slots after the leading `kind` — a missing field is an
    /// empty slot, never a column shift.
    fn csv_row(kind: &str, f: [String; 24]) {
        let path = csv_path();
        if let Ok(mut file) = std::fs::OpenOptions::new()
            .create(true)
            .append(true)
            .open(&path)
        {
            if file.metadata().map(|m| m.len() == 0).unwrap_or(false) {
                let _ = writeln!(file, "{CSV_COLS}");
            }
            let mut line = String::with_capacity(128);
            line.push_str(kind);
            for v in &f {
                line.push(',');
                line.push_str(&v.replace(',', ";"));
            }
            line.push_str(",test_process_including_client_origin_and_warmup");
            let _ = writeln!(file, "{line}");
        }
    }

    /// A 24-slot record — `csv_row("cell", rec![cell,status])` style.
    macro_rules! rec {
        ($($x:expr),* $(,)?) => {{
            let mut v: [String; 24] = std::array::from_fn(|_| String::new());
            let mut i = 0usize;
            $( { v[i] = ($x).to_string(); i += 1; } )*
            v
        }};
    }

    /// One cell under its deadline: per-cell proc deltas, raw per-run
    /// records, median/p95, status. On failure the worker is cancelled —
    /// client socks force-closed, per-op timeouts bound their exit — and
    /// the exit is confirmed before the next cell begins. A leaked
    /// worker is recorded, never hidden — and the return value tells
    /// `matrix` to stop the suite rather than run on contaminated state.
    /// Returns `Some("leaked")` only when the worker could not be
    /// confirmed dead.
    fn cell(
        label: &str,
        up: bool,
        proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
        conc: usize,
        per_client: usize,
        connect: fn(
            &Arc<Cancel>,
            std::net::SocketAddr,
            std::net::SocketAddr,
        ) -> (TcpStream, Duration),
    ) -> Option<&'static str> {
        let st0 = proc_stats();
        emitted().lock().unwrap().insert(label.to_string());
        let cancel = Cancel::new();
        let (tx, rx) = std::sync::mpsc::channel();
        let c2 = Arc::clone(&cancel);
        let worker = thread::spawn(move || {
            let _ = tx.send(cell_body(up, proxy, origin, conc, per_client, connect, &c2));
        });
        let (status, out) = match rx.recv_timeout(CELL_DEADLINE) {
            Ok(out) => ("ok", Some(out)),
            Err(std::sync::mpsc::RecvTimeoutError::Disconnected) => ("cell-error", None),
            Err(std::sync::mpsc::RecvTimeoutError::Timeout) => ("timeout", None),
        };
        // Cancel + confirm worker death before the next cell begins:
        // a panicked worker is already dead (join returns the panic);
        // a timed-out worker gets the cancel flag + force-closed client
        // sockets and is either confirmed gone or recorded `leaked`.
        let cleanup = match status {
            "ok" => {
                let _ = worker.join();
                "clean"
            }
            "cell-error" => {
                let _ = worker.join();
                "worker-dead"
            }
            _ => {
                cancel.fire();
                match rx.recv_timeout(CLEANUP_WAIT) {
                    Ok(_) | Err(std::sync::mpsc::RecvTimeoutError::Disconnected) => {
                        "cancelled-confirmed"
                    }
                    Err(std::sync::mpsc::RecvTimeoutError::Timeout) => "leaked",
                }
            }
        };
        let st1 = proc_stats();
        let cpu_s = (st1.cpu_ms - st0.cpu_ms) / 1000.0;
        match out {
            Some(out) => {
                let gib = out.resource_bytes as f64 / (1u64 << 30) as f64;
                assert!(gib > 0.0, "no verified bytes in the resource window");
                for (i, (m, t)) in out.rates.iter().zip(out.ttfbs.iter()).enumerate() {
                    jlog(serde_json::json!({
                        "cell": label, "run": i + 1, "mbps": m,
                        "ttfb_ms": t, "concurrency": conc,
                        "dir": if up { "up" } else { "dn" },
                    }));
                    csv_row(
                        "run",
                        rec![
                            label,
                            (i + 1).to_string(),
                            (if up { "up" } else { "dn" }),
                            conc,
                            conc,
                            format!("{m:.2}"),
                            format!("{t:.3}"),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            "ok",
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            run_stamp()
                        ],
                    );
                    println!("B0 {label} run{} {:.1} MB/s ttfb_ms={t:.2}", i + 1, m);
                }
                let med = median(&out.rates);
                let p95 = percentile(&out.rates, 0.95);
                let rec = serde_json::json!({
                    "cell": label, "runs": out.rates,
                    "median_mbps": med,
                    "p95_mbps": p95,
                    "concurrency": conc, "connections": conc,
                    "cpu_s": cpu_s, "gib": gib,
                    "cpu_s_per_gib": cpu_s / gib,
                    "resource_bytes": out.resource_bytes,
                    "resource_scope": "test_process_including_client_origin_and_warmup",
                    "ws_kib": st1.ws_kib, "rss_steady_kib": st1.ws_kib,
                    "peak_ws_kib": st1.peak_ws_kib,
                    "handles_delta": st1.handles as i64 - st0.handles as i64,
                    "handles": st1.handles,
                    "worker_exit": status, "cleanup": cleanup,
                });
                println!(
                    "B0 {label} median {:.1} MB/s p95 {:.1} cpu_s/GiB={:.2} ws_kib={} peak={} handles_d={} exit={status} cleanup={cleanup}",
                    med, p95, cpu_s / gib, st1.ws_kib, st1.peak_ws_kib,
                    st1.handles as i64 - st0.handles as i64
                );
                csv_row(
                    "cell",
                    rec![
                        label,
                        String::new(),
                        (if up { "up" } else { "dn" }),
                        conc,
                        conc,
                        String::new(),
                        String::new(),
                        format!("{med:.2}"),
                        format!("{p95:.2}"),
                        format!("{cpu_s:.3}"),
                        format!("{:.3}", cpu_s / gib),
                        format!("{gib:.3}"),
                        st1.ws_kib,
                        st1.peak_ws_kib,
                        st1.handles,
                        st1.handles as i64 - st0.handles as i64,
                        status,
                        cleanup,
                        status,
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        run_stamp()
                    ],
                );
                jlog(rec);
            }
            None => {
                println!("B0 {label} FAIL {status} cleanup={cleanup}");
                jlog(serde_json::json!({
                    "cell": label, "status": status, "cleanup": cleanup,
                    "deadline_s": CELL_DEADLINE.as_secs(), "concurrency": conc,
                    "worker_exit": status,
                }));
                csv_row(
                    "cell",
                    rec![
                        label,
                        String::new(),
                        (if up { "up" } else { "dn" }),
                        conc,
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        status,
                        cleanup,
                        status,
                        format!("deadline_s={}", CELL_DEADLINE.as_secs()),
                        String::new(),
                        String::new(),
                        String::new(),
                        run_stamp()
                    ],
                );
            }
        }
        (cleanup == "leaked").then_some("leaked")
    }

    /// Direction × concurrency over one proxy/origin pair — the shared
    /// matrix driver. A source writes exactly what one client asks for;
    /// flooding more would bury the proxy under unread kernel-buffer
    /// data and skew the cell (the c16 collapse was this harness bug).
    fn matrix(
        prefix: &str,
        proxy: std::net::SocketAddr,
        sink: std::net::SocketAddr,
        concs: &[usize],
        connect: fn(
            &Arc<Cancel>,
            std::net::SocketAddr,
            std::net::SocketAddr,
        ) -> (TcpStream, Duration),
    ) {
        let per = |c: usize| TOTAL / c;
        for &conc in concs {
            for (label, up) in [("up", true), ("dn", false)] {
                let origin = if up { sink } else { source_origin(per(conc)) };
                let leaked = cell(
                    &format!("{prefix}/{label}/c{conc}"),
                    up,
                    proxy,
                    origin,
                    conc,
                    per(conc),
                    connect,
                );
                if leaked.is_some() {
                    // A worker that cannot be confirmed dead still owns
                    // sockets — running the next cell on top of it would
                    // contaminate every later measurement. Stop the suite;
                    // unrun cells are written `missing` by emit_missing.
                    println!("B0 suite-abort after {prefix}/{label}/c{conc}: leaked worker");
                    jlog(serde_json::json!({
                        "kind": "suite-abort", "after": format!("{prefix}/{label}/c{conc}"),
                        "reason": "leaked-worker",
                    }));
                    csv_row(
                        "suite-abort",
                        rec![
                            format!("{prefix}/{label}/c{conc}"),
                            String::new(),
                            (if up { "up" } else { "dn" }),
                            conc,
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            String::new(),
                            "leaked",
                            "leaked-worker",
                            String::new(),
                            String::new(),
                            String::new(),
                            run_stamp()
                        ],
                    );
                    return;
                }
            }
        }
    }

    /// The run header — fixed build identity + rig facts for the record.
    /// The CSV twin row carries the same head+fingerprint so neither
    /// file can be quoted without its source binding.
    fn run_header(suite: &str) {
        let head = build_id();
        let fp = source_fingerprint();
        jlog(serde_json::json!({
            "kind": "run-header", "suite": suite,
            "stamp": run_stamp(), "head": head,
            "fingerprint": fp,
            "os": std::env::consts::OS, "arch": std::env::consts::ARCH,
            "cpus": thread::available_parallelism().map(|n| n.get()).unwrap_or(0),
            "total_bytes_per_dir": TOTAL, "timed_runs": TIMED_RUNS,
            "warmup_runs": 1,
            "resource_scope": "test_process_including_client_origin_and_warmup",
            "cell_deadline_s": CELL_DEADLINE.as_secs(),
        }));
        csv_row(
            "run-header",
            rec![
                suite,
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                head,
                fp,
                suite,
                run_stamp()
            ],
        );
    }

    /// Labels of cells that emitted a record this run — the missing-cell
    /// ledger reads it at suite end.
    fn emitted() -> &'static std::sync::Mutex<std::collections::HashSet<String>> {
        static E: std::sync::OnceLock<std::sync::Mutex<std::collections::HashSet<String>>> =
            std::sync::OnceLock::new();
        E.get_or_init(|| std::sync::Mutex::new(std::collections::HashSet::new()))
    }

    /// Cells the suite promised but that never produced a record get an
    /// explicit `missing` entry — absence must never read as a pass.
    fn emit_missing(expected: &[String]) {
        let done = emitted().lock().unwrap();
        for label in expected {
            if !done.contains(label) {
                println!("B0 {label} MISSING no-record");
                jlog(serde_json::json!({
                    "cell": label, "status": "missing",
                }));
                csv_row(
                    "cell",
                    rec![
                        label,
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        String::new(),
                        "missing",
                        "no-record",
                        String::new(),
                        String::new(),
                        String::new(),
                        run_stamp()
                    ],
                );
            }
        }
    }

    /// Record an expected-cell skip (peer unavailable) — never a pass.
    fn emit_skip(label: &str, why: &str) {
        println!("B0 {label} SKIP {why}");
        jlog(serde_json::json!({
            "cell": label, "status": "skip", "reason": why,
        }));
        csv_row(
            "cell",
            rec![
                label,
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                "skip",
                why,
                String::new(),
                String::new(),
                String::new(),
                run_stamp()
            ],
        );
        emitted().lock().unwrap().insert(label.to_string());
    }

    /// Every label a `matrix(prefix, ·, concs)` call would run — the
    /// expected list `emit_missing` audits at suite end.
    fn matrix_labels(prefix: &str, concs: &[usize]) -> Vec<String> {
        let mut v = Vec::new();
        for &c in concs {
            for d in ["up", "dn"] {
                v.push(format!("{prefix}/{d}/c{c}"));
            }
        }
        v
    }

    /// Terminate the peer and record the real exit status — a peer left
    /// running would contaminate the next suite's ports and CPU numbers.
    fn peer_exit(tag: &str, child: &mut std::process::Child) {
        let _ = child.kill();
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
        let st = loop {
            match child.try_wait() {
                Ok(Some(s)) => break format!("exit:{}", s.code().unwrap_or(-1)),
                Ok(None) if Instant::now() < deadline => {
                    std::thread::sleep(Duration::from_millis(50))
                }
                Ok(None) => break "unkillable".to_string(),
                Err(e) => break format!("error:{e}"),
            }
        };
        jlog(serde_json::json!({
            "kind": "peer-exit", "peer": tag, "state": st,
        }));
        csv_row(
            "peer-exit",
            rec![
                tag,
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                st,
                String::new(),
                String::new(),
                String::new(),
                String::new(),
                run_stamp()
            ],
        );
    }

    /// The F02 audit hook: count cell/run records on both sides of the
    /// same stamp — a CSV that dropped rows shows up as a mismatch, not
    /// an absence. Returns (jsonl_runs, csv_runs, jsonl_cells,
    /// csv_cells); the caller asserts equality.
    fn csv_jsonl_parity() -> (usize, usize, usize, usize) {
        let dir = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("artifacts/w4-b0");
        let jl = dir.join(format!("b0-{}.jsonl", run_stamp()));
        let mut jr = 0;
        let mut jc = 0;
        if let Ok(text) = std::fs::read_to_string(&jl) {
            for line in text.lines() {
                let Ok(v) = serde_json::from_str::<serde_json::Value>(line) else {
                    continue;
                };
                if v.get("run").is_some() {
                    jr += 1;
                } else if v.get("cell").is_some() {
                    jc += 1;
                }
            }
        }
        let mut cr = 0;
        let mut cc = 0;
        if let Ok(text) = std::fs::read_to_string(csv_path()) {
            for line in text.lines().skip(1) {
                if line.starts_with("run,") {
                    cr += 1;
                } else if line.starts_with("cell,") {
                    cc += 1;
                }
            }
        }
        println!("B0 parity jsonl_runs={jr} csv_runs={cr} jsonl_cells={jc} csv_cells={cc}");
        jlog(serde_json::json!({
            "kind": "parity", "jsonl_runs": jr, "csv_runs": cr,
            "jsonl_cells": jc, "csv_cells": cc,
            "match": jr == cr && jc == cc,
        }));
        (jr, cr, jc, cc)
    }

    /// Same-window raw ceiling: the client dials the origin directly —
    /// no proxy — so every protocol cell can be read against the loopback
    /// floor on the same rig. Same cancel/watch ordering as the proxy
    /// handshakes.
    fn direct_connect(
        cancel: &Arc<Cancel>,
        _proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
    ) -> (TcpStream, Duration) {
        let t = Instant::now();
        let s = TcpStream::connect_timeout(&origin, CONNECT_TIMEOUT).unwrap();
        cancel.watch(&s);
        (s, t.elapsed())
    }

    #[test]
    fn b0_resource_window_counts_every_peer_verified_run() {
        const CONC: usize = 2;
        const BYTES: usize = 4096;
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = listener.local_addr().unwrap();
        let peer = thread::spawn(move || {
            let mut received = 0u64;
            for _ in 0..(TIMED_RUNS + 1) * CONC {
                let (mut s, _) = listener.accept().unwrap();
                s.set_read_timeout(Some(SOCK_OP_TIMEOUT)).unwrap();
                let mut size = [0; 8];
                s.read_exact(&mut size).unwrap();
                assert_eq!(u64::from_be_bytes(size), BYTES as u64);
                let mut data = [0; BYTES];
                s.read_exact(&mut data).unwrap();
                assert!(data.iter().all(|&x| x == 0xA5));
                received += data.len() as u64;
                s.write_all(&size).unwrap();
            }
            received
        });
        let cancel = Cancel::new();
        let out = cell_body(true, addr, addr, CONC, BYTES, direct_connect, &cancel);
        let received = peer.join().unwrap();
        assert_eq!(received, 65_536, "eight runs, two clients, 4096 bytes each");
        assert_eq!(
            out.resource_bytes, received,
            "CPU denominator matches the peer"
        );
        assert_eq!(out.rates.len(), 7, "warmup stays out of timed rate samples");
        assert!(
            cancel.socks.lock().unwrap().is_empty(),
            "no retained run sockets"
        );
    }

    #[test]
    fn b0_download_rejects_short_or_corrupted_payloads() {
        for (size, value) in [(16, 0x5A), (32, 0x00)] {
            let listener = TcpListener::bind("127.0.0.1:0").unwrap();
            let addr = listener.local_addr().unwrap();
            let peer = thread::spawn(move || {
                let (mut s, _) = listener.accept().unwrap();
                s.write_all(&vec![value; size]).unwrap();
            });
            let cancel = Cancel::new();
            let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                download_run(addr, addr, 1, 32, direct_connect, &cancel)
            }));
            peer.join().unwrap();
            cancel.finish_run();
            assert!(result.is_err(), "an invalid body must never produce a rate");
        }
    }

    #[test]
    fn b0_upload_requires_the_origins_byte_acknowledgement() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = listener.local_addr().unwrap();
        let peer = thread::spawn(move || {
            let (mut s, _) = listener.accept().unwrap();
            s.set_read_timeout(Some(SOCK_OP_TIMEOUT)).unwrap();
            let mut size = [0; 8];
            s.read_exact(&mut size).unwrap();
            assert_eq!(u64::from_be_bytes(size), 19);
            let mut data = [0; 19];
            s.read_exact(&mut data).unwrap();
            assert!(data.iter().all(|&x| x == 0xA5));
            s.write_all(&0u64.to_be_bytes()).unwrap();
        });
        let cancel = Cancel::new();
        let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
            upload_run(addr, addr, 1, 19, direct_connect, &cancel)
        }));
        peer.join().unwrap();
        cancel.finish_run();
        assert!(result.is_err(), "socket enqueue is not origin delivery");
    }

    /// sing-box node arm — returns (proxy_addr, child) when the peer exe
    /// exists; our backend dials it as the node, matching interop cells.
    fn sb_node(json: &str) -> (u16, Option<crate::backend::interop_test::NodeProc>) {
        let exe = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("..\\.tools\\peers\\sing-box-1.14.1-windows-amd64\\sing-box.exe");
        if !exe.exists() {
            return (0, None);
        }
        let (port, proc) = crate::backend::interop_test::sing_box_node(json);
        (port, Some(proc))
    }

    #[test]
    #[ignore]
    fn b0_loopback_socks5_matrix() {
        run_header("socks5");
        let st0 = proc_stats();
        let (sink, _sink_bytes) = sink_origin();
        // The raw loopback floor in the same process window — the column
        // every proxied cell is compared against.
        matrix("direct", sink, sink, &[1, 8], direct_connect);
        let proxy = spawn_proxy();
        matrix("socks5", proxy, sink, &[1, 8], socks5_connect);
        let mut expected = matrix_labels("direct", &[1, 8]);
        expected.extend(matrix_labels("socks5", &[1, 8]));
        emit_missing(&expected);
        let st1 = proc_stats();
        println!(
            "B0 proc cpu_ms={:.0} ws_kib={} peak_ws_kib={} handles={}",
            st1.cpu_ms - st0.cpu_ms,
            st1.ws_kib,
            st1.peak_ws_kib,
            st1.handles
        );
        jlog(serde_json::json!({
            "kind": "suite-end", "suite": "socks5",
            "cpu_ms": st1.cpu_ms - st0.cpu_ms, "ws_kib": st1.ws_kib,
            "peak_ws_kib": st1.peak_ws_kib, "handles": st1.handles,
        }));
        // PacketTunnel reference: the Mach-O cannot run on this host —
        // the comparison column is recorded as unavailable, not blank.
        println!("B0 packetunnel N/A (Mach-O reference cannot execute on Windows)");
        jlog(
            serde_json::json!({"kind": "reference", "target": "packetunnel", "status": "unavailable-macho"}),
        );
        let (jr, cr, jc, cc) = csv_jsonl_parity();
        assert_eq!((jr, jc), (cr, cc), "csv/jsonl record counts diverged");
    }

    /// The HTTP-framing arm of the matrix: `Mode::Http` inbound, CONNECT
    /// handshake per flow, then the same relay path the SOCKS5 cells
    /// measure. Bare-vs-framed comparison is a W4 minimum.
    #[test]
    #[ignore]
    fn b0_loopback_http_matrix() {
        run_header("http");
        let st0 = proc_stats();
        let (sink, _sink_bytes) = sink_origin();
        let proxy = spawn_proxy_with(
            Arc::new(crate::backend::direct::Direct),
            inbound::Mode::Http,
        );
        matrix("http", proxy, sink, &[1, 8], http_connect);
        emit_missing(&matrix_labels("http", &[1, 8]));
        let st1 = proc_stats();
        println!(
            "B0 proc cpu_ms={:.0} ws_kib={} peak_ws_kib={} handles={}",
            st1.cpu_ms - st0.cpu_ms,
            st1.ws_kib,
            st1.peak_ws_kib,
            st1.handles
        );
        let (jr, cr, jc, cc) = csv_jsonl_parity();
        assert_eq!((jr, jc), (cr, cc), "csv/jsonl record counts diverged");
    }

    /// The AEAD arm: our Shadowsocks backend against the independent Go
    /// `-relay` peer, one matrix per cipher. A missing peer prints SKIP —
    /// the interop gate's rule that SKIP never reads as PASS applies here.
    #[test]
    #[ignore]
    fn b0_loopback_ss_matrix() {
        run_header("ss");
        let st0 = proc_stats();
        let (sink, _sink_bytes) = sink_origin();
        let mut expected = Vec::new();
        for method in ["aes-256-gcm", "chacha20-ietf-poly1305"] {
            let tag = format!("ss-{}", method.replace("-ietf-poly1305", ""));
            expected.extend(matrix_labels(&tag, &[1, 8]));
            let Some((peer, mut child)) = spawn_ss_peer(method) else {
                for l in matrix_labels(&tag, &[1, 8]) {
                    emit_skip(&l, "peer-missing");
                }
                continue;
            };
            let srv = crate::backend::Server {
                kind: "Shadowsocks".into(),
                host: peer.ip().to_string(),
                port: peer.port(),
                password: "shadowcore-interop".into(),
                method: method.into(),
                ..Default::default()
            };
            match crate::backend::ss::new(&srv) {
                Ok(b) => {
                    let proxy = spawn_proxy_with(b.into(), inbound::Mode::Socks5);
                    matrix(&tag, proxy, sink, &[1, 8], socks5_connect);
                }
                Err(e) => {
                    for l in matrix_labels(&tag, &[1, 8]) {
                        emit_skip(&l, &format!("backend-{e}"));
                    }
                }
            }
            peer_exit(&format!("ss-peer-{method}"), &mut child);
        }
        emit_missing(&expected);
        let st1 = proc_stats();
        println!(
            "B0 proc cpu_ms={:.0} ws_kib={} peak_ws_kib={} handles={}",
            st1.cpu_ms - st0.cpu_ms,
            st1.ws_kib,
            st1.peak_ws_kib,
            st1.handles
        );
        let (jr, cr, jc, cc) = csv_jsonl_parity();
        assert_eq!((jr, jc), (cr, cc), "csv/jsonl record counts diverged");
    }

    /// W4's same-rig comparison: sing-box and xray each as a
    /// socks→shadowsocks proxy onto the same Go relay, same cells as our
    /// `ss-*` arm. Each absent/refused peer prints SKIP, never a number.
    #[test]
    #[ignore]
    fn b0_loopback_competitor_matrix() {
        run_header("competitor");
        let (sink, _sink_bytes) = sink_origin();
        let mut expected = Vec::new();
        for method in ["aes-256-gcm", "chacha20-ietf-poly1305"] {
            for name in ["sing-box", "xray"] {
                expected.extend(matrix_labels(
                    &format!("{name}-{}", method.replace("-ietf-poly1305", "")),
                    &[1, 8],
                ));
            }
            let Some((peer, mut peer_child)) = spawn_ss_peer(method) else {
                for name in ["sing-box", "xray"] {
                    for l in matrix_labels(
                        &format!("{name}-{}", method.replace("-ietf-poly1305", "")),
                        &[1, 8],
                    ) {
                        emit_skip(&l, "peer-missing");
                    }
                }
                continue;
            };
            let fns: [(
                &str,
                fn(std::net::SocketAddr, &str) -> Option<(u16, std::process::Child)>,
            ); 2] = [("sing-box", spawn_singbox), ("xray", spawn_xray)];
            for (name, spawn) in fns {
                let tag = format!("{name}-{}", method.replace("-ietf-poly1305", ""));
                match spawn(peer, method) {
                    Some((port, mut child)) => {
                        let addr = std::net::SocketAddr::from(([127, 0, 0, 1], port));
                        matrix(&tag, addr, sink, &[1, 8], socks5_connect);
                        peer_exit(&tag, &mut child);
                    }
                    None => {
                        for l in matrix_labels(&tag, &[1, 8]) {
                            emit_skip(&l, "spawn-failed");
                        }
                    }
                }
            }
            peer_exit(&format!("ss-peer-{method}"), &mut peer_child);
        }
        emit_missing(&expected);
        let (jr, cr, jc, cc) = csv_jsonl_parity();
        assert_eq!((jr, jc), (cr, cc), "csv/jsonl record counts diverged");
    }

    /// TLS arm — our Trojan backend through a sing-box trojan inbound, so
    /// the cell prices real TLS + trojan framing, not a direct pipe.
    /// The QUIC arm: hysteria2 (TCP streams over QUIC) through a sing-box
    /// hy2 inbound. SKIP is recorded when the peer exe is absent — never
    /// reported as a number.
    #[test]
    #[ignore]
    fn b0_loopback_tls_quic_matrix() {
        run_header("tls-quic");
        let (sink, _sink_bytes) = sink_origin();
        let mut expected = matrix_labels("trojan-tls", &[1, 8]);
        expected.extend(matrix_labels("hy2-quic", &[1, 8]));
        // Trojan + TLS
        let (port, node) = sb_node(
            r#"{"type":"trojan","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-trojan"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        match node {
            Some(mut node) => {
                let srv = crate::backend::Server {
                    kind: "Trojan".into(),
                    host: "127.0.0.1".into(),
                    port,
                    password: "shadowcore-trojan".into(),
                    tls: true,
                    sni: "pkcs12-test".into(),
                    allow_insecure: true,
                    ..Default::default()
                };
                match crate::backend::trojan::new(&srv) {
                    Ok(b) => {
                        let proxy = spawn_proxy_with(b.into(), inbound::Mode::Socks5);
                        matrix("trojan-tls", proxy, sink, &[1, 8], socks5_connect);
                    }
                    Err(e) => {
                        for l in matrix_labels("trojan-tls", &[1, 8]) {
                            emit_skip(&l, &format!("backend-{e}"));
                        }
                    }
                }
                peer_exit("trojan-singbox", &mut *node);
            }
            None => {
                for l in matrix_labels("trojan-tls", &[1, 8]) {
                    emit_skip(&l, "peer-missing");
                }
            }
        }
        // Hysteria2 — TCP flows over a QUIC transport.
        let (port, node) = sb_node(
            r#"{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-hy2"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        match node {
            Some(mut node) => {
                let srv = crate::backend::Server {
                    kind: "Hysteria2".into(),
                    host: "127.0.0.1".into(),
                    port,
                    password: "shadowcore-hy2".into(),
                    sni: "pkcs12-test".into(),
                    allow_insecure: true,
                    ..Default::default()
                };
                match crate::backend::hysteria::new(&srv) {
                    Ok(b) => {
                        let proxy = spawn_proxy_with(b.into(), inbound::Mode::Socks5);
                        matrix("hy2-quic", proxy, sink, &[1, 8], socks5_connect);
                    }
                    Err(e) => {
                        for l in matrix_labels("hy2-quic", &[1, 8]) {
                            emit_skip(&l, &format!("backend-{e}"));
                        }
                    }
                }
                peer_exit("hy2-singbox", &mut *node);
            }
            None => {
                for l in matrix_labels("hy2-quic", &[1, 8]) {
                    emit_skip(&l, "peer-missing");
                }
            }
        }
        emit_missing(&expected);
        let (jr, cr, jc, cc) = csv_jsonl_parity();
        assert_eq!((jr, jc), (cr, cc), "csv/jsonl record counts diverged");
    }
}
