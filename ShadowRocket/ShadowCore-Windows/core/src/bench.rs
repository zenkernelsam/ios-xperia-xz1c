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
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let backend: Arc<dyn Backend> = Arc::new(crate::backend::direct::Direct);
        thread::spawn(move || {
            inbound::serve(l, backend, inbound::Mode::Socks5, None, false, None);
        });
        addr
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

    /// `concurrency` clients × `total` bytes each of upload, wall-timed.
    fn upload_run(
        proxy: std::net::SocketAddr,
        sink: std::net::SocketAddr,
        concurrency: usize,
        total: usize,
    ) -> (f64, Duration) {
        let t0 = Instant::now();
        let mut hs = Vec::with_capacity(concurrency);
        for _ in 0..concurrency {
            hs.push(thread::spawn(move || {
                let (mut s, _) = socks5_connect(proxy, sink);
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
    ) -> (f64, f64) {
        let t0 = Instant::now();
        let mut hs = Vec::with_capacity(concurrency);
        let ttfbs = Arc::new(std::sync::Mutex::new(Vec::new()));
        for _ in 0..concurrency {
            let ttfbs = Arc::clone(&ttfbs);
            hs.push(thread::spawn(move || {
                let t_in = Instant::now();
                let (mut s, _) = socks5_connect(proxy, source);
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

    /// One cell = warm-up + 3 timed runs. Prints raw + median lines in a
    /// grep-able `B0` format for artifacts/w4-b0/ transcripts.
    fn cell(
        label: &str,
        up: bool,
        proxy: std::net::SocketAddr,
        origin: std::net::SocketAddr,
        conc: usize,
        per_client: usize,
    ) {
        let mut rates = Vec::new();
        for run in 0..4 {
            let (mbps, extra) = if up {
                let (m, el) = upload_run(proxy, origin, conc, per_client);
                (m, format!("wall_s={:.3}", el.as_secs_f64()))
            } else {
                let (m, t) = download_run(proxy, origin, conc, per_client);
                (m, format!("ttfb_ms={:.2}", t))
            };
            if run == 0 {
                println!("B0 {label} warmup {mbps:.1} MB/s {extra}");
            } else {
                println!("B0 {label} run{run} {mbps:.1} MB/s {extra}");
                rates.push(mbps);
            }
        }
        println!("B0 {label} median {:.1} MB/s", median(&rates));
    }

    #[test]
    #[ignore]
    fn b0_loopback_socks5_matrix() {
        let st0 = proc_stats();
        let (sink, _sink_bytes) = sink_origin();
        let proxy = spawn_proxy();
        let per = |c: usize| TOTAL / c;
        for conc in [1usize, 4, 16] {
            for (label, up) in [("up", true), ("dn", false)] {
                // A source writes exactly what one client asks for —
                // flooding TOTAL per connection would bury the proxy
                // under unread kernel-buffer data and skew the cell.
                let origin = if up { sink } else { source_origin(per(conc)) };
                cell(
                    &format!("socks5/{label}/c{conc}"),
                    up,
                    proxy,
                    origin,
                    conc,
                    per(conc),
                );
            }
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
}
