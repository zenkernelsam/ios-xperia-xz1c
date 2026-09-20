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
//! UDP and TCP are here: UDP is one datagram each way, TCP carries the same message behind
//! the two-byte length prefix of RFC 1035 §4.2.2, and a UDP answer that comes back
//! truncated is asked for again over TCP - which is what `fallbackTransportForQuery:` does,
//! and what makes the datagram path *correct* rather than merely common. A resolver is
//! allowed to truncate, and returning half an answer instead of asking again is a bug that
//! only shows up on the queries whose answers are large - which is to say on the ones that
//! matter.
//!
//! DoT, DoH and DoQ are still out, and they need a decision this module cannot take on its
//! own: they run inside TLS, and the pinned-CA policy the rest of the device uses would have
//! to be extended to a real trust store before a public resolver could be reached at all.
//! The handover records that gap rather than implying every upstream kind works.

use crate::dns::{self, Response};
use crate::fakeip::FakeIp;
use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::net::{IpAddr, Ipv4Addr, SocketAddr, TcpStream, UdpSocket};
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

/// How a query reaches an upstream.
///
/// The engine chooses one per query (`fallbackTransportForQuery:`) and keeps a socket per
/// transport (`dnsSockets[]`: UDP / DoT / DoH / DoQ). Two of those kinds are here; they
/// carry the same message and differ in framing.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub enum Transport {
    /// One datagram out, one datagram back.
    Udp,
    /// The query and the reply each behind a two-byte length, over a connection.
    Tcp,
    /// The same framing inside TLS (`DLWDotSocket` of §6.8), which is what makes the query
    /// unreadable on the way and the answer unforgeable on the way back.
    Tls,
}

/// One upstream server and how it is reached.
///
/// The TLS parameters travel with the server for the same reason the transport does: a TLS
/// resolver is identified by the name its certificate carries, and this device pins the CA it
/// accepts rather than reading a public trust store (the handover records that policy), so both
/// have to come from whoever configured the upstream.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Upstream {
    pub at: SocketAddr,
    pub transport: Transport,
    /// For `Tls`: the name the certificate has to be issued for.
    pub sni: String,
    /// For `Tls`: the CA to pin, as a DER path.
    pub ca: Option<String>,
}

/// The upstream servers, by pool.
#[derive(Default)]
pub struct Upstreams {
    pools: HashMap<Pool, Vec<Upstream>>,
}

impl Upstreams {
    pub fn new() -> Upstreams {
        Upstreams::default()
    }

    /// Replace a pool with these servers, all asked over UDP.
    pub fn set(&mut self, pool: Pool, servers: Vec<SocketAddr>) {
        self.pools.insert(
            pool,
            servers
                .into_iter()
                .map(|at| Upstream {
                    at,
                    transport: Transport::Udp,
                    sni: String::new(),
                    ca: None,
                })
                .collect(),
        );
    }

    /// Add a server asked over UDP, which is what a bare `push` means.
    pub fn push(&mut self, pool: Pool, server: SocketAddr) {
        self.push_over(pool, server, Transport::Udp);
    }

    /// Add a server asked over a particular transport.
    pub fn push_over(&mut self, pool: Pool, server: SocketAddr, transport: Transport) {
        self.pools.entry(pool).or_default().push(Upstream {
            at: server,
            transport,
            sni: String::new(),
            ca: None,
        });
    }

    /// Add a server reached inside TLS, with the name its certificate has to carry and the CA to
    /// pin. Both are required: without the name there is nothing to verify the certificate
    /// against, and without the CA there is nothing to verify it with.
    pub fn push_dot(&mut self, pool: Pool, server: SocketAddr, sni: &str, ca: &str) {
        self.pools.entry(pool).or_default().push(Upstream {
            at: server,
            transport: Transport::Tls,
            sni: sni.to_string(),
            ca: Some(ca.to_string()),
        });
    }

    /// Every server to try, in the order the engine tries them: pool by pool, and
    /// within a pool in the order it was configured.
    ///
    /// The transport travels with the server rather than being decided here: a pool
    /// configured for TCP must not be asked over UDP, and the retry a truncated answer
    /// triggers is the one case where the transport is chosen after the fact.
    pub fn order(&self) -> Vec<Upstream> {
        let mut out = Vec::new();
        for pool in Pool::ORDER {
            if let Some(servers) = self.pools.get(&pool) {
                out.extend_from_slice(servers);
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

/// A name, remembered for an address that a *real* answer resolved it to.
struct Remembered {
    name: String,
    expires: u64,
}

/// A resolver: the pools it may ask, and what it already knows.
pub struct Resolver {
    upstreams: Upstreams,
    cache: HashMap<(String, u16), Cached>,
    /// address -> the name a real answer resolved it for.
    ///
    /// The engine keeps a DNS result context (`resultForDomain:` / `saveDNSResult:`) and
    /// hands the rule manager to its own answer writer
    /// (`writePacket:ip:ttl:domain:direct:ruleManager:`), which is what makes an answer
    /// *direct* rather than faked. A real address needs remembering for the same reason a
    /// fake one does: a connection arrives carrying an address, and the rules are written
    /// against names.
    by_addr: HashMap<Ipv4Addr, Remembered>,
    timeout: Duration,
}

impl Resolver {
    pub fn new(upstreams: Upstreams) -> Resolver {
        Resolver {
            upstreams,
            cache: HashMap::new(),
            by_addr: HashMap::new(),
            timeout: Duration::from_secs(5),
        }
    }

    pub fn with_timeout(mut self, timeout: Duration) -> Resolver {
        self.timeout = timeout;
        self
    }

    pub fn cached(&self) -> usize {
        self.cache.len()
    }

    /// Forward the client's own query and hand back the reply, remembering what the answer
    /// says an address is called.
    ///
    /// This is the path a name takes when a rule says it is not one to answer locally. The
    /// query goes out as it arrived, id and all, because the client is waiting for an answer
    /// to *its* question - and the reply has to carry that id back, or it is not an answer.
    ///
    /// The answer itself is not cached here (the client keeps its own), but the
    /// address-to-name pairs are: they are what lets a later connection to that address still
    /// be matched against the rules by name, which is the whole reason a rule can safely say
    /// "resolve this one for real".
    pub fn forward(&mut self, query: &[u8], now: u64) -> Result<Vec<u8>, String> {
        if query.len() < 4 {
            return Err("the query is too short to carry a header".into());
        }
        let id = u16::from_be_bytes([query[0], query[1]]);
        let servers = self.upstreams.order();
        if servers.is_empty() {
            return Err("no upstream server is configured".into());
        }
        let mut last = String::new();
        for upstream in servers {
            let label = format!("{} over {:?}", upstream.at, upstream.transport);
            let reply = match upstream.transport {
                Transport::Udp => exchange_udp(upstream.at, query, self.timeout),
                Transport::Tcp => exchange_tcp(upstream.at, query, self.timeout),
                Transport::Tls => exchange_tls(&upstream, query, self.timeout),
            };
            match reply {
                Ok(reply) => match dns::parse(&reply) {
                    Ok(parsed) if parsed.id == id => {
                        self.remember(&parsed, now);
                        return Ok(reply);
                    }
                    Ok(other) => last = format!("{label}: the reply carried id {}", other.id),
                    Err(e) => last = format!("{label}: {e}"),
                },
                Err(e) => last = format!("{label}: {e}"),
            }
        }
        Err(format!("every upstream refused: {last}"))
    }

    /// The name a real answer resolved this address for, while that answer still stands.
    pub fn name_of(&self, addr: Ipv4Addr, now: u64) -> Option<&str> {
        let hit = self.by_addr.get(&addr)?;
        if hit.expires <= now {
            return None;
        }
        Some(hit.name.as_str())
    }

    /// How many address-to-name pairs are still live, for tests and callers that report.
    pub fn remembered(&self) -> usize {
        self.by_addr.len()
    }

    fn remember(&mut self, response: &Response, now: u64) {
        let ttl = shortest_ttl(response);
        // A zero TTL is the answer saying "do not keep this", and a response with no question
        // has nothing to call the address.
        if ttl == 0 || response.question.is_empty() {
            return;
        }
        for addr in response.addresses() {
            self.by_addr.insert(
                addr,
                Remembered {
                    name: response.question.clone(),
                    expires: now.saturating_add(ttl as u64),
                },
            );
        }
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
        let servers = self.upstreams.order();
        if servers.is_empty() {
            return Err("no upstream server is configured".into());
        }
        let mut last = String::new();
        for upstream in servers {
            let label = format!("{} over {:?}", upstream.at, upstream.transport);
            match self.ask(&upstream, name, qtype) {
                Ok(response) => {
                    let ttl = shortest_ttl(&response);
                    // Every answer names its addresses, whether it is one this device made up or
                    // one it was told: the engine's own context does the same (`saveDNSResult:`),
                    // and it is what lets a connection that arrives carrying an address still be
                    // matched against a rule written against a name.
                    self.remember(&response, now);
                    self.cache.insert(
                        key,
                        Cached {
                            response: response.clone(),
                            expires: now.saturating_add(ttl as u64),
                        },
                    );
                    return Ok(response);
                }
                Err(e) => last = format!("{label}: {e}"),
            }
        }
        Err(format!("every upstream refused: {last}"))
    }

    /// The ECH config a name publishes, read from its HTTPS record.
    ///
    /// This is the spec's `resolveECH:`: the config is fetched from DNS rather than configured,
    /// which is the point - it keeps working when a site rotates its keys, and it needs nothing
    /// from the caller but the name it was already going to use as SNI.
    ///
    /// `None` covers both "the name published none" and "the question could not be asked": a
    /// caller that has no config simply connects without one, so there is no decision hiding in
    /// here. If the resolution itself is broken, the address lookup for the same name is saying
    /// so already.
    pub fn resolve_ech(&mut self, name: &str, now: u64) -> Option<Vec<u8>> {
        let response = self.resolve(name, dns::TYPE_HTTPS, now).ok()?;
        response
            .answers
            .iter()
            .find_map(|answer| match &answer.rdata {
                dns::RData::Https(https) => https.ech().map(<[u8]>::to_vec),
                _ => None,
            })
    }

    fn ask(&self, upstream: &Upstream, name: &str, qtype: u16) -> Result<Response, String> {
        let id = dns::random_id();
        let query = dns::query(id, name, qtype)?;
        let answer = match upstream.transport {
            Transport::Udp => exchange_udp(upstream.at, &query, self.timeout),
            Transport::Tcp => exchange_tcp(upstream.at, &query, self.timeout),
            Transport::Tls => exchange_tls(upstream, &query, self.timeout),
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
        if response.truncated {
            // TC means the answer did not fit the transport, which is exactly what TCP
            // exists for: RFC 1035 §4.2.2 says to ask the *same* server again the other
            // way, and that is what the engine's `fallbackTransportForQuery:` does. A
            // reply truncated over TCP too is an error - there is nothing left to fall
            // back to, and half an answer is worse than none.
            return match upstream.transport {
                Transport::Udp => {
                    let mut retry = upstream.clone();
                    retry.transport = Transport::Tcp;
                    self.ask(&retry, name, qtype)
                }
                Transport::Tcp | Transport::Tls => {
                    Err("the reply was truncated on the transport that carries it".into())
                }
            };
        }
        Ok(response)
    }
}

/// The shortest TTL among the answers, which is what governs how long the whole
/// response may be kept. No answers means no reason to keep it at all.
fn shortest_ttl(response: &Response) -> u32 {
    response.answers.iter().map(|a| a.ttl).min().unwrap_or(0)
}

/// One TCP exchange: the query and the reply are each behind their own two-byte length,
/// which is the only difference from the datagram shape (RFC 1035 §4.2.2).
///
/// Both timeouts are set: a resolver that accepts the connection and then says nothing
/// must not pin the caller, and this call is made from a thread the device is waiting on.
fn exchange_tcp(server: SocketAddr, query: &[u8], timeout: Duration) -> io::Result<Vec<u8>> {
    let mut stream = TcpStream::connect_timeout(&server, timeout)?;
    stream.set_read_timeout(Some(timeout))?;
    stream.set_write_timeout(Some(timeout))?;
    framed(&mut stream, query)
}

/// One exchange inside TLS (`DLWDotSocket`): the same length-prefixed message the stream
/// transport carries, with the name the certificate has to be in the SNI.
///
/// The CA is pinned rather than read from a trust store, which is this device's policy
/// everywhere a certificate is checked - so a TLS upstream has to name the CA it trusts. Both
/// parameters missing is a configuration error and says so, rather than falling back to
/// something unsigned.
fn exchange_tls(upstream: &Upstream, query: &[u8], timeout: Duration) -> io::Result<Vec<u8>> {
    let ca = upstream.ca.as_deref().ok_or_else(|| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            "a TLS upstream needs the CA to pin",
        )
    })?;
    if upstream.sni.is_empty() {
        return Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            "a TLS upstream needs the name its certificate carries",
        ));
    }
    let stream = TcpStream::connect_timeout(&upstream.at, timeout)?;
    stream.set_read_timeout(Some(timeout))?;
    stream.set_write_timeout(Some(timeout))?;
    let roots = Arc::new(crate::tls::pinned_roots(ca)?);
    let mut stream = crate::tls::connect(stream, &upstream.sni, roots)?;
    framed(&mut stream, query)
}

/// The message shape TCP and TLS share: a two-byte length before the query, and the reply read
/// only after its own length is known, so a short read is an error rather than half a message
/// handed to the parser.
fn framed<S: Read + Write>(stream: &mut S, query: &[u8]) -> io::Result<Vec<u8>> {
    let len = u16::try_from(query.len()).map_err(|_| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            "the query does not fit a two-byte length",
        )
    })?;
    let mut out = Vec::with_capacity(2 + query.len());
    out.extend_from_slice(&len.to_be_bytes());
    out.extend_from_slice(query);
    stream.write_all(&out)?;

    let mut len_buf = [0u8; 2];
    stream.read_exact(&mut len_buf)?;
    let want = usize::from(u16::from_be_bytes(len_buf));
    let mut reply = vec![0u8; want];
    stream.read_exact(&mut reply)?;
    Ok(reply)
}

/// One UDP exchange: send the query, and read until the reply for it arrives.
///
/// The socket is connected before it is used, so a reply from anyone else is dropped
/// by the kernel rather than parsed - an off-path forgery has to guess the port as
/// well as the query id, and the port is what connecting fixes.
fn exchange_udp(server: SocketAddr, query: &[u8], timeout: Duration) -> io::Result<Vec<u8>> {
    let bind: SocketAddr = if server.is_ipv4() {
        "0.0.0.0:0".parse().expect("v4 bind")
    } else {
        "[::]:0".parse().expect("v6 bind")
    };
    let sock = UdpSocket::bind(bind)?;
    sock.set_read_timeout(Some(timeout))?;
    sock.set_write_timeout(Some(timeout))?;
    sock.connect(server)?;
    sock.send(query)?;

    let mut buf = vec![0u8; 4096];
    loop {
        let n = sock.recv(&mut buf)?;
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
    use std::net::{Ipv4Addr, TcpListener};
    use std::thread;

    /// The reply a stub sends: the query's id and question verbatim, then one A record.
    ///
    /// Built by hand rather than with the codec under test, so a test is never asking the
    /// resolver to verify its own output.
    fn answer(query: &[u8], addr: [u8; 4], ttl: u32) -> Vec<u8> {
        let mut reply = Vec::new();
        reply.extend_from_slice(&query[..2]); // the id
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
        reply
    }

    /// The reply a stub sends to an HTTPS query: the query echoed, then one HTTPS record carrying
    /// `ech`. Built by hand for the same reason `answer` is.
    fn https_answer(query: &[u8], ech: &[u8], ttl: u32) -> Vec<u8> {
        let mut rdata = Vec::new();
        rdata.extend_from_slice(&1u16.to_be_bytes()); // priority
        rdata.push(0); // target: the root
        rdata.extend_from_slice(&dns::SVC_PARAM_ECH.to_be_bytes());
        rdata.extend_from_slice(&(ech.len() as u16).to_be_bytes());
        rdata.extend_from_slice(ech);

        let mut reply = Vec::new();
        reply.extend_from_slice(&query[..2]);
        reply.extend_from_slice(&0x8180u16.to_be_bytes());
        reply.extend_from_slice(&1u16.to_be_bytes());
        reply.extend_from_slice(&1u16.to_be_bytes());
        reply.extend_from_slice(&[0u8; 4]);
        reply.extend_from_slice(&query[12..]);
        reply.extend_from_slice(&[0xC0, 0x0C]);
        reply.extend_from_slice(&dns::TYPE_HTTPS.to_be_bytes());
        reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
        reply.extend_from_slice(&ttl.to_be_bytes());
        reply.extend_from_slice(&(rdata.len() as u16).to_be_bytes());
        reply.extend_from_slice(&rdata);
        reply
    }

    /// A stub upstream that answers one HTTPS query and then closes.
    fn https_stub(ech: Vec<u8>, ttl: u32) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            let Ok((n, from)) = sock.recv_from(&mut buf) else {
                return;
            };
            let reply = https_answer(&buf[..n], &ech, ttl);
            let _ = sock.send_to(&reply, from);
        });
        (at, handle)
    }

    /// The ECH config is read out of the name's HTTPS record, a second ask is served from the
    /// cache, and a name that publishes none is not an error.
    #[test]
    fn the_ech_config_comes_from_the_names_https_record() {
        let ech = vec![0xFE, 0x0D, 0x00, 0x20, 0xAA];
        let (at, handle) = https_stub(ech.clone(), 60);
        let mut ups = Upstreams::new();
        ups.push_over(Pool::System, at, Transport::Udp);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));

        assert_eq!(r.resolve_ech("secure.example", 1_000), Some(ech.clone()));
        assert_eq!(
            r.resolve_ech("secure.example", 1_030),
            Some(ech.clone()),
            "the stub answered once; this one came from the cache"
        );
        // Past the record's own TTL the cache may not answer, and the stub is gone - so the
        // answer is gone too. The first version of this test asked at 1_100 with a 60 second
        // record and blamed the cache; "fresh" is what the record said, not what the caller
        // wanted.
        assert_eq!(r.resolve_ech("secure.example", 1_100), None);
        handle.join().expect("stub");

        // A name whose answer is an address publishes no ECH - which is a `None` and not a
        // failure, because connecting without a config is the ordinary path.
        let (at, handle) = stub(1, 0, [1, 2, 3, 4], 60);
        let mut ups = Upstreams::new();
        ups.push_over(Pool::System, at, Transport::Udp);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        assert_eq!(r.resolve_ech("plain.example", 1_000), None);
        handle.join().expect("stub");

        // And no upstream at all is also just `None`: there is nothing to connect to anyway.
        let mut r = Resolver::new(Upstreams::new());
        assert_eq!(r.resolve_ech("secure.example", 1_000), None);
    }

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
                let mut reply = answer(query, addr, ttl);
                let id = u16::from_be_bytes([query[0], query[1]]).wrapping_add(id_delta as u16);
                reply[..2].copy_from_slice(&id.to_be_bytes());
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, handle)
    }

    /// A resolver that truncates over UDP and answers the same question over TCP, on one
    /// address - which is how a real one behaves when the answer outgrows a datagram.
    fn truncating_stub(
        addr: [u8; 4],
        ttl: u32,
    ) -> (SocketAddr, thread::JoinHandle<()>, thread::JoinHandle<()>) {
        let tcp = TcpListener::bind("127.0.0.1:0").expect("bind tcp stub");
        let at = tcp.local_addr().expect("addr");
        // The same port on the other protocol: that is what "ask the same server again"
        // means, and what the retry has to find.
        let udp = UdpSocket::bind(at).expect("bind udp beside it");
        let udp_handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            let Ok((n, from)) = udp.recv_from(&mut buf) else {
                return;
            };
            let query = &buf[..n];
            let mut reply = Vec::new();
            reply.extend_from_slice(&query[..2]); // the id
            reply.extend_from_slice(&0x8380u16.to_be_bytes()); // QR|TC|RD|RA
            reply.extend_from_slice(&1u16.to_be_bytes());
            reply.extend_from_slice(&[0u8; 6]); // and no answers
            reply.extend_from_slice(&query[12..]);
            let _ = udp.send_to(&reply, from);
        });
        let tcp_handle = thread::spawn(move || {
            let Ok((mut conn, _)) = tcp.accept() else {
                return;
            };
            let mut len_buf = [0u8; 2];
            if conn.read_exact(&mut len_buf).is_err() {
                return;
            }
            let mut query = vec![0u8; usize::from(u16::from_be_bytes(len_buf))];
            if conn.read_exact(&mut query).is_err() {
                return;
            }
            let reply = answer(&query, addr, ttl);
            let mut framed = Vec::with_capacity(2 + reply.len());
            framed.extend_from_slice(&(reply.len() as u16).to_be_bytes());
            framed.extend_from_slice(&reply);
            let _ = conn.write_all(&framed);
        });
        (at, udp_handle, tcp_handle)
    }

    /// A stream-only stub: a query that arrives over UDP has nowhere to land, so a
    /// lookup that succeeds proves the transport was honoured.
    fn tcp_stub(addr: [u8; 4], ttl: u32) -> (SocketAddr, thread::JoinHandle<()>) {
        let tcp = TcpListener::bind("127.0.0.1:0").expect("bind tcp stub");
        let at = tcp.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let Ok((mut conn, _)) = tcp.accept() else {
                return;
            };
            let mut len_buf = [0u8; 2];
            if conn.read_exact(&mut len_buf).is_err() {
                return;
            }
            let mut query = vec![0u8; usize::from(u16::from_be_bytes(len_buf))];
            if conn.read_exact(&mut query).is_err() {
                return;
            }
            let reply = answer(&query, addr, ttl);
            let mut framed = Vec::with_capacity(2 + reply.len());
            framed.extend_from_slice(&(reply.len() as u16).to_be_bytes());
            framed.extend_from_slice(&reply);
            let _ = conn.write_all(&framed);
        });
        (at, handle)
    }

    fn resolver(server: SocketAddr) -> Resolver {
        let mut ups = Upstreams::new();
        ups.push(Pool::System, server);
        // Short, because the tests that prove a lookup did *not* happen would
        // otherwise wait out a real timeout.
        Resolver::new(ups).with_timeout(Duration::from_millis(200))
    }

    /// The fallback order is the engine's, and it is the order the pool names are
    /// declared in rather than the order they were configured.
    #[test]
    fn the_pool_order_is_the_order_the_engine_consults() {
        let mut ups = Upstreams::new();
        let at = |p: u16| SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), p));
        // Configured back to front, so a pass cannot come from insertion order.
        ups.push(Pool::Fallback, at(5));
        ups.push(Pool::Alter, at(4));
        ups.push(Pool::Assign, at(3));
        ups.push(Pool::Direct, at(2));
        ups.push(Pool::System, at(1));
        let ports: Vec<u16> = ups.order().iter().map(|u| u.at.port()).collect();
        assert_eq!(ports, vec![1, 2, 3, 4, 5]);
        // A bare push means UDP; the transport still has to survive the ordering, or a
        // pool configured for TCP would quietly be asked over UDP.
        assert!(ups.order().iter().all(|u| u.transport == Transport::Udp));
        ups.push_over(Pool::Fallback, at(6), Transport::Tcp);
        assert_eq!(
            ups.order().pop().expect("an upstream").transport,
            Transport::Tcp,
            "the transport travels with its server"
        );
        // And so do the TLS parameters, which are part of what a server *is* here.
        ups.push_dot(Pool::System, at(7), "dot.example", "/tmp/ca.der");
        let dot = ups
            .order()
            .into_iter()
            .find(|u| u.transport == Transport::Tls)
            .expect("the TLS one");
        assert_eq!(dot.at.port(), 7, "found by transport, not by position");
        assert_eq!(dot.sni, "dot.example");
        assert_eq!(dot.ca.as_deref(), Some("/tmp/ca.der"));
        assert!(!ups.is_empty());
        assert!(Upstreams::new().is_empty());
    }

    /// A truncated answer is asked for again over TCP, and the whole one comes back.
    ///
    /// This is the difference between "UDP only" and "correct": TC means the answer did
    /// not fit a datagram, and both RFC 1035 §4.2.2 and the engine's
    /// `fallbackTransportForQuery:` ask the same server again the other way. Before this the
    /// path reported "the TCP retry is not implemented" and the caller got nothing at all.
    #[test]
    fn a_truncated_answer_is_asked_for_again_over_tcp() {
        let (at, udp_handle, tcp_handle) = truncating_stub([198, 18, 0, 8], 60);
        let mut r = resolver(at);
        let response = r.resolve("big.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.question, "big.test");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 8)]);
        assert!(!response.truncated, "the answer that came back is whole");
        udp_handle.join().expect("udp stub");
        tcp_handle.join().expect("tcp stub");
    }

    /// An upstream configured for TCP is asked over TCP: the stub has no datagram side, so a
    /// query that went out over UDP could not be answered at all.
    #[test]
    fn a_tcp_upstream_is_asked_over_tcp() {
        let (at, handle) = tcp_stub([198, 18, 0, 9], 60);
        let mut ups = Upstreams::new();
        ups.push_over(Pool::System, at, Transport::Tcp);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let response = r.resolve("stream.test", dns::TYPE_A, 0).expect("resolve");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(198, 18, 0, 9)]);
        handle.join().expect("tcp stub");
    }

    /// A forwarded query is answered as asked, and the address the answer names is
    /// remembered - which is what lets a later connection to it still be matched by name.
    #[test]
    fn a_forwarded_answer_is_remembered_by_address() {
        let (at, handle) = stub(1, 0, [203, 0, 113, 9], 60);
        let mut r = resolver(at);
        let query = dns::query_a(0x2468, "real.example").expect("query");

        let reply = r.forward(&query, 0).expect("forwarded");
        let parsed = dns::parse(&reply).expect("a real answer");
        assert_eq!(parsed.id, 0x2468, "the client's own id came back");
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(203, 0, 113, 9)]);
        assert_eq!(
            r.name_of(Ipv4Addr::new(203, 0, 113, 9), 0),
            Some("real.example"),
            "the address is remembered for its name"
        );
        assert_eq!(r.remembered(), 1);
        // Past the TTL the address stops standing for the name, exactly as the fake pool does.
        assert_eq!(r.name_of(Ipv4Addr::new(203, 0, 113, 9), 60), None);
        handle.join().expect("stub");
    }

    /// A reply that is not an answer to the question asked never becomes one.
    ///
    /// The exchange reads until the id matches - that is what `exchange_udp` is for - so a
    /// reply carrying someone else's id is not handed up at all, and `forward`'s own check is
    /// the second lock on the same door rather than the only one. What matters for the caller is
    /// that nothing was remembered from it: an address that only a forged reply named must not
    /// become the name a later connection is dialled as.
    #[test]
    fn a_forwarded_reply_with_the_wrong_id_is_not_accepted() {
        let (at, handle) = stub(1, 7, [203, 0, 113, 10], 60);
        let mut r = resolver(at);
        let query = dns::query_a(0x1111, "wrong.example").expect("query");
        assert!(
            r.forward(&query, 0).is_err(),
            "an answer to a different question is not an answer"
        );
        assert_eq!(r.remembered(), 0, "and nothing was remembered from it");
        handle.join().expect("stub");
    }

    /// A TLS upstream without the two things that make TLS mean anything is a configuration
    /// error that says so, rather than a connection that quietly goes out unverified.
    #[test]
    fn a_tls_upstream_needs_a_name_and_a_ca() {
        let at: SocketAddr = "127.0.0.1:853".parse().expect("addr");
        let query = dns::query_a(1, "needs.example").expect("query");
        let bare = Upstream {
            at,
            transport: Transport::Tls,
            sni: String::new(),
            ca: None,
        };
        let e = exchange_tls(&bare, &query, Duration::from_millis(50)).err();
        // Nothing is listening on 853 either, so the *reason* is what is under test: the
        // parameters are checked before a socket is opened.
        let e = e.expect("refused").to_string();
        assert!(e.contains("CA"), "got: {e}");

        let no_name = Upstream {
            ca: Some("/tmp/absent.der".into()),
            ..bare
        };
        let e = exchange_tls(&no_name, &query, Duration::from_millis(50))
            .expect_err("refused")
            .to_string();
        assert!(e.contains("name"), "got: {e}");
    }

    /// The same gate over TLS: the node mints a certificate for itself, writes the CA out, and
    /// serves DNS inside the handshake - so this is what proves the framing *and* the pinned
    /// certificate rather than merely that a stream opened. Run by scripts/interop.sh.
    ///
    /// Named so that the DNS filter used by the UDP/TCP segment does not pick it up: that
    /// segment asserts how many tests ran, and a name that drifted into it would make the count
    /// lie.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_name_resolves_over_dot_through_the_go_node() {
        let addr = std::env::var("SHADOWCORE_DNS_INTEROP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");
        let ca = std::env::var("SHADOWCORE_DNS_DOT_CERT").expect("set the CA to pin");

        let server: SocketAddr = addr.parse().expect("host:port");
        let mut ups = Upstreams::new();
        ups.push_dot(Pool::System, server, "shadowcore.test", &ca);
        let mut r = Resolver::new(ups);

        let response = r.resolve(&name, dns::TYPE_A, 0).expect("resolve over tls");
        assert_eq!(response.question, name, "the question came back whole");
        assert_eq!(
            response.addresses(),
            vec![want],
            "the Go node's answer inside TLS"
        );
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
            .expect_err("accepted");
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
        ups.push(Pool::Fallback, at);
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
            .expect_err("no upstream");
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

    /// The ECH config a name publishes crosses from the Go node's hand-written HTTPS record into
    /// this reader, with the ALPN list beside it: two implementations of the RFC 9460 layout
    /// agreeing on the same bytes, neither of them the codec alone.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn the_ech_config_comes_through_the_go_dns_node() {
        let addr = std::env::var("SHADOWCORE_DNS_INTEROP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let at: SocketAddr = addr.parse().expect("host:port");
        let mut ups = Upstreams::new();
        ups.push_over(Pool::System, at, Transport::Udp);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));

        // The bytes the Go node publishes, pinned here rather than handed over in the environment:
        // a variable read from both sides could agree on a wrong value and still pass.
        let want = [
            0x00, 0x0E, 0xFE, 0x0D, 0x00, 0x0A, b'S', b'H', b'A', b'D', b'O', b'W', b'C', b'O',
            b'R', b'E',
        ];
        let got = r.resolve_ech(&name, 0).expect("the node published one");
        assert_eq!(got, want, "byte for byte, as the node wrote it");

        // And the ALPN list came along in the record, so the parameters beside `ech` were walked
        // rather than skipped over to.
        let response = r.resolve(&name, dns::TYPE_HTTPS, 0).expect("the record");
        match &response.answers[0].rdata {
            dns::RData::Https(https) => {
                assert_eq!(https.priority, 1);
                assert_eq!(https.alpn(), vec!["h2"]);
            }
            other => panic!("expected an HTTPS record, got {other:?}"),
        }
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
        ups.push(Pool::System, server);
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

    /// The same gate over the TCP transport, where the two-byte length prefix has to be
    /// right for the node to answer at all - so this is what proves the framing, not just
    /// that a stream was opened. Run by scripts/interop.sh.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_name_resolves_through_the_go_dns_node_over_tcp() {
        let addr = std::env::var("SHADOWCORE_DNS_INTEROP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");

        let server: SocketAddr = addr.parse().expect("host:port");
        let mut ups = Upstreams::new();
        ups.push_over(Pool::System, server, Transport::Tcp);
        let mut r = Resolver::new(ups);

        let response = r.resolve(&name, dns::TYPE_A, 0).expect("resolve over tcp");
        assert_eq!(response.question, name, "the question came back whole");
        assert_eq!(
            response.addresses(),
            vec![want],
            "the Go node's answer over TCP"
        );
    }
}
