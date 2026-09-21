//! The front proxy: the hop a node is reached *through* (§2.9's chain, `DLWChainBackend`).
//!
//! The engine's chain is not another wire format. `-[DLWChainSocket writeChainConnectData]` writes an
//! ordinary **SOCKS5 CONNECT** (RFC 1928: `05 01 00` then ATYP, address, and a big-endian port), and
//! `writeChainAuthData` writes **RFC 1929** (`01 ulen user plen pass`) when the proxy wants a name and
//! a password; a proxy that speaks HTTP instead gets `base64("user:pass")`. Both are in
//! `analysis/FORMATS_RECOVERED.md` §6, with the addresses. Multi-hop is this hop nested: each node's
//! stream is a connection made through the hop before it, up to the engine's depth cap.
//!
//! So there is nothing new to implement at the stream level - the SOCKS5 half of this is the code
//! `socks5.rs` already had for using a SOCKS node as a backend, and this module reuses its encoders
//! and readers rather than a second copy of them. What is new is the HTTP CONNECT half, and the fact
//! that both are asked for *the node's address* rather than for the origin's: that is what makes the
//! node reachable, and then the node's own protocol runs over the socket returned here.

use super::socks5::{
    auth_request, connect_request, greeting, read_auth_status, read_method, read_reply,
    METHOD_NONE, METHOD_NO_AUTH, METHOD_USER_PASS,
};
use crate::io_util::TcpStreamBox;
use std::io::{self, Read, Write};
use std::time::Duration;

/// Which handshake the front proxy speaks. The engine's `ChainProxy.Type` names the same two.
#[derive(Clone, Copy, Debug, PartialEq, Eq, serde::Serialize, serde::Deserialize)]
#[serde(rename_all = "lowercase")]
pub enum Kind {
    Socks5,
    Http,
}

impl Kind {
    /// The keyword the config uses, which is also how a refusal names it.
    pub fn parse(value: &str) -> Result<Kind, String> {
        match value.trim().to_ascii_lowercase().as_str() {
            "socks5" | "socks" => Ok(Kind::Socks5),
            "http" | "https" => Ok(Kind::Http),
            other => Err(format!(
                "unknown proxy type {other:?}: expected socks5 or http"
            )),
        }
    }

    pub fn name(self) -> &'static str {
        match self {
            Kind::Socks5 => "socks5",
            Kind::Http => "http",
        }
    }
}

/// A proxy to reach nodes through.
#[derive(Clone, Debug, PartialEq, Eq, serde::Serialize, serde::Deserialize)]
pub struct Front {
    pub kind: Kind,
    pub host: String,
    pub port: u16,
    /// The credentials, when the proxy wants them. `None` is not "empty": SOCKS5 offers only no-auth
    /// then, and HTTP sends no `Proxy-Authorization` at all.
    #[serde(default)]
    pub user: Option<String>,
    #[serde(default)]
    pub password: String,
}

impl Front {
    /// The address of the proxy itself, which is what actually gets dialled.
    pub fn at(&self) -> String {
        format!("{}:{}", self.host, self.port)
    }

    /// Open a connection to `host:port`, made *through* this proxy.
    ///
    /// The timeout bounds both the dial and the handshake: a proxy that accepts and then says nothing
    /// must fail here rather than pin the flow for as long as the operating system's patience lasts.
    /// What is handed back is the shape a direct connection has - a blocking socket with a long read
    /// allowance and no write allowance - because that is what the backends above expect.
    pub fn dial(&self, host: &str, port: u16, timeout: Duration) -> io::Result<TcpStreamBox> {
        let at = format!("{host}:{port}");
        let tcp = crate::backend::connect_within(&self.at(), timeout)?;
        tcp.set_nodelay(true).ok();
        tcp.set_read_timeout(Some(timeout)).ok();
        tcp.set_write_timeout(Some(timeout)).ok();
        let mut stream = TcpStreamBox(tcp);

        match self.kind {
            Kind::Socks5 => self.socks5(&mut stream, &at, timeout)?,
            Kind::Http => self.http(&mut stream, &at)?,
        }

        stream
            .0
            .set_read_timeout(Some(Duration::from_secs(300)))
            .map_err(|e| io::Error::other(e.to_string()))?;
        stream.0.set_write_timeout(None).ok();
        Ok(stream)
    }

    /// RFC 1928 + RFC 1929, byte for byte what the engine's chain socket writes.
    fn socks5(&self, stream: &mut TcpStreamBox, at: &str, timeout: Duration) -> io::Result<()> {
        stream.write_all(&greeting(self.user.is_some()))?;
        stream.flush()?;
        match read_method(stream, timeout)? {
            METHOD_NO_AUTH => {}
            METHOD_USER_PASS => {
                let user = self.user.as_deref().ok_or_else(|| {
                    invalid(
                        "the proxy wants a user name and password, and the config has none".into(),
                    )
                })?;
                let request = auth_request(user, &self.password).map_err(invalid)?;
                stream.write_all(&request)?;
                stream.flush()?;
                read_auth_status(stream, timeout)?;
            }
            METHOD_NONE => {
                return Err(invalid(
                    "the proxy accepted none of the methods offered".to_string(),
                ))
            }
            other => {
                return Err(invalid(format!(
                    "the proxy chose method {other:#04x}, which was not offered"
                )))
            }
        }
        let request = connect_request(at).map_err(invalid)?;
        stream.write_all(&request)?;
        stream.flush()?;
        read_reply(stream, timeout)
    }

    /// HTTP CONNECT (RFC 9110 §9.3.6): `CONNECT host:port HTTP/1.1`, with `Basic` credentials when
    /// there are any, and a `2xx` means the tunnel is open. The proxy's answer is read to the end of
    /// its headers and nothing further is taken from the socket - what follows is the node's.
    fn http(&self, stream: &mut TcpStreamBox, at: &str) -> io::Result<()> {
        let mut request = format!("CONNECT {at} HTTP/1.1\r\nHost: {at}\r\n");
        if let Some(user) = self.user.as_deref() {
            let pair = format!("{user}:{}", self.password);
            request.push_str(&format!(
                "Proxy-Authorization: Basic {}\r\n",
                base64(pair.as_bytes())
            ));
        }
        request.push_str("\r\n");
        stream.write_all(request.as_bytes())?;
        stream.flush()?;

        // Read until the headers end. A proxy that opens a tunnel answers with headers only, so one
        // read is usually enough; the bound is there because "usually" is not "always".
        let mut seen = Vec::new();
        let mut byte = [0u8; 1];
        while !seen.ends_with(b"\r\n\r\n") {
            if seen.len() > 8192 {
                return Err(invalid(
                    "the proxy's answer has no end of headers in its first 8192 bytes".to_string(),
                ));
            }
            match stream.read(&mut byte) {
                Ok(0) => {
                    return Err(invalid(
                        "the proxy closed before it answered the CONNECT".to_string(),
                    ))
                }
                Ok(_) => seen.push(byte[0]),
                Err(e) => return Err(e),
            }
        }
        let text = String::from_utf8_lossy(&seen);
        let status = text.lines().next().unwrap_or_default().trim().to_string();
        let code = status
            .split_whitespace()
            .nth(1)
            .and_then(|c| c.parse::<u16>().ok())
            .ok_or_else(|| {
                invalid(format!(
                    "the proxy's answer does not open with a status: {status:?}"
                ))
            })?;
        if !(200..300).contains(&code) {
            return Err(invalid(format!("the proxy refused the tunnel: {status}")));
        }
        Ok(())
    }
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// base64, standard alphabet with padding - what an HTTP `Basic` credential needs.
///
/// The tree had a decoder for the ECH config list but no encoder, and a `Proxy-Authorization` header
/// is the first thing here that needs one. The test pins it against a known pair rather than against
/// itself.
pub fn base64(data: &[u8]) -> String {
    const ALPHABET: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::with_capacity(data.len().div_ceil(3) * 4);
    for chunk in data.chunks(3) {
        let b = [
            chunk[0],
            chunk.get(1).copied().unwrap_or(0),
            chunk.get(2).copied().unwrap_or(0),
        ];
        let n = ((b[0] as u32) << 16) | ((b[1] as u32) << 8) | b[2] as u32;
        out.push(ALPHABET[(n >> 18) as usize & 63] as char);
        out.push(ALPHABET[(n >> 12) as usize & 63] as char);
        out.push(if chunk.len() > 1 {
            ALPHABET[(n >> 6) as usize & 63] as char
        } else {
            '='
        });
        out.push(if chunk.len() > 2 {
            ALPHABET[n as usize & 63] as char
        } else {
            '='
        });
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::TcpListener;

    /// A SOCKS5 proxy that reads a fixed number of bytes, answers, and repeats.
    ///
    /// Fixed sizes rather than "read until quiet" because that is exactly what the protocol makes a
    /// client do: the greeting is three bytes, the method answer comes back, and only then does the
    /// request go out. A test that did not respect that would be testing its own impatience.
    fn socks5_proxy(
        steps: &'static [(usize, &'static [u8])],
    ) -> (String, std::thread::JoinHandle<Vec<u8>>) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr").to_string();
        let handle = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            let mut seen = Vec::new();
            for (size, reply) in steps {
                let mut buf = vec![0u8; *size];
                sock.read_exact(&mut buf).expect("a request in turn");
                seen.extend_from_slice(&buf);
                sock.write_all(reply).expect("the answer");
                sock.flush().expect("flush");
            }
            // Hold the socket open until the client is done reading: closing it early is how a test
            // like this turns into a race.
            std::thread::sleep(Duration::from_millis(50));
            seen
        });
        (at, handle)
    }

    /// An HTTP proxy: one request, read to the end of its headers, one answer.
    fn http_proxy(reply: &'static [u8]) -> (String, std::thread::JoinHandle<Vec<u8>>) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr").to_string();
        let handle = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            let mut seen = Vec::new();
            let mut byte = [0u8; 1];
            while !seen.ends_with(b"\r\n\r\n") {
                match sock.read(&mut byte) {
                    Ok(0) => break,
                    Ok(_) => seen.push(byte[0]),
                    Err(e) => panic!("the proxy could not read: {e}"),
                }
            }
            sock.write_all(reply).expect("the answer");
            sock.flush().expect("flush");
            std::thread::sleep(Duration::from_millis(50));
            seen
        });
        (at, handle)
    }

    fn front(at: &str, kind: Kind, user: Option<&str>) -> Front {
        let (host, port) = at.split_once(':').expect("host:port");
        Front {
            kind,
            host: host.to_string(),
            port: port.parse().expect("port"),
            user: user.map(|u| u.to_string()),
            password: "pw".to_string(),
        }
    }

    /// What a successful SOCKS5 answer to a CONNECT looks like: success, then a bound address of
    /// 0.0.0.0:0, which is what a proxy that has no address of its own to report sends.
    const BOUND: &[u8] = &[0x05, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0];

    /// The SOCKS5 hop is the bytes the engine's chain socket writes: the greeting, then the CONNECT
    /// with the *node's* address in it, which is what makes a node reachable rather than an origin.
    #[test]
    fn the_socks5_hop_asks_for_the_node_by_the_rfc_1928_form() {
        // greeting(3) -> method, then the CONNECT for node.example:8388 (VER/CMD/RSV/ATYP + length +
        // twelve bytes of name + two of port) -> bound.
        const STEPS: &[(usize, &[u8])] = &[(3, &[0x05, 0x00]), (19, BOUND)];
        let (at, handle) = socks5_proxy(STEPS);
        let stream = front(&at, Kind::Socks5, None)
            .dial("node.example", 8388, Duration::from_secs(5))
            .expect("the hop opens");
        let seen = handle.join().expect("the proxy thread");

        assert_eq!(
            &seen[..3],
            &[0x05, 0x01, 0x00],
            "greeting: one method, no auth"
        );
        assert_eq!(
            &seen[3..8],
            &[0x05, 0x01, 0x00, 0x03, 12],
            "CONNECT, a domain name of twelve bytes"
        );
        assert_eq!(&seen[8..20], b"node.example");
        assert_eq!(
            &seen[20..22],
            &8388u16.to_be_bytes(),
            "the port is big-endian"
        );
        drop(stream);
    }

    /// With credentials the greeting offers both methods, and the request is RFC 1929 - `01 ulen
    /// user plen pass` - before the CONNECT.
    #[test]
    fn the_socks5_hop_carries_credentials_when_it_is_given_them() {
        // greeting(4: two methods offered) -> the one wanted, auth(8) -> accepted, CONNECT(19).
        const STEPS: &[(usize, &[u8])] = &[(4, &[0x05, 0x02]), (8, &[0x01, 0x00]), (19, BOUND)];
        let (at, handle) = socks5_proxy(STEPS);
        let stream = front(&at, Kind::Socks5, Some("bob"))
            .dial("node.example", 8388, Duration::from_secs(5))
            .expect("the hop opens");
        let seen = handle.join().expect("the proxy thread");

        assert_eq!(
            &seen[..4],
            &[0x05, 0x02, 0x00, 0x02],
            "greeting: no-auth and user/pass, both offered"
        );
        assert_eq!(
            &seen[4..12],
            &[0x01, 3, b'b', b'o', b'b', 2, b'p', b'w'],
            "RFC 1929: version, name length and name, password length and password"
        );
        assert_eq!(&seen[12..15], &[0x05, 0x01, 0x00], "then the CONNECT");
        drop(stream);
    }

    /// HTTP CONNECT, with the `Basic` header. The base64 of `user:pw` is `dXNlcjpwdw==`, and the
    /// encoder is the first one in this tree (the ECH path only ever decoded).
    #[test]
    fn the_http_hop_writes_a_connect_with_basic_credentials() {
        let (at, handle) = http_proxy(b"HTTP/1.1 200 Connection established\r\n\r\n");
        let stream = front(&at, Kind::Http, Some("user"))
            .dial("node.example", 8443, Duration::from_secs(5))
            .expect("the hop opens");
        let seen = handle.join().expect("the proxy thread");
        let text = String::from_utf8_lossy(&seen);
        assert!(
            text.starts_with("CONNECT node.example:8443 HTTP/1.1\r\n"),
            "got: {text:?}"
        );
        assert!(
            text.contains("Proxy-Authorization: Basic dXNlcjpwdw==\r\n"),
            "`user:pw` in base64, got: {text:?}"
        );
        drop(stream);

        assert_eq!(base64(b"user:pass"), "dXNlcjpwYXNz");
        assert_eq!(base64(b"u"), "dQ==");
        assert_eq!(base64(b"uu"), "dXU=");
        assert_eq!(base64(b""), "");
    }

    /// A refusal is a refusal: the status is what says so, and it is quoted back.
    #[test]
    fn a_proxy_that_refuses_is_named_not_ignored() {
        let (at, handle) = http_proxy(b"HTTP/1.1 407 Proxy Authentication Required\r\n\r\n");
        let e = match front(&at, Kind::Http, None).dial("node.example", 443, Duration::from_secs(5))
        {
            Ok(_) => panic!("407 is not a tunnel"),
            Err(e) => e,
        };
        assert!(e.to_string().contains("407"), "got: {e}");
        let _ = handle.join();
    }

    /// A proxy that answers with a method nobody offered is a proxy to refuse, not to guess at.
    #[test]
    fn a_method_that_was_not_offered_is_refused() {
        const STEPS: &[(usize, &[u8])] = &[(3, &[0x05, 0xff])];
        let (at, handle) = socks5_proxy(STEPS);
        let e = match front(&at, Kind::Socks5, None).dial(
            "node.example",
            443,
            Duration::from_secs(5),
        ) {
            Ok(_) => panic!("no method was offered"),
            Err(e) => e,
        };
        assert!(e.to_string().contains("accepted none"), "got: {e}");
        let _ = handle.join();
    }

    #[test]
    fn the_type_keyword_is_the_one_the_config_writes() {
        assert_eq!(Kind::parse("socks5").expect("socks5"), Kind::Socks5);
        assert_eq!(Kind::parse(" SOCKS ").expect("socks"), Kind::Socks5);
        assert_eq!(Kind::parse("http").expect("http"), Kind::Http);
        let e = Kind::parse("socks4").expect_err("not a type here");
        assert!(e.contains("socks5 or http"), "got: {e}");
    }

    /// A SOCKS5 server that opens the connection it was asked for and then copies bytes both ways.
    ///
    /// It is a *forwarder*, which is what makes a chain a chain: the client speaks the next hop's
    /// protocol through it, so two of these in a row are two hops.
    fn socks5_forwarder() -> (String, std::thread::JoinHandle<()>) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr").to_string();
        let handle = std::thread::spawn(move || {
            let (mut client, _) = listener.accept().expect("accept");
            let mut head = [0u8; 3];
            client.read_exact(&mut head).expect("the greeting");
            client.write_all(&[0x05, 0x00]).expect("the method");
            let mut first = [0u8; 4];
            client.read_exact(&mut first).expect("the request head");
            let target = match first[3] {
                0x01 => {
                    let mut addr = [0u8; 6];
                    client.read_exact(&mut addr).expect("the v4 address");
                    format!(
                        "{}.{}.{}.{}:{}",
                        addr[0],
                        addr[1],
                        addr[2],
                        addr[3],
                        u16::from_be_bytes([addr[4], addr[5]])
                    )
                }
                0x03 => {
                    let mut len = [0u8; 1];
                    client.read_exact(&mut len).expect("the name length");
                    let mut rest = vec![0u8; len[0] as usize + 2];
                    client.read_exact(&mut rest).expect("the name and port");
                    let host = String::from_utf8_lossy(&rest[..len[0] as usize]).to_string();
                    let port =
                        u16::from_be_bytes([rest[len[0] as usize], rest[len[0] as usize + 1]]);
                    format!("{host}:{port}")
                }
                other => panic!("the test wrote an ATYP of {other}"),
            };
            let mut upstream =
                std::net::TcpStream::connect(&target).expect("the hop's own connection");
            client
                .write_all(&[0x05, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0])
                .expect("the reply");
            let mut back = upstream.try_clone().expect("a second handle");
            let mut down = client.try_clone().expect("a second handle the other way");
            let copier = std::thread::spawn(move || {
                let _ = std::io::copy(&mut back, &mut down);
            });
            let _ = std::io::copy(&mut client, &mut upstream);
            let _ = copier.join();
        });
        (at, handle)
    }

    /// Multi-hop, end to end: the node sits behind two hops, and the connection has to cross both.
    ///
    /// The shape is the engine's: the front is a property of the node's description, the hop asks for
    /// the *node's* address rather than the origin's, and the node's own protocol then runs inside the
    /// tunnel the hop opened. Two hops are used because one would pass even if the front were ignored.
    #[test]
    fn a_node_behind_two_hops_is_reached_through_both() {
        // The origin: four bytes in, the same four back out.
        let origin = TcpListener::bind("127.0.0.1:0").expect("bind");
        let origin_at = origin.local_addr().expect("addr").to_string();
        let origin_thread = std::thread::spawn(move || {
            let (mut sock, _) = origin.accept().expect("accept");
            let mut buf = [0u8; 4];
            sock.read_exact(&mut buf).expect("the four bytes");
            sock.write_all(&buf).expect("the echo");
        });

        // Two forwarders: the outer is the front, the inner is the node.
        let (outer, _outer_thread) = socks5_forwarder();
        let (inner, _inner_thread) = socks5_forwarder();
        let (inner_host, inner_port) = inner.split_once(':').expect("host:port");

        // Our SOCKS5 *node* is the inner hop, reached through the outer one.
        let srv = crate::backend::Server {
            kind: "SOCKS5".into(),
            host: inner_host.to_string(),
            port: inner_port.parse().expect("port"),
            front: Some(front(&outer, Kind::Socks5, None)),
            ..Default::default()
        };
        let node = crate::backend::socks5::new(&srv).expect("the node builds");
        let mut stream = node
            .dial(&origin_at, Duration::from_secs(5))
            .expect("the origin is reached through both hops");
        stream
            .write_all(b"ping")
            .expect("a write through the chain");
        stream.flush().expect("flush");
        let mut echo = [0u8; 4];
        std::io::Read::read_exact(&mut stream, &mut echo).expect("the echo comes back");
        assert_eq!(&echo, b"ping", "four bytes through two hops");
        origin_thread.join().expect("the origin thread");
    }
}
