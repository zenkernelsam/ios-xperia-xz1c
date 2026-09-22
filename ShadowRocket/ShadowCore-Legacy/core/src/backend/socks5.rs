//! U2: the SOCKS5 outbound backend (§2.7's registry entry for `Socks5`/`SSocks5`).
//!
//! The wire format is RFC 1928 with RFC 1929's credential sub-negotiation - a public standard, so
//! nothing here is inferred from the binary. What is shared is the address encoding: SOCKS5's ATYP
//! form is the same one the Shadowsocks and Trojan headers carry, so `socks::encode_addr` is reused
//! verbatim rather than written a second time.
//!
//! A dial, in order: greet with the methods on offer, read back the one the node chose, present the
//! credential if that is what it chose, send CONNECT with the destination, read the reply. The
//! reply's bound address is consumed rather than left in the stream - see `read_reply` for why that
//! is not a detail.
//!
//! Two things are deliberately not:
//!
//! - **BIND and UDP ASSOCIATE are not implemented.** Both are `CMD` values the RFC defines; a flow
//!   here is a TCP connection to a destination, which is CONNECT. There is no third door in.
//! - **`SSocks5` is not distinguished from `Socks5`.** The spec's table puts both type strings on one
//!   class (`DLWSocksBackend`) and records no difference between the two, so both build this. That
//!   is a reading of the spec and written down as one.
//!
//! `tls = true` on one of these nodes is refused rather than ignored: a node that asked for TLS and
//! silently got plain TCP would be a different security promise than the config made.

use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::socks::encode_addr;
use std::io::{self, Write};
use std::time::Duration;

/// The version byte the greeting, the request and the reply all carry.
pub const VERSION: u8 = 0x05;

/// `METHOD` values. `METHOD_NONE` is what a node replies when it will take none of the ones offered.
pub const METHOD_NO_AUTH: u8 = 0x00;
pub const METHOD_USER_PASS: u8 = 0x02;
pub const METHOD_NONE: u8 = 0xFF;

/// `CMD` values, named for the reply table: only CONNECT is ever sent.
pub const CMD_CONNECT: u8 = 0x01;

/// RFC 1929's version byte, which is 1 and not 5.
pub const AUTH_VERSION: u8 = 0x01;

/// The reply codes as the RFC names them.
pub fn reply_name(rep: u8) -> &'static str {
    match rep {
        0x00 => "succeeded",
        0x01 => "general SOCKS server failure",
        0x02 => "connection not allowed by ruleset",
        0x03 => "network unreachable",
        0x04 => "host unreachable",
        0x05 => "connection refused",
        0x06 => "TTL expired",
        0x07 => "command not supported",
        0x08 => "address type not supported",
        _ => "an unknown reply code",
    }
}

/// The greeting: version, how many methods follow, then the methods.
///
/// With a credential there are two - no-auth and user/pass, in that order - which is the pair curl
/// offers, and the reason is the same: a node that requires credentials picks user/pass off the
/// list, and a node that merely tolerates them picks no-auth, so one greeting covers both. The node
/// chooses; `METHOD_NONE` is it refusing everything on offer.
pub fn greeting(offer_auth: bool) -> Vec<u8> {
    if offer_auth {
        vec![VERSION, 2, METHOD_NO_AUTH, METHOD_USER_PASS]
    } else {
        vec![VERSION, 1, METHOD_NO_AUTH]
    }
}

/// RFC 1929's request: version, a length-prefixed name, a length-prefixed password.
///
/// Both lengths are one byte, so a value that does not fit is refused rather than truncated -
/// truncating would send a different credential silently.
pub fn auth_request(user: &str, password: &str) -> Result<Vec<u8>, String> {
    let (user, password) = (user.as_bytes(), password.as_bytes());
    if user.len() > 255 || password.len() > 255 {
        return Err("a SOCKS5 user name or password is longer than 255 bytes".into());
    }
    let mut out = Vec::with_capacity(3 + user.len() + password.len());
    out.push(AUTH_VERSION);
    out.push(user.len() as u8);
    out.extend_from_slice(user);
    out.push(password.len() as u8);
    out.extend_from_slice(password);
    Ok(out)
}

/// The CONNECT request: version, command, the reserved byte the RFC requires to be zero, then the
/// destination in SOCKS5's own address form.
pub fn connect_request(target: &str) -> Result<Vec<u8>, String> {
    let addr = encode_addr(target)?;
    let mut out = Vec::with_capacity(3 + addr.len());
    out.extend_from_slice(&[VERSION, CMD_CONNECT, 0x00]);
    out.extend_from_slice(&addr);
    Ok(out)
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// A handshake read that ran into the dial allowance is reported as silence.
///
/// A bare `WouldBlock` out of a handshake would send a reader looking for a bug in the poll loop;
/// what actually happened is that the node accepted the connection and then had nothing to say.
fn silent(timeout: Duration, e: io::Error) -> io::Error {
    if matches!(
        e.kind(),
        io::ErrorKind::WouldBlock | io::ErrorKind::TimedOut
    ) {
        io::Error::new(
            io::ErrorKind::TimedOut,
            format!("the SOCKS5 node said nothing within {timeout:?}"),
        )
    } else {
        e
    }
}

/// Read the greeting's answer: version then the chosen method.
pub(crate) fn read_method(stream: &mut dyn Stream, timeout: Duration) -> io::Result<u8> {
    let mut reply = [0u8; 2];
    stream
        .read_exact(&mut reply)
        .map_err(|e| silent(timeout, e))?;
    if reply[0] != VERSION {
        return Err(invalid(format!(
            "the node greeted with version {:#04x}, which is not SOCKS5",
            reply[0]
        )));
    }
    Ok(reply[1])
}

/// Read RFC 1929's answer: version then a status byte.
pub(crate) fn read_auth_status(stream: &mut dyn Stream, timeout: Duration) -> io::Result<()> {
    let mut reply = [0u8; 2];
    stream
        .read_exact(&mut reply)
        .map_err(|e| silent(timeout, e))?;
    if reply[0] != AUTH_VERSION {
        return Err(invalid(format!(
            "the node answered the credential with version {:#04x}",
            reply[0]
        )));
    }
    if reply[1] != 0x00 {
        return Err(invalid(
            "the node rejected the user name and password (RFC 1929 status was not success)".into(),
        ));
    }
    Ok(())
}

/// Read the reply to CONNECT, leaving the stream at the first byte of payload.
///
/// The bound address and port are read off, not skipped by hoping: they are part of the reply, and a
/// caller that stopped after the reply code would hand the relay a payload whose first bytes were
/// the node's own bound address. Their length depends on the address type, which is why the type
/// byte is what the read is driven by.
///
/// The reserved byte is not checked: the RFC reserves it, which means a client that rejected a
/// non-zero value would break against a node that used it for something.
pub(crate) fn read_reply(stream: &mut dyn Stream, timeout: Duration) -> io::Result<()> {
    let mut head = [0u8; 4];
    stream
        .read_exact(&mut head)
        .map_err(|e| silent(timeout, e))?;
    if head[0] != VERSION {
        return Err(invalid(format!(
            "the node replied with version {:#04x}, which is not SOCKS5",
            head[0]
        )));
    }
    if head[1] != 0x00 {
        return Err(invalid(format!(
            "the node refused the CONNECT: {} (reply {:#04x})",
            reply_name(head[1]),
            head[1]
        )));
    }
    let rest = match head[3] {
        0x01 => 4 + 2,
        0x04 => 16 + 2,
        0x03 => {
            let mut len = [0u8; 1];
            stream
                .read_exact(&mut len)
                .map_err(|e| silent(timeout, e))?;
            len[0] as usize + 2
        }
        other => {
            return Err(invalid(format!(
                "the node replied with address type {other:#04x}"
            )))
        }
    };
    let mut bound = vec![0u8; rest];
    stream
        .read_exact(&mut bound)
        .map_err(|e| silent(timeout, e))?;
    Ok(())
}

struct Socks5 {
    /// The type string the config used, so a refusal says `SSocks5` for an `SSocks5` node.
    kind: String,
    host: String,
    port: u16,
    /// The credential, when the config named a user. A password on its own is not one: RFC 1929
    /// carries a pair, and inventing the other half would be guessing at somebody's node.
    user: Option<String>,
    password: String,
    /// The hop this node is reached through, when the configuration names one: a SOCKS5 node behind
    /// another proxy is a chain, and the hop is what makes it reachable at all.
    front: Option<super::front::Front>,
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err(format!("{} needs a host and a port", srv.kind));
    }
    if srv.tls {
        return Err(format!(
            "{} over TLS is not implemented; drop tls= or use a backend that wraps it",
            srv.kind
        ));
    }
    let user = if srv.user.is_empty() {
        if srv.password.is_empty() {
            None
        } else {
            return Err(format!(
                "{} has a password but no user name; RFC 1929 carries both, so set user= too",
                srv.kind
            ));
        }
    } else {
        Some(srv.user.clone())
    };
    // The pair is checked here rather than at dial time, so a config that cannot work says so once.
    if let Some(user) = &user {
        auth_request(user, &srv.password).map_err(|e| format!("{}: {e}", srv.kind))?;
    }
    Ok(Box::new(Socks5 {
        kind: srv.kind.clone(),
        host: srv.host.clone(),
        port: srv.port,
        user,
        password: srv.password.clone(),
        front: srv.front.clone(),
    }))
}

impl Backend for Socks5 {
    fn name(&self) -> &str {
        &self.kind
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        let request =
            connect_request(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let tcp =
            crate::backend::connect_to_node(self.front.as_ref(), &self.host, self.port, timeout)?;
        tcp.set_nodelay(true).ok();
        // Both allowances are set before the handshake: a node that accepts and then says nothing has
        // to fail here, not pin the flow for as long as the operating system's patience lasts.
        tcp.set_read_timeout(Some(timeout)).ok();
        tcp.set_write_timeout(Some(timeout)).ok();
        let mut stream = TcpStreamBox(tcp);

        stream.write_all(&greeting(self.user.is_some()))?;
        stream.flush()?;
        let method = read_method(&mut stream, timeout)?;
        match method {
            METHOD_NO_AUTH => {}
            METHOD_USER_PASS => {
                let user = self.user.as_deref().ok_or_else(|| {
                    invalid(
                        "the node wants a user name and password, and the config has none".into(),
                    )
                })?;
                let request = auth_request(user, &self.password).map_err(invalid)?;
                stream.write_all(&request)?;
                stream.flush()?;
                read_auth_status(&mut stream, timeout)?;
            }
            METHOD_NONE => {
                return Err(invalid(format!(
                    "the node accepted none of the methods offered ({} offered {})",
                    self.kind,
                    if self.user.is_some() {
                        "no-auth and user/pass"
                    } else {
                        "no-auth, the only one there is without a user name"
                    }
                )))
            }
            other => {
                return Err(invalid(format!(
                    "the node chose method {other:#04x}, which was not offered and is not defined"
                )))
            }
        }

        stream.write_all(&request)?;
        stream.flush()?;
        read_reply(&mut stream, timeout)?;

        // The allowance bounded the handshake and it does not bound the flow: a node that took a
        // second to check a credential is not a reason to give up on a download an hour later. What
        // is left is the shape `direct` hands back - a blocking socket with a long read allowance
        // and no write allowance.
        stream
            .0
            .set_read_timeout(Some(Duration::from_secs(300)))
            .map_err(|e| io::Error::other(e.to_string()))?;
        stream.0.set_write_timeout(None).ok();
        Ok(Box::new(stream))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Read;
    use std::net::{TcpListener, TcpStream};

    fn node(host: &str, port: u16) -> Server {
        Server {
            kind: "Socks5".into(),
            host: host.into(),
            port,
            ..Server::default()
        }
    }

    fn with_credentials(host: &str, port: u16, user: &str, password: &str) -> Server {
        Server {
            user: user.into(),
            password: password.into(),
            ..node(host, port)
        }
    }

    /// A node on a port of its own, driven by `serve`, which is handed the accepted socket. The
    /// address is returned already formatted for a `Server`.
    fn listening<F>(serve: F) -> (String, std::thread::JoinHandle<()>)
    where
        F: FnOnce(TcpStream) + Send + 'static,
    {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let addr = listener.local_addr().expect("addr").to_string();
        let handle = std::thread::spawn(move || {
            let (socket, _) = listener.accept().expect("accept");
            // So a failed assertion in the client shows up as that, rather than as a test that hangs
            // waiting for a node that is waiting for the client.
            socket
                .set_read_timeout(Some(Duration::from_secs(5)))
                .expect("read timeout");
            serve(socket);
        });
        (addr, handle)
    }

    fn backend_for(addr: &str, srv: Server) -> Box<dyn Backend> {
        let port = addr.rsplit_once(':').expect("host:port").1;
        let srv = Server {
            port: port.parse().expect("port"),
            ..srv
        };
        new(&srv).expect("backend")
    }

    /// The greeting as the node sees it: version, how many methods, the methods.
    fn read_greeting(s: &mut TcpStream) -> (u8, Vec<u8>) {
        let mut head = [0u8; 2];
        s.read_exact(&mut head).expect("greeting");
        let mut methods = vec![0u8; head[1] as usize];
        s.read_exact(&mut methods).expect("methods");
        (head[0], methods)
    }

    /// The CONNECT request as the node sees it: version, command, reserved byte, address. The address
    /// starts at its own type byte, which is what a caller asserts against.
    fn read_request(s: &mut TcpStream) -> (u8, u8, u8, Vec<u8>) {
        let mut head = [0u8; 4];
        s.read_exact(&mut head).expect("request");
        let mut addr = vec![head[3]];
        let rest = match head[3] {
            1 => 4 + 2,
            4 => 16 + 2,
            3 => {
                let mut len = [0u8; 1];
                s.read_exact(&mut len).expect("name length");
                addr.push(len[0]);
                len[0] as usize + 2
            }
            other => panic!("the client sent address type {other:#04x}"),
        };
        let mut tail = vec![0u8; rest];
        s.read_exact(&mut tail).expect("address");
        addr.extend_from_slice(&tail);
        (head[0], head[1], head[2], addr)
    }

    /// A successful reply whose bound address is deliberately not the destination, so a client that
    /// left it in the stream reads it back as if it were payload.
    fn reply_bound(s: &mut TcpStream, atyp: u8, addr: &[u8], port: u16) {
        let mut out = vec![VERSION, 0x00, 0x00, atyp];
        // A name in the reply carries its length, exactly as one in a request does.
        if atyp == 0x03 {
            out.push(addr.len() as u8);
        }
        out.extend_from_slice(addr);
        out.extend_from_slice(&port.to_be_bytes());
        s.write_all(&out).expect("reply");
        s.flush().expect("flush");
    }

    #[test]
    fn the_greeting_offers_the_methods_that_are_available() {
        assert_eq!(greeting(false), vec![VERSION, 1, METHOD_NO_AUTH]);
        // Both, in this order, when there is a credential to present.
        assert_eq!(
            greeting(true),
            vec![VERSION, 2, METHOD_NO_AUTH, METHOD_USER_PASS]
        );
    }

    #[test]
    fn the_auth_request_carries_the_name_and_password() {
        assert_eq!(
            auth_request("alice", "s3cret").unwrap(),
            b"\x01\x05alice\x06s3cret".to_vec()
        );
        // Empty halves are still lengths, not omissions.
        assert_eq!(auth_request("", "").unwrap(), b"\x01\x00\x00".to_vec());
        // A length that does not fit one byte is refused, never truncated.
        let long = "x".repeat(256);
        assert!(auth_request(&long, "pw")
            .expect_err("refused")
            .contains("255"));
        assert!(auth_request("alice", &long).is_err());
        assert!(auth_request(&"x".repeat(255), "").is_ok());
    }

    #[test]
    fn the_connect_request_is_the_rfc_1928_form() {
        // A name goes in as ATYP 3: count, bytes, then the port big-endian.
        let got = connect_request("example.com:443").unwrap();
        assert_eq!(&got[..3], &[VERSION, CMD_CONNECT, 0x00]);
        assert_eq!(got[3], 3);
        assert_eq!(got[4], 11);
        assert_eq!(&got[5..16], b"example.com");
        assert_eq!(&got[16..18], &[0x01, 0xbb]);
        assert_eq!(got.len(), 18);

        // And a literal is ATYP 1, the same encoding the SS and Trojan headers use.
        let got = connect_request("1.2.3.4:80").unwrap();
        assert_eq!(&got[..4], &[VERSION, CMD_CONNECT, 0x00, 1]);
        assert_eq!(&got[4..8], &[1, 2, 3, 4]);
        assert_eq!(&got[8..10], &[0x00, 0x50]);
    }

    #[test]
    fn the_backend_refuses_what_it_cannot_do() {
        // A host and a port are the whole address.
        assert!(new(&node("127.0.0.1", 1080)).is_ok());
        assert!(new(&node("", 1080)).is_err());
        assert!(new(&node("127.0.0.1", 0)).is_err());

        // TLS is refused rather than quietly ignored.
        let mut s = node("127.0.0.1", 1080);
        s.tls = true;
        let e = new(&s).err().expect("refused");
        assert!(e.contains("TLS"), "got: {e}");

        // A password with no name is half a credential, which is a config mistake and not a node.
        let mut s = node("127.0.0.1", 1080);
        s.password = "pw".into();
        let e = new(&s).err().expect("refused");
        assert!(e.contains("user name"), "got: {e}");

        // And a credential that cannot fit in the field is refused up front.
        let e = new(&with_credentials("127.0.0.1", 1080, &"x".repeat(256), "pw"))
            .err()
            .expect("refused");
        assert!(e.contains("255"), "got: {e}");
    }

    /// The whole exchange with a node that insists on a credential, over the real bytes: the greeting,
    /// the RFC 1929 pair, the CONNECT, the reply, and then payload in both directions.
    #[test]
    fn a_node_that_wants_credentials_gets_them() {
        let (addr, server) = listening(|mut s| {
            let (version, methods) = read_greeting(&mut s);
            assert_eq!(version, VERSION);
            assert_eq!(methods, vec![METHOD_NO_AUTH, METHOD_USER_PASS]);
            // Choose user/pass, which is the branch the client is being tested on.
            s.write_all(&[VERSION, METHOD_USER_PASS]).unwrap();
            s.flush().unwrap();

            let mut head = [0u8; 2];
            s.read_exact(&mut head).unwrap();
            assert_eq!(head, [AUTH_VERSION, 5], "name length");
            let mut pair = vec![0u8; 5 + 1 + 6];
            s.read_exact(&mut pair).unwrap();
            assert_eq!(&pair, b"alice\x06s3cret", "the credential is the pair");
            s.write_all(&[AUTH_VERSION, 0x00]).unwrap();
            s.flush().unwrap();

            let (version, cmd, rsv, addr) = read_request(&mut s);
            assert_eq!((version, cmd, rsv), (VERSION, CMD_CONNECT, 0x00));
            assert_eq!(addr[0], 3);
            assert_eq!(&addr[2..13], b"example.com");
            assert_eq!(&addr[13..], &[0x01, 0xbb]);

            // A bound address that is nothing like the destination, on the fixed-length path.
            reply_bound(&mut s, 0x01, &[203, 0, 113, 9], 9);
            let mut echo = [0u8; 4];
            s.read_exact(&mut echo).unwrap();
            s.write_all(&echo).unwrap();
            s.flush().unwrap();
        });

        let backend = backend_for(
            &addr,
            with_credentials("127.0.0.1", 1080, "alice", "s3cret"),
        );
        assert_eq!(backend.name(), "Socks5");
        let mut conn = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");
        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo");
        assert_eq!(&echo, b"ping");
        server.join().expect("the node thread");
    }

    /// The reply's bound address is consumed, and this is what says so: the node's bound address is
    /// 13 bytes long (a name), so a client that left it in the stream would read it back as the first
    /// 13 bytes of "payload" and this echo would never line up.
    #[test]
    fn the_bound_address_in_the_reply_is_not_payload() {
        let (addr, server) = listening(|mut s| {
            let (version, methods) = read_greeting(&mut s);
            assert_eq!(version, VERSION);
            assert_eq!(
                methods,
                vec![METHOD_NO_AUTH],
                "no credential was configured"
            );
            s.write_all(&[VERSION, METHOD_NO_AUTH]).unwrap();
            s.flush().unwrap();

            let (_, cmd, _, _) = read_request(&mut s);
            assert_eq!(cmd, CMD_CONNECT);
            reply_bound(&mut s, 0x03, b"198.51.100.7", 8080);
            let mut echo = [0u8; 4];
            s.read_exact(&mut echo).unwrap();
            s.write_all(&echo).unwrap();
            s.flush().unwrap();
        });

        let backend = backend_for(&addr, node("127.0.0.1", 1080));
        let mut conn = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");
        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo");
        assert_eq!(&echo, b"ping", "the bound address leaked into the payload");
        server.join().expect("the node thread");
    }

    #[test]
    fn a_refusal_is_named_and_a_stranger_is_rejected() {
        // A reply code is the node's answer and reads as its meaning, not as a number.
        let (addr, server) = listening(|mut s| {
            let _ = read_greeting(&mut s);
            s.write_all(&[VERSION, METHOD_NO_AUTH]).unwrap();
            s.flush().unwrap();
            let _ = read_request(&mut s);
            s.write_all(&[VERSION, 0x05, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
                .unwrap();
            s.flush().unwrap();
        });
        let backend = backend_for(&addr, node("127.0.0.1", 1080));
        let e = backend
            .dial("example.com:443", Duration::from_secs(5))
            .err()
            .expect("refused");
        assert!(e.to_string().contains("connection refused"), "got: {e}");
        assert!(e.to_string().contains("0x05"), "the code is kept: {e}");
        server.join().expect("the node thread");

        // A server that is not SOCKS5 is named as such rather than parsed as one.
        let (addr, server) = listening(|mut s| {
            let _ = read_greeting(&mut s);
            s.write_all(&[0x04, METHOD_NO_AUTH]).unwrap();
            s.flush().unwrap();
        });
        let backend = backend_for(&addr, node("127.0.0.1", 1080));
        let e = backend
            .dial("example.com:443", Duration::from_secs(5))
            .err()
            .expect("refused");
        assert!(e.to_string().contains("version 0x04"), "got: {e}");
        server.join().expect("the node thread");
    }

    /// A node that accepts and then says nothing is caught by the dial allowance, and the window is
    /// asserted rather than the outcome alone: "failed instantly" and "failed when the allowance ran
    /// out" are the same error value, and only one of them is the fix.
    #[test]
    fn a_silent_node_is_reported_as_silence() {
        let (addr, server) = listening(|s| {
            std::thread::sleep(Duration::from_secs(10));
            drop(s);
        });
        let backend = backend_for(&addr, node("127.0.0.1", 1080));
        let started = std::time::Instant::now();
        let e = backend
            .dial("example.com:443", Duration::from_millis(300))
            .err()
            .expect("refused");
        let elapsed = started.elapsed();
        assert_eq!(e.kind(), io::ErrorKind::TimedOut, "got: {e}");
        assert!(e.to_string().contains("said nothing"), "got: {e}");
        assert!(
            elapsed >= Duration::from_millis(250),
            "it gave up in {elapsed:?}, which is before the allowance could have run out"
        );
        assert!(
            elapsed < Duration::from_secs(3),
            "it took {elapsed:?}, which is the operating system's patience rather than the allowance"
        );
        // The node thread is still asleep; it is detached here on purpose, and the accept socket
        // going away with the test is what ends it.
        drop(server);
    }

    /// The U2 gate for this backend: our client - the greeting, the credential and the request -
    /// against a SOCKS5 server written by somebody else. Run by scripts/interop.sh against Xray's
    /// `socks` inbound.
    #[test]
    #[ignore = "needs the Xray node: run scripts/interop.sh"]
    fn a_socks5_node_reaches_the_origin() {
        let addr = std::env::var("SHADOWCORE_SOCKS5_INTEROP")
            .expect("set SHADOWCORE_SOCKS5_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");

        // The account is required rather than optional here, because a credential is the half a
        // no-auth node would not exercise: Xray's inbound is given this pair, so a client that
        // skipped RFC 1929 would be refused rather than quietly served.
        let mut srv = node(host, port.parse().expect("port"));
        srv.user = std::env::var("SHADOWCORE_SOCKS5_USER").expect("set SHADOWCORE_SOCKS5_USER");
        srv.password =
            std::env::var("SHADOWCORE_SOCKS5_PASSWORD").expect("set SHADOWCORE_SOCKS5_PASSWORD");
        let backend = new(&srv).expect("backend");

        // Xray's freedom outbound dials the address carried in the CONNECT request, so the origin's
        // body arriving proves the request was read and followed, not merely accepted.
        let body = std::env::var("SHADOWCORE_INTEROP_MARK").expect("the origin's body");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("the origin to ask for");
        let mut conn = backend.dial(&target, Duration::from_secs(5)).expect("dial");
        // A name, not a literal: the request's ATYP 3 path is the one a config exercises.
        let request = format!("GET / HTTP/1.1\r\nHost: {target}\r\nConnection: close\r\n\r\n");
        conn.write_all(request.as_bytes()).expect("write");
        conn.flush().expect("flush");

        let mut response = Vec::new();
        let deadline = std::time::Instant::now() + Duration::from_secs(10);
        while std::time::Instant::now() < deadline {
            let mut chunk = [0u8; 4096];
            match conn.read(&mut chunk) {
                Ok(0) => break,
                Ok(n) => {
                    response.extend_from_slice(&chunk[..n]);
                    if response.windows(body.len()).any(|w| w == body.as_bytes()) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => continue,
                Err(e) => panic!("read: {e}"),
            }
        }
        let text = String::from_utf8_lossy(&response);
        // The status line's protocol is not asserted: the origin is `python3 -m http.server`, which
        // answers 1.0, and which one it says is not what this test is about.
        let status = text.lines().next().unwrap_or("").to_string();
        assert!(
            status.contains(" 200"),
            "the origin did not answer: {status:?}"
        );
        assert!(text.contains(&body), "the body never arrived: {text}");
    }
}
