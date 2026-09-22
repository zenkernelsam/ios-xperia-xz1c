//! U6: the entry that acts on what `handlePacket:` decided.
//!
//! `udp::decide` is the decision; this is the doing. A datagram it says to answer is
//! built and queued for the link; one it says to send opens or reuses a flow; a DNS
//! query is answered from the fake-IP pool; and anything refused is remembered so the
//! client's next identical datagram costs nothing.
//!
//! Two defaults are taken here without the rule manager that would otherwise decide them
//! (U4), and both are named rather than left implicit:
//!
//! A name is answered locally with a fake address. That is fake-IP mode, and it is what
//! the engine does when a rule says so; with no rules, every name takes that path rather
//! than none, because an answered query is more useful to the caller than a forwarded
//! one whose answer can no longer be recognised on the way back.
//!
//! A name that has to be *reached* - a datagram to a fake address - needs the resolver,
//! which the caller may or may not have. Without one it is refused with a reason rather
//! than dropped: "no resolver is configured" is a fact a caller can act on, and "the
//! datagram vanished" is not.
//!
//! The clock is this module's own. The entry is called from the ingress path, which has
//! no clock to pass, and every timeout here is in seconds.

use crate::dns;
use crate::dns_tunnel::{self, Resolver};
use crate::fakeip::FakeIp;
use crate::net::Claim;
use crate::udp::{self, Action, Destination, PortFilter, RejectCache, Sessions};
use crate::udp_packet;
use crate::udp_relay::Relay;
use std::collections::HashMap;
use std::io;
use std::net::{IpAddr, Ipv4Addr, SocketAddr};
use std::sync::{Arc, Mutex};
use std::time::Instant;

/// The TTL a locally answered name is given. The spec does not record one; this is what
/// a fake-IP answer usually carries, short enough that the pool does not fill with names
/// nobody asked for twice.
const FAKE_TTL: u32 = 60;

/// How long a flow may sit idle before its socket is closed. UDP has no FIN, so this is
/// the only thing that closes one.
const FLOW_TIMEOUT: u64 = 30;

/// How long a refusal is remembered.
const REJECT_TTL: u64 = 60;

/// How many refusal reasons are kept, so the list cannot grow without bound.
const MAX_REFUSALS: usize = 16;

/// How long the first datagram of a proxied flow waits for its node.
///
/// Shorter than the TCP path's ten seconds on purpose: this dial happens on the tunnel's own thread, so
/// a node that accepts and then says nothing would hold the rest of the stack's work with it. A datagram
/// that cannot open its carrier is dropped anyway - UDP has nobody to tell.
const UOT_DIAL_TIMEOUT: std::time::Duration = std::time::Duration::from_secs(3);
/// What a reply on one flow has to look like.
///
/// It is kept separately from the flow table because the flow key is the engine's -
/// host, destination port and the *client's port* - and none of those is the client's
/// address, which is the one thing a reply cannot be sent without. Two flows to the same
/// destination from one port of two different clients would share a key and need two
/// answers, and only this shape can tell them apart.
#[derive(Clone, Debug)]
struct Reply {
    /// Who to send it to.
    client: Ipv4Addr,
    client_port: u16,
    /// What it should appear to come from, which is what the client sent to - the fake
    /// address in one case and the real one in the other, with no branch needed.
    from: Ipv4Addr,
    from_port: u16,
}

/// The UDP side of the tunnel: what it decided, what it opened, and what a client's
/// datagram turned into.
pub struct Entry {
    pool: FakeIp,
    filter: PortFilter,
    rejects: RejectCache,
    sessions: Sessions,
    replies: HashMap<String, Reply>,
    relay: Relay,
    /// Present when a name can be resolved. A datagram to an address does not need it.
    resolver: Option<Resolver>,
    dns_port: u16,
    /// Packets to send towards the client, drained by the link.
    out: Vec<Vec<u8>>,
    /// The rules, once a caller has loaded them.
    ///
    /// They decide one thing here: whether a name is answered locally with a fake address or
    /// resolved for real. The engine's answer writer takes the rule manager for exactly this
    /// (`writePacket:ip:ttl:domain:direct:ruleManager:`).
    rules: Option<crate::rules::Rules>,
    started: Instant,
    /// What has crossed this device, so a control message can report it (§6.25).
    ///
    /// The tunnel owns the counters and hands them over; an entry built on its own keeps its own set,
    /// which is what a test wants.
    counters: std::sync::Arc<crate::usage::Counters>,
    /// Whether a control message that is *not* in the channel's envelope is accepted.
    ///
    /// Off, and it stays off now that the envelope is implemented (`crate::control::envelope`): the
    /// engine's channel puts every message in `DLWENC1`/AES-256-CBC, so an unencrypted one is either a
    /// test or a peer on this device. `tun_control=plain` is this kernel's own switch for saying so -
    /// the spec has no such field - and it is the only way an unencrypted message is acted on.
    plain_control: bool,
    /// The control channel's key, when this device has one.
    ///
    /// The engine always has one (it makes it the first time it is needed and keeps it), so this is
    /// `Some` on a device whose key file exists and `None` only when the file could not be read or
    /// made - in which case a message in the envelope is refused with *that* reason rather than being
    /// answered from an unauthenticated guess.
    control_key: Option<Vec<u8>>,
    /// The node a datagram goes through when a rule asks for the proxy.
    ///
    /// `None` on an entry nobody gave one, which is what a test without a node wants: a proxied
    /// datagram is then refused with *that* as the reason instead of being sent direct, because a
    /// direct send under a rule that says PROXY is a leak that looks like a working connection.
    backend: Option<std::sync::Arc<dyn crate::backend::Backend>>,
    /// Which UDP-over-TCP framing that node wants (`Server.uot`). Zero means it was never asked for
    /// datagrams, so a proxied flow is refused by name rather than framed by a guess.
    uot: u8,
    /// Which datagram framing the node was asked for (`Server.udp`; 3 is XUDP, the engine's
    /// `supportsXudp`). Zero means UoT is the only thing it could be, and `uot == 0` then refuses.
    udp: u8,
    /// The engine's global counter for the id a XUDP `New` frame carries: monotone, and not a hash of
    /// anything, which is what its own writer uses.
    global_ids: u64,
    /// Why the last few datagrams could not be carried, so a caller sees a reason
    /// instead of only the absence of an answer.
    refusals: Vec<String>,
    /// The policy groups, shared with the tunnel that owns them (`tunnel::Tunnel::set_groups`).
    ///
    /// A handle rather than a copy: `group.read` asks what each group resolved to **now**, which is what
    /// the engine's `-[DLWRuleManager allPolicyGroupResults]` answers with, and a copy taken when this
    /// device was built would be stale from the first round of probing on.
    group_source: Option<std::sync::Arc<std::sync::Mutex<Vec<crate::group::Group>>>>,
}

/// Why a destination could not be reached.
///
/// It is a reason and not a bool because the two cases are different problems: a rule refused this
/// flow, or the rules want it somewhere this kernel cannot put it.
pub(crate) enum UdpPolicy {
    /// Out of this device.
    Direct,
    /// Nowhere, with the reason - which quotes the rule when a rule is what said so.
    Refuse(String),
    /// Through the node, with the rule that said so. The datagram travels as a framed one over a
    /// stream the node was asked for by name (`uot`), which is the shape §2.5's `backendXUDPPacket`
    /// is about; what the reason carries is which rule wanted it, for a report.
    Proxy(String),
}

impl Entry {
    pub fn new(pool: FakeIp, dns_port: u16, resolver: Option<Resolver>) -> Entry {
        Entry {
            pool,
            filter: PortFilter::open(),
            rejects: RejectCache::new(REJECT_TTL),
            sessions: Sessions::new(FLOW_TIMEOUT),
            replies: HashMap::new(),
            relay: Relay::new(FLOW_TIMEOUT),
            resolver,
            dns_port,
            out: Vec::new(),
            rules: None,
            started: Instant::now(),
            counters: std::sync::Arc::new(crate::usage::Counters::new()),
            plain_control: false,
            control_key: None,
            backend: None,
            uot: 0,
            udp: 0,
            global_ids: 0,
            refusals: Vec::new(),
            group_source: None,
        }
    }

    /// Hand this entry the tunnel's counters, so `stats.read` reports the device's numbers rather than
    /// an entry's own.
    pub fn set_counters(&mut self, counters: std::sync::Arc<crate::usage::Counters>) {
        self.counters = counters;
    }

    /// Accept control messages without the channel's encryption. See the field's note.
    pub fn accept_plain_control(&mut self, on: bool) {
        self.plain_control = on;
    }

    /// Hand this entry the channel key, so a message that arrives in the envelope can be opened. See the
    /// field's note for what a missing key means.
    pub fn set_control_key(&mut self, key: Option<Vec<u8>>) {
        self.control_key = key;
    }

    /// Hand this entry the tunnel's policy groups, so a `group.read` can answer with what they have
    /// resolved to at that moment rather than with what they had resolved to when this was built.
    pub fn set_group_source(
        &mut self,
        groups: std::sync::Arc<std::sync::Mutex<Vec<crate::group::Group>>>,
    ) {
        self.group_source = Some(groups);
    }

    /// Hand this entry the node a proxied datagram goes through, and the framing that node wants.
    pub fn set_backend(
        &mut self,
        backend: std::sync::Arc<dyn crate::backend::Backend>,
        uot: u8,
        udp: u8,
    ) {
        self.backend = Some(backend);
        self.uot = uot;
        self.udp = udp;
    }

    /// Restrict the ports that may go out. An empty filter allows everything, which is
    /// what a device with no configured ports looks like.
    pub fn filter_mut(&mut self) -> &mut PortFilter {
        &mut self.filter
    }

    pub fn pool(&self) -> &FakeIp {
        &self.pool
    }

    /// The pool, for a caller that has to write a mapping itself.
    ///
    /// The DNS path writes through `dns_tunnel::dummy_answer`, which is the only writer in
    /// service; this exists for the same reason `filter_mut` does - the entry owns the pool,
    /// and the components that need to touch it live elsewhere. A rule manager (U4) will be
    /// one of them, and a test that needs a name in the pool without a whole UDP exchange is
    /// another.
    pub fn pool_mut(&mut self) -> &mut FakeIp {
        &mut self.pool
    }

    /// The entry's clock, in seconds since it started.
    ///
    /// Exposed because a name's TTL is measured on it: a caller that asks the pool about an
    /// address from outside has to pass the same clock, or an expiry test it did not mean to
    /// make would fail against it.
    pub fn now(&self) -> u64 {
        self.started.elapsed().as_secs()
    }

    /// Load the rules that decide which names are answered locally.
    pub fn set_rules(&mut self, rules: crate::rules::Rules) {
        self.rules = Some(rules);
    }

    /// The name a real answer resolved this address for, if one did.
    ///
    /// This is the real-address half of what the pool does for fake ones: a connection
    /// arrives carrying an address, and a rule may be written against a name.
    pub fn real_name_for(&self, addr: Ipv4Addr, now: u64) -> Option<String> {
        self.resolver
            .as_ref()
            .and_then(|resolver| resolver.name_of(addr, now))
            .map(|name| name.to_string())
    }

    /// Resolve a name to an address, for a rule that has to be matched against one.
    ///
    /// This is the lookup `no-resolve` is about: the same resolver the DNS side uses, so a rule
    /// sees the answer the device would have given - and the answer names its addresses on the
    /// way through, so the connection that follows is still known by its name.
    pub fn resolve_address(&mut self, name: &str, now: u64) -> Result<IpAddr, String> {
        let Some(resolver) = self.resolver.as_mut() else {
            return Err("no resolver is configured".into());
        };
        let response = resolver.resolve(name, dns::TYPE_A, now)?;
        let addr = response
            .addresses()
            .first()
            .copied()
            .ok_or_else(|| format!("{name} resolved to no address"))?;
        Ok(IpAddr::V4(addr))
    }

    pub fn flows(&self) -> usize {
        self.relay.len()
    }

    pub fn refusals(&self) -> &[String] {
        &self.refusals
    }

    /// What the rules say about a destination.
    ///
    /// The question is asked the way the engine asks it: a name when the address was a fake one
    /// (`domainOfAddress:`), the address itself when it was real. `Direct` and `Reject` are the two
    /// answers this kernel can honour; a policy that names a proxy or a group is the third case -
    /// the rules asking for something that is not here.
    fn udp_policy(&self, dest: &Destination, src: Ipv4Addr) -> UdpPolicy {
        let Some(rules) = self.rules.as_ref() else {
            return UdpPolicy::Direct;
        };
        let request = crate::rules::Request {
            domain: if dest.is_domain {
                Some(dest.host.as_str())
            } else {
                None
            },
            ip: if dest.is_domain {
                None
            } else {
                dest.host.parse::<IpAddr>().ok()
            },
            src: Some(IpAddr::V4(src)),
            port: dest.port,
            network: crate::rules::Network::Udp,
        };
        match rules.decide(&request) {
            None => UdpPolicy::Direct,
            Some(rule) => match rule.policy {
                crate::rules::Policy::Direct => UdpPolicy::Direct,
                crate::rules::Policy::Reject => UdpPolicy::Refuse(format!(
                    "{} refused a UDP flow to {}:{}",
                    rule.line, dest.host, dest.port
                )),
                // A rule wants this datagram to go through the proxy, so it needs a carrier: the node
                // is asked for UDP over TCP by name (`uot::Version::address`, port zero - the engine's
                // own way, §8.1) and the flow table frames every datagram after that.
                _ => UdpPolicy::Proxy(format!(
                    "{} sent a UDP flow to {}:{}",
                    rule.line, dest.host, dest.port
                )),
            },
        }
    }

    /// Send one datagram through the node, opening a UoT flow on first use.
    ///
    /// This is what a rule that says PROXY gets instead of a refusal. The node is asked for datagrams
    /// the engine's own way: dial with the magic name and port zero (`FORMATS_RECOVERED.md` §8.1), then
    /// every datagram is a frame on that stream. Two things are refused rather than guessed at - a node
    /// that was never asked for UDP (`uot == 0`) and an entry with no node - because the framings are
    /// not compatible and a direct send under a PROXY rule is the leak this path exists to avoid.
    /// Which name to ask the node for, and which framing to write to it.
    ///
    /// The node's own settings decide, exactly as the engine's do: `udp == 3` is XUDP (and a config only
    /// allows that on VLESS or Vmess), otherwise `uot` picks one of the two UoT framings.
    fn datagram_framing(&mut self, dest: &Destination) -> (String, crate::udp_relay::Framer) {
        if self.udp == 3 {
            // `v1.mux.cool` and port 666 are what ask for XUDP rather than a connection: the port is the
            // discriminator, and the id is the engine's own monotone counter rather than a hash.
            self.global_ids = self.global_ids.wrapping_add(1);
            (
                format!("{}:{}", crate::xudp::MAGIC, crate::xudp::MAGIC_PORT),
                crate::udp_relay::Framer::Xudp {
                    writer: crate::xudp::Writer::new(
                        crate::xudp::Target::new(&dest.host, dest.port),
                        self.global_ids,
                    ),
                },
            )
        } else {
            let version = crate::uot::Version::from_setting(self.uot);
            (
                format!("{}:{}", version.address(), crate::uot::PORT),
                crate::udp_relay::Framer::Uot {
                    version,
                    writer: crate::uot::Writer::new(
                        version,
                        crate::uot::Target::new(&dest.host, dest.port),
                    ),
                },
            )
        }
    }

    fn send_proxied(&mut self, dest: Destination, payload: &[u8], reply: Reply, rule: &str) {
        // The order matters for the report: with no node at all, "there is no node" is the honest
        // answer, and only a device that *has* one can be told its node was never asked for UDP.
        let Some(backend) = self.backend.clone() else {
            self.refuse(format!(
                "{rule}, and this device has no node to carry it through"
            ));
            return;
        };
        if self.uot == 0 && self.udp != 3 {
            self.refuse(format!(
                "{rule}, and this node was not asked for UDP (neither `uot=` nor `udp=3`): the framings \
                 are not compatible, so writing one anyway would send bytes the node reads as something \
                 else"
            ));
            return;
        }
        let (target, framer) = self.datagram_framing(&dest);
        let now = self.now();
        let key = dest.key();

        // An open flow takes the datagram as it is: the stream is already there and the writer is the
        // one that has to decide whether version two's first frame has gone out yet.
        if self.relay.get(&key).is_some() {
            match self.relay.send_frame(&key, payload, now) {
                Ok(()) => {
                    self.sessions.touch(dest, now);
                    self.replies.insert(key, reply);
                }
                Err(e) => self.refuse(format!("{rule}: {e}")),
            }
            return;
        }

        // The first datagram for this flow: dial the node. The bound is short on purpose - this runs on
        // the tunnel's own thread, so a node that accepts and says nothing would hold the stack's other
        // work with it.
        match backend.dial(&target, UOT_DIAL_TIMEOUT) {
            Ok(stream) => match self
                .relay
                .send_through(dest.clone(), framer, stream, payload, now)
            {
                Ok(_) => {
                    self.sessions.touch(dest, now);
                    self.replies.insert(key, reply);
                }
                Err(e) => self.refuse(format!("{rule}: {e}")),
            },
            Err(e) => self.refuse(format!(
                "{rule}, and the node could not be reached for UDP: {e}"
            )),
        }
    }

    fn refuse(&mut self, reason: String) {
        if self.refusals.len() >= MAX_REFUSALS {
            self.refusals.remove(0);
        }
        self.refusals.push(reason);
    }

    /// Answer a query from the pool, the way `dummyIpRecordForName:type:` does, and wrap
    /// it as a datagram from the engine's own DNS address back to the client.
    fn answer_from_pool(&mut self, query: &[u8], to: Ipv4Addr, to_port: u16) -> Option<Vec<u8>> {
        let now = self.now();
        match dns_tunnel::dummy_answer(&mut self.pool, query, FAKE_TTL, now) {
            Ok((answer, _)) => {
                let dns = self.pool.dns_address();
                Some(udp_packet::reply(dns, self.dns_port, to, to_port, &answer))
            }
            Err(e) => {
                self.refuse(format!("the query could not be answered: {e}"));
                None
            }
        }
    }

    /// Whether a rule sends this name out for real, which is what keeps it out of the pool.
    ///
    /// `DIRECT` is the policy that counts: the spec records `alwaysRealIPTrie` as the index of
    /// names that always get a real address, and a name going out through the device's own
    /// route is the one that has to. What a *rejected* name's query should become is not
    /// recorded anywhere, so nothing is invented for it - it keeps the fake answer and the
    /// connection is refused where it always was.
    fn routes_direct(&self, query: &[u8], client: Ipv4Addr) -> bool {
        let Some(rules) = self.rules.as_ref() else {
            return false;
        };
        let Ok(parsed) = dns::parse(query) else {
            return false;
        };
        let request = crate::rules::Request {
            domain: Some(parsed.question.as_str()),
            ip: None,
            src: Some(IpAddr::V4(client)),
            port: self.dns_port,
            network: crate::rules::Network::Udp,
        };
        matches!(
            rules.decide(&request).map(|rule| &rule.policy),
            Some(crate::rules::Policy::Direct)
        )
    }

    /// Ask upstream and answer with what it said, instead of with an address of our own.
    ///
    /// The client's query goes out as it is, so what comes back is an answer to its question
    /// with its id - and the resolver remembers the addresses that answer names, so a later
    /// connection to one of them can still be matched against the rules by name.
    fn forward(&mut self, query: &[u8], to: Ipv4Addr, to_port: u16) -> Option<Vec<u8>> {
        let now = self.now();
        let Some(resolver) = self.resolver.as_mut() else {
            self.refuse(
                "a name has to be resolved for real, and no resolver is configured".to_string(),
            );
            return None;
        };
        match resolver.forward(query, now) {
            Ok(reply) => {
                let dns = self.pool.dns_address();
                Some(udp_packet::reply(dns, self.dns_port, to, to_port, &reply))
            }
            Err(e) => {
                self.refuse(format!("the query could not be forwarded: {e}"));
                None
            }
        }
    }

    /// Open or reuse a flow for a datagram and hand it the payload.
    fn send(&mut self, dest: Destination, payload: &[u8], reply: Reply) {
        let at = match self.address_for(&dest) {
            Ok(at) => at,
            Err(e) => {
                self.refuse(e);
                return;
            }
        };
        let now = self.now();
        let key = dest.key();
        match self.relay.send_to(dest.clone(), at, payload, now) {
            Ok(_) => {
                self.sessions.touch(dest, now);
                self.replies.insert(key, reply);
            }
            Err(e) => self.refuse(e),
        }
    }

    /// Answer a control message with the device's own world.
    ///
    /// `stats.read` needs only the counters, and `dns.lookup` needs the resolver this device already
    /// has - the same one `resolve_address` uses to turn a name into a datagram's destination, so the
    /// answer a control message gets is the answer the device itself would have used rather than a
    /// second opinion. The resolver is `FnMut` because it caches (`crate::control::Resolver`).
    ///
    /// The group half of the world is empty here, and deliberately: the engine reads
    /// `allPolicyGroupResults` at the moment the message arrives, and the groups are the *tunnel's* -
    /// `Entry` has no handle on them, so a snapshot taken when the device was built would go stale the
    /// first time a round ran. `Group::current()` is what would go in this field once that handle
    /// exists; until then a `group.read` here answers with an empty dictionary rather than with a
    /// guess.
    fn answer_control(&mut self, plain: &[u8]) -> Result<Vec<u8>, String> {
        // The clock and the field borrows are taken before the closure, so only the resolver is held
        // mutably for the call - and the groups are read before that borrow too, because a `&self` call
        // and a `&mut self.resolver` cannot be alive at once.
        let now = self.now();
        let groups = self.group_results();
        let counters = &self.counters;
        let resolver = &mut self.resolver;
        let mut ask = |host: &str, prefer_ipv6: bool| -> Result<Vec<String>, String> {
            let resolver = resolver
                .as_mut()
                .ok_or_else(|| "no resolver is configured".to_string())?;
            // The engine appends ip4 and ip6 as it finds them and reports the order in `preferIPv6`,
            // so the preference is answered by ordering rather than by filtering anything out.
            let mut ips: Vec<String> = Vec::new();
            if prefer_ipv6 {
                let answer = resolver.resolve(host, dns::TYPE_AAAA, now)?;
                ips.extend(answer.addresses_v6().iter().map(|a| a.to_string()));
            }
            let answer = resolver.resolve(host, dns::TYPE_A, now)?;
            ips.extend(answer.addresses().iter().map(|a| a.to_string()));
            if ips.is_empty() {
                return Err(format!("{host} resolved to no address"));
            }
            Ok(ips)
        };
        let mut world = crate::control::World {
            groups,
            resolve: Some(&mut ask),
        };
        crate::control::handle_with(plain, counters, &mut world)
    }

    /// What each policy group has resolved to, in the engine's own reduction: the group's name and the
    /// member it is using, with a group that has resolved to nothing left out (the reply's dictionary is
    /// keyed by name, and an empty value would be a group the engine never writes).
    fn group_results(&self) -> Vec<(String, String)> {
        let Some(source) = self.group_source.as_ref() else {
            return Vec::new();
        };
        let groups = source.lock().expect("the groups");
        groups
            .iter()
            .filter_map(|group| {
                group
                    .current()
                    .map(|member| (group.name.clone(), member.to_string()))
            })
            .collect()
    }

    /// Where a destination actually is: an address directly, or a name resolved first.
    fn address_for(&mut self, dest: &Destination) -> Result<SocketAddr, String> {
        if !dest.is_domain {
            return format!("{}:{}", dest.host, dest.port)
                .parse()
                .map_err(|_| format!("{} is not an address", dest.host));
        }
        // Read the clock before borrowing the resolver: the borrow lasts for the call.
        let now = self.now();
        let Some(resolver) = self.resolver.as_mut() else {
            return Err(format!(
                "{} has to be resolved and no resolver is configured",
                dest.host
            ));
        };
        let response = resolver.resolve(&dest.host, dns::TYPE_A, now)?;
        let addr = response
            .addresses()
            .first()
            .copied()
            .ok_or_else(|| format!("{} resolved to no address", dest.host))?;
        Ok(SocketAddr::from((addr, dest.port)))
    }

    /// Read whatever the flows have and turn it into datagrams for the client.
    ///
    /// Called from the poll loop rather than from ingress: an upstream's reply arrives
    /// when it arrives, not when the client next happens to send something.
    pub fn service(&mut self) -> bool {
        let now = self.now();
        let mut worked = false;
        let mut buf = [0u8; 2048];
        for key in self.relay.keys() {
            // A flow with no reply shape cannot be answered, which cannot happen: both
            // are written in the same step that opens the flow.
            let Some(reply) = self.replies.get(&key).cloned() else {
                continue;
            };
            loop {
                match self.relay.recv_from(&key, &mut buf, now) {
                    Ok(Some(n)) => {
                        self.out.push(udp_packet::reply(
                            reply.from,
                            reply.from_port,
                            reply.client,
                            reply.client_port,
                            &buf[..n],
                        ));
                        worked = true;
                    }
                    Ok(None) => break,
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => break,
                }
            }
        }
        worked |= self.reap();
        worked
    }

    /// Close what has gone idle, and forget the reply shape with it, so neither table
    /// grows with every destination a client has ever touched.
    pub fn reap(&mut self) -> bool {
        let now = self.now();
        let closed = self.relay.reap(now);
        self.sessions.reap(now);
        let live: Vec<String> = self.relay.keys();
        self.replies.retain(|key, _| live.contains(key));
        closed > 0
    }
}

impl Claim for Entry {
    fn claim(&mut self, packet: &[u8]) -> bool {
        let Ok(datagram) = udp_packet::parse(packet) else {
            // Not a datagram this path can carry. Whether the stack wants it is the
            // stack's business, so it is declined rather than swallowed.
            return false;
        };
        let now = self.now();
        let (client, client_port) = (datagram.src, datagram.sport);
        let (from, from_port) = (datagram.dst, datagram.dport);
        match udp::decide(
            &datagram,
            &mut self.pool,
            &self.filter,
            &mut self.rejects,
            self.dns_port,
            now,
        ) {
            Action::Answer(bytes) => {
                self.out.push(bytes);
                true
            }
            Action::Dns { payload, .. } => {
                // The rules decide whether this name is one to answer locally. The engine's
                // answer writer takes a `direct:` flag and the rule manager
                // (`writePacket:ip:ttl:domain:direct:ruleManager:`), and it keeps an
                // `alwaysRealIPTrie` for the names that must not be faked: a name a rule routes
                // DIRECT has to resolve for real, or the direct route would be dialled with an
                // address this device invented.
                let answer = if self.routes_direct(&payload, client) {
                    self.forward(&payload, client, client_port)
                } else {
                    self.answer_from_pool(&payload, client, client_port)
                };
                if let Some(answer) = answer {
                    self.out.push(answer);
                }
                true
            }
            Action::Send(dest) => {
                // The rules decide where a UDP flow goes, as they do for a TCP one. There is one
                // place a datagram can go today - out of this device - because there is no UDP
                // transport behind a proxy yet, so a rule that asks for the proxy is refused and
                // reported instead of being sent direct: a direct send under a rule that says
                // PROXY is a leak that looks exactly like a working connection.
                let payload = datagram.payload.to_vec();
                match self.udp_policy(&dest, client) {
                    UdpPolicy::Direct => {
                        self.send(
                            dest,
                            &payload,
                            Reply {
                                client,
                                client_port,
                                from,
                                from_port,
                            },
                        );
                    }
                    UdpPolicy::Refuse(reason) => {
                        // Remembered, so a client that keeps sending does not cost another rule
                        // decision each time - the engine's `rejectCache` does the same for a
                        // refused destination.
                        self.rejects.insert(&dest.key(), now);
                        self.refuse(reason);
                    }
                    UdpPolicy::Proxy(rule) => {
                        self.send_proxied(
                            dest,
                            &payload,
                            Reply {
                                client,
                                client_port,
                                from,
                                from_port,
                            },
                            &rule,
                        );
                    }
                }
                true
            }
            Action::Control {
                src,
                sport,
                payload,
            } => {
                // The engine opens the message before the dispatcher sees it (`dlw_decryptedNetworkData`),
                // and that layer is implemented here: `control::envelope` is `"DLWENC1"`, a fresh iv, and
                // AES-256-CBC/PKCS7 under the device's own key. A message that arrives in the envelope is
                // opened with that key; one that does not is plain, which stays opt-in.
                let plain = if crate::control::envelope::is_encrypted(&payload) {
                    match self.control_key.as_ref() {
                        Some(key) => match crate::control::envelope::open(key, &payload) {
                            Ok(opened) => opened,
                            Err(e) => {
                                self.refuse(format!("control: {e}"));
                                return true;
                            }
                        },
                        None => {
                            self.refuse(
                                "a control message arrived in the channel's envelope and this device has \
                                 no key for it, so it cannot be read"
                                    .to_string(),
                            );
                            return true;
                        }
                    }
                } else if self.plain_control {
                    payload.clone()
                } else {
                    self.refuse(
                        "a control message arrived unencrypted, and `tun_control=plain` is not set: the \
                         engine's channel puts every message in its envelope"
                            .to_string(),
                    );
                    return true;
                };
                match self.answer_control(&plain) {
                    Ok(reply) => {
                        let gateway = self.pool.gateway_address();
                        self.out.push(udp_packet::reply(
                            gateway,
                            udp::CONTROL_PORT,
                            src,
                            sport,
                            &reply,
                        ));
                    }
                    Err(e) => self.refuse(format!("control: {e}")),
                }
                true
            }
            Action::Reject { key, reason } => {
                if !key.is_empty() {
                    self.rejects.insert(&key, now);
                }
                self.refuse(reason.to_string());
                true
            }
        }
    }

    fn take_replies(&mut self) -> Vec<Vec<u8>> {
        std::mem::take(&mut self.out)
    }
}

/// The entry as a claim hook, shared with the poll loop.
///
/// It has to be shared because the link owns the hook and the loop owns the servicing,
/// and both need the same state: the ingress path is where a datagram is claimed, and the
/// loop is where a flow's reply is noticed. One mutex around one entry is the whole cost,
/// and the hook is called once per ingress packet.
pub struct SharedEntry(pub Arc<Mutex<Entry>>);

impl Claim for SharedEntry {
    fn claim(&mut self, packet: &[u8]) -> bool {
        match self.0.lock() {
            Ok(mut entry) => entry.claim(packet),
            // A poisoned lock means a previous panic. Declining is the safe answer: the
            // packet goes to the stack, which is what happens when no hook is installed.
            Err(_) => false,
        }
    }

    fn take_replies(&mut self) -> Vec<Vec<u8>> {
        match self.0.lock() {
            Ok(mut entry) => entry.take_replies(),
            Err(_) => Vec::new(),
        }
    }
}

/// Unused today, kept because a reply that came from a fake address is the case the
/// reverse lookup exists for and a caller may want to ask.
pub fn name_behind(pool: &FakeIp, at: SocketAddr, now: u64) -> Option<String> {
    match at.ip() {
        IpAddr::V4(v4) => pool.domain_of(v4, now).map(|s| s.to_string()),
        IpAddr::V6(_) => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::UdpSocket;
    use std::thread;
    use std::time::Duration;

    /// A datagram from a client to `dst:port` carrying `payload`.
    fn from_client(dst: Ipv4Addr, port: u16, payload: &[u8]) -> Vec<u8> {
        udp_packet::reply(Ipv4Addr::new(10, 0, 0, 2), 40000, dst, port, payload)
    }

    /// An entry with no resolver, which is what a device with no upstream DNS configured
    /// has.
    fn entry() -> Entry {
        Entry::new(FakeIp::default_range().expect("default"), 53, None)
    }

    /// A query is answered from the pool, and what the client gets back is a datagram
    /// from the engine's own DNS address carrying an address the reverse lookup already
    /// knows - which is the whole point of answering rather than forwarding.
    #[test]
    fn a_query_is_answered_from_the_pool() {
        let mut e = entry();
        let dns_ip = e.pool().dns_address();
        let query = dns::query_a(0x1234, "ads.example").expect("query");

        assert!(
            e.claim(&from_client(dns_ip, 53, &query)),
            "the entry took the datagram"
        );
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer, from the pool");

        let d = udp_packet::parse(&replies[0]).expect("parse the answer");
        assert_eq!(d.src, dns_ip, "it comes from the DNS address");
        assert_eq!(d.dst, Ipv4Addr::new(10, 0, 0, 2));
        assert_eq!(d.sport, 53);
        assert_eq!(d.dport, 40000, "and goes back to the port that asked");

        let response = dns::parse(d.payload).expect("the payload is a DNS answer");
        assert_eq!(response.id, 0x1234, "the query's id came back");
        assert_eq!(response.question, "ads.example");
        let addr = response.addresses()[0];
        assert!(e.pool().contains(addr), "the address is from the pool");
        assert_eq!(
            e.pool().domain_of(addr, 0),
            Some("ads.example"),
            "and the name is reversable, which is what a later connection needs"
        );
    }

    /// The control channel answers `stats.read` with this device's counters, and a message it cannot
    /// authenticate is refused with the reason rather than acted on (§3.3).
    ///
    /// The message here is plain JSON because the channel's encryption is not implemented; the switch
    /// that permits that is this kernel's own and off by default, so the first half of this test is what
    /// a device actually does.
    #[test]
    fn a_control_message_reads_the_counters() {
        let counters = std::sync::Arc::new(crate::usage::Counters::new());
        counters.add(
            crate::usage::Route::Proxy,
            crate::usage::Direction::Out,
            4096,
        );
        let pool = FakeIp::default_range().expect("default");
        let gateway = pool.gateway_address();
        let mut e = Entry::new(pool, 53, None);
        e.set_counters(std::sync::Arc::clone(&counters));

        let request = crate::control::Message::request(crate::control::STATS_READ, None, "id-1");
        let bytes = request.bytes().expect("bytes");

        assert!(e.claim(&from_client(gateway, 80, &bytes)));
        assert!(e.take_replies().is_empty(), "nothing goes back");
        assert!(
            e.refusals().iter().any(|r| r.contains("tun_control=plain")),
            "an unencrypted message is refused by default, and the reason names the switch: {:?}",
            e.refusals()
        );

        // Asked for, the answer is a datagram from the gateway carrying the counters.
        e.accept_plain_control(true);
        assert!(e.claim(&from_client(gateway, 80, &bytes)));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer");
        let parsed = udp_packet::parse(&replies[0]).expect("a datagram");
        assert_eq!(parsed.src, gateway);
        assert_eq!(parsed.sport, udp::CONTROL_PORT);
        let answer = crate::control::Message::parse(parsed.payload).expect("a control message");
        assert_eq!(answer.action(), crate::control::STATS_READ);
        assert_eq!(answer.message_id(), "id-1", "the id is echoed");
        let stats: crate::usage::Stats =
            serde_json::from_value(answer.payload().expect("a payload").clone()).expect("stats");
        assert_eq!(stats.proxy_out_bytes, 4096, "the device's own counters");
    }

    /// A stub upstream that answers one address query, so a lookup can succeed without a real DNS
    /// server. The reply is the query echoed with one answer record appended - the shape
    /// `dns_tunnel`'s own tests build - and the type answers are what this test reads back.
    fn address_stub() -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            // Until the questions stop rather than a fixed count: a resolver may retry, and a stub that
            // answered once and left would look exactly like a name that does not resolve.
            let _ = sock.set_read_timeout(Some(std::time::Duration::from_millis(300)));
            loop {
                let mut buf = [0u8; 1024];
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                if n < 12 {
                    return;
                }
                let query = &buf[..n];
                let qtype = u16::from_be_bytes([query[n - 4], query[n - 3]]);
                let rdata: Vec<u8> = if qtype == dns::TYPE_AAAA {
                    // 2001:db8::1, the example range.
                    let mut v6 = vec![0x20, 0x01, 0x0d, 0xb8];
                    v6.extend_from_slice(&[0u8; 11]);
                    v6.push(1);
                    v6
                } else {
                    vec![93, 184, 216, 34]
                };
                let mut reply = Vec::with_capacity(64);
                reply.extend_from_slice(&query[..2]);
                reply.extend_from_slice(&[0x81, 0x80]);
                reply.extend_from_slice(&query[4..6]);
                reply.extend_from_slice(&[0, 1]);
                // nscount and arcount, four bytes between them: the header is twelve bytes, and a
                // reply whose header is a different length is parsed as a different message.
                reply.extend_from_slice(&[0u8; 4]);
                reply.extend_from_slice(&query[12..]);
                reply.extend_from_slice(&[0xC0, 0x0C]);
                reply.extend_from_slice(&qtype.to_be_bytes());
                reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
                reply.extend_from_slice(&60u32.to_be_bytes());
                reply.extend_from_slice(&(rdata.len() as u16).to_be_bytes());
                reply.extend_from_slice(&rdata);
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, handle)
    }

    /// The seam this commit is about: a `dns.lookup` that arrives on the control channel is answered by
    /// the device's **own** resolver, so the addresses a caller gets are the ones this device would send
    /// a datagram to. Nothing but a real answer distinguishes it from a refusal - both come back as an
    /// answer message - so the assertion is on the addresses the stub upstream was told to give.
    #[test]
    fn a_control_lookup_is_answered_by_the_devices_own_resolver() {
        let (at, stub) = address_stub();
        let mut upstreams = crate::dns_tunnel::Upstreams::new();
        upstreams.push_over(
            crate::dns_tunnel::Pool::System,
            at,
            crate::dns_tunnel::Transport::Udp,
        );
        let resolver = crate::dns_tunnel::Resolver::new(upstreams)
            .with_timeout(std::time::Duration::from_millis(500));
        let pool = FakeIp::default_range().expect("default");
        let gateway = pool.gateway_address();
        let mut e = Entry::new(pool, 53, Some(resolver));
        e.accept_plain_control(true);

        let request = crate::control::Message::request(
            crate::control::DNS_LOOKUP,
            Some(serde_json::json!({"host": "example.com", "preferIPv6": true})),
            "id-2",
        );
        let bytes = request.bytes().expect("bytes");
        assert!(e.claim(&from_client(gateway, 80, &bytes)));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer");
        let parsed = udp_packet::parse(&replies[0]).expect("a datagram");
        let answer = crate::control::Message::parse(parsed.payload).expect("a control message");
        assert_eq!(answer.action(), crate::control::DNS_LOOKUP);
        let raw = String::from_utf8_lossy(parsed.payload).to_string();
        let payload = answer
            .payload()
            .unwrap_or_else(|| panic!("the answer carries no payload: {raw}"));
        assert_eq!(payload["host"], "example.com");
        assert_eq!(payload["preferIPv6"], true);
        assert_eq!(payload["state"], 0, "an unsigned int in the engine's reply");
        let ips: Vec<String> = payload["ips"]
            .as_array()
            .expect("the addresses")
            .iter()
            .map(|v| v.as_str().expect("an address").to_string())
            .collect();
        assert_eq!(
            ips.first().map(String::as_str),
            Some("2001:db8::1"),
            "the preference is answered by ordering, got {ips:?}"
        );
        assert!(ips.contains(&"93.184.216.34".to_string()), "got {ips:?}");
        let _ = stub.join();
    }

    /// A `group.read` answered from the groups **as they are when the message arrives**, which is the
    /// only shape the engine has (`-[DLWRuleManager allPolicyGroupResults]` reads the live objects). The
    /// proof is that the answer changes when the groups do, without the device being rebuilt: a snapshot
    /// handed over at build time would keep answering with the first one.
    #[test]
    fn a_group_read_answers_with_the_groups_as_they_are_now() {
        let pool = FakeIp::default_range().expect("default");
        let gateway = pool.gateway_address();
        let mut e = Entry::new(pool, 53, None);
        e.accept_plain_control(true);
        let groups = std::sync::Arc::new(std::sync::Mutex::new(vec![crate::group::Group::new(
            "Proxy",
            crate::group::Strategy::Fallback,
            &["node-a", "node-b"],
        )]));
        e.set_group_source(std::sync::Arc::clone(&groups));

        let first = group_reply(&mut e, gateway);
        assert_eq!(
            first["PROXY"], "node-a",
            "a group that has not been tested offers its first"
        );

        // The groups change the way a round would change them - by being replaced with what the tunnel
        // holds now - and the next answer is the new one.
        *groups.lock().expect("the groups") = vec![crate::group::Group::new(
            "Other",
            crate::group::Strategy::Select,
            &["node-c"],
        )];
        let second = group_reply(&mut e, gateway);
        assert_eq!(second["OTHER"], "node-c");
        assert!(
            second.get("PROXY").is_none(),
            "the group that is gone is not still reported: {second}"
        );

        // And a device with no groups answers with an empty dictionary rather than failing.
        let barren = Entry::new(FakeIp::default_range().expect("default"), 53, None);
        let gateway = barren.pool.gateway_address();
        let mut barren = barren;
        barren.accept_plain_control(true);
        assert_eq!(group_reply(&mut barren, gateway), serde_json::json!({}));
    }

    /// One `group.read` through the device, and the payload it answers with.
    fn group_reply(e: &mut Entry, gateway: Ipv4Addr) -> serde_json::Value {
        let request = crate::control::Message::request(crate::control::GROUP_READ, None, "id-3");
        let bytes = request.bytes().expect("bytes");
        assert!(e.claim(&from_client(gateway, 80, &bytes)));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer");
        let parsed = udp_packet::parse(&replies[0]).expect("a datagram");
        let answer = crate::control::Message::parse(parsed.payload).expect("a control message");
        let raw = String::from_utf8_lossy(parsed.payload).to_string();
        answer
            .payload()
            .cloned()
            .unwrap_or_else(|| panic!("the answer carries no payload: {raw}"))
    }

    /// XUDP against Xray: the datagram framing this kernel writes is the one the peer reads.
    ///
    /// The unit tests next door check the frames against our own reader, which is exactly what a shared
    /// misunderstanding looks like when it passes. Xray is the implementation the layout came from
    /// (`common/xudp`, and the engine's `DLWV2rayFrame`), and it is also the only one that can say whether
    /// a `New` frame really is what makes a node dispatch a UDP flow.
    ///
    /// The rule says PROXY for the origin's own address rather than a name, because a name would have to
    /// resolve on the far side and this test is about the framing, not about DNS.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn xudp_carries_a_datagram_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_XUDP_INTEROP").expect("set it to host:port");
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_XUDP_TARGET").expect("set the UDP origin address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let tport: u16 = tport.parse().expect("a port");
        let srv = crate::backend::Server {
            kind: "VLESS".into(),
            host: host.into(),
            port: port.parse().expect("a port"),
            password: uuid,
            udp: 3,
            ..crate::backend::Server::default()
        };
        let backend = std::sync::Arc::from(
            crate::backend::Registry::builtin()
                .build(&srv)
                .expect("a vless node"),
        );
        let mut e = Entry::new(FakeIp::default_range().expect("default"), 53, None);
        e.set_rules(crate::rules::Rules::parse("IP-CIDR,127.0.0.1/32,PROXY\n").expect("rules"));
        // `uot` zero and `udp` three is the XUDP framing: the two are not interchangeable, so a node
        // that was never asked for datagrams refuses rather than being framed by a guess.
        e.set_backend(backend, 0, 3);

        let dst: Ipv4Addr = thost.parse().expect("an address");
        assert!(e.claim(&from_client(dst, tport, b"ping")));
        assert!(
            e.refusals().is_empty(),
            "an XUDP datagram is carried, not refused: {:?}",
            e.refusals()
        );

        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(10);
        let mut replies = Vec::new();
        while replies.is_empty() && std::time::Instant::now() < deadline {
            e.service();
            replies = e.take_replies();
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
        assert_eq!(replies.len(), 1, "one datagram back");
        let parsed = udp_packet::parse(&replies[0]).expect("a datagram");
        assert_eq!(
            parsed.payload, b"pong",
            "the echo has to come back through the node: {parsed:?}"
        );
    }

    /// The channel's own shape: a message in the envelope is opened with the device's key and answered,
    /// and the same datagram without a key is refused with the reason that names the key rather than the
    /// message.
    #[test]
    fn a_sealed_control_message_needs_the_key() {
        let pool = FakeIp::default_range().expect("default");
        let gateway = pool.gateway_address();
        let mut e = Entry::new(pool, 53, None);
        let key = vec![0x5au8; crate::control::envelope::KEY_LEN];
        let request = crate::control::Message::request(crate::control::STATS_READ, None, "id-9");
        let sealed =
            crate::control::envelope::seal(&key, &request.bytes().expect("bytes")).expect("seal");

        // No key: the envelope cannot be opened, and the reason says which of the two is missing.
        assert!(e.claim(&from_client(gateway, 80, &sealed)));
        assert!(e.take_replies().is_empty(), "nothing goes back");
        assert!(
            e.refusals().iter().any(|r| r.contains("no key")),
            "got: {:?}",
            e.refusals()
        );

        // With the device's key: the same datagram is opened and answered.
        e.set_control_key(Some(key));
        assert!(e.claim(&from_client(gateway, 80, &sealed)));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer");
        let parsed = udp_packet::parse(&replies[0]).expect("a datagram");
        assert_eq!(parsed.src, gateway);
        assert_eq!(parsed.sport, udp::CONTROL_PORT);
        let answer = crate::control::Message::parse(parsed.payload).expect("a control message");
        assert_eq!(answer.action(), crate::control::STATS_READ);
        assert_eq!(answer.message_id(), "id-9", "the id is echoed");
    }

    /// A datagram this path cannot carry is still consumed - the stack must not see a
    /// packet the entry took - and the reason is kept rather than only the silence.
    #[test]
    fn a_refused_datagram_is_consumed_and_explained() {
        let mut e = entry();
        let black_hole = e.pool().black_hole_address();
        assert!(e.claim(&from_client(black_hole, 80, b"x")));
        assert!(e.take_replies().is_empty(), "nothing goes back");
        assert!(
            e.refusals().iter().any(|r| r.contains("reserved")),
            "the reason is kept: {:?}",
            e.refusals()
        );
    }

    /// A name that has to be reached, with no resolver to reach it: refused with a
    /// reason, and no flow opened. "No resolver is configured" is something a caller can
    /// act on; a datagram that vanished is not.
    #[test]
    fn a_name_without_a_resolver_is_refused_with_a_reason() {
        let mut pool = FakeIp::default_range().expect("default");
        let addr = pool.assign("needs.resolving", 60, 0).expect("assign");
        let mut e = Entry::new(pool, 53, None);

        assert!(e.claim(&from_client(addr, 443, b"x")));
        assert!(
            e.refusals().iter().any(|r| r.contains("no resolver")),
            "got: {:?}",
            e.refusals()
        );
        assert_eq!(e.flows(), 0, "and nothing was opened");
    }

    /// A rule that refuses a name refuses its UDP flow too.
    ///
    /// The UDP path used to ask the rules nothing but "may this DNS query be answered locally", so a
    /// `REJECT` rule stopped a TCP connection and let the datagram straight through - the quietest
    /// way for a rule to be wrong, since the client sees a working flow either way.
    #[test]
    fn a_udp_flow_a_rule_refuses_is_not_sent() {
        let mut pool = FakeIp::default_range().expect("default");
        let addr = pool.assign("blocked.example", 60, 0).expect("assign");
        let mut e = Entry::new(pool, 53, None);
        e.set_rules(crate::rules::Rules::parse("DOMAIN,blocked.example,REJECT\n").expect("rules"));

        assert!(e.claim(&from_client(addr, 443, b"quic")));
        assert_eq!(e.flows(), 0, "no flow was opened");
        assert!(
            e.refusals()
                .iter()
                .any(|r| r.contains("DOMAIN,blocked.example,REJECT")),
            "the rule is quoted: {:?}",
            e.refusals()
        );
        // And a client that keeps sending is refused from the cache rather than matched again.
        assert!(e.claim(&from_client(addr, 443, b"quic")));
        assert_eq!(e.flows(), 0);
        assert!(
            e.refusals().iter().any(|r| r.contains("refused")),
            "a repeated send is still explained: {:?}",
            e.refusals()
        );
    }

    /// A rule that wants a flow to go through the proxy is carried by the node as UoT - and when there
    /// is no way to carry it, it is refused rather than sent direct.
    ///
    /// This is the case that must not be "handled" by falling back: sending direct what a rule said to
    /// proxy is a leak, and it looks exactly like a working connection. Both halves are pinned here -
    /// a device with no node refuses and names the rule, and a node with no framing asked for refuses
    /// too, because the two UoT framings are not interchangeable and guessing one sends bytes the node
    /// reads as something else.
    #[test]
    fn a_proxied_udp_flow_never_falls_back_to_direct() {
        let mut pool = FakeIp::default_range().expect("default");
        let addr = pool.assign("through.example", 60, 0).expect("assign");
        let mut e = Entry::new(pool, 53, None);
        e.set_rules(crate::rules::Rules::parse("DOMAIN,through.example,PROXY\n").expect("rules"));

        assert!(e.claim(&from_client(addr, 443, b"quic")));
        assert_eq!(e.flows(), 0, "nothing was sent anywhere");
        let reason = e.refusals().join(" ");
        assert!(
            reason.contains("DOMAIN,through.example,PROXY")
                && reason.contains("no node to carry it through"),
            "the refusal names the rule and what is missing: {reason}"
        );

        // With a node, but one that was never asked for UDP: refused by name rather than framed by a
        // guess, and still nothing sent direct.
        let backend = crate::backend::Registry::builtin()
            .build(&crate::backend::Server {
                kind: "direct".into(),
                ..Default::default()
            })
            .expect("a backend");
        let mut pool2 = FakeIp::default_range().expect("default");
        let addr2 = pool2
            .assign("through.example", 60, 0)
            .expect("assign in this pool");
        let mut e2 = Entry::new(pool2, 53, None);
        e2.set_rules(crate::rules::Rules::parse("DOMAIN,through.example,PROXY\n").expect("rules"));
        e2.set_backend(std::sync::Arc::from(backend), 0, 0);
        assert!(e2.claim(&from_client(addr2, 443, b"quic")));
        assert_eq!(e2.flows(), 0, "still nothing sent");
        assert!(
            e2.refusals().iter().any(|r| r.contains("uot=")),
            "got: {:?}",
            e2.refusals()
        );
    }

    /// A backend that answers with a stream to a local listener, so the proxied path can be driven
    /// without a node: what it is asked for is the magic name, and what it returns is the connection.
    struct FakeNode {
        at: std::net::SocketAddr,
    }

    impl crate::backend::Backend for FakeNode {
        fn name(&self) -> &str {
            "fake-uoT-node"
        }
        fn dial(
            &self,
            _target: &str,
            timeout: std::time::Duration,
        ) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
            let socket = std::net::TcpStream::connect_timeout(&self.at, timeout)?;
            Ok(Box::new(crate::io_util::TcpStreamBox(socket)))
        }
    }

    /// A datagram a rule sends to the proxy goes out as a UoT frame, and the frame that comes back
    /// becomes a datagram to the client.
    ///
    /// The whole proxied path in one test: the entry asks the node for UDP over TCP by name (which is
    /// what the fake asserts, byte for byte), frames the datagram, and turns the node's reply frame into
    /// a datagram addressed back to the client's own port.
    #[test]
    fn a_proxied_datagram_is_framed_and_its_reply_becomes_a_datagram() {
        use std::io::{Read as _, Write as _};

        let listener = std::net::TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr");
        let node = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("the entry dials");
            sock.set_read_timeout(Some(std::time::Duration::from_secs(5)))
                .expect("timeout");
            let mut seen = Vec::new();
            let mut buf = [0u8; 128];
            let n = sock.read(&mut buf).expect("the first frame");
            seen.extend_from_slice(&buf[..n]);
            // Answer with one version-two frame.
            sock.write_all(&[0x00, 0x04, b'p', b'o', b'n', b'g'])
                .expect("write");
            sock.flush().expect("flush");
            std::thread::sleep(std::time::Duration::from_millis(50));
            seen
        });

        let mut pool = FakeIp::default_range().expect("default");
        let addr = pool.assign("through.example", 60, 0).expect("assign");
        let mut e = Entry::new(pool, 53, None);
        e.set_rules(crate::rules::Rules::parse("DOMAIN,through.example,PROXY\n").expect("rules"));
        e.set_backend(std::sync::Arc::new(FakeNode { at }), 2, 0);

        assert!(e.claim(&from_client(addr, 443, b"ping")));
        assert_eq!(e.flows(), 1, "the flow is open");
        assert!(
            e.refusals().is_empty(),
            "a proxied datagram is carried, not refused: {:?}",
            e.refusals()
        );

        // What the node saw: version two's first frame, with the destination's own name and port.
        let seen = node.join().expect("the node thread");
        assert_eq!(seen[0], 0x01, "the version-two marker");
        assert_eq!(&seen[1..3], &[0x03, 15], "a name of fifteen bytes");
        assert_eq!(&seen[3..18], b"through.example");
        assert_eq!(
            &seen[18..20],
            &443u16.to_be_bytes(),
            "the port the client asked for"
        );
        assert_eq!(
            &seen[20..],
            &[0x00, 0x04, b'p', b'i', b'n', b'g'],
            "and the datagram"
        );

        // What came back became a datagram to the client, on the port it came from.
        let deadline = std::time::Instant::now() + std::time::Duration::from_secs(5);
        let mut replies = Vec::new();
        while replies.is_empty() && std::time::Instant::now() < deadline {
            e.service();
            replies = e.take_replies();
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
        assert_eq!(replies.len(), 1, "one datagram back");
        let parsed = udp_packet::parse(&replies[0]).expect("a datagram");
        assert_eq!(parsed.payload, b"pong");
        assert_eq!(
            parsed.dport, 40000,
            "back to the client's own source port, not the destination's"
        );
    }

    /// A rule that sends a name out for real keeps it out of the pool.
    ///
    /// The engine's answer writer takes a `direct:` flag and the rule manager
    /// (`writePacket:ip:ttl:domain:direct:ruleManager:`), and it keeps an `alwaysRealIPTrie` for
    /// the names that must not be faked. `DIRECT` is what fills that index here: a name going
    /// out through the device's own route has to resolve for real, or the route would be dialled
    /// with an address this device invented.
    #[test]
    fn a_name_a_rule_sends_direct_is_answered_for_real() {
        let pool = FakeIp::default_range().expect("default");
        let dns_ip = pool.dns_address();
        let (resolver, handle) = resolver_answering([203, 0, 113, 7]);
        let mut e = Entry::new(pool, 53, Some(resolver));
        e.set_rules(
            crate::rules::Rules::parse(
                "DOMAIN,real.example,DIRECT\nDOMAIN,proxied.example,PROXY\n",
            )
            .expect("rules"),
        );

        // The rule sends this one out for real, so the answer is upstream's and the pool never
        // hands out an address for it.
        let query = dns::query_a(0x5150, "real.example").expect("query");
        assert!(e.claim(&from_client(dns_ip, 53, &query)));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer, from upstream");
        let payload = udp_packet::parse(&replies[0]).expect("parse").payload;
        let response = dns::parse(payload).expect("a real answer");
        assert_eq!(response.addresses(), vec![Ipv4Addr::new(203, 0, 113, 7)]);
        assert_eq!(e.pool().live(), 0, "nothing was taken from the pool");
        assert_eq!(
            e.real_name_for(Ipv4Addr::new(203, 0, 113, 7), e.now()),
            Some("real.example".to_string()),
            "and the address is remembered, so a later connection can still be named"
        );

        // A name a rule sends to the proxy - and one with no rule at all - is answered locally.
        let query = dns::query_a(0x5151, "proxied.example").expect("query");
        assert!(e.claim(&from_client(dns_ip, 53, &query)));
        let replies = e.take_replies();
        let payload = udp_packet::parse(&replies[0]).expect("parse").payload;
        let response = dns::parse(payload).expect("a fake answer");
        let fake = response.addresses()[0];
        assert!(e.pool().contains(fake), "the pool answered this one");
        assert_ne!(fake, Ipv4Addr::new(203, 0, 113, 7));
        handle.join().expect("resolver stub");
    }

    /// A responder that answers every A query with one fixed address, built by hand so
    /// the test does not lean on the codec under test to produce what it then reads.
    fn resolver_answering(addr: [u8; 4]) -> (Resolver, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            sock.set_read_timeout(Some(Duration::from_secs(5)))
                .expect("timeout");
            if let Ok((n, from)) = sock.recv_from(&mut buf) {
                let q = &buf[..n];
                let mut end = 12;
                while end < q.len() && q[end] != 0 {
                    end += q[end] as usize + 1;
                }
                let mut reply = Vec::new();
                reply.extend_from_slice(&q[..2]);
                reply.extend_from_slice(&0x8180u16.to_be_bytes());
                reply.extend_from_slice(&[0, 1, 0, 1, 0, 0, 0, 0]);
                reply.extend_from_slice(&q[12..end + 5]);
                reply.extend_from_slice(&[0xC0, 0x0C]);
                reply.extend_from_slice(&[0, 1, 0, 1]);
                reply.extend_from_slice(&60u32.to_be_bytes());
                reply.extend_from_slice(&[0, 4]);
                reply.extend_from_slice(&addr);
                let _ = sock.send_to(&reply, from);
            }
        });
        let mut ups = crate::dns_tunnel::Upstreams::new();
        ups.push(crate::dns_tunnel::Pool::System, at);
        (Resolver::new(ups), handle)
    }

    /// And with a resolver, the name is resolved and a flow opens - which is the whole
    /// path for a datagram to a fake address.
    #[test]
    fn a_name_with_a_resolver_opens_a_flow() {
        let mut pool = FakeIp::default_range().expect("default");
        let fake = pool.assign("api.example", 60, 0).expect("assign");
        let (resolver, handle) = resolver_answering([203, 0, 113, 7]);
        let mut e = Entry::new(pool, 53, Some(resolver));

        assert!(e.claim(&from_client(fake, 443, b"hello")));
        assert_eq!(e.flows(), 1, "a flow was opened for the name");
        // The flow went to the address the name resolved to, not to the fake address,
        // which means nothing outside this device.
        let key = Destination {
            host: "api.example".into(),
            port: 443,
            sport: 40000,
            is_domain: true,
        }
        .key();
        let at = e
            .relay
            .destination_of(&key)
            .expect("the flow knows where it goes");
        assert_eq!(at.to_string(), "203.0.113.7:443");
        handle.join().expect("resolver stub");
    }
}
