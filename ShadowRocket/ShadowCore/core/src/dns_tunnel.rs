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
    /// DNS inside HTTPS (`DLWDohSocket` of §6.8): the query is the body of a POST and the answer is
    /// the body of the reply. See `exchange_doh` for why this is HTTP/1.1 and what that gives up.
    Doh,
    /// DNS inside QUIC (`ngtcp2`'s family, §6.4): RFC 9250, one client-initiated bidirectional stream
    /// per query. See `quic.rs` for what the RFC fixes and what the shape here gives up.
    Doq,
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

    /// Add a resolver reached over HTTPS (`DLWDohSocket`).
    ///
    /// The same three things DoT needs, because it is the same server reached a different way; the
    /// path is `/dns-query`, which is the RFC's own URI template rather than a setting this kernel
    /// made up (see `exchange_doh`).
    pub fn push_doh(&mut self, pool: Pool, server: SocketAddr, sni: &str, ca: &str) {
        self.pools.entry(pool).or_default().push(Upstream {
            at: server,
            transport: Transport::Doh,
            sni: sni.to_string(),
            ca: Some(ca.to_string()),
        });
    }

    /// Add a resolver reached over QUIC (RFC 9250).
    ///
    /// The same pair as DoT and DoH, for the same reason: a QUIC handshake checks a certificate too,
    /// and this kernel pins the anchor rather than reading a public store.
    pub fn push_doq(&mut self, pool: Pool, server: SocketAddr, sni: &str, ca: &str) {
        self.pools.entry(pool).or_default().push(Upstream {
            at: server,
            transport: Transport::Doq,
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
    /// The DoH connections that are kept, one per upstream.
    ///
    /// RFC 8484 §5.2 argues for HTTP/2 over HTTP/1.1 for parallelism and header compression across
    /// many queries - and that argument only holds on a connection that outlives one query. A fresh
    /// connection per query would cost an extra round trip and compress nothing, which is why this is
    /// kept here rather than opened inside the exchange.
    doh: HashMap<SocketAddr, Kept>,
    /// The QUIC connections that are kept, one per upstream.
    ///
    /// RFC 9250 §5.5.1 expects exactly this: a client keeps its connection and adds a stream per
    /// query, which is also what the engine's QUIC stack does. A connection per query would be
    /// correct and a handshake slower, and the count is exposed for a test rather than trusted.
    doq: HashMap<SocketAddr, crate::quic::Doq>,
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
            doh: HashMap::new(),
            doq: HashMap::new(),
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
    /// to *its* question - and the reply has to carry that id back, or it is not an answer. DoH is
    /// the one transport that changes that, and only on the wire: see below.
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
            // RFC 8484 §4.1.1 applies to a forwarded query as much as to one this device asked
            // itself: the wire carries a DNS ID of 0 and HTTP carries the correlation. The client's
            // own id goes back on the reply before it is handed over, and the check below is made
            // against what was actually on the wire.
            let mut attempt = query.to_vec();
            let zero_id = matches!(upstream.transport, Transport::Doh | Transport::Doq);
            if zero_id {
                attempt[..2].copy_from_slice(&0u16.to_be_bytes());
            }
            let reply = match upstream.transport {
                Transport::Udp => exchange_udp(upstream.at, &attempt, self.timeout),
                Transport::Tcp => exchange_tcp(upstream.at, &attempt, self.timeout),
                Transport::Tls => exchange_tls(&upstream, &attempt, self.timeout),
                Transport::Doh => self.doh_exchange(&upstream, &attempt),
                Transport::Doq => self.doq_exchange(&upstream, &attempt),
            };
            match reply {
                Ok(mut reply) => {
                    let expected = if zero_id { 0 } else { id };
                    match dns::parse(&reply) {
                        Ok(parsed) if parsed.id == expected => {
                            if zero_id {
                                reply[..2].copy_from_slice(&id.to_be_bytes());
                            }
                            self.remember(&parsed, now);
                            return Ok(reply);
                        }
                        Ok(other) => last = format!("{label}: the reply carried id {}", other.id),
                        Err(e) => last = format!("{label}: {e}"),
                    }
                }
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

    /// How many DoH connections are being kept, which is what says whether queries are sharing one.
    pub fn doh_connections(&self) -> usize {
        self.doh.len()
    }

    /// How many QUIC connections are kept, so "one connection, many queries" is a count a test can
    /// read rather than a shape it has to trust.
    #[cfg(test)]
    pub fn doq_connections(&self) -> usize {
        self.doq.len()
    }

    /// A DoH query, preferring HTTP/2 the way RFC 8484 §5.2 does.
    ///
    /// HTTP/2 first, on a connection that is kept between queries. A server that does not speak it
    /// fails the handshake before any question is asked, and §5.2 allows the earlier version - "earlier
    /// versions of HTTP are capable of conveying the semantic requirements of DoH" - so the fallback is
    /// HTTP/1.1 on a connection of its own.
    fn doh_exchange(&mut self, upstream: &Upstream, query: &[u8]) -> io::Result<Vec<u8>> {
        match self.doh_over_h2(upstream, query)? {
            OverH2::Answer(answer) => Ok(answer),
            OverH2::NoH2 => exchange_doh(upstream, query, self.timeout),
        }
    }

    /// One query over the kept HTTP/2 connection, reconnecting once if it turned out to be closed.
    fn doh_over_h2(&mut self, upstream: &Upstream, query: &[u8]) -> io::Result<OverH2> {
        let headers = doh_headers(upstream, query.len());
        let borrowed: Vec<(&str, &str)> = headers
            .iter()
            .map(|(name, value)| (*name, value.as_str()))
            .collect();
        let first = match self.kept_h2(upstream)? {
            Some(kept) => kept.conn.request(&borrowed, query),
            None => return Ok(OverH2::NoH2),
        };
        let response = match first {
            Ok(response) => response,
            // A kept connection can be closed while it is idle, which is not a failure of the question:
            // it is dropped and the whole attempt made once more, on a fresh connection.
            Err(_) => {
                self.doh.remove(&upstream.at);
                match self.kept_h2(upstream)? {
                    Some(kept) => kept.conn.request(&borrowed, query)?,
                    None => return Ok(OverH2::NoH2),
                }
            }
        };
        Ok(OverH2::Answer(doh_body(response)?))
    }

    /// The kept HTTP/2 connection to this upstream, opening one when there is none.
    ///
    /// `None` means the server would not agree to `h2`, which is a decision about the transport and
    /// not a failure of the question.
    fn kept_h2(&mut self, upstream: &Upstream) -> io::Result<Option<&mut Kept>> {
        let open = match self.doh.get(&upstream.at) {
            Some(kept) => !kept.matches(upstream),
            None => true,
        };
        if open {
            self.doh.remove(&upstream.at);
            let timeout = self.timeout;
            match connect_h2(upstream, timeout)? {
                Some(kept) => {
                    self.doh.insert(upstream.at, kept);
                }
                None => return Ok(None),
            }
        }
        Ok(self.doh.get_mut(&upstream.at))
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

    /// One query over the connection this resolver keeps for that upstream.
    ///
    /// The upstream's pinned CA and the name its certificate must carry are required here rather than
    /// at the call site, so a config that names a QUIC resolver without them is refused instead of
    /// being dialled without a check.
    fn doq_exchange(&mut self, upstream: &Upstream, query: &[u8]) -> io::Result<Vec<u8>> {
        let ca = upstream.ca.clone().ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::InvalidInput,
                "a QUIC upstream needs the CA to pin",
            )
        })?;
        if upstream.sni.is_empty() {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "a QUIC upstream needs the name its certificate must carry",
            ));
        }
        if let std::collections::hash_map::Entry::Vacant(slot) = self.doq.entry(upstream.at) {
            let doq = crate::quic::Doq::new(&ca).map_err(io::Error::other)?;
            slot.insert(doq);
        }
        let timeout = self.timeout;
        let doq = self
            .doq
            .get(&upstream.at)
            .ok_or_else(|| io::Error::other("the QUIC connection went missing"))?;
        exchange_doq(doq, upstream, query, timeout)
    }

    fn ask(&mut self, upstream: &Upstream, name: &str, qtype: u16) -> Result<Response, String> {
        let id = dns::random_id();
        let mut query = dns::query(id, name, qtype)?;
        // RFC 8484 §4.1.1: a DoH client SHOULD put a DNS ID of 0 in every request, because HTTP is
        // what correlates the reply with the request - and a varying id would make two clients'
        // identical questions cache separately. The id the caller needs goes back on below.
        //
        // RFC 9250 §4.2.1 is stricter for DoQ and says MUST: the stream is the correlation there, so
        // an id would be a second one, free to disagree with the first.
        if matches!(upstream.transport, Transport::Doh | Transport::Doq) {
            query[..2].copy_from_slice(&0u16.to_be_bytes());
        }
        let answer = match upstream.transport {
            Transport::Udp => exchange_udp(upstream.at, &query, self.timeout),
            Transport::Tcp => exchange_tcp(upstream.at, &query, self.timeout),
            Transport::Tls => exchange_tls(upstream, &query, self.timeout),
            Transport::Doh => self.doh_exchange(upstream, &query),
            Transport::Doq => self.doq_exchange(upstream, &query),
        }
        .map_err(|e| e.to_string())?;
        let mut response = dns::parse(&answer)?;
        // A response that does not carry the question's id is not an answer to this question, and
        // taking it would be how a forged reply gets into the cache. For DoH the id the request
        // carried is 0, so that is what the check is against - and then the caller's own id goes
        // back on, because everything above this line treats the id as the correlation.
        let expected = if matches!(upstream.transport, Transport::Doh | Transport::Doq) {
            0
        } else {
            id
        };
        if response.id != expected {
            return Err(format!(
                "the reply carried id {} and the query carried {expected}",
                response.id
            ));
        }
        if matches!(upstream.transport, Transport::Doh | Transport::Doq) {
            response.id = id;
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
                Transport::Tcp | Transport::Tls | Transport::Doh | Transport::Doq => {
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
    let mut stream = tls_session(upstream, timeout)?;
    framed(&mut stream, query)
}

/// One query over QUIC, on a connection the resolver keeps (RFC 9250 §5.5.1).
///
/// The connection is opened on the first query to an upstream and reused after that, which is the
/// engine's shape and the RFC's; `Doq::ask` is the one place that knows how a stream carries a
/// query.
fn exchange_doq(
    doq: &crate::quic::Doq,
    upstream: &Upstream,
    query: &[u8],
    timeout: Duration,
) -> io::Result<Vec<u8>> {
    doq.ask(upstream.at, &upstream.sni, query, timeout)
        .map_err(io::Error::other)
}

/// A TLS session to an upstream, with the CA pinned and the name its certificate must carry.
///
/// DoT and DoH need exactly this and need it *before* they differ: what goes on inside the session
/// is the whole difference between them, and the trust decision is not allowed to differ at all -
/// this device pins the CA everywhere a certificate is checked.
fn tls_session(upstream: &Upstream, timeout: Duration) -> io::Result<crate::tls::TlsStream> {
    tls_session_alpn(upstream, timeout, &[])
}

/// The same session, offering `alpn` as the protocols this client speaks.
fn tls_session_alpn(
    upstream: &Upstream,
    timeout: Duration,
    alpn: &[&str],
) -> io::Result<crate::tls::TlsStream> {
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
    crate::tls::connect_with_alpn(stream, &upstream.sni, roots, alpn)
}

/// A TLS session that agreed to speak HTTP/2, or `None` when the server would not.
///
/// The agreement is *read back* rather than assumed, because rustls does not make it a condition of the
/// handshake: a server that answers with no ALPN at all leaves the session usable, and sending an HTTP/2
/// preface down a connection whose peer never named a protocol is exactly the confusion this check
/// prevents (the first version of this did not check, and an HTTP/1.1 server answered by refusing a
/// request line beginning "PRI * HTTP/2.0"). A server that names a protocol the client did not offer
/// fails the handshake instead, which is the other way this comes out as `None`.
fn connect_h2(upstream: &Upstream, timeout: Duration) -> io::Result<Option<Kept>> {
    let stream = match tls_session_alpn(upstream, timeout, &["h2"]) {
        Ok(stream) => stream,
        Err(e) if crate::tls::no_application_protocol(&e) => return Ok(None),
        Err(e) => return Err(e),
    };
    if stream.alpn().as_deref() != Some(b"h2") {
        return Ok(None);
    }
    let conn = crate::h2::Conn::new(stream)?;
    Ok(Some(Kept::new(upstream, conn)))
}

/// What came of trying to carry a query over HTTP/2.
enum OverH2 {
    /// The answer, off a connection that stays open for the next query.
    Answer(Vec<u8>),
    /// The server does not speak HTTP/2: a decision about the transport, not a failure.
    NoH2,
}

/// A DoH connection that is being kept, and the trust decision it was opened under.
///
/// The decision travels with the connection because it is what the pin was checked against: an
/// upstream whose name or CA has changed is a different upstream, and the kept connection has to be
/// replaced rather than reused.
struct Kept {
    sni: String,
    ca: String,
    conn: crate::h2::Conn<crate::tls::TlsStream>,
}

impl Kept {
    fn new(upstream: &Upstream, conn: crate::h2::Conn<crate::tls::TlsStream>) -> Kept {
        Kept {
            sni: upstream.sni.clone(),
            ca: upstream.ca.clone().unwrap_or_default(),
            conn,
        }
    }

    fn matches(&self, upstream: &Upstream) -> bool {
        self.sni == upstream.sni && self.ca == upstream.ca.clone().unwrap_or_default()
    }
}

/// The headers for one DoH query over HTTP/2.
///
/// The same things the HTTP/1.1 path sends, in HTTP/2's spelling: the pseudo-headers replace the
/// request line and the `Host` header (RFC 7540 §8.1.2.3), the path is RFC 8484's own URI template,
/// and both media types are named as it requires.
fn doh_headers(upstream: &Upstream, len: usize) -> Vec<(&'static str, String)> {
    vec![
        (":method", "POST".to_string()),
        (":scheme", "https".to_string()),
        (":path", "/dns-query".to_string()),
        (":authority", upstream.sni.clone()),
        ("content-type", "application/dns-message".to_string()),
        ("accept", "application/dns-message".to_string()),
        ("content-length", len.to_string()),
    ]
}

/// The body of a DoH reply, once its status says it is one.
///
/// The same rule the HTTP/1.1 reader follows: only 2xx is an answer to this request, and a redirect is
/// not followed, because RFC 8484 §5.3 has the client establish that the URI it chose is the one to
/// use.
fn doh_body(response: crate::h2::Response) -> io::Result<Vec<u8>> {
    match response.status() {
        Some(status) if (200..300).contains(&status) => Ok(response.body),
        other => Err(io::Error::new(
            io::ErrorKind::InvalidData,
            format!(
                "the server answered :status {}",
                other.map_or_else(|| "and it did not say".to_string(), |s| s.to_string())
            ),
        )),
    }
}

/// One DoH exchange: the query as the body of a POST, the answer as the body of the reply.
///
/// RFC 8484 defines this, and the version it settles is worth stating rather than assuming: §5.2
/// says HTTP/2 is the minimum *recommended* version and that "earlier versions of HTTP are capable
/// of conveying the semantic requirements of DoH". So this is HTTP/1.1 - a conformant client, not
/// an approximation - and what is given up is exactly what §5.2 gives it up for: parallelism and
/// header compression across many queries, which one query on one connection does not need.
///
/// What the RFC *does* require is on the wire here: POST to the server's URI (its template is
/// `https://server/dns-query{?dns}`, so the path is `/dns-query`), `content-type` and `accept` both
/// `application/dns-message`, and a `Host` header naming the server.
fn exchange_doh(upstream: &Upstream, query: &[u8], timeout: Duration) -> io::Result<Vec<u8>> {
    // The Host header is the name the certificate is for: this device already requires an HTTPS
    // upstream to name one (that is what the pin is checked against), and inventing a second name
    // for the same server would be a second thing to get wrong.
    let host = upstream.sni.clone();
    let mut stream = tls_session(upstream, timeout)?;

    let mut request = Vec::with_capacity(query.len() + 192);
    request.extend_from_slice(
        format!(
            "POST /dns-query HTTP/1.1\r\nhost: {host}\r\naccept: application/dns-message\r\n\
             content-type: application/dns-message\r\ncontent-length: {}\r\n\r\n",
            query.len()
        )
        .as_bytes(),
    );
    request.extend_from_slice(query);
    stream.write_all(&request)?;
    read_doh_response(&mut stream)
}

/// Read one HTTP/1.1 response: its status line, its headers, and the body they describe.
fn read_doh_response<S: Read>(stream: &mut S) -> io::Result<Vec<u8>> {
    let head = read_head(stream)?;
    let head = String::from_utf8_lossy(&head).into_owned();
    let mut lines = head.split("\r\n");
    let status = lines.next().unwrap_or_default().to_string();
    // Only 2xx is an answer to this request. A redirect in particular is not followed: RFC 8484
    // §5.3 makes the client establish that the URI it chose is the one to use, and following a
    // redirect would be accepting a different server's word for that.
    if !(status.starts_with("HTTP/1.1 2") || status.starts_with("HTTP/1.0 2")) {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            format!("the server answered {status:?}"),
        ));
    }
    let mut length: Option<usize> = None;
    for line in lines {
        let Some((name, value)) = line.split_once(':') else {
            continue;
        };
        match name.trim().to_ascii_lowercase().as_str() {
            "content-length" => {
                length = Some(value.trim().parse().map_err(|_| {
                    io::Error::new(
                        io::ErrorKind::InvalidData,
                        format!("a content-length of {:?}", value.trim()),
                    )
                })?);
            }
            // Chunked is legal HTTP and this reader does not implement it, so it says so rather
            // than reading chunk sizes as if they were DNS.
            "transfer-encoding" if value.trim().eq_ignore_ascii_case("chunked") => {
                return Err(io::Error::new(
                    io::ErrorKind::Unsupported,
                    "the server used chunked transfer-encoding, which this reader does not implement",
                ));
            }
            _ => {}
        }
    }
    match length {
        Some(len) => {
            let mut body = vec![0u8; len];
            stream.read_exact(&mut body)?;
            Ok(body)
        }
        // Neither a length nor chunking: the body runs to the end of the connection, which is the
        // third thing HTTP/1.1 allows and the last one left here.
        None => {
            let mut body = Vec::new();
            stream.read_to_end(&mut body)?;
            Ok(body)
        }
    }
}

/// The header block, up to and including the empty line that ends it.
///
/// Read a byte at a time on purpose: byte reads cannot run past the end of the headers into the
/// body, and a DNS request's headers are a couple of hundred bytes. A peer that never ends its
/// headers is an error rather than a reason to keep growing.
fn read_head<S: Read>(stream: &mut S) -> io::Result<Vec<u8>> {
    const MAX_HEAD: usize = 16 * 1024;
    let mut head = Vec::with_capacity(256);
    let mut byte = [0u8; 1];
    while head.len() < MAX_HEAD {
        stream.read_exact(&mut byte)?;
        head.push(byte[0]);
        if head.ends_with(b"\r\n\r\n") {
            return Ok(head);
        }
    }
    Err(io::Error::new(
        io::ErrorKind::InvalidData,
        "the response headers never ended",
    ))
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

    /// The HTTP reader, over bytes, without a socket: what a reply has to look like to be taken as
    /// an answer, and what it looks like when it is not one.
    #[test]
    fn an_http_response_is_read_only_when_it_is_one() {
        let body: &[u8] = &[0x12, 0x34, 0x00, 0x00];
        let ok: &[u8] =
            b"HTTP/1.1 200 OK\r\ncontent-type: application/dns-message\r\ncontent-length: 4\r\n\r\n\x12\x34\x00\x00";
        assert_eq!(read_doh_response(&mut &ok[..]).expect("a 200"), body);

        // A header name's case is not part of it, and a body with no length runs to the end.
        let upper: &[u8] = b"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\n\x12\x34\x00\x00";
        assert_eq!(read_doh_response(&mut &upper[..]).expect("a 200"), body);
        let bare: &[u8] = b"HTTP/1.1 200 OK\r\n\r\nanything at all";
        assert_eq!(
            read_doh_response(&mut &bare[..]).expect("no length"),
            b"anything at all"
        );

        // A status that is not 2xx is not an answer. A redirect in particular is not followed, and
        // the error says which status it was rather than only that something went wrong.
        let redirect: &[u8] = b"HTTP/1.1 301 Moved Permanently\r\nlocation: /elsewhere\r\n\r\n";
        let err = read_doh_response(&mut &redirect[..]).expect_err("a redirect");
        assert!(err.to_string().contains("301"), "got: {err}");

        // A length that is not a number, and a body shorter than the length it declared: the second
        // is the one that matters, because taking a short body would hand half a DNS message to the
        // parser and look like a decoding bug.
        let bad: &[u8] = b"HTTP/1.1 200 OK\r\ncontent-length: many\r\n\r\n";
        let err = read_doh_response(&mut &bad[..]).expect_err("a bad length");
        assert!(err.to_string().contains("content-length"), "got: {err}");
        let short: &[u8] = b"HTTP/1.1 200 OK\r\ncontent-length: 4\r\n\r\n\x01\x02";
        let err = read_doh_response(&mut &short[..]).expect_err("a short body");
        assert_eq!(err.kind(), io::ErrorKind::UnexpectedEof);

        // Chunked is legal HTTP and is not implemented, so it is refused by name instead of being
        // read as if the chunk sizes were DNS.
        let chunked: &[u8] =
            b"HTTP/1.1 200 OK\r\ntransfer-encoding: chunked\r\n\r\n4\r\nab\r\n0\r\n\r\n";
        let err = read_doh_response(&mut &chunked[..]).expect_err("chunked");
        assert!(err.to_string().contains("chunked"), "got: {err}");

        // Headers that never end stop at the bound; a peer that just stops is an EOF.
        let mut never: Vec<u8> = b"HTTP/1.1 200 OK\r\n".to_vec();
        never.extend(std::iter::repeat_n(b'x', 20_000));
        let err = read_doh_response(&mut &never[..]).expect_err("no end");
        assert!(err.to_string().contains("never ended"), "got: {err}");
        let cut: &[u8] = b"HTTP/1.1 200 OK\r\nx: y\r\n";
        let err = read_doh_response(&mut &cut[..]).expect_err("a short read");
        assert_eq!(err.kind(), io::ErrorKind::UnexpectedEof);
    }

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
        // The two sockets must share a port - "ask the same server again" is what the retry has to
        // find - but a port the kernel just handed a TCP socket is **not** reserved for this
        // process's next UDP bind: anything else binding UDP in between takes it. That window is how
        // this helper flaked once (the `expect` below was the failure), so the pair is taken again
        // until both halves come up on one number. What is being avoided is a port somebody else
        // holds, which is not a defect in anything under test.
        let (tcp, at, udp) = loop {
            let tcp = TcpListener::bind("127.0.0.1:0").expect("bind tcp stub");
            let at = tcp.local_addr().expect("addr");
            match UdpSocket::bind(at) {
                Ok(udp) => break (tcp, at, udp),
                Err(_) => continue,
            }
        };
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
        // The generous allowance on purpose, and not `resolver(at)`'s 200ms: that short one is for
        // the tests this file uses it for - the ones that assert a lookup did *not* happen, where a
        // long wait would be the assertion. This test expects two exchanges to succeed (one datagram,
        // then a connection), and on a loaded machine 200ms is not a bound such a test should be held
        // to: a transient window should cost a slower pass, not a spurious failure.
        let mut ups = Upstreams::new();
        ups.push(Pool::System, at);
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(5));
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

    /// The DoQ path against the Go node, whose peer is quic-go - a QUIC stack nobody here wrote.
    ///
    /// Two names, one connection: RFC 9250 §5.5.1's shape is what the count asserts on this side, and
    /// the node's own log is the other half of the evidence (one connection, a stream per query). Two
    /// *different* names on purpose, because the resolver caches answers and a repeat would never
    /// reach the wire.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_name_resolves_over_doq_through_the_go_node() {
        let addr = std::env::var("SHADOWCORE_DNS_INTEROP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");
        let ca = std::env::var("SHADOWCORE_DNS_DOQ_CERT").expect("set the CA to pin");

        let server: SocketAddr = addr.parse().expect("host:port");
        let mut ups = Upstreams::new();
        ups.push_doq(Pool::System, server, "shadowcore.test", &ca);
        let mut r = Resolver::new(ups);

        for (round, asked) in [format!("one.{name}"), format!("two.{name}")]
            .iter()
            .enumerate()
        {
            let response = r
                .resolve(asked, dns::TYPE_A, 0)
                .unwrap_or_else(|e| panic!("round {round} over quic: {e}"));
            assert_eq!(
                response.question, *asked,
                "round {round}: the question came back"
            );
            assert_eq!(
                response.addresses(),
                vec![want],
                "round {round}: the Go node's answer inside QUIC"
            );
        }
        assert_eq!(
            r.doq_connections(),
            1,
            "two queries were asked on one kept QUIC connection, which is §5.5.1's shape"
        );
    }

    /// The DoH path against the Go node, where the evidence is the peer's reading of the request
    /// rather than this side's idea of what it sent: the node answers only a POST to `/dns-query`
    /// with both media types named and a DNS ID of 0 (RFC 8484 §4.1.1).
    ///
    /// The forwarded query is the one that shows the id handling - it arrives with the client's id,
    /// goes out as 0, and comes back with the client's id restored.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_name_resolves_over_doh_through_the_go_node() {
        let addr = std::env::var("SHADOWCORE_DNS_INTEROP").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");
        let ca = std::env::var("SHADOWCORE_DNS_DOH_CERT").expect("set the CA to pin");

        let server: SocketAddr = addr.parse().expect("host:port");
        let mut ups = Upstreams::new();
        ups.push_doh(Pool::System, server, "shadowcore.test", &ca);
        let mut r = Resolver::new(ups);

        let response = r
            .resolve(&name, dns::TYPE_A, 0)
            .expect("resolve over https");
        assert_eq!(response.question, name, "the question came back whole");
        assert_eq!(
            response.addresses(),
            vec![want],
            "the Go node's answer inside HTTPS"
        );

        let query = dns::query(0xBEEF, &name, dns::TYPE_A).expect("a query");
        let reply = r.forward(&query, 0).expect("forwarded over https");
        let parsed = dns::parse(&reply).expect("the reply parses");
        assert_eq!(parsed.id, 0xBEEF, "the caller's id came back");
        assert_eq!(parsed.addresses(), vec![want]);
    }

    /// Three DoH queries over HTTP/2, against a real HTTP/2 server.
    ///
    /// The evidence is the peer's: the node counts its own connections, and `interop.sh` asserts that
    /// three requests were served over **one** of them. That is the whole of RFC 8484 §5.2's argument
    /// for HTTP/2 over HTTP/1.1 - many queries sharing a connection - and it is not something this side
    /// can claim about itself. A successful query also says `h2` was negotiated, because rustls fails
    /// the handshake when the server picks a protocol the client did not offer.
    #[test]
    #[ignore = "needs the Go HTTP/2 node: run scripts/interop.sh"]
    fn doh_queries_over_http2_share_one_connection() {
        let addr = std::env::var("SHADOWCORE_DNS_H2").expect("set host:port");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");
        let ca = std::env::var("SHADOWCORE_DNS_H2_CERT").expect("set the CA to pin");
        let server: SocketAddr = addr.parse().expect("host:port");

        let mut ups = Upstreams::new();
        ups.push_doh(Pool::System, server, "shadowcore.test", &ca);
        let mut r = Resolver::new(ups);

        // Three different names, because the resolver caches answers: a repeated question would be
        // answered without asking anyone, and asking is what this test is about.
        for name in [
            "one.shadowcore.test",
            "two.shadowcore.test",
            "three.shadowcore.test",
        ] {
            let response = r
                .resolve(name, dns::TYPE_A, 0)
                .expect("resolve over http/2");
            assert_eq!(response.question, name);
            assert_eq!(response.addresses(), vec![want], "the node's answer");
        }
        assert_eq!(
            r.doh_connections(),
            1,
            "one connection was opened and kept for all three"
        );
    }

    /// The fallback: a server that does not speak HTTP/2 is asked over HTTP/1.1.
    ///
    /// RFC 8484 §5.2 allows it outright - "earlier versions of HTTP are capable of conveying the
    /// semantic requirements of DoH" - and the node here is the one that serves DoT and DoH on a single
    /// port by reading the first bytes. Its TLS config names no protocol at all, so the `h2` handshake is
    /// refused before any query is sent, and the question is asked the other way.
    #[test]
    #[ignore = "needs the Go DNS node: run scripts/interop.sh"]
    fn a_server_without_http2_is_asked_over_http11() {
        let addr = std::env::var("SHADOWCORE_DNS_H2_FALLBACK").expect("set host:port");
        let name = std::env::var("SHADOWCORE_DNS_NAME").expect("set a name to ask for");
        let want: Ipv4Addr = std::env::var("SHADOWCORE_DNS_ANSWER")
            .expect("set the address the node answers with")
            .parse()
            .expect("address");
        let ca = std::env::var("SHADOWCORE_DNS_DOH_CERT").expect("set the CA to pin");
        let server: SocketAddr = addr.parse().expect("host:port");

        let mut ups = Upstreams::new();
        ups.push_doh(Pool::System, server, "shadowcore.test", &ca);
        let mut r = Resolver::new(ups);

        let response = r
            .resolve(&name, dns::TYPE_A, 0)
            .expect("resolve over http/1.1");
        assert_eq!(response.question, name);
        assert_eq!(response.addresses(), vec![want]);
        assert_eq!(
            r.doh_connections(),
            0,
            "nothing was kept, because the server never agreed to h2"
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
