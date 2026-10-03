//! W4-001 B0 — the loopback baseline harness. `#[ignore]` tests only;
//! run with `cargo test --release bench -- --ignored --nocapture`.
//!
//! Per W4: fixed rig before tuning. Real sockets end to end — a discard
//! or source origin, the real `serve` accept loop, `Mode::Socks5`, the
//! `Direct` backend — so every byte crosses handshake → consult → relay
//! threads exactly once. Reported cells: direction × concurrency, warm-
//! up then >=3 timed runs, raw values plus median. CPU comes from
//! GetProcessTimes, memory/handles from K32GetProcessMemoryInfo and
//! GetProcessHandleCount. Nothing here is a benchmark *result* — it is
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

    /// A discard origin: accepts, reads to EOF, reports bytes seen.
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
                    let mut b = vec![0u8; CHUNK];
                    while let Ok(r) = s.read(&mut b) {
                        if r == 0 {
                            break;
                        }
                        *n3.lock().unwrap() += r as u64;
                    }
                });
            }
        });
        (addr, n)
    }

    /// A source origin: accepts, writes `bytes` then keeps the socket
    /// open briefly so the client's tail isn't RST before it is read.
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
                    thread::sleep(Duration::from_millis(400));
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
        use std::io::BufRead;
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
        let mut line = String::new();
        let mut rdr = std::io::BufReader::new(child.stdout.take()?);
        if rdr.read_line(&mut line).is_err() {
            let _ = child.kill();
            return None;
        }
        // `listening 127.0.0.1:P shadowsocks method X` — then keep the
        // pipe drained so target lines never fill it and stall the peer.
        let addr = line
            .strip_prefix("listening ")
            .and_then(|s| s.split(' ').next())
            .and_then(|s| s.parse().ok());
        thread::spawn(move || {
            let mut sink = Vec::new();
            let _ = rdr.read_to_end(&mut sink);
        });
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
    fn socks5_connect(
        proxy: std::net::SocketAddr,
        target: std::net::SocketAddr,
    ) -> (TcpStream, Duration) {
        let t0 = Instant::now();
        let mut s = TcpStream::connect(proxy).unwrap();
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
    fn http_connect(
        proxy: std::net::SocketAddr,
        target: std::net::SocketAddr,
    ) -> (TcpStream, Duration) {
        let t0 = Instant::now();
        let mut s = TcpStream::connect(proxy).unwrap();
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

    /// `concurrency` clients × `total` bytes each of upload, wall-timed.
    fn upload_run(
        proxy: std::net::SocketAddr,
        sink: std::net::SocketAddr,
        concurrency: usize,
        total: usize,
        connect: fn(std::net::SocketAddr, std::net::SocketAddr) -> (TcpStream, Duration),
    ) -> (f64, Duration) {
        let t0 = Instant::now();
        let mut hs = Vec::with_capacity(concurrency);
        for _ in 0..concurrency {
            hs.push(thread::spawn(move || {
                let (mut s, _) = connect(proxy, sink);
                let b = vec![0xA5u8; CHUNK];
                let mut left = total;
                while left > 0 {
                    let w = left.min(CHUNK);
                    s.write_all(&b[..w]).unwrap();
                    left -= w;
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
        connect: fn(std::net::SocketAddr, std::net::SocketAddr) -> (TcpStream, Duration),
    ) -> (f64, f64) {
        let t0 = Instant::now();
        let mut hs = Vec::with_capacity(concurrency);
        let ttfbs = Arc::new(std::sync::Mutex::new(Vec::new()));
        for _ in 0..concurrency {
            let ttfbs = Arc::clone(&ttfbs);
            hs.push(thread::spawn(move || {
                let t_in = Instant::now();
                let (mut s, _) = connect(proxy, source);
                let mut b = vec![0u8; CHUNK];
                let f0 = Instant::now();
                let n = s.read(&mut b).unwrap();
                let ttfb = f0.elapsed().as_secs_f64() * 1000.0;
                let mut left = total - n;
                while left > 0 {
                    let r = s.read(&mut b).unwrap();
                    if r == 0 {
                        break;
                    }
                    left -= r;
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

    /// Build identity for the record — the git HEAD the binary came from.
    fn build_id() -> String {
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("..");
        let head = root.join(".git/HEAD");
        if let Ok(h) = std::fs::read_to_string(&head) {
            if let Some(r) = h.trim().strip_prefix("ref: ") {
                if let Ok(c) = std::fs::read_to_string(root.join(".git").join(r)) {
                    return c.trim().to_string();
                }
                // packed-refs fallback
                if let Ok(pr) = std::fs::read_to_string(root.join(".git/packed-refs")) {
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

    const TIMED_RUNS: usize = 7;
    /// A cell wedging must not hang the matrix — the watchdog returns the
    /// cell as a failure and the run continues.
    const CELL_DEADLINE: Duration = Duration::from_secs(240);

    struct CellOut {
        rates: Vec<f64>,
        ttfbs: Vec<f64>,
    }

    /// The timed half of a cell: warm-up discarded, `TIMED_RUNS` recorded.
    fn cell_body(
        up: bool,
        proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
        conc: usize,
        per_client: usize,
        connect: fn(std::net::SocketAddr, std::net::SocketAddr) -> (TcpStream, Duration),
    ) -> CellOut {
        let mut out = CellOut {
            rates: Vec::new(),
            ttfbs: Vec::new(),
        };
        for run in 0..=TIMED_RUNS {
            let (mbps, ttfb) = if up {
                let (m, _) = upload_run(proxy, origin, conc, per_client, connect);
                (m, 0.0)
            } else {
                download_run(proxy, origin, conc, per_client, connect)
            };
            if run > 0 {
                out.rates.push(mbps);
                out.ttfbs.push(ttfb);
            }
        }
        out
    }

    /// One cell under its deadline: per-cell proc deltas, raw per-run
    /// records, median/p95, status. A timeout is recorded, never silent.
    fn cell(
        label: &str,
        up: bool,
        proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
        conc: usize,
        per_client: usize,
        connect: fn(std::net::SocketAddr, std::net::SocketAddr) -> (TcpStream, Duration),
    ) {
        let st0 = proc_stats();
        let (tx, rx) = std::sync::mpsc::channel();
        thread::spawn(move || {
            let _ = tx.send(cell_body(up, proxy, origin, conc, per_client, connect));
        });
        match rx.recv_timeout(CELL_DEADLINE) {
            Ok(out) => {
                let st1 = proc_stats();
                for (i, (m, t)) in out.rates.iter().zip(out.ttfbs.iter()).enumerate() {
                    jlog(serde_json::json!({
                        "cell": label, "run": i + 1, "mbps": m,
                        "ttfb_ms": t, "concurrency": conc,
                        "dir": if up { "up" } else { "dn" },
                    }));
                    println!("B0 {label} run{} {:.1} MB/s ttfb_ms={t:.2}", i + 1, m);
                }
                let rec = serde_json::json!({
                    "cell": label, "runs": out.rates, "median_mbps": median(&out.rates),
                    "p95_mbps": percentile(&out.rates, 0.95),
                    "concurrency": conc, "connections": conc,
                    "cpu_ms": st1.cpu_ms - st0.cpu_ms, "ws_kib": st1.ws_kib,
                    "peak_ws_kib": st1.peak_ws_kib,
                    "handles_delta": st1.handles as i64 - st0.handles as i64,
                    "status": "ok",
                });
                println!(
                    "B0 {label} median {:.1} MB/s p95 {:.1} cpu_ms={:.0} ws_kib={} handles_d={}",
                    rec["median_mbps"],
                    rec["p95_mbps"],
                    rec["cpu_ms"],
                    st1.ws_kib,
                    rec["handles_delta"]
                );
                jlog(rec);
            }
            Err(std::sync::mpsc::RecvTimeoutError::Disconnected) => {
                // The cell thread panicked (e.g. a reset connection
                // propagated through unwrap) — a distinct failure, not
                // a stall.
                println!("B0 {label} FAIL cell-error");
                jlog(serde_json::json!({
                    "cell": label, "status": "cell-error", "concurrency": conc,
                }));
            }
            Err(std::sync::mpsc::RecvTimeoutError::Timeout) => {
                println!("B0 {label} FAIL hard-timeout {CELL_DEADLINE:?}");
                jlog(serde_json::json!({
                    "cell": label, "status": "timeout",
                    "deadline_s": CELL_DEADLINE.as_secs(), "concurrency": conc,
                }));
            }
        }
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
        connect: fn(std::net::SocketAddr, std::net::SocketAddr) -> (TcpStream, Duration),
    ) {
        let per = |c: usize| TOTAL / c;
        for &conc in concs {
            for (label, up) in [("up", true), ("dn", false)] {
                let origin = if up { sink } else { source_origin(per(conc)) };
                cell(
                    &format!("{prefix}/{label}/c{conc}"),
                    up,
                    proxy,
                    origin,
                    conc,
                    per(conc),
                    connect,
                );
            }
        }
    }

    /// The run header — fixed build identity + rig facts for the record.
    fn run_header(suite: &str) {
        jlog(serde_json::json!({
            "kind": "run-header", "suite": suite,
            "stamp": run_stamp(), "head": build_id(),
            "os": std::env::consts::OS, "arch": std::env::consts::ARCH,
            "cpus": thread::available_parallelism().map(|n| n.get()).unwrap_or(0),
            "total_bytes_per_dir": TOTAL, "timed_runs": TIMED_RUNS,
            "cell_deadline_s": CELL_DEADLINE.as_secs(),
        }));
    }

    /// Same-window raw ceiling: the client dials the origin directly —
    /// no proxy — so every protocol cell can be read against the loopback
    /// floor on the same rig.
    fn direct_connect(
        _proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
    ) -> (TcpStream, Duration) {
        let t = Instant::now();
        let s = TcpStream::connect(origin).unwrap();
        (s, t.elapsed())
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
        let st1 = proc_stats();
        println!(
            "B0 proc cpu_ms={:.0} ws_kib={} peak_ws_kib={} handles={}",
            st1.cpu_ms - st0.cpu_ms,
            st1.ws_kib,
            st1.peak_ws_kib,
            st1.handles
        );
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
        for method in ["aes-256-gcm", "chacha20-ietf-poly1305"] {
            let Some((peer, mut child)) = spawn_ss_peer(method) else {
                println!("B0 ss/{method} SKIP peer-missing");
                jlog(
                    serde_json::json!({"cell": format!("ss-{method}"), "status": "skip-peer-missing"}),
                );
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
                    let tag = format!("ss-{}", method.replace("-ietf-poly1305", ""));
                    matrix(&tag, proxy, sink, &[1, 8], socks5_connect);
                }
                Err(e) => println!("B0 ss/{method} SKIP backend-{e}"),
            }
            let _ = child.kill();
        }
        let st1 = proc_stats();
        println!(
            "B0 proc cpu_ms={:.0} ws_kib={} peak_ws_kib={} handles={}",
            st1.cpu_ms - st0.cpu_ms,
            st1.ws_kib,
            st1.peak_ws_kib,
            st1.handles
        );
    }

    /// W4's same-rig comparison: sing-box and xray each as a
    /// socks→shadowsocks proxy onto the same Go relay, same cells as our
    /// `ss-*` arm. Each absent/refused peer prints SKIP, never a number.
    #[test]
    #[ignore]
    fn b0_loopback_competitor_matrix() {
        let (sink, _sink_bytes) = sink_origin();
        for method in ["aes-256-gcm", "chacha20-ietf-poly1305"] {
            let Some((peer, mut peer_child)) = spawn_ss_peer(method) else {
                println!("B0 peer/{method} SKIP peer-missing");
                continue;
            };
            let fns: [(
                &str,
                fn(std::net::SocketAddr, &str) -> Option<(u16, std::process::Child)>,
            ); 2] = [("sing-box", spawn_singbox), ("xray", spawn_xray)];
            for (name, spawn) in fns {
                match spawn(peer, method) {
                    Some((port, mut child)) => {
                        let addr = std::net::SocketAddr::from(([127, 0, 0, 1], port));
                        let tag = format!("{name}-{}", method.replace("-ietf-poly1305", ""));
                        matrix(&tag, addr, sink, &[1, 8], socks5_connect);
                        let _ = child.kill();
                    }
                    None => println!("B0 {name}/{method} SKIP spawn-failed"),
                }
            }
            let _ = peer_child.kill();
        }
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
        // Trojan + TLS
        let (port, node) = sb_node(
            r#"{"type":"trojan","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-trojan"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        match node {
            Some(_node) => {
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
                    Err(e) => println!("B0 trojan SKIP backend-{e}"),
                }
            }
            None => {
                println!("B0 trojan SKIP peer-missing");
                jlog(serde_json::json!({"cell": "trojan-tls", "status": "skip-peer-missing"}));
            }
        }
        // Hysteria2 — TCP flows over a QUIC transport.
        let (port, node) = sb_node(
            r#"{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-hy2"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        match node {
            Some(_node) => {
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
                    Err(e) => println!("B0 hy2 SKIP backend-{e}"),
                }
            }
            None => {
                println!("B0 hy2 SKIP peer-missing");
                jlog(serde_json::json!({"cell": "hy2-quic", "status": "skip-peer-missing"}));
            }
        }
    }
}
