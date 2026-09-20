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
//! DoT, DoH and DoQ are not here yet. They are transports over this same policy, and
//! the handover records the gap rather than implying every upstream kind works.

use crate::dns::{self, Response};
use crate::fakeip::FakeIp;
use std::collections::HashMap;
use std::io;
use std::net::{IpAddr, Ipv4Addr, SocketAddr, UdpSocket};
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

/// The upstream servers, by pool.
#[derive(Default)]
pub struct Upstreams {
    pools: HashMap<Pool, Vec<SocketAddr>>,
}

impl Upstreams {
    pub fn new() -> Upstreams {
        Upstreams::default()
    }

    pub fn set(&mut self, pool: Pool, servers: Vec<SocketAddr>) {
        self.pools.insert(pool, servers);
    }

    pub fn push(&mut self, pool: Pool, server: SocketAddr) {
        self.pools.entry(pool).or_default().push(server);
    }

    /// Every server to try, in the order the engine tries them: pool by pool, and
    /// within a pool in the order it was configured.
    pub fn order(&self) -> Vec<SocketAddr> {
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

/// A resolver: the pools it may ask, and what it already knows.
pub struct Resolver {
    upstreams: Upstreams,
    cache: HashMap<(String, u16), Cached>,
    timeout: Duration,
}

impl Resolver {
    pub fn new(upstreams: Upstreams) -> Resolver {
        Resolver {
            upstreams,
            cache: HashMap::new(),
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
        for server in servers {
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
                Err(e) => last = format!("{server}: {e}"),
            }
        }
        Err(format!("every upstream refused: {last}"))
    }

    fn ask(&self, server: SocketAddr, name: &str, qtype: u16) -> Result<Response, String> {
        let id = dns::random_id();
        let query = dns::query(id, name, qtype)?;
        let answer = exchange_udp(server, &query, self.timeout).map_err(|e| e.to_string())?;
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
            // The engine retries a truncated answer over TCP; that transport is not
            // here yet, so this says so instead of returning half an answer.
            return Err("the reply was truncated, and the TCP retry is not implemented".into());
        }
        Ok(response)
    }
}

/// The shortest TTL among the answers, which is what governs how long the whole
/// response may be kept. No answers means no reason to keep it at all.
fn shortest_ttl(response: &Response) -> u32 {
    response
        .answers
        .iter()
        .map(|a| a.ttl)
        .min()
        .unwrap_or(0)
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
    use std::net::Ipv4Addr;
    use std::thread;

    /// A stub upstream that answers exactly `serves` queries and then closes.
    ///
    /// The reply is built here by hand rather than with the codec under test, so the
    /// test is not asking the resolver to verify its own output.
    fn stub(serves: usize, id_delta: i16, addr: [u8; 4], ttl: u32) -> (SocketAddr, thread::JoinHandle<()>) {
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
        let ports: Vec<u16> = ups.order().iter().map(|s| s.port()).collect();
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

        let again = r.resolve("cached.test", dns::TYPE_A, 59).expect("from the cache");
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

        assert!(r.resolve("brief.test", dns::TYPE_A, 30).is_err(), "the TTL is up");
    }

    /// A reply whose id is not the query's is not an answer, and it must not reach the
    /// cache: that is the whole job of the id.
    #[test]
    fn a_reply_with_the_wrong_id_is_not_accepted() {
        let (at, handle) = stub(1, 1234, [198, 18, 0, 8], 60);
        let mut r = resolver(at);
        let e = r.resolve("forged.test", dns::TYPE_A, 0).err().expect("accepted");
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
        let e = r.resolve("nowhere.test", dns::TYPE_A, 0).err().expect("no upstream");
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
        assert!(
            pool.contains(addr),
            "the answer's address is from the pool"
        );

        // The reverse direction, which is what a connection on a fake address needs.
        assert_eq!(
            name_for(&pool, IpAddr::V4(addr), 0).as_deref(),
            Some("ads.example")
        );

        // Idempotent: the same name does not consume a second address.
        let (again, addr2) = dummy_answer(&mut pool, &query, 60, 0).expect("answer");
        assert_eq!(addr, addr2);
        assert_eq!(parsed.addresses(), dns::parse(&again).expect("parse").addresses());
        assert_eq!(pool.live(), 1);
    }

    #[test]
    fn a_query_with_nothing_to_answer_is_refused() {
        let mut pool = FakeIp::default_range().expect("default");
        assert!(dummy_answer(&mut pool, &[0u8; 4], 60, 0).is_err(), "no header");
        let root = dns::query_a(1, ".").expect("query");
        assert!(dummy_answer(&mut pool, &root, 60, 0).is_err(), "the root has no name");
        assert_eq!(pool.live(), 0, "and nothing was allocated trying");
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
}
