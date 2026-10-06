//! A88: `DLWChainServer` — the global "chain proxy" upstream every
//! non-mux TCP socket dials through when the app-group switch is on.
//!
//! `reload` (0x1001c2adc) reads `group.com.liguangming.ChainProxy*`:
//! `Enabled` && a non-empty `Address` && a nonzero `Port`, `Type ==
//! "SOCKS5"` picks the SOCKS5 handshake, anything else HTTP CONNECT, and
//! `User`+`Password` both non-empty arms `hasAuth`.
//!
//! The socket gate lives in `DLWChainSocket`: `connectToHost:onPort:` and
//! `connectToAddress:server:` chain only when `type <= 1` (plain TCP), and
//! `connectToAddress:` when `type != 2` — mux sockets (type 2) bypass, and
//! so do the L3/QUIC socket classes. `chainConnectToHost:` (0x100083940)
//! forces the hop socket to type 0 with no TFO, connects to the upstream
//! `host:port`, and steals the delegate until `maybeStartTLS` reports the
//! original target connected.
//!
//! The handshake itself is `tcpSocket:didConnectToHost:port:` +
//! `didReadData:withTag:` (0x100084a84 / 0x1000851f4) driven by write tags:
//!
//! SOCKS5 —
//! * greeting `05 01 02` when `hasAuth`, else `05 01 00` (auth offers
//!   *only* method 2, never 0+2),
//! * method reply `05 02` → write `01 ulen user plen pass`
//!   (`buildAuthWithUser:password:`), `05 FF` → "socks hello failed",
//!   any other method → connect request (0x01 GSSAPI included),
//! * auth reply must be `01 00` or "socks auth error",
//! * connect `05 01 00 {01|03|04}` — atyp from a *literal* host
//!   (`addressWithHost:port:` is inet_pton-only; a domain always goes
//!   over atyp 3),
//! * connect reply must be `05 00` ("socks connect error"), then the
//!   bound address drains by atyp: v4 6 bytes, v6 18, domain 1-byte len
//!   then `len` bytes — **the 2-byte bound port is never read** and the
//!   stranded bytes land in the application's first read (a bug in the
//!   binary, kept here).
//!
//! HTTP CONNECT —
//! `CONNECT host:port HTTP/1.1` + `Host:` + `User-Agent: curl/7.51.0` +
//! `Proxy-Authorization: Basic <b64>` (emitted unconditionally, empty
//! when no auth) + `Proxy-Connection: Keep-Alive`; the first read chunk
//! is consumed **without any status validation** and the stream reports
//! connected — a 407 still "succeeds" until the layered handshake fails.

use std::io::{self, Read, Write};
use std::net::{IpAddr, TcpStream};
use std::sync::RwLock;

/// `-[DLWChainServer reload]`'s five keys as one value.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ChainProxy {
    pub address: String,
    pub port: u16,
    /// `ChainProxyType == "SOCKS5"`; anything else is HTTP CONNECT.
    pub socks5: bool,
    pub user: String,
    pub password: String,
}

impl ChainProxy {
    /// `hasAuth` — user and password both non-empty.
    fn has_auth(&self) -> bool {
        !self.user.is_empty() && !self.password.is_empty()
    }
}

/// The `sharedInstance`: installed once at startup, read per connect.
static SHARED: RwLock<Option<ChainProxy>> = RwLock::new(None);

/// `-[DLWChainServer reload]` — an enabled flag is meaningless without a
/// host and a nonzero port, so the pair alone decides (the binary
/// force-disables the same condition).
pub fn install(
    enabled: bool,
    address: String,
    port: u16,
    socks5: bool,
    user: String,
    password: String,
) {
    let proxy = (enabled && !address.is_empty() && port != 0).then_some(ChainProxy {
        address,
        port,
        socks5,
        user,
        password,
    });
    #[cfg(test)]
    LOCAL.with(|l| *l.borrow_mut() = proxy.clone());
    *SHARED.write().expect("chain proxy") = proxy;
}

/// `+sharedInstance`-`-enabled` — the configured upstream, when armed.
/// Test builds scope the armed proxy to the installing thread: `SHARED`
/// is process-global while cargo runs suites in parallel, and an armed
/// upstream would otherwise reroute every concurrent dial into a dead
/// scripted listener.
fn current() -> Option<ChainProxy> {
    #[cfg(test)]
    return LOCAL.with(|l| l.borrow().clone());
    #[cfg(not(test))]
    SHARED.read().expect("chain proxy").clone()
}

#[cfg(test)]
thread_local! {
    static LOCAL: std::cell::RefCell<Option<ChainProxy>> =
        const { std::cell::RefCell::new(None) };
}

fn invalid(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::ConnectionAborted, msg.to_string())
}

/// `-[DLWChainSocket connectToAddress:server:]` for a plain socket —
/// `type <= 1` chains; mux (`socket_kind == Mux`), L3 and QUIC classes
/// take their own socket path and never reach this gate. `dial_over`'s
/// forward hop is a plain socket too, so the same call sites serve it.
pub fn connect_server(srv: &crate::backend::Server) -> io::Result<TcpStream> {
    let exempt = srv.socket_kind(false) != crate::backend::SocketKind::Plain;
    // `backendConnectWithHost:onPort:` — the dial target is
    // `server.finalHost:finalPort`, resolved per connect.
    let host = srv.dial_host();
    // `-[DLWTcpRelaySocket connectToHost:port:]` — a `supportsIPOnly`
    // (TrustTunnel) server whose host isn't already an IP literal is
    // resolved through the DNS tunnel before dialing; the IP then enters
    // the ordinary gated connect. No resolver singleton is reachable here,
    // so the system resolver answers.
    // `setFastOpenEnabled:` — the socket takes the node's `supportsTFO`
    // verdict (`tfo=1` & no plugin, or `pluginParam.tfo`) before connect,
    // gated by `!supportsPluginForward` (`setServer:`'s tail).
    let tfo = srv.socket_fast_open();
    if srv.supports_ip_only() && !maybe_ip(&host) {
        let mut addrs = crate::dns_tunnel::resolve_dial(&host, srv.final_port())?.into_iter();
        if let Some(ip) = addrs.next() {
            return connect_gated_tfo(&ip.ip().to_string(), ip.port(), exempt, tfo);
        }
        return Err(invalid("ip-only host resolved empty"));
    }
    connect_gated_tfo(&host, srv.final_port(), exempt, tfo)
}

/// `-[NSString maybeIpAddress]` (0x100124b30) — length ≥ 2 and the last
/// character is an ASCII hex digit (`0-9`/`A-F`/`a-f`); a heuristic, not a
/// real IP parse.
fn maybe_ip(host: &str) -> bool {
    host.len() >= 2 && host.as_bytes()[host.len() - 1].is_ascii_hexdigit()
}

/// `-[DLWChainSocket connectToAddress:]` — the direct-target form. Its
/// gate is `type != 2`; a direct dial is never a mux socket, so it always
/// chains when the upstream is armed.
pub fn connect_addr(host: &str, port: u16) -> io::Result<TcpStream> {
    connect_gated(host, port, false)
}

/// `connect_addr` for a `"host:port"` target string — `Direct::dial`'s
/// shape, brackets around a v6 literal tolerated.
pub fn connect_target(target: &str) -> io::Result<TcpStream> {
    let (h, p) = target
        .rsplit_once(':')
        .ok_or_else(|| invalid("bad target"))?;
    let port: u16 = p.parse().map_err(|_| invalid("bad target"))?;
    let host = h
        .strip_prefix('[')
        .and_then(|s| s.strip_suffix(']'))
        .unwrap_or(h);
    connect_addr(host, port)
}

/// The gate for a caller that resolved its own socket kind already —
/// Sudoku keeps `srv.mux` in its parsed config, not a live `Server`.
pub fn connect_gated(host: &str, port: u16, exempt: bool) -> io::Result<TcpStream> {
    connect_gated_tfo(host, port, exempt, false)
}

/// `connect_gated` carrying the server's `supportsTFO` verdict — the
/// `setFastOpenEnabled:` the socket takes from the node before its
/// connect. The chain-proxy hop itself is always plain
/// (`chainConnectToHost:` forces `fastOpenEnabled = 0` on it).
pub fn connect_gated_tfo(host: &str, port: u16, exempt: bool, tfo: bool) -> io::Result<TcpStream> {
    match current() {
        Some(p) if !exempt => {
            // `chainConnectToHost:` — the hop is a DLWTcpSocket dial, so
            // the upstream gets the same family race with TFO forced off.
            let mut s = dial_tcp(&p.address, p.port, false)?;
            handshake(&mut s, host, port, &p)?;
            Ok(s)
        }
        _ => dial_tcp(host, port, tfo),
    }
}

/// `connectToHost:onPort:`'s dual-stack race — `connectWithAddress4:
/// address6:` starts the preferred family and schedules the alternate
/// `alternateAddressDelay` out. The binary's defaults hold (nothing calls
/// the family setters): both families enabled, **IPv4 preferred**, delay
/// 0.3 s. The alternate's dispatch block re-checks `stateIndex`, so a
/// primary that already finished means it never fires.
fn dial_tcp(host: &str, port: u16, tfo: bool) -> io::Result<TcpStream> {
    let mut v4 = None;
    let mut v6 = None;
    // The socket layer keeps one fd per family — the first v4 and the
    // first v6 of the resolution are what race.
    for a in crate::dns_tunnel::resolve_dial(host, port)? {
        match a {
            std::net::SocketAddr::V4(_) if v4.is_none() => v4 = Some(a),
            std::net::SocketAddr::V6(_) if v6.is_none() => v6 = Some(a),
            _ => {}
        }
    }
    // `withTimeout:5.0` — every stream-level connect call site passes a
    // 5-second connect timeout (`ScriptStream`, `HTTP2Upstream`,
    // `DobSocket`, …); the timer covers the whole connect op, so the
    // family race shares one deadline.
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(5);
    match (v4, v6) {
        (Some(a4), Some(a6)) => race_families(a4, a6, tfo, deadline),
        (Some(a), None) | (None, Some(a)) => connect_one(a, tfo, deadline),
        (None, None) => TcpStream::connect((host, port)),
    }
}

/// The 300 ms stagger: the primary connects inline, the alternate's
/// thread waits out `alternateAddressDelay` and abandons its attempt if
/// the primary already succeeded. First `Ok` wins; a fast primary
/// failure still waits on the alternate's result.
fn race_families(
    a4: std::net::SocketAddr,
    a6: std::net::SocketAddr,
    tfo: bool,
    deadline: std::time::Instant,
) -> io::Result<TcpStream> {
    use std::sync::atomic::{AtomicBool, Ordering};
    use std::sync::{mpsc, Arc};
    let (tx, rx) = mpsc::channel();
    let done = Arc::new(AtomicBool::new(false));
    for (addr, delay) in [(a4, 0u64), (a6, 300)] {
        let tx = tx.clone();
        let done = done.clone();
        std::thread::spawn(move || {
            if delay != 0 {
                std::thread::sleep(std::time::Duration::from_millis(delay));
                if done.load(Ordering::SeqCst) {
                    return;
                }
            }
            let r = connect_one(addr, tfo, deadline);
            if r.is_ok() {
                done.store(true, Ordering::SeqCst);
            }
            let _ = tx.send(r);
        });
    }
    drop(tx);
    let mut err = None;
    while let Ok(r) = rx.recv() {
        match r {
            Ok(s) => return Ok(s),
            Err(e) => err = Some(e),
        }
    }
    Err(err.unwrap_or_else(|| invalid("connect: every address failed")))
}

/// One family's connect attempt — TFO when the node asked for it and the
/// stack offers it, otherwise a plain `connect(2)`, each bounded by the
/// shared 5 s connect deadline (`withTimeout:5.0`).
fn connect_one(
    addr: std::net::SocketAddr,
    tfo: bool,
    deadline: std::time::Instant,
) -> io::Result<TcpStream> {
    let left = deadline.saturating_duration_since(std::time::Instant::now());
    if left.is_zero() {
        return Err(io::Error::new(io::ErrorKind::TimedOut, "connect timeout"));
    }
    if tfo {
        match connect_tfo(addr, left)? {
            Some(s) => return Ok(s),
            None => {} // the stack has no TFO — degrade to a plain connect
        }
    }
    TcpStream::connect_timeout(&addr, left)
}

/// `+[GCDAsyncSocket connectx:address:buffer:length:]`'s no-payload arm —
/// `CONNECT_DATA_IDEMPOTENT | CONNECT_RESUME_ON_READ_WRITE` with a nil
/// iovec: the SYN asks for a TFO cookie and nothing rides it. On Windows
/// that is `TCP_FASTOPEN` on the socket plus `ConnectEx` with an empty
/// send buffer. `Ok(None)` means this stack has no TFO — the caller
/// degrades to a plain connect, which is what the flag buys on a non-TFO
/// path anyway. A real connect failure is `Err`.
#[cfg(windows)]
fn connect_tfo(
    addr: std::net::SocketAddr,
    timeout: std::time::Duration,
) -> io::Result<Option<TcpStream>> {
    use std::os::windows::io::{FromRawSocket, RawSocket};
    use std::sync::OnceLock;
    use windows_sys::core::GUID;
    use windows_sys::Win32::Networking::WinSock::*;
    use windows_sys::Win32::System::IO::OVERLAPPED;

    /// One-shot `WSAStartup` — std networking usually beat us to it, but a
    /// tfo dial can be the process's first socket.
    fn wsa_up() -> bool {
        static UP: OnceLock<bool> = OnceLock::new();
        *UP.get_or_init(|| unsafe {
            let mut d: WSADATA = std::mem::zeroed();
            WSAStartup(0x0202, &mut d) == 0
        })
    }
    /// `sockaddr` for one resolved address.
    fn sockaddr_of(a: std::net::SocketAddr) -> (SOCKADDR_STORAGE, i32) {
        let mut st = SOCKADDR_STORAGE::default();
        unsafe {
            match a {
                std::net::SocketAddr::V4(v4) => {
                    let sin = &mut *(std::ptr::addr_of_mut!(st) as *mut SOCKADDR_IN);
                    sin.sin_family = AF_INET;
                    sin.sin_port = v4.port().to_be();
                    sin.sin_addr.S_un.S_addr = u32::from_ne_bytes(v4.ip().octets());
                }
                std::net::SocketAddr::V6(v6) => {
                    let sin6 = &mut *(std::ptr::addr_of_mut!(st) as *mut SOCKADDR_IN6);
                    sin6.sin6_family = AF_INET6;
                    sin6.sin6_port = v6.port().to_be();
                    sin6.sin6_flowinfo = v6.flowinfo();
                    sin6.Anonymous.sin6_scope_id = v6.scope_id();
                    sin6.sin6_addr.u.Byte = v6.ip().octets();
                }
            }
        }
        (
            st,
            match a {
                std::net::SocketAddr::V4(_) => std::mem::size_of::<SOCKADDR_IN>() as i32,
                std::net::SocketAddr::V6(_) => std::mem::size_of::<SOCKADDR_IN6>() as i32,
            },
        )
    }

    if !wsa_up() {
        return Ok(None);
    }
    let sock = unsafe {
        WSASocketW(
            if addr.is_ipv4() { AF_INET } else { AF_INET6 } as i32,
            SOCK_STREAM,
            IPPROTO_TCP,
            std::ptr::null(),
            0,
            WSA_FLAG_OVERLAPPED,
        )
    };
    if sock == INVALID_SOCKET {
        return Err(io::Error::last_os_error());
    }
    let r = unsafe {
        // The option failing means the stack lacks TFO — degrade rather
        // than refuse, mirroring a cleared fastOpenEnabled.
        let on: u8 = 1;
        let armed = setsockopt(sock, IPPROTO_TCP, TCP_FASTOPEN, &on, 1) == 0;
        let mut cx: LPFN_CONNECTEX = None;
        let mut got: u32 = 0;
        let ok = WSAIoctl(
            sock,
            SIO_GET_EXTENSION_FUNCTION_POINTER,
            &WSAID_CONNECTEX as *const _ as *const _,
            std::mem::size_of::<GUID>() as u32,
            &mut cx as *mut _ as *mut _,
            std::mem::size_of::<LPFN_CONNECTEX>() as u32,
            &mut got,
            std::ptr::null_mut(),
            None,
        );
        if ok != 0 || cx.is_none() || !armed {
            None
        } else {
            // ConnectEx requires a bound socket — wildcard bind first.
            let (any, any_len) = sockaddr_of(match addr {
                std::net::SocketAddr::V4(_) => (std::net::Ipv4Addr::UNSPECIFIED, 0).into(),
                std::net::SocketAddr::V6(_) => (std::net::Ipv6Addr::UNSPECIFIED, 0).into(),
            });
            if bind(sock, std::ptr::addr_of!(any) as *const SOCKADDR, any_len) != 0 {
                Some(Err(io::Error::from_raw_os_error(WSAGetLastError())))
            } else {
                let (st, len) = sockaddr_of(addr);
                let mut ov = OVERLAPPED::default();
                ov.hEvent = WSACreateEvent() as _;
                let sent = cx.unwrap_unchecked()(
                    sock,
                    std::ptr::addr_of!(st) as *const SOCKADDR,
                    len,
                    std::ptr::null(),
                    0,
                    std::ptr::null_mut(),
                    &mut ov,
                );
                let done = if sent == 0 {
                    match WSAGetLastError() {
                        e if e == WSA_IO_PENDING => {
                            let ms = timeout.as_millis().min(u32::MAX as u128) as u32;
                            const WAIT_TIMEOUT: u32 = 0x102;
                            if WSAWaitForMultipleEvents(1, &ov.hEvent, 1, ms, 0) == WAIT_TIMEOUT {
                                // The 5 s connect timer fired — same
                                // verdict the binary's timer produces.
                                WSACloseEvent(ov.hEvent as _);
                                closesocket(sock);
                                return Err(io::Error::new(
                                    io::ErrorKind::TimedOut,
                                    "connect timeout",
                                ));
                            }
                            let mut xfer: u32 = 0;
                            let mut fl: u32 = 0;
                            WSAGetOverlappedResult(sock, &ov, &mut xfer, 0, &mut fl)
                        }
                        _ => 0,
                    }
                } else {
                    sent
                };
                WSACloseEvent(ov.hEvent as _);
                if done == 0 {
                    Some(Err(io::Error::from_raw_os_error(WSAGetLastError())))
                } else {
                    setsockopt(
                        sock,
                        SOL_SOCKET,
                        SO_UPDATE_CONNECT_CONTEXT,
                        std::ptr::null(),
                        0,
                    );
                    Some(Ok(sock))
                }
            }
        }
    };
    match r {
        Some(Ok(sock)) => Ok(Some(unsafe {
            TcpStream::from_raw_socket(sock as RawSocket)
        })),
        Some(Err(e)) => {
            unsafe { closesocket(sock) };
            Err(e)
        }
        None => {
            unsafe { closesocket(sock) };
            Ok(None)
        }
    }
}

/// The same arm off Windows: `connectx` has no direct equivalent here, so
/// the socket connects plainly — a non-TFO SYN is exactly what the binary
/// emits with `fastOpenEnabled` cleared.
#[cfg(not(windows))]
fn connect_tfo(
    _addr: std::net::SocketAddr,
    _timeout: std::time::Duration,
) -> io::Result<Option<TcpStream>> {
    Ok(None)
}

fn handshake(s: &mut TcpStream, host: &str, port: u16, p: &ChainProxy) -> io::Result<()> {
    if p.socks5 {
        socks5(s, host, port, p)
    } else {
        http_connect(s, host, port, p)
    }
}

fn socks5(s: &mut TcpStream, host: &str, port: u16, p: &ChainProxy) -> io::Result<()> {
    // `didConnectToHost:` tag -2 — the greeting offers method 2 alone
    // when auth exists, 0 alone otherwise.
    s.write_all(if p.has_auth() { &[5, 1, 2] } else { &[5, 1, 0] })?;
    let mut g = [0u8; 2];
    s.read_exact(&mut g)?;
    if g[0] != 5 || g[1] == 0xFF {
        return Err(invalid("socks hello failed"));
    }
    if g[1] == 2 {
        // `buildAuthWithUser:password:` — RFC 1929 `01 ulen user plen pass`.
        let mut a = Vec::with_capacity(p.user.len() + p.password.len() + 3);
        a.push(1);
        a.push(p.user.len() as u8);
        a.extend_from_slice(p.user.as_bytes());
        a.push(p.password.len() as u8);
        a.extend_from_slice(p.password.as_bytes());
        s.write_all(&a)?;
        let mut r = [0u8; 2];
        s.read_exact(&mut r)?;
        if r[0] != 1 || r[1] != 0 {
            return Err(invalid("socks auth error"));
        }
    }
    // `writeChainConnectData:` — atyp comes from a literal parse; the
    // binary resolves nothing here (`inet_pton` only). `::ffff:a.b.c.d`
    // reaches it as a v6 parse but the sockaddr it builds is the v4
    // form when the host supports IPv4 — `to_ipv4_mapped` mirrors that.
    let mut c = Vec::with_capacity(22);
    c.extend_from_slice(&[5, 1, 0]);
    match host.parse::<IpAddr>().ok().map(|ip| match ip {
        IpAddr::V6(v6) => v6
            .to_ipv4_mapped()
            .map(IpAddr::V4)
            .unwrap_or(IpAddr::V6(v6)),
        v4 => v4,
    }) {
        Some(IpAddr::V4(a)) => {
            c.push(1);
            c.extend_from_slice(&a.octets());
        }
        Some(IpAddr::V6(a)) => {
            c.push(4);
            c.extend_from_slice(&a.octets());
        }
        None => {
            c.push(3);
            c.push(host.len() as u8);
            c.extend_from_slice(host.as_bytes());
        }
    }
    c.extend_from_slice(&port.to_be_bytes());
    s.write_all(&c)?;
    let mut h = [0u8; 4];
    s.read_exact(&mut h)?;
    if h[0] != 5 || h[1] != 0 {
        return Err(invalid("socks connect error"));
    }
    match h[3] {
        // BND.ADDR+BND.PORT drain: v4 4+2, v6 16+2.
        1 => drain(s, 6),
        4 => drain(s, 18),
        3 => {
            let mut l = [0u8; 1];
            s.read_exact(&mut l)?;
            // A zero-length bound name completes immediately; otherwise
            // only `len` bytes are read — the port's two bytes stay in
            // the stream, exactly like the binary leaves them.
            if l[0] != 0 {
                drain(s, l[0] as usize)?;
            }
            Ok(())
        }
        _ => Err(invalid("socks connect network error")),
    }
}

fn drain(s: &mut TcpStream, n: usize) -> io::Result<()> {
    let mut buf = [0u8; 18];
    s.read_exact(&mut buf[..n])
}

fn http_connect(s: &mut TcpStream, host: &str, port: u16, p: &ChainProxy) -> io::Result<()> {
    // An IPv6 literal is bracketed in the CONNECT line and Host header.
    let bracketed = if host.contains(':') {
        format!("[{host}]")
    } else {
        host.to_string()
    };
    // `Proxy-Authorization: Basic <auth>` — always emitted; `auth` is
    // base64("user:pass") or the empty string when `hasAuth` is off.
    let basic = if p.has_auth() {
        base64::encode(format!("{}:{}", p.user, p.password))
    } else {
        String::new()
    };
    let req = format!(
        "CONNECT {bracketed}:{port} HTTP/1.1\r\nHost: {bracketed}:{port}\r\nUser-Agent: curl/7.51.0\r\nProxy-Authorization: Basic {basic}\r\nProxy-Connection: Keep-Alive\r\n\r\n"
    );
    s.write_all(req.as_bytes())?;
    // The response is consumed with `readDataWithTimeout:-1.0 tag:-1` —
    // any first chunk, status unparsed, then `maybeStartTLS`.
    let mut buf = [0u8; 2048];
    s.read(&mut buf)?;
    Ok(())
}

/// `buildAuthWithUser:password:`'s HTTP half — `base64("user:pass")`.
/// Shared with the proxy-share credential token (`reloadSettings`).
pub(crate) mod base64 {
    const TBL: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    pub fn encode(s: String) -> String {
        let b = s.as_bytes();
        let mut out = String::with_capacity(b.len().div_ceil(3) * 4);
        for chunk in b.chunks(3) {
            let (a, b0, c) = (
                chunk[0] as u32,
                *chunk.get(1).unwrap_or(&0) as u32,
                *chunk.get(2).unwrap_or(&0) as u32,
            );
            let n = (a << 16) | (b0 << 8) | c;
            out.push(TBL[(n >> 18) as usize & 63] as char);
            out.push(TBL[(n >> 12) as usize & 63] as char);
            out.push(if chunk.len() > 1 {
                TBL[(n >> 6) as usize & 63] as char
            } else {
                '='
            });
            out.push(if chunk.len() > 2 {
                TBL[n as usize & 63] as char
            } else {
                '='
            });
        }
        out
    }

    /// `initWithBase64EncodedString:options:0` — strict alphabet; `=` or
    /// any non-alphabet byte ends the input (`NSData` returns whatever
    /// decoded so far, which is nil for a bad first quad).
    pub fn decode(s: &str) -> Result<Vec<u8>, String> {
        fn val(c: u8) -> Option<u32> {
            match c {
                b'A'..=b'Z' => Some((c - b'A') as u32),
                b'a'..=b'z' => Some((c - b'a' + 26) as u32),
                b'0'..=b'9' => Some((c - b'0' + 52) as u32),
                b'+' => Some(62),
                b'/' => Some(63),
                _ => None,
            }
        }
        let mut out = Vec::with_capacity(s.len() / 4 * 3);
        let mut quad = [0u32; 4];
        let mut n = 0usize;
        for &c in s.as_bytes() {
            match val(c) {
                Some(v) => {
                    quad[n] = v;
                    n += 1;
                    if n == 4 {
                        let w = (quad[0] << 18) | (quad[1] << 12) | (quad[2] << 6) | quad[3];
                        out.extend_from_slice(&w.to_be_bytes()[1..]);
                        n = 0;
                    }
                }
                None => break,
            }
        }
        match n {
            0 => {}
            2 => out.push((((quad[0] << 18) | (quad[1] << 12)) >> 16) as u8),
            3 => {
                let w = (quad[0] << 18) | (quad[1] << 12) | (quad[2] << 6);
                out.extend_from_slice(&w.to_be_bytes()[1..3]);
            }
            _ => return Err(format!("bad base64 length ({})", s.len())),
        }
        Ok(out)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::TcpListener;
    use std::sync::Mutex;
    use std::thread;

    /// `SHARED` is process-global: every test takes the lock for the whole
    /// install → dial → join cycle so parallel cases cannot re-arm the
    /// upstream mid-handshake. The guard also disarms on drop — a test
    /// worker thread is reused for later cases, and a leftover armed
    /// `LOCAL` would reroute their dials into a dead listener.
    static SERIAL: Mutex<()> = Mutex::new(());

    struct Serial(std::sync::MutexGuard<'static, ()>);

    impl Drop for Serial {
        fn drop(&mut self) {
            install(false, String::new(), 0, true, String::new(), String::new());
        }
    }

    fn serial() -> Serial {
        Serial(SERIAL.lock().unwrap_or_else(|e| e.into_inner()))
    }

    /// A scripted upstream: assert `want`, reply `reply`, done. Only fits a
    /// single write→read exchange — multi-phase protocols interleave the
    /// replies inline like `socks5_auth_round_trip` does.
    fn upstream(want: &[u8], reply: &[u8]) -> (u16, thread::JoinHandle<Vec<u8>>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let want = want.to_vec();
        let reply = reply.to_vec();
        let h = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut got = vec![0u8; want.len()];
            s.read_exact(&mut got).unwrap();
            assert_eq!(got, want);
            s.write_all(&reply).unwrap();
            got
        });
        (port, h)
    }

    /// A no-auth SOCKS5 upstream: greeting reply first, then the connect
    /// reply — `upstream()` would deadlock reading the whole transcript
    /// before answering.
    fn socks5_server(connect_want: &[u8], connect_reply: &[u8]) -> (u16, thread::JoinHandle<()>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let want = connect_want.to_vec();
        let reply = connect_reply.to_vec();
        let h = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut g = [0u8; 3];
            s.read_exact(&mut g).unwrap();
            assert_eq!(g, [5, 1, 0]);
            s.write_all(&[5, 0]).unwrap();
            let mut c = vec![0u8; want.len()];
            s.read_exact(&mut c).unwrap();
            assert_eq!(c, want);
            s.write_all(&reply).unwrap();
        });
        (port, h)
    }

    fn install_proxy(port: u16, socks5: bool, user: &str, pass: &str) {
        install(
            true,
            "127.0.0.1".into(),
            port,
            socks5,
            user.into(),
            pass.into(),
        );
    }

    #[test]
    fn disabled_and_blank_address_disarm() {
        let _serial = serial();
        install(
            false,
            "127.0.0.1".into(),
            8080,
            true,
            "u".into(),
            "p".into(),
        );
        assert!(current().is_none());
        install(
            true,
            String::new(),
            8080,
            true,
            String::new(),
            String::new(),
        );
        assert!(current().is_none());
        install(true, "h".into(), 0, true, String::new(), String::new());
        assert!(current().is_none());
    }

    #[test]
    fn socks5_no_auth_connects_by_domain() {
        let _serial = serial();
        let (port, h) = socks5_server(
            b"\x05\x01\x00\x03\x0bexample.com\x00\x50",
            b"\x05\x00\x00\x01\x7f\x00\x00\x01\x04\x38",
        );
        install_proxy(port, true, "", "");
        connect_addr("example.com", 80).unwrap();
        h.join().unwrap();
    }

    #[test]
    fn socks5_auth_round_trip() {
        let _serial = serial();
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let h = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut g = [0u8; 3];
            s.read_exact(&mut g).unwrap();
            assert_eq!(g, [5, 1, 2]);
            s.write_all(&[5, 2]).unwrap();
            let mut a = [0u8; 3 + 1 + 1];
            s.read_exact(&mut a).unwrap();
            assert_eq!(&a, b"\x01\x01u\x01p");
            s.write_all(&[1, 0]).unwrap();
            let mut c = [0u8; 4];
            s.read_exact(&mut c).unwrap();
            assert_eq!(c, [5, 1, 0, 1]);
            let mut tail = [0u8; 6];
            s.read_exact(&mut tail).unwrap();
            assert_eq!(&tail[..4], &[9, 9, 9, 9]);
            assert_eq!(&tail[4..], &80u16.to_be_bytes());
            s.write_all(&[5, 0, 0, 4]).unwrap();
            s.write_all(&[0u8; 18]).unwrap();
        });
        install_proxy(port, true, "u", "p");
        connect_addr("9.9.9.9", 80).unwrap();
        h.join().unwrap();
    }

    #[test]
    fn socks5_hello_rejected() {
        let _serial = serial();
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let h = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut g = [0u8; 3];
            s.read_exact(&mut g).unwrap();
            assert_eq!(g, [5, 1, 0]);
            s.write_all(&[5, 0xFF]).unwrap();
        });
        install_proxy(port, true, "", "");
        let e = connect_addr("example.com", 80).unwrap_err();
        assert_eq!(e.to_string(), "socks hello failed");
        h.join().unwrap();
    }

    #[test]
    fn socks5_domain_bound_leaves_the_port() {
        let _serial = serial();
        // atyp-3 reply: the binary reads the len byte + the name and
        // leaves the two port bytes — they surface in the next read.
        let (port, h) = socks5_server(
            b"\x05\x01\x00\x03\x0bexample.com\x00\x50",
            b"\x05\x00\x00\x03\x03www\x30\x39",
        );
        install_proxy(port, true, "", "");
        let mut s = connect_addr("example.com", 80).unwrap();
        h.join().unwrap();
        let mut first = [0u8; 2];
        s.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        s.read_exact(&mut first).unwrap();
        assert_eq!(&first, b"09"); // the stranded bound-port bytes
    }

    #[test]
    fn http_connect_writes_the_exact_request() {
        let _serial = serial();
        let (port, h) = upstream(
            b"CONNECT example.com:80 HTTP/1.1\r\nHost: example.com:80\r\nUser-Agent: curl/7.51.0\r\nProxy-Authorization: Basic \r\nProxy-Connection: Keep-Alive\r\n\r\n",
            b"HTTP/1.1 407 Proxy Auth Required\r\n\r\n",
        );
        install_proxy(port, false, "", "");
        // A 407 still "connects" — the binary never parses the status.
        connect_addr("example.com", 80).unwrap();
        h.join().unwrap();
    }

    #[test]
    fn http_connect_auth_and_v6_brackets() {
        let _serial = serial();
        let (port, h) = upstream(
            b"CONNECT [::1]:443 HTTP/1.1\r\nHost: [::1]:443\r\nUser-Agent: curl/7.51.0\r\nProxy-Authorization: Basic dTpw\r\nProxy-Connection: Keep-Alive\r\n\r\n",
            b"HTTP/1.1 200 OK\r\n\r\n",
        );
        install_proxy(port, false, "u", "p");
        connect_addr("::1", 443).unwrap();
        h.join().unwrap();
    }

    #[test]
    fn no_upstream_is_a_plain_connect() {
        let _serial = serial();
        install(false, String::new(), 0, true, String::new(), String::new());
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let t = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 1];
            s.read_exact(&mut b).unwrap();
        });
        let mut s = connect_addr("127.0.0.1", port).unwrap();
        s.write_all(b"x").unwrap();
        t.join().unwrap();
    }

    #[test]
    fn mux_and_l3_socket_kinds_bypass() {
        let _serial = serial();
        // `type != 2` / `type <= 1` gates: a mux or L3 server keeps the
        // plain connect even when the upstream is armed — the target's
        // own listener sees the SYN, not the chain proxy.
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let t = thread::spawn(move || {
            for _ in 0..2 {
                let (mut s, _) = l.accept().unwrap();
                let mut b = [0u8; 1];
                s.read_exact(&mut b).unwrap();
            }
        });
        install(
            true,
            "192.0.2.1".into(),
            1,
            true,
            String::new(),
            String::new(),
        );
        let mut srv = crate::backend::Server::default();
        srv.host = "127.0.0.1".into();
        srv.port = port;
        for (kind, mux) in [("Trojan", true), ("WireGuard", false)] {
            srv.kind = kind.into();
            srv.mux = mux;
            assert_ne!(srv.socket_kind(false), crate::backend::SocketKind::Plain);
            let mut s = connect_server(&srv).unwrap();
            s.write_all(b"x").unwrap();
        }
        t.join().unwrap();
    }

    /// `setFastOpenEnabled:` on the dial socket — a `tfo=1` node connects
    /// through the ConnectEx+TCP_FASTOPEN path (or its plain fallback) and
    /// still moves bytes. Loopback can't prove the SYN carried the
    /// request, but the armed path must be a working connect.
    #[test]
    fn tfo_node_connects_through_the_fastopen_path() {
        let _serial = serial();
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let t = thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut b = [0u8; 3];
            s.read_exact(&mut b).unwrap();
            s.write_all(b"ack").unwrap();
        });
        let mut srv = crate::backend::Server::default();
        srv.kind = "Trojan".into();
        srv.host = "127.0.0.1".into();
        srv.port = port;
        srv.tfo = 1;
        // `supportsTFO`'s first arm — `tfo` counts only on `plugin=none`.
        srv.plugin = "none".into();
        assert!(srv.supports_tfo());
        let mut s = connect_server(&srv).unwrap();
        s.write_all(b"syn").unwrap();
        let mut r = [0u8; 3];
        s.read_exact(&mut r).unwrap();
        assert_eq!(&r, b"ack");
        t.join().unwrap();
    }

    /// `connectWithAddress4:address6:` — a dead v4 primary does not sink
    /// the dial; the v6 alternate fires after `alternateAddressDelay` and
    /// wins the race.
    #[test]
    fn v6_alternate_wins_when_v4_refuses() {
        let l6 = match TcpListener::bind("[::1]:0") {
            Ok(l) => l,
            Err(_) => return, // no v6 loopback on this host
        };
        let p6 = l6.local_addr().unwrap().port();
        let t = thread::spawn(move || {
            let (mut s, _) = l6.accept().unwrap();
            let mut b = [0u8; 3];
            s.read_exact(&mut b).unwrap();
            s.write_all(b"v6!").unwrap();
        });
        // 127.0.0.1:9 — the discard port refuses fast on Windows.
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let mut s = race_families(
            "127.0.0.1:9".parse().unwrap(),
            format!("[::1]:{p6}").parse().unwrap(),
            false,
            deadline,
        )
        .unwrap();
        s.write_all(b"alt").unwrap();
        let mut r = [0u8; 3];
        s.read_exact(&mut r).unwrap();
        assert_eq!(&r, b"v6!");
        t.join().unwrap();
    }

    /// The alternate's dispatch block re-checks state: a primary that
    /// connected inside the 300 ms window means the alternate socket
    /// never fires — no wasted SYN to the v6 listener.
    #[test]
    fn a_finished_primary_suppresses_the_alternate() {
        let l4 = TcpListener::bind("127.0.0.1:0").unwrap();
        let l6 = match TcpListener::bind("[::1]:0") {
            Ok(l) => l,
            Err(_) => return,
        };
        let p4 = l4.local_addr().unwrap().port();
        let p6 = l6.local_addr().unwrap().port();
        l6.set_nonblocking(true).unwrap();
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let mut s = race_families(
            format!("127.0.0.1:{p4}").parse().unwrap(),
            format!("[::1]:{p6}").parse().unwrap(),
            false,
            deadline,
        )
        .unwrap();
        let (mut a4, _) = l4.accept().unwrap();
        s.write_all(b"pri").unwrap();
        let mut b = [0u8; 3];
        a4.read_exact(&mut b).unwrap();
        assert_eq!(&b, b"pri");
        // Past the stagger the v6 listener must still be untouched.
        std::thread::sleep(std::time::Duration::from_millis(450));
        assert!(l6.accept().is_err(), "alternate fired after primary won");
    }

    /// `withTimeout:5.0` — an expired connect deadline fails fast with
    /// `TimedOut` instead of issuing a syscall that could outlive it.
    #[test]
    fn an_expired_deadline_times_out_without_dialing() {
        let past = std::time::Instant::now() - std::time::Duration::from_secs(1);
        let e = connect_one("127.0.0.1:9".parse().unwrap(), false, past).unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::TimedOut);
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let e = connect_one(format!("127.0.0.1:{port}").parse().unwrap(), false, past).unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::TimedOut, "even a live listener");
    }
}
