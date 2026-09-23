//! U2: the Trojan backend's request framing (§2.7's registry entry).
//!
//! Trojan authenticates with a hash of the password rather than a cipher. The
//! request is
//!
//! ```text
//! hex(SHA-224(password)) CRLF cmd ATYP addr CRLF payload
//! ```
//!
//! with `cmd = 0x01` for CONNECT and an ATYP address identical to SOCKS5's, so
//! F1's `encode_addr` is reused verbatim rather than reimplemented.
//!
//! What is here is the framing. A real node speaks it inside TLS, and the TLS
//! wrap is not wired yet - the handover records that gap rather than implying
//! the backend works against a live server.

use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::socks::encode_addr;
use crate::tls;
use sha2::{Digest, Sha224};
use std::io::{self, Write};
use std::sync::Arc;
use std::time::Duration;

/// CONNECT, the only command implemented here. `0x03` is UDP ASSOCIATE.
pub const CMD_CONNECT: u8 = 0x01;

/// The credential a Trojan request carries: the lowercase hex SHA-224 of the
/// password, 56 characters.
pub fn password_hash(password: &str) -> String {
    let digest = Sha224::digest(password.as_bytes());
    let mut out = String::with_capacity(56);
    for byte in digest {
        out.push_str(&format!("{byte:02x}"));
    }
    out
}

/// The request head: hash, CRLF, command, address, CRLF. Whatever payload
/// follows rides after the second CRLF, on the same stream.
pub fn request_head(password: &str, cmd: u8, target: &str) -> Result<Vec<u8>, String> {
    let addr = encode_addr(target)?;
    let mut out = Vec::with_capacity(56 + 2 + 1 + addr.len() + 2);
    out.extend_from_slice(password_hash(password).as_bytes());
    out.extend_from_slice(b"\r\n");
    out.push(cmd);
    out.extend_from_slice(&addr);
    out.extend_from_slice(b"\r\n");
    Ok(out)
}

struct Trojan {
    host: String,
    port: u16,
    password: String,
    /// The hop this node is reached through, when the configuration names one.
    front: Option<super::front::Front>,
    /// When set, the request is spoken inside TLS, which is what a real node
    /// expects. The anchor is pinned rather than taken from a bundled root
    /// store, so a self-signed node can be used deliberately.
    tls: Option<(String, String)>,
    /// The ECH config list to ask with, when the node has one. Kept as the config wrote it (base64,
    /// as a DNS record carries it) and handed to the TLS layer at dial time.
    ech: String,
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Trojan needs a host and a port".into());
    }
    if srv.password.is_empty() {
        return Err("Trojan needs a password: the request is authenticated by its hash".into());
    }
    let tls = if srv.tls {
        if srv.cert.is_empty() {
            return Err(
                "Trojan over TLS needs a pinned certificate (cert= or \"cert\"); public roots \
                 are not bundled yet"
                    .into(),
            );
        }
        let sni = if srv.sni.is_empty() {
            srv.host.clone()
        } else {
            srv.sni.clone()
        };
        Some((sni, srv.cert.clone()))
    } else {
        None
    };
    // An ECH list is parsed here, not at dial time, and it needs a TLS handshake to apply to: a node
    // that carries one without `tls` is a config that cannot mean what it says.
    if !srv.ech.is_empty() {
        if tls.is_none() {
            return Err("ech needs tls= (ECH rides inside the TLS handshake)".into());
        }
        crate::tls::ech_config(&srv.ech).map_err(|e| format!("Trojan ech: {e}"))?;
    }
    Ok(Box::new(Trojan {
        host: srv.host.clone(),
        port: srv.port,
        password: srv.password.clone(),
        front: srv.front.clone(),
        tls,
        ech: srv.ech.clone(),
    }))
}

impl Backend for Trojan {
    fn name(&self) -> &str {
        "Trojan"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        let head = request_head(&self.password, CMD_CONNECT, target)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let stream =
            crate::backend::connect_to_node(self.front.as_ref(), &self.host, self.port, timeout)?;
        stream.set_nodelay(true).ok();
        // Both timeouts are set before the handshake: a node that accepts and then says nothing must fail
        // here rather than hold the caller until the operating system gives up. `complete_io` reads and
        // writes, so a read timeout is what bounds it.
        stream.set_read_timeout(Some(timeout)).ok();
        stream.set_write_timeout(Some(timeout)).ok();

        // The head goes first, and the relay's first write of payload follows it
        // on the same stream, which is exactly the wire layout. Over TLS the
        // handshake is completed during dial, so the poll loop only ever sees a
        // session that is ready to carry records.
        let mut out: Box<dyn Stream> = match &self.tls {
            Some((sni, cert)) => {
                let roots = Arc::new(tls::pinned_roots(cert)?);
                if self.ech.is_empty() {
                    Box::new(tls::connect(stream, sni, roots)?)
                } else {
                    // The `sni` here is the **inner** name - the node - and the outer one comes from the
                    // config list's own `public_name`, which is what the middlebox sees.
                    Box::new(tls::connect_ech(stream, sni, roots, &[], &self.ech)?)
                }
            }
            None => Box::new(TcpStreamBox(stream)),
        };
        out.write_all(&head)?;
        out.flush()?;
        Ok(out)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn node(host: &str, port: u16) -> Server {
        Server {
            name: String::new(),
            kind: "Trojan".into(),
            host: host.into(),
            port,
            user: String::new(),
            password: "shadowcore-trojan".into(),
            proto: String::new(),
            v6_mode: String::new(),
            method: String::new(),
            forward: false,
            tls: false,
            sni: String::new(),
            cert: String::new(),
            obfs: String::new(),
            obfs_host: String::new(),
            path: String::new(),
            ech: String::new(),
            front: None,
            uot: 0,
            encryption: String::new(),
            udp: 0,
            script: String::new(),
            mux: false,
            kcp: false,
            single_mux: false,
            keepalive: String::new(),
            datashard: 0,
            parityshard: 0,
            kcp_tune: crate::mkcp_conn::Tune::default(),
        }
    }

    /// The hash is the whole credential, so it is pinned to a value an
    /// independent implementation produced: `printf %s <pw> | openssl dgst
    /// -sha224`.
    #[test]
    fn the_password_hash_matches_openssl() {
        assert_eq!(
            password_hash("shadowcore-trojan"),
            "bb92a459ffca02fe28d7506778b5c8cd64a25fccc28e1873020c5e94"
        );
        assert_eq!(
            password_hash("password"),
            "d63dc919e201d7bc4c825630d2cf25fdc93d4b2f0d46706d29038d01"
        );
        assert_eq!(password_hash("x").len(), 56, "SHA-224 hex is 56 characters");
        assert_ne!(password_hash("a"), password_hash("b"));
    }

    #[test]
    fn the_request_head_layout_is_the_wire_format() {
        let head = request_head("pw", CMD_CONNECT, "example.com:443").unwrap();
        // Asserted on the bytes, not on a lossy string: the port's 0xbb is not
        // valid UTF-8, and lossy conversion would silently shift every offset.
        assert_eq!(
            std::str::from_utf8(&head[..56]).unwrap(),
            password_hash("pw")
        );
        assert_eq!(&head[56..58], b"\r\n");
        assert_eq!(head[58], CMD_CONNECT);
        // ATYP 3 (domain), length, name, port, then the closing CRLF.
        assert_eq!(head[59], 3);
        assert_eq!(head[60], "example.com".len() as u8);
        assert_eq!(&head[61..72], b"example.com");
        assert_eq!(&head[72..74], &[0x01, 0xbb]); // 443
        assert_eq!(&head[74..], b"\r\n");
    }

    #[test]
    fn an_ipv4_target_uses_atyp_one() {
        let head = request_head("pw", CMD_CONNECT, "1.2.3.4:80").unwrap();
        let addr = &head[56 + 2 + 1..];
        assert_eq!(addr[0], 1);
        assert_eq!(&addr[1..5], &[1, 2, 3, 4]);
        assert_eq!(&addr[5..7], &[0, 80]);
        assert_eq!(&addr[7..], b"\r\n");
    }

    /// The U2 gate for the framing: the request this backend builds, against a
    /// node written in Go that checks the credential and the command. Run by
    /// scripts/interop.sh.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_backend_reaches_the_go_server() {
        use std::io::Read;

        let addr = std::env::var("SHADOWCORE_TROJAN_INTEROP")
            .expect("set SHADOWCORE_TROJAN_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let backend = new(&node(host, port.parse().expect("port"))).expect("backend");

        let mut conn = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-TROJAN-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner");
        assert_eq!(&banner, BANNER, "the node did not accept the request head");

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo");
        assert_eq!(&echo, b"ping", "the payload after the head did not arrive");
    }

    /// Trojan as a real node speaks it: inside TLS, with the node's
    /// certificate pinned. The Go node mints a self-signed certificate and
    /// writes its DER out, so this pins exactly what the server presents.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn trojan_over_tls_reaches_the_go_server() {
        use std::io::Read;

        let addr = std::env::var("SHADOWCORE_TROJAN_TLS_INTEROP")
            .expect("set SHADOWCORE_TROJAN_TLS_INTEROP=host:port (scripts/interop.sh does)");
        let cert = std::env::var("SHADOWCORE_TROJAN_TLS_CERT").expect("cert path");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.tls = true;
        s.cert = cert;
        s.sni = "shadowcore.test".into();
        let backend = new(&s).expect("backend");

        let mut conn = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("TLS dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-TROJAN-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner over TLS");
        assert_eq!(&banner, BANNER);

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo over TLS");
        assert_eq!(&echo, b"ping");
    }

    #[test]
    fn the_backend_refuses_an_incomplete_node() {
        assert!(new(&node("127.0.0.1", 443)).is_ok());
        assert!(new(&node("", 443)).is_err());
        assert!(new(&node("127.0.0.1", 0)).is_err());
        // Without a password there is no credential to present.
        let mut s = node("127.0.0.1", 443);
        s.password = String::new();
        assert!(new(&s).err().expect("refused").contains("password"));
    }

    /// TLS without a pinned anchor is refused rather than silently downgraded
    /// to a default trust store, which would be a different security promise
    /// than the config asked for.
    #[test]
    fn tls_without_an_anchor_is_refused() {
        let mut s = node("127.0.0.1", 443);
        s.tls = true;
        let e = new(&s).err().expect("refused");
        assert!(e.contains("pinned certificate"), "got: {e}");

        // With an anchor it builds, and the anchor is checked when dialling.
        s.cert = "/nonexistent/node.der".into();
        assert!(new(&s).is_ok());
    }

    /// An ECH list is a TLS property: it has to parse where the **config** is read, and it needs a TLS
    /// handshake to ride inside. Both are config errors rather than dial-time surprises, which is what
    /// keeps a node that asked for ECH off a plain connection.
    #[test]
    fn an_ech_list_is_checked_where_the_config_is_read() {
        let list = crate::tls::ech_config_list("front.example");

        let mut s = node("127.0.0.1", 443);
        s.tls = true;
        s.cert = "/nonexistent/node.der".into();
        s.ech = list.clone();
        assert!(new(&s).is_ok(), "a list plus an anchor builds");

        // A list that is not one is refused here, not dropped quietly at dial time.
        s.ech = "not base64!".into();
        let e = new(&s).err().expect("refused");
        assert!(e.contains("ech"), "got: {e}");

        // And ECH without TLS has nowhere to ride, which is the same class of config mistake.
        let mut plain = node("127.0.0.1", 443);
        plain.ech = list;
        let e = new(&plain).err().expect("refused");
        assert!(e.contains("tls="), "got: {e}");
    }
}
