//! U3: the DNS tunnel's policy half (§2.6 of the port spec).
//!
//! The engine's `DLWDNSTunnel` keeps five upstream pools - `systemServers`,
//! `directServers`, `assignServers`, `alterServers`, `fallbackServers` - and
//! `fallbackTransportForQuery:` chooses a transport per query. What is here is the
//! part that decides *where* a query goes and what is kept from the answer: the pool
//! order, one UDP transport, the cache, and the path where the engine answers a
//! query itself instead of asking anyone.
//!
//! The self-answering path is the one fake-IP depends on. `dummyIpRecordForName:type:`
//! builds a record for a name the engine has decided to answer locally, and
//! `writePacket:ip:ttl:domain:direct:ruleManager:` writes it out - so the pool hands
//! out an address and the answer never leaves the device.
//!
//! DoT (`DLWDotSocket`) is here: `tls://`/`dot://` upstreams - and a bare server
//! on port 853, which `isDoT` counts the same - run a TLS session carrying
//! length-prefixed messages, and `tcp://` runs the same framing in clear TCP.
//! A truncated UDP answer retries over TCP, the fallback the engine makes for
//! it. DoH, DoQ and DNSCrypt are parsed but not spoken: a query routed to one
//! is refused by name rather than sent over the wrong transport.

use crate::dns::{self, Response};
use crate::dns_server::{DnsServer, Kind};
use crate::doh;
use crate::fakeip::FakeIp;
use crate::tls;
use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::net::{IpAddr, Ipv4Addr, SocketAddr, TcpStream, ToSocketAddrs, UdpSocket};
use std::sync::Arc;
use std::time::Duration;

/// The pools the engine consults, in the order it declares them.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub enum Pool {
    /// The resolver the device was configured with.
    System,
    /// Servers resolved through the direct route, which is what keeps a proxy from
    /// having to resolve its own name.
    Direct,
    /// Servers a rule assigned to this name.
    Assign,
    /// The altered servers a rule set substituted.
    Alter,
    /// The last resort.
    Fallback,
    /// `proxy-dns-server`: resolved through the proxy. Stored, but not part of
    /// the fallback order - DNS over the proxy backend is not routed yet.
    Proxy,
}

impl Pool {
    /// The order the engine falls back through, which is the order the names are
    /// listed in: an assigned server beats an altered one, and both beat the public
    /// fallback.
    pub const ORDER: [Pool; 5] = [
        Pool::System,
        Pool::Direct,
        Pool::Assign,
        Pool::Alter,
        Pool::Fallback,
    ];
}

/// The upstream servers, by pool.
#[derive(Default)]
pub struct Upstreams {
    pools: HashMap<Pool, Vec<DnsServer>>,
}

impl Upstreams {
    pub fn new() -> Upstreams {
        Upstreams::default()
    }

    pub fn set(&mut self, pool: Pool, servers: Vec<DnsServer>) {
        self.pools.insert(pool, servers);
    }

    pub fn push(&mut self, pool: Pool, server: DnsServer) {
        self.pools.entry(pool).or_default().push(server);
    }

    /// Every server to try, in the order the engine tries them: pool by pool, and
    /// within a pool in the order it was configured.
    pub fn order(&self) -> Vec<&DnsServer> {
        let mut out = Vec::new();
        for pool in Pool::ORDER {
            if let Some(servers) = self.pools.get(&pool) {
                out.extend(servers.iter());
            }
        }
        out
    }

    pub fn is_empty(&self) -> bool {
        self.order().is_empty()
    }
}

/// One cached answer and when it stops being usable.
struct Cached {
    response: Response,
    expires: u64,
}

/// A resolver: the pools it may ask, and what it already knows.
pub struct Resolver {
    upstreams: Upstreams,
    cache: HashMap<(String, u16), Cached>,
    /// One `DLWDNSCryptSocket` per `sdns://` upstream — the certificate and
    /// session keys outlive a single exchange, so the socket is kept across
    /// queries by the address it was configured with.
    dnscrypt: HashMap<String, crate::dnscrypt::Socket>,
    timeout: Duration,
    /// The public roots a DoT server is verified against, built only when an
    /// upstream can need it: Mozilla's bundle, which travels with the binary
    /// rather than depending on each platform's store.
    roots: Option<Arc<rustls::RootCertStore>>,
}

impl Resolver {
    pub fn new(upstreams: Upstreams) -> Resolver {
        let roots = upstreams
            .order()
            .iter()
            .any(|s| s.is_dot() || s.is_doh() || s.is_doq())
            .then(|| {
                Arc::new(rustls::RootCertStore::from_iter(
                    webpki_roots::TLS_SERVER_ROOTS.iter().cloned(),
                ))
            });
        Resolver {
            upstreams,
            cache: HashMap::new(),
            dnscrypt: HashMap::new(),
            timeout: Duration::from_secs(5),
            roots,
        }
    }

    pub fn with_timeout(mut self, timeout: Duration) -> Resolver {
        self.timeout = timeout;
        self
    }

    pub fn cached(&self) -> usize {
        self.cache.len()
    }

    /// Ask for a name, from the cache when it is still good.
    ///
    /// A name is only cached as long as its shortest TTL says, because a response
    /// carrying one record that expires in five seconds and another in a day is
    /// wrong in a way the shorter one governs.
    pub fn resolve(&mut self, name: &str, qtype: u16, now: u64) -> Result<Response, String> {
        let key = (name.to_ascii_lowercase(), qtype);
        if let Some(hit) = self.cache.get(&key) {
            if hit.expires > now {
                return Ok(hit.response.clone());
            }
        }
        let servers: Vec<DnsServer> = self.upstreams.order().into_iter().cloned().collect();
        if servers.is_empty() {
            return Err("no upstream server is configured".into());
        }
        let mut last = String::new();
        for server in &servers {
            match self.ask(server, name, qtype) {
                Ok(response) => {
                    let ttl = shortest_ttl(&response);
                    self.cache.insert(
                        key,
                        Cached {
                            response: response.clone(),
                            expires: now.saturating_add(ttl as u64),
                        },
                    );
                    return Ok(response);
                }
                Err(e) => last = format!("{}:{}: {e}", server.host, server.port),
            }
        }
        Err(format!("every upstream refused: {last}"))
    }

    /// `createSocketWithServer:` reduced to the transport choice: DoT or TCP run
    /// the stream framing (TLS iff `isDoT`), UDP runs one datagram and retries a
    /// truncated answer over TCP, DoH3/DoQ share `DLWDoqSocket`, and `sdns://`
    /// lands on `DLWDNSCryptSocket`.
    fn ask(&mut self, server: &DnsServer, name: &str, qtype: u16) -> Result<Response, String> {
        let id = dns::random_id();
        let query = dns::query(id, name, qtype)?;
        let answer = if server.is_tcp() {
            self.exchange_stream(server, &query, false)
        } else if server.is_dot() {
            self.exchange_stream(server, &query, true)
        } else if server.is_doh3() || server.is_doq() {
            // `createSocketWithServer:` — isDoH3 and isDoQ both land on
            // `DLWDoqSocket`; the socket's own `0x40` flag picks the dialect.
            self.exchange_doq(server, &query)
        } else if server.is_dnscrypt() {
            // `isDNSCrypt` lands on `DLWDNSCryptSocket`.
            self.exchange_dnscrypt(server, &query)
        } else if server.is_doh() {
            self.exchange_doh(server, &query)
        } else {
            match server.kind {
                Kind::Udp => self.exchange_udp(server, &query),
                other => Err(io::Error::other(format!(
                    "dns transport {other:?} is not implemented"
                ))),
            }
        }
        .map_err(|e| e.to_string())?;
        let response = dns::parse(&answer)?;
        // A response that does not carry the question's id is not an answer to this
        // question, and taking it would be how a forged reply gets into the cache.
        if response.id != id {
            return Err(format!(
                "the reply carried id {} and the query carried {id}",
                response.id
            ));
        }
        if response.truncated && server.kind == Kind::Udp && !server.is_dot() {
            // The truncated UDP answer is retried over TCP to the same server -
            // the fallback the engine makes for it.
            let answer = self
                .exchange_stream(server, &query, false)
                .map_err(|e| e.to_string())?;
            let response = dns::parse(&answer)?;
            if response.id != id {
                return Err(format!(
                    "the TCP retry carried id {} and the query carried {id}",
                    response.id
                ));
            }
            return Ok(response);
        }
        Ok(response)
    }

    /// The address a server resolves to. `lookupHost:port:`: a literal is used
    /// as-is; a name goes through the system resolver, and the first answer is
    /// the one taken.
    fn socket_addr(&self, server: &DnsServer) -> Result<SocketAddr, String> {
        if let Ok(ip) = server.host.parse::<IpAddr>() {
            return Ok(SocketAddr::new(ip, server.port));
        }
        (server.host.as_str(), server.port)
            .to_socket_addrs()
            .map_err(|e| format!("{}: {e}", server.host))?
            .next()
            .ok_or_else(|| format!("{} resolved to nothing", server.host))
    }

    /// One UDP exchange against `server`.
    fn exchange_udp(&self, server: &DnsServer, query: &[u8]) -> io::Result<Vec<u8>> {
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        exchange_udp_addr(addr, query, self.timeout)
    }

    /// `writeSocketData:`/`parseDotBuffer:` over one connection: `u16be` length,
    /// then the message, and the same frame read back. `use_tls` wraps the
    /// socket in TLS with the server's peer name and ALPN `dot` - the
    /// `tlsSettingsForTcpSocket:` contract - and `#skip-cert-verify` maps to
    /// the insecure verifier it names.
    fn exchange_stream(
        &self,
        server: &DnsServer,
        query: &[u8],
        use_tls: bool,
    ) -> io::Result<Vec<u8>> {
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        let sock = TcpStream::connect_timeout(&addr, self.timeout)?;
        sock.set_read_timeout(Some(self.timeout))?;
        sock.set_write_timeout(Some(self.timeout))?;
        let mut framed = Vec::with_capacity(query.len() + 2);
        framed.extend_from_slice(&(query.len() as u16).to_be_bytes());
        framed.extend_from_slice(query);
        if use_tls {
            let roots = self
                .roots
                .clone()
                .unwrap_or_else(|| Arc::new(rustls::RootCertStore::empty()));
            let mut tls = tls::connect_with(
                sock,
                server.peer(),
                roots,
                &[b"dot".to_vec()],
                server.skip_cert_verify(),
            )?;
            tls.write_all(&framed)?;
            tls.flush()?;
            read_frame(&mut tls)
        } else {
            let mut sock = sock;
            sock.write_all(&framed)?;
            read_frame(&mut sock)
        }
    }

    /// `DLWDohSocket`: TLS to the DoH peer with ALPN `["h2", "http/1.1"]`,
    /// then whichever path the handshake left standing — the h2 session or
    /// the verbatim HTTP/1.1 POST.
    fn exchange_doh(&self, server: &DnsServer, query: &[u8]) -> io::Result<Vec<u8>> {
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        let sock = TcpStream::connect_timeout(&addr, self.timeout)?;
        sock.set_read_timeout(Some(self.timeout))?;
        sock.set_write_timeout(Some(self.timeout))?;
        let roots = self
            .roots
            .clone()
            .unwrap_or_else(|| Arc::new(rustls::RootCertStore::empty()));
        let mut tls = tls::connect_with(
            sock,
            server.peer(),
            roots,
            &[b"h2".to_vec(), b"http/1.1".to_vec()],
            server.skip_cert_verify(),
        )?;
        let h2 = tls.alpn().as_deref() == Some(b"h2");
        doh::exchange(&mut tls, h2, server, query)
    }

    /// `DLWDoqSocket`: QUIC to the upstream — ALPN `h3` for `h3://`
    /// (DoH3) and `doq-i02/doq-i00/doq/dq` for `quic://`/`doq://`, with
    /// the socket's `0x20` flag keying RFC 9250 framing off the
    /// negotiated protocol.
    fn exchange_doq(&self, server: &DnsServer, query: &[u8]) -> io::Result<Vec<u8>> {
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        let mut sock = crate::doq::Socket::connect(server, addr, self.roots.clone(), self.timeout)?;
        sock.query(query, self.timeout)
    }

    /// `DLWDNSCryptSocket`: the socket is keyed by the upstream's address so a
    /// certificate fetched for one query serves the next. The exchange itself
    /// is one datagram or one framed TCP request, whichever the session picks.
    fn exchange_dnscrypt(&mut self, server: &DnsServer, query: &[u8]) -> io::Result<Vec<u8>> {
        if !self.dnscrypt.contains_key(server.address()) {
            let sock = crate::dnscrypt::Socket::connect(server, self.timeout)?;
            self.dnscrypt.insert(server.address().to_string(), sock);
        }
        self.dnscrypt
            .get_mut(server.address())
            .expect("inserted")
            .query(query)
            .map_err(io::Error::from)
    }
}

/// `parseDotBuffer:`'s shape for a single answer: the two-byte length, then
/// that many bytes. Reads are exact - a short read is a truncated stream, not a
/// shorter message.
fn read_frame<R: Read>(r: &mut R) -> io::Result<Vec<u8>> {
    let mut len = [0u8; 2];
    r.read_exact(&mut len)?;
    let mut body = vec![0u8; u16::from_be_bytes(len) as usize];
    r.read_exact(&mut body)?;
    Ok(body)
}

/// The shortest TTL among the answers, which is what governs how long the whole
/// response may be kept. No answers means no reason to keep it at all.
fn shortest_ttl(response: &Response) -> u32 {
    response.answers.iter().map(|a| a.ttl).min().unwrap_or(0)
}

/// One UDP exchange: send the query, and read until the reply for it arrives.
///
/// The socket is connected before it is used, so a reply from anyone else is dropped
/// by the kernel rather than parsed - an off-path forgery has to guess the port as
/// well as the query id, and the port is what connecting fixes.
fn exchange_udp_addr(server: SocketAddr, query: &[u8], timeout: Duration) -> io::Result<Vec<u8>> {
    let bind: SocketAddr = if server.is_ipv4() {
        "0.0.0.0:0".parse().expect("v4 bind")
    } else {
        "[::]:0".parse().expect("v6 bind")
    };
    let sock = UdpSocket::bind(bind)?;
    sock.set_read_timeout(Some(timeout))?;
    sock.set_write_timeout(Some(timeout))?;
    // `DLWUdpSocket` kill literals: `connect error` on setup, `send error
    // => %@:%hu, %s` on a datagram write failure, `recv error => %s` on a
    // read failure (timeouts stay a bare timeout — the binary's EAGAIN arm
    // is a resume, not a kill).
    sock.connect(server)
        .map_err(|_| io::Error::other("connect error"))?;
    sock.send(query).map_err(|e| {
        io::Error::other(format!(
            "send error => {}:{}, {e}",
            server.ip(),
            server.port()
        ))
    })?;

    let mut buf = vec![0u8; 4096];
    loop {
        let n = match sock.recv(&mut buf) {
            Ok(n) => n,
            Err(e) if e.kind() == io::ErrorKind::TimedOut => return Err(e),
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Err(e),
            Err(e) => return Err(io::Error::other(format!("recv error => {e}"))),
        };
        if n >= 2 && buf[..2] == query[..2] {
            return Ok(buf[..n].to_vec());
        }
        // Not this query's answer. Keep waiting rather than failing: a stray reply is
        // not a broken upstream.
    }
}

/// The engine's `dummyIpRecordForName:type:`: hand the queried name a fake address and
/// answer with it, asking nobody.
///
/// The address comes from the pool, so asking twice for the same name answers with the
/// same address - which is what makes the reverse lookup on the way back work.
pub fn dummy_answer(
    pool: &mut FakeIp,
    query: &[u8],
    ttl: u32,
    now: u64,
) -> Result<(Vec<u8>, Ipv4Addr), String> {
    if query.len() < 12 {
        return Err("a query of fewer than twelve bytes is not a query".into());
    }
    let (name, _) = dns::decode_name(query, 12)?;
    if name.is_empty() {
        return Err("a query with no name cannot be answered from the pool".into());
    }
    let addr = pool.assign(&name, ttl as u64, now)?;
    Ok((dns::fake_answer(query, addr, ttl)?, addr))
}

/// The reverse direction: what a fake destination stands for, which is how a
/// connection that arrives at a fake address is turned back into a name.
pub fn name_for(pool: &FakeIp, addr: IpAddr, now: u64) -> Option<String> {
    match addr {
        IpAddr::V4(v4) => pool.domain_of(v4, now).map(|s| s.to_string()),
        IpAddr::V6(_) => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::Ipv4Addr;
    use std::thread;

    /// A stub upstream that answers exactly `serves` queries and then closes.
    ///
    /// The reply is built here by hand rather than with the codec under test, so the
    /// test is not asking the resolver to verify its own output.
    fn stub(
        serves: usize,
        id_delta: i16,
        addr: [u8; 4],
        ttl: u32,
    ) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            for _ in 0..serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                let mut reply = Vec::new();
                let id = u16::from_be_bytes([query[0], query[1]]).wrapping_add(id_delta as u16);
                reply.extend_from_slice(&id.to_be_bytes());
                reply.extend_from_slice(&0x8180u16.to_be_bytes()); // QR|RD|RA
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&[0u8; 4]);
                reply.extend_from_slice(&query[12..]); // the question, verbatim
                reply.extend_from_slice(&[0xC0, 0x0C]); // the answer's name points at it
                reply.extend_from_slice(&dns::TYPE_A.to_be_bytes());
                reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
                reply.extend_from_slice(&ttl.to_be_bytes());
                reply.extend_from_slice(&4u16.to_be_bytes());
                reply.extend_from_slice(&addr);
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, handle)
    }

    /// The stream counterpart: accepts one connection, reads a `u16be`-framed
    /// query and writes the framed answer back — the `writeSocketData:` /
    /// `parseDotBuffer:` wire shape `tcp://` and `tls://` share.
    fn tcp_stub(addr: [u8; 4], ttl: u32) -> (SocketAddr, thread::JoinHandle<()>) {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let Ok((mut sock, _)) = listener.accept() else {
                return;
            };
            let mut len = [0u8; 2];
            if sock.read_exact(&mut len).is_err() {
                return;
            }
            let mut query = vec![0u8; u16::from_be_bytes(len) as usize];
            if sock.read_exact(&mut query).is_err() {
                return;
            }
            let mut reply = Vec::new();
            reply.extend_from_slice(&query[..2]);
            reply.extend_from_slice(&0x8180u16.to_be_bytes());
            reply.extend_from_slice(&1u16.to_be_bytes());
            reply.extend_from_slice(&1u16.to_be_bytes());
            reply.extend_from_slice(&[0u8; 4]);
            reply.extend_from_slice(&query[12..]);
            reply.extend_from_slice(&[0xC0, 0x0C]);
            reply.extend_from_slice(&dns::TYPE_A.to_be_bytes());
            reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
            reply.extend_from_slice(&ttl.to_be_bytes());
            reply.extend_from_slice(&4u16.to_be_bytes());
            reply.extend_from_slice(&addr);
            let mut frame = (reply.len() as u16).to_be_bytes().to_vec();
            frame.extend_from_slice(&reply);
            let _ = sock.write_all(&frame);
        });
        (at, handle)
    }

    /// A UDP stub whose every answer carries TC: it serves `serves` truncated
    /// replies and nothing else, so the retry has to go elsewhere.
    fn truncated_stub(serves: usize) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            for _ in 0..serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                let mut reply = Vec::new();
                reply.extend_from_slice(&query[..2]);
                reply.extend_from_slice(&0x8380u16.to_be_bytes()); // QR|TC|RD|RA
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&[0u8; 6]);
                reply.extend_from_slice(&query[12..]);
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, handle)
    }

    fn resolver(server: SocketAddr) -> Resolver {
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(server));
        // Short, because the tests that prove a lookup did *not* happen would
        // otherwise wait out a real timeout.
        Resolver::new(ups).with_timeout(Duration::from_millis(200))
    }

    /// The fallback order is the engine's, and it is the order the pool names are
    /// declared in rather than the order they were configured.
    #[test]
    fn the_pool_order_is_the_order_the_engine_consults() {
        let mut ups = Upstreams::new();
        let at = |p: u16| DnsServer::udp(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), p)));
        // Configured back to front, so a pass cannot come from insertion order.
        ups.push(Pool::Fallback, at(5));
        ups.push(Pool::Alter, at(4));
        ups.push(Pool::Assign, at(3));
        ups.push(Pool::Direct, at(2));
        ups.push(Pool::System, at(1));
        let ports: Vec<u16> = ups.order().iter().map(|s| s.port).collect();
        assert_eq!(ports, vec![1, 2, 3, 4, 5]);
        assert!(!ups.is_empty());
        assert!(Upstreams::new().is_empty());
    }

    /// The whole path: a query goes out over a real UDP socket, the answer is parsed,
    /// and the address comes back.
    #[test]
    fn a_name_is_answered_over_a_real_udp_socket() {
        let (at, handle) = stub(1, 0, [198, 18, 0, 5], 60);
        let mut r = resolver(at);
        let response = r.resolve("example.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.question, "example.test");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 5)]);
        assert_eq!(r.cached(), 1);
        handle.join().expect("stub");
    }

    /// A name asked for twice inside its TTL is answered from the cache: the stub is
    /// gone after the first query, so a second lookup could only fail.
    #[test]
    fn a_second_question_inside_the_ttl_is_answered_without_asking() {
        let (at, handle) = stub(1, 0, [198, 18, 0, 6], 60);
        let mut r = resolver(at);
        let first = r.resolve("cached.test", dns::TYPE_A, 0).expect("first");
        handle.join().expect("stub");

        let again = r
            .resolve("cached.test", dns::TYPE_A, 59)
            .expect("from the cache");
        assert_eq!(again.addresses(), first.addresses());

        // The same resolver cannot reach anything else, which is what proves the
        // second answer did not come off the network.
        assert!(r.resolve("other.test", dns::TYPE_A, 59).is_err());
    }

    /// Past the TTL the cache stops answering and the lookup goes out again - and with
    /// the stub gone, that is visible as an error rather than a stale address.
    #[test]
    fn a_cached_answer_stops_being_used_after_its_shortest_ttl() {
        let (at, handle) = stub(1, 0, [198, 18, 0, 7], 30);
        let mut r = resolver(at);
        r.resolve("brief.test", dns::TYPE_A, 0).expect("first");
        handle.join().expect("stub");

        assert!(
            r.resolve("brief.test", dns::TYPE_A, 30).is_err(),
            "the TTL is up"
        );
    }

    /// A reply whose id is not the query's is not an answer, and it must not reach the
    /// cache: that is the whole job of the id.
    #[test]
    fn a_reply_with_the_wrong_id_is_not_accepted() {
        let (at, handle) = stub(1, 1234, [198, 18, 0, 8], 60);
        let mut r = resolver(at);
        let e = r
            .resolve("forged.test", dns::TYPE_A, 0)
            .err()
            .expect("accepted");
        assert!(e.contains("refused"), "got: {e}");
        assert_eq!(r.cached(), 0, "nothing was cached from it");
        handle.join().expect("stub");
    }

    /// The pools are a fallback chain: a query goes to the first server that answers,
    /// so a name still resolves when only a later pool has anything in it.
    #[test]
    fn a_later_pool_is_used_when_the_earlier_ones_are_empty() {
        let (at, handle) = stub(1, 0, [198, 18, 0, 9], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::Fallback, DnsServer::udp(at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let response = r.resolve("fallback.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 9)]);
        handle.join().expect("stub");
    }

    #[test]
    fn having_no_upstream_at_all_is_an_error_rather_than_a_silent_answer() {
        let mut r = Resolver::new(Upstreams::new());
        let e = r
            .resolve("nowhere.test", dns::TYPE_A, 0)
            .err()
            .expect("no upstream");
        assert!(e.contains("no upstream"), "got: {e}");
    }

    /// The path fake-IP depends on: the engine answers a name itself, the pool gives
    /// out the address, and the same name gets the same address twice - which is what
    /// makes the reverse lookup work when a connection arrives.
    #[test]
    fn a_fake_answer_assigns_an_address_that_can_be_read_back() {
        let mut pool = FakeIp::default_range().expect("default");
        let query = dns::query_a(0x4242, "ads.example").expect("query");

        let (bytes, addr) = dummy_answer(&mut pool, &query, 60, 0).expect("answer");
        let parsed = dns::parse(&bytes).expect("parse");
        assert_eq!(parsed.id, 0x4242, "the query's id came back");
        assert_eq!(parsed.question, "ads.example");
        assert_eq!(parsed.addresses(), vec![addr]);
        assert!(pool.contains(addr), "the answer's address is from the pool");

        // The reverse direction, which is what a connection on a fake address needs.
        assert_eq!(
            name_for(&pool, IpAddr::V4(addr), 0).as_deref(),
            Some("ads.example")
        );

        // Idempotent: the same name does not consume a second address.
        let (again, addr2) = dummy_answer(&mut pool, &query, 60, 0).expect("answer");
        assert_eq!(addr, addr2);
        assert_eq!(
            parsed.addresses(),
            dns::parse(&again).expect("parse").addresses()
        );
        assert_eq!(pool.live(), 1);
    }

    #[test]
    fn a_query_with_nothing_to_answer_is_refused() {
        let mut pool = FakeIp::default_range().expect("default");
        assert!(
            dummy_answer(&mut pool, &[0u8; 4], 60, 0).is_err(),
            "no header"
        );
        let root = dns::query_a(1, ".").expect("query");
        assert!(
            dummy_answer(&mut pool, &root, 60, 0).is_err(),
            "the root has no name"
        );
        assert_eq!(pool.live(), 0, "and nothing was allocated trying");
    }

    /// A `tcp://` upstream: the same framing `tls://` carries, without the TLS.
    #[test]
    fn a_tcp_server_answers_over_the_framed_stream() {
        let (at, handle) = tcp_stub([198, 18, 0, 20], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tcp://127.0.0.1:{}", at.port())).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));
        let response = r.resolve("tcp.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 20)]);
        handle.join().expect("stub");
    }

    /// The TC bit on a UDP answer sends the same query back out over TCP to the
    /// same server — the truncated-answer fallback `fallbackTransportForQuery:`
    /// makes.
    #[test]
    fn a_truncated_udp_answer_is_retried_over_tcp() {
        let (udp_at, udp_handle) = truncated_stub(1);
        // The TCP side listens on the same port the UDP stub answered on.
        let listener = std::net::TcpListener::bind(udp_at).expect("tcp bind on the same port");
        let tcp_handle = thread::spawn(move || {
            let Ok((mut sock, _)) = listener.accept() else {
                return;
            };
            let mut len = [0u8; 2];
            if sock.read_exact(&mut len).is_err() {
                return;
            }
            let mut query = vec![0u8; u16::from_be_bytes(len) as usize];
            if sock.read_exact(&mut query).is_err() {
                return;
            }
            let mut reply = Vec::new();
            reply.extend_from_slice(&query[..2]);
            reply.extend_from_slice(&0x8180u16.to_be_bytes());
            reply.extend_from_slice(&1u16.to_be_bytes());
            reply.extend_from_slice(&1u16.to_be_bytes());
            reply.extend_from_slice(&[0u8; 4]);
            reply.extend_from_slice(&query[12..]);
            reply.extend_from_slice(&[0xC0, 0x0C]);
            reply.extend_from_slice(&dns::TYPE_A.to_be_bytes());
            reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
            reply.extend_from_slice(&60u32.to_be_bytes());
            reply.extend_from_slice(&4u16.to_be_bytes());
            reply.extend_from_slice(&[198, 18, 0, 21]);
            let mut frame = (reply.len() as u16).to_be_bytes().to_vec();
            frame.extend_from_slice(&reply);
            let _ = sock.write_all(&frame);
        });
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(udp_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));
        let response = r
            .resolve("wide.test", dns::TYPE_A, 0)
            .expect("resolve over TCP");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 21)]);
        udp_handle.join().expect("udp stub");
        tcp_handle.join().expect("tcp stub");
    }

    /// A `tls://` upstream against a plain listener fails the TLS handshake rather
    /// than falling back to cleartext — the transport is the server's own claim.
    #[test]
    fn a_dot_server_does_not_speak_cleartext() {
        let (at, handle) = tcp_stub([198, 18, 0, 22], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tls://127.0.0.1:{}", at.port())).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));
        assert!(
            r.resolve("dot.test", dns::TYPE_A, 0).is_err(),
            "a DoT handshake to a plaintext listener must fail"
        );
        handle.join().expect("stub");
    }

    /// The U3 gate: a real resolution over a real socket, against a resolver written in
    /// Go that shares no code with this one. Run by scripts/interop.sh.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_name_resolves_through_the_go_dns_node() {
        let addr = std::env::var("SHADOWCORE_DNS_INTEROP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");

        let server: SocketAddr = addr.parse().expect("host:port");
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(server));
        let mut r = Resolver::new(ups);

        let response = r.resolve(&name, dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.question, name, "the question came back whole");
        assert_eq!(response.addresses(), vec![want], "the Go node's answer");
        assert!(response.recursion_available);

        // A second ask inside the TTL is served from the cache: the node's log shows
        // one answered query rather than two.
        let again = r.resolve(&name, dns::TYPE_A, 1).expect("from the cache");
        assert_eq!(again.addresses(), vec![want]);
    }

    /// The same real resolution over the node's TCP socket, through the
    /// `tcp://` server grammar and the two-byte length framing.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_name_resolves_over_tcp_through_the_go_dns_node() {
        let addr = std::env::var("SHADOWCORE_DNS_TCP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");

        let server = DnsServer::parse(&format!("tcp://{addr}")).expect("server");
        assert!(
            server.is_tcp() && !server.is_dot(),
            "the grammar classified it"
        );
        let mut ups = Upstreams::new();
        ups.push(Pool::System, server);
        let mut r = Resolver::new(ups);

        let response = r.resolve(&name, dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![want], "the Go node's answer");
    }

    /// The DoT leg: a real TLS handshake (ALPN "dot"), then the same framed
    /// exchange. The node mints a certificate it cannot prove to a public
    /// root, so the server string carries `skip-cert-verify` — the option
    /// exists in the binary for exactly this.
    #[test]
    #[ignore = "needs the Go DoT node: run scripts/interop.sh"]
    fn a_name_resolves_over_tls_through_the_go_dot_node() {
        let addr = std::env::var("SHADOWCORE_DNS_DOT").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");

        let server = DnsServer::parse(&format!("tls://{addr}#skip-cert-verify")).expect("server");
        assert!(server.is_dot(), "the grammar classified it");
        let mut ups = Upstreams::new();
        ups.push(Pool::System, server);
        let mut r = Resolver::new(ups);

        let response = r.resolve(&name, dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![want], "the Go node's answer");
    }

    /// The same node without `skip-cert-verify`: its self-signed certificate
    /// is not anchored anywhere the resolver trusts, so the query must fail
    /// rather than silently downgrade or accept. A DoT answer that only
    /// arrives under an untrusted peer is not a pass.
    #[test]
    #[ignore = "needs the Go DoT node: run scripts/interop.sh"]
    fn dot_refuses_a_certificate_the_resolver_does_not_trust() {
        let addr = std::env::var("SHADOWCORE_DNS_DOT").expect("set host:port");

        let server = DnsServer::parse(&format!("tls://{addr}")).expect("server");
        assert!(server.is_dot() && !server.skip_cert_verify());
        let mut ups = Upstreams::new();
        ups.push(Pool::System, server);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));

        assert!(
            r.resolve("dot.test", dns::TYPE_A, 0).is_err(),
            "an unanchored DoT certificate must refuse the exchange"
        );
    }

    /// The whole DoH socket against the independent Go server, whose net/http
    /// picks the ALPN leg. `SHADOWCORE_DOH_*` carries host:port; the Go side
    /// mints a self-signed cert, so `skip-cert-verify` is what the test
    /// config carries — a public-anchor leg needs a real CA.
    fn doh_leg(env: &str) {
        let addr = std::env::var(env).expect("set host:port (scripts/interop.sh does)");
        let server = DnsServer::parse(&format!("https://{addr}/dns-query#skip-cert-verify"))
            .expect("server");
        assert!(
            server.is_doh() && !server.is_doh3(),
            "the grammar classified it"
        );
        let mut ups = Upstreams::new();
        ups.push(Pool::System, server);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let response = r
            .resolve("doh.test", dns::TYPE_A, 0)
            .expect("resolve through the Go DoH node");
        assert_eq!(
            response.addresses(),
            vec![Ipv4Addr::new(203, 0, 113, 9)],
            "the Go node's answer"
        );
    }

    /// ALPN picks h2: Go's net/http serves real HTTP/2 — HEADERS+DATA frames,
    /// HPACK fields, the SETTINGS/PING dance — none of which this project
    /// wrote, so agreement here is the interop argument.
    #[test]
    #[ignore = "needs the Go DoH node: run scripts/interop.sh"]
    fn a_name_resolves_over_http2_through_the_go_doh_node() {
        doh_leg("SHADOWCORE_DOH_H2");
    }

    /// The same server restricted to http/1.1 forces the `flags & 1` path:
    /// the verbatim POST format and the llhttp-style response read.
    #[test]
    #[ignore = "needs the Go DoH node: run scripts/interop.sh"]
    fn a_name_resolves_over_http1_through_the_go_doh_node() {
        doh_leg("SHADOWCORE_DOH_H1");
    }

    /// `createSocketWithServer:` — a `doq://` upstream lands on
    /// `DLWDoqSocket`; the resolver must return its answer, id restored.
    #[test]
    fn a_name_resolves_over_doq_through_the_quic_peer() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"doq".to_vec()], 3);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("doq://127.0.0.1:{port}#skip-cert-verify=true"))
                .expect("doq upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let response = r.resolve("doq.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.question, "doq.test");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 99)]);
    }

    /// `h3://` shares the socket but rides HTTP/3 — GET puts the query in
    /// `?dns=`, POST in a DATA frame; both answer through the resolver.
    #[test]
    fn a_name_resolves_over_doh3_get_through_the_quic_peer() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 5);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true"
            ))
            .expect("doh3 upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let response = r.resolve("doh3.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 99)]);
    }

    #[test]
    fn a_name_resolves_over_doh3_post_through_the_quic_peer() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 5);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true&post=true"
            ))
            .expect("doh3 upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let response = r.resolve("doh3.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 99)]);
    }
}
