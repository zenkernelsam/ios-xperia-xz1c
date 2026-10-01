//! Shared harness for interop cells against peer implementations we did
//! not write. `sing_box_node` spawns sing-box on loopback with a single
//! inbound; `echo_origin` is the byte-echo it dials; `assert_echo` runs
//! the marker round-trip with a stall deadline.
#![cfg(test)]

use std::io::{Read, Write};

/// A loopback byte-echo origin for the node to dial.
pub(crate) fn echo_origin() -> std::net::SocketAddr {
    let origin = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
    let addr = origin.local_addr().unwrap();
    std::thread::spawn(move || {
        for s in origin.incoming() {
            let Ok(mut s) = s else { continue };
            std::thread::spawn(move || {
                let mut b = [0u8; 8192];
                loop {
                    match s.read(&mut b) {
                        Ok(0) | Err(_) => break,
                        Ok(n) => {
                            if s.write_all(&b[..n]).is_err() {
                                break;
                            }
                        }
                    }
                }
            });
        }
    });
    addr
}

/// A loopback datagram-echo origin for the node's UDP leg.
pub(crate) fn udp_echo_origin() -> std::net::SocketAddr {
    let s = std::net::UdpSocket::bind("127.0.0.1:0").unwrap();
    let addr = s.local_addr().unwrap();
    std::thread::spawn(move || {
        let mut b = [0u8; 8192];
        loop {
            match s.recv_from(&mut b) {
                Ok((n, peer)) => {
                    let _ = s.send_to(&b[..n], peer);
                }
                Err(_) => break,
            }
        }
    });
    addr
}

/// Serialized: a dozen concurrent sing-box instances plus their QUIC
/// handshakes stampede loopback and flake the run, so each cell holds
/// this lock from spawn to teardown.
static CELL: std::sync::Mutex<()> = std::sync::Mutex::new(());

/// The peer child — kills on drop so a panicking cell never leaves the
/// process (and the inherited pipe handles it keeps open) running, then
/// releases the cell lock. `_rx` keeps the stderr reader thread alive:
/// dropping the receiver would make `send` fail and the reader exit,
/// silently dropping every post-startup log line.
pub(crate) struct NodeProc {
    ch: std::process::Child,
    _rx: std::sync::mpsc::Receiver<String>,
    _cell: std::sync::MutexGuard<'static, ()>,
}

impl std::ops::Deref for NodeProc {
    type Target = std::process::Child;
    fn deref(&self) -> &Self::Target {
        &self.ch
    }
}

impl std::ops::DerefMut for NodeProc {
    fn deref_mut(&mut self) -> &mut Self::Target {
        &mut self.ch
    }
}

impl Drop for NodeProc {
    fn drop(&mut self) {
        let _ = self.ch.kill();
        let _ = self.ch.wait();
    }
}

/// sing-box on loopback with `inbound_json` as its only inbound (`__PORT__`
/// substituted) and a direct outbound. Readiness is the child's `server
/// started` log line (works for UDP inbounds a TCP probe cannot see).
/// Panics — never skips — when the exe is absent or refuses to listen.
pub(crate) fn sing_box_node(inbound_json: &str) -> (u16, NodeProc) {
    let cell = CELL.lock().unwrap_or_else(|e| e.into_inner());
    let exe = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("..\\.tools\\peers\\sing-box-1.14.1-windows-amd64\\sing-box.exe");
    assert!(exe.exists(), "sing-box.exe missing under .tools/peers");
    let port = std::net::TcpListener::bind("127.0.0.1:0")
        .unwrap()
        .local_addr()
        .unwrap()
        .port();
    let dir = std::env::temp_dir().join(format!("sc-sb-{port}"));
    std::fs::create_dir_all(&dir).unwrap();
    // Test cert material is served from testdata — absolute, forward
    // slashes so the JSON never has to escape a Windows path.
    let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"));
    let cert = root
        .join("src/testdata/pfx_leaf.pem")
        .to_string_lossy()
        .replace('\\', "/");
    let key = root
        .join("src/testdata/pfx_key.pem")
        .to_string_lossy()
        .replace('\\', "/");
    let cfg = format!(
        r#"{{"log":{{"level":"debug"}},"inbounds":[{}],"outbounds":[{{"type":"direct","tag":"out"}}]}}"#,
        inbound_json
            .replace("__PORT__", &port.to_string())
            .replace("__CERT__", &cert)
            .replace("__KEY__", &key)
    );
    let cfg_path = dir.join("config.json");
    std::fs::write(&cfg_path, &cfg).unwrap();
    let mut child = std::process::Command::new(&exe)
        .args(["run", "-c"])
        .arg(&cfg_path)
        .current_dir(exe.parent().unwrap())
        .stdout(std::process::Stdio::null())
        .stderr(std::process::Stdio::piped())
        .spawn()
        .expect("spawn sing-box");
    // sing-box logs `<proto> server started` per inbound on stderr. UDP
    // inbounds have no listen port a TCP probe can see, so the log line is
    // the universal readiness signal. Every line also lands in
    // `artifacts/tmp/sb-<port>.log` for postmortem when a cell flakes.
    let (tx, rx) = std::sync::mpsc::channel();
    let err = child.stderr.take().unwrap();
    let log = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("artifacts/tmp")
        .join(format!("sb-{port}.log"));
    std::thread::spawn(move || {
        use std::io::BufRead;
        let mut log = std::fs::File::create(&log).ok();
        for line in std::io::BufReader::new(err).lines() {
            let Ok(line) = line else { return };
            if let Some(f) = log.as_mut() {
                use std::io::Write;
                let _ = writeln!(f, "{line}");
            }
            if tx.send(line).is_err() {
                return;
            }
        }
    });
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
    loop {
        match rx.recv_timeout(std::time::Duration::from_millis(200)) {
            Ok(line) => {
                if line.contains("server started") || line.contains("listening") {
                    return (
                        port,
                        NodeProc {
                            ch: child,
                            _rx: rx,
                            _cell: cell,
                        },
                    );
                }
            }
            Err(std::sync::mpsc::RecvTimeoutError::Timeout) => {}
            Err(std::sync::mpsc::RecvTimeoutError::Disconnected) => {
                let _ = child.kill();
                panic!("sing-box closed its log before the inbound started");
            }
        }
        if let Ok(Some(st)) = child.try_wait() {
            panic!("sing-box exited before listening: {st}");
        }
        assert!(
            std::time::Instant::now() < deadline,
            "sing-box never started its inbound on 127.0.0.1:{port}"
        );
    }
}

/// `bytes` through `conn` with a stall deadline — the shared drain shape.
pub(crate) fn assert_echo(conn: &mut dyn crate::io_util::Stream, marker: &[u8], what: &str) {
    conn.write_all(marker).expect("request");
    conn.flush().expect("flush");
    conn.set_nonblocking(true).expect("nonblocking");
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
    let mut got = Vec::new();
    let mut buf = [0u8; 4096];
    loop {
        match conn.read(&mut buf) {
            Ok(0) => break,
            Ok(n) => {
                got.extend_from_slice(&buf[..n]);
                if got.windows(marker.len()).any(|w| w == marker) {
                    break;
                }
            }
            Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                assert!(
                    std::time::Instant::now() < deadline,
                    "{what}: the node stalled; the echo never came back"
                );
                std::thread::sleep(std::time::Duration::from_millis(5));
            }
            Err(e) => panic!("{what}: read through the node: {e:?}"),
        }
    }
    assert!(
        got.windows(marker.len()).any(|w| w == marker),
        "{what}: the echo never arrived; {} bytes came back",
        got.len()
    );
}

/// One datagram round-trip on a `dial_udp` channel with a stall
/// deadline — QUIC DATAGRAMs drop by design, so a couple of resends are
/// part of the shape.
pub(crate) fn assert_udp_echo(chan: &mut dyn crate::backend::Datagrams, marker: &[u8], what: &str) {
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(15);
    let mut resend_at = std::time::Instant::now();
    let mut buf = [0u8; 8192];
    chan.send(marker).expect("send");
    loop {
        match chan.recv(&mut buf) {
            Ok(n) => {
                if &buf[..n] == marker {
                    return;
                }
            }
            Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                assert!(
                    std::time::Instant::now() < deadline,
                    "{what}: the datagram echo never came back"
                );
                if std::time::Instant::now() >= resend_at {
                    let _ = chan.send(marker);
                    resend_at = std::time::Instant::now() + std::time::Duration::from_millis(500);
                }
                std::thread::sleep(std::time::Duration::from_millis(10));
            }
            Err(e) => panic!("{what}: recv through the node: {e:?}"),
        }
    }
}
