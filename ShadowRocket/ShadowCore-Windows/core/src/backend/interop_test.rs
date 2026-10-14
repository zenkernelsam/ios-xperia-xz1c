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

/// TCP availability alone does not imply UDP availability on Windows
/// (for example, a TCP-free5353 can still reject the UDP bind). Hold both
/// transports until the peer is about to start, including while writing config.
fn reserve_peer_port() -> (u16, (std::net::TcpListener, std::net::UdpSocket)) {
    for _ in 0..32 {
        let udp = std::net::UdpSocket::bind("127.0.0.1:0").expect("reserve peer UDP port");
        let port = udp.local_addr().unwrap().port();
        if let Ok(tcp) = std::net::TcpListener::bind((std::net::Ipv4Addr::LOCALHOST, port)) {
            return (port, (tcp, udp));
        }
    }
    panic!("no shared TCP/UDP loopback port available for the test peer");
}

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
    sing_box_node_with_outbound(inbound_json, r#"{"type":"direct","tag":"out"}"#)
}

/// `sing_box_node` with an explicit `outbounds` member — for cells where
/// sing-box is the *client* and the wire under test is our own inbound.
pub(crate) fn sing_box_node_with_outbound(
    inbound_json: &str,
    outbound_json: &str,
) -> (u16, NodeProc) {
    let cell = CELL.lock().unwrap_or_else(|e| e.into_inner());
    let exe = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("..\\.tools\\peers\\sing-box-1.14.1-windows-amd64\\sing-box.exe");
    assert!(exe.exists(), "sing-box.exe missing under .tools/peers");
    let (port, port_lease) = reserve_peer_port();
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
        r#"{{"log":{{"level":"debug"}},"inbounds":[{}],"outbounds":[{}]}}"#,
        inbound_json
            .replace("__PORT__", &port.to_string())
            .replace("__CERT__", &cert)
            .replace("__KEY__", &key),
        outbound_json
    );
    let cfg_path = dir.join("config.json");
    std::fs::write(&cfg_path, &cfg).unwrap();
    drop(port_lease);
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

/// Xray as a second independent peer — same loopback shape as
/// `sing_box_node` but driving `xray.exe` with its own config schema.
/// Readiness is the `started` log line on stderr/stdout.
#[allow(dead_code)]
pub(crate) fn xray_node(inbound_json: &str) -> (u16, NodeProc) {
    let cell = CELL.lock().unwrap_or_else(|e| e.into_inner());
    let exe =
        std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("..\\.tools\\peers\\xray\\xray.exe");
    assert!(exe.exists(), "xray.exe missing under .tools/peers");
    let (port, port_lease) = reserve_peer_port();
    let dir = std::env::temp_dir().join(format!("sc-xr-{port}"));
    std::fs::create_dir_all(&dir).unwrap();
    let cfg = format!(
        r#"{{"log":{{"loglevel":"warning"}},"inbounds":[{}],"outbounds":[{{"protocol":"freedom","tag":"out"}}]}}"#,
        inbound_json.replace("__PORT__", &port.to_string())
    );
    let cfg_path = dir.join("config.json");
    std::fs::write(&cfg_path, &cfg).unwrap();
    drop(port_lease);
    let mut child = std::process::Command::new(&exe)
        .args(["run", "-c"])
        .arg(&cfg_path)
        .current_dir(exe.parent().unwrap())
        .stdout(std::process::Stdio::piped())
        .stderr(std::process::Stdio::piped())
        .spawn()
        .expect("spawn xray");
    let (tx, rx) = std::sync::mpsc::channel();
    let pipes: [Box<dyn std::io::Read + Send>; 2] = [
        Box::new(child.stderr.take().unwrap()),
        Box::new(child.stdout.take().unwrap()),
    ];
    for pipe in pipes {
        let tx = tx.clone();
        let log = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("artifacts/tmp")
            .join(format!("xr-{port}.log"));
        std::thread::spawn(move || {
            use std::io::BufRead;
            let mut log = std::fs::OpenOptions::new()
                .create(true)
                .append(true)
                .open(&log)
                .ok();
            for line in std::io::BufReader::new(pipe).lines() {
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
    }
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
    loop {
        match rx.recv_timeout(std::time::Duration::from_millis(200)) {
            Ok(line) => {
                if line.contains("started") || line.contains("listening") {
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
                panic!("xray closed its log before the inbound started");
            }
        }
        if let Ok(Some(st)) = child.try_wait() {
            panic!("xray exited before listening: {st}");
        }
        assert!(
            std::time::Instant::now() < deadline,
            "xray never started its inbound on 127.0.0.1:{port}"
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

/// Chain-proxy interop — `DLWChainSocket`'s upstream handshake against
/// sing-box's socks/http inbounds, with a real shadowsocks node behind
/// the hop so the whole two-hop path is independently implemented.
#[cfg(test)]
mod chain_tests {
    use super::*;

    fn ss_node(port: u16) -> crate::backend::Server {
        crate::backend::Server {
            kind: "Shadowsocks".into(),
            host: "127.0.0.1".into(),
            port,
            password: "shadowcore-ss".into(),
            method: "aes-256-gcm".into(),
            ..Default::default()
        }
    }

    /// `up_json` is the chain upstream inbound on `__PORT__`; the ss node
    /// sits beside it and only the upstream ever sees our socket.
    fn chained_ss(up_json: &str, socks5: bool) {
        let ss_port = std::net::TcpListener::bind("127.0.0.1:0")
            .unwrap()
            .local_addr()
            .unwrap()
            .port();
        let origin = echo_origin();
        let inbound = format!(
            r#"{up_json},{{"type":"shadowsocks","tag":"ss","listen":"127.0.0.1","listen_port":{ss_port},"method":"aes-256-gcm","password":"shadowcore-ss"}}"#
        );
        let (port, mut node_proc) = sing_box_node(&inbound);
        crate::chain_proxy::install(
            true,
            "127.0.0.1".into(),
            port,
            socks5,
            String::new(),
            String::new(),
        );
        let backend = crate::backend::ss::new(&ss_node(ss_port)).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the chained upstream");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "chain+ss/sing-box");
        crate::chain_proxy::install(false, String::new(), 0, true, String::new(), String::new());
        let _ = node_proc.kill();
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn socks5_chain_reaches_the_node_through_sing_box() {
        chained_ss(
            r#"{"type":"socks","tag":"up","listen":"127.0.0.1","listen_port":__PORT__}"#,
            true,
        );
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn http_connect_chain_reaches_the_node_through_sing_box() {
        chained_ss(
            r#"{"type":"http","tag":"up","listen":"127.0.0.1","listen_port":__PORT__}"#,
            false,
        );
    }
}

/// The reverse direction — sing-box as the *client* of our own socks5/http
/// inbounds, so our server-side greeting and CONNECT parsing are checked
/// against an implementation we did not write.
#[cfg(test)]
mod inbound_tests {
    use super::*;
    use std::net::{TcpListener, TcpStream};
    use std::sync::Arc;

    /// Boot our inbound on a thread with a Direct backend; returns its port.
    fn serve_our_inbound(mode: crate::inbound::Mode) -> u16 {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let backend: Arc<dyn crate::backend::Backend> =
            Arc::from(crate::backend::direct::new(&Default::default()).expect("direct"));
        std::thread::spawn(move || crate::inbound::serve(l, backend, mode, None, false, None));
        port
    }

    /// `CONNECT` through sing-box's own http inbound — its outbound then
    /// speaks the protocol under test to our listener.
    fn connect_via_sing_box(sb_port: u16, target: std::net::SocketAddr) -> TcpStream {
        let mut c = TcpStream::connect(("127.0.0.1", sb_port)).unwrap();
        c.write_all(format!("CONNECT {target} HTTP/1.1\r\nHost: {target}\r\n\r\n").as_bytes())
            .unwrap();
        c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
            .unwrap();
        let mut head = Vec::new();
        let mut b = [0u8; 1024];
        while !head.ends_with(b"\r\n\r\n") {
            let n = c.read(&mut b).expect("connect reply");
            assert!(n > 0, "sing-box closed the CONNECT");
            head.extend_from_slice(&b[..n]);
        }
        let status = String::from_utf8_lossy(&head);
        assert!(
            status.starts_with("HTTP/1.1 200") || status.starts_with("HTTP/1.0 200"),
            "CONNECT rejected: {status}"
        );
        c
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn our_socks5_inbound_serves_a_sing_box_client() {
        let our_port = serve_our_inbound(crate::inbound::Mode::Socks5);
        let origin = echo_origin();
        let inbound = r#"{"type":"http","tag":"in","listen":"127.0.0.1","listen_port":__PORT__}"#;
        let outbound = format!(
            r#"{{"type":"socks","tag":"up","server":"127.0.0.1","server_port":{our_port}}}"#
        );
        let (port, mut node_proc) = sing_box_node_with_outbound(inbound, &outbound);
        let c = connect_via_sing_box(port, origin);
        let mut s = crate::io_util::TcpStreamBox::new(c);
        assert_echo(&mut s, b"SHADOWCORE-ORIGIN-OK", "sb-client/our-socks5");
        let _ = node_proc.kill();
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn our_http_inbound_serves_a_sing_box_client() {
        let our_port = serve_our_inbound(crate::inbound::Mode::Http);
        let origin = echo_origin();
        let inbound = r#"{"type":"http","tag":"in","listen":"127.0.0.1","listen_port":__PORT__}"#;
        let outbound = format!(
            r#"{{"type":"http","tag":"up","server":"127.0.0.1","server_port":{our_port}}}"#
        );
        let (port, mut node_proc) = sing_box_node_with_outbound(inbound, &outbound);
        let c = connect_via_sing_box(port, origin);
        let mut s = crate::io_util::TcpStreamBox::new(c);
        assert_echo(&mut s, b"SHADOWCORE-ORIGIN-OK", "sb-client/our-http");
        let _ = node_proc.kill();
    }
}
