//! The assembly: one userspace stack, one TUN device, one outbound backend.
//!
//! F1's inbound model meets F3's stack here. Packets arrive on the TUN, smoltcp
//! terminates TCP, and every accepted flow is relayed to the backend through
//! the F5 stream state machine, moving F4 pool blocks instead of copies.
//!
//! Nothing blocks: the stack is polled, the backend stream is switched to
//! non-blocking, and every partially completed step is retained - the socket's
//! send window, the stream's `pendingLength`, the flow's client-bound tail - so
//! a slow peer shows up as backpressure rather than a stalled thread.
//!
//! Known gaps, listed rather than implied:
//! - `Backend::dial` is a blocking call, so a slow node stalls the poll loop
//!   while connecting. Running dial on the F6 queue is the fix.
//! - The tunnel intercepts the port it is told to listen on. A real transparent
//!   proxy has to answer a SYN for *any* port, which smoltcp cannot express as a
//!   listening socket; it needs either a listener per port or a packet-level SYN
//!   handler that creates the flow itself.
//! - One smoltcp socket serves one connection, so the listener is replaced as
//!   soon as it is taken. A connection arriving in the same ingress batch as
//!   another is therefore refused: the replacement cannot be bound while the
//!   previous socket is mid-handshake, and a pool of listeners on the same port
//!   does not work either (measured: the sockets stay in SynReceived, so the
//!   handshake never completes). lwIP, which the author uses, clones the
//!   listening PCB and so has a real backlog; smoltcp's socket model cannot
//!   express that.

use crate::backend::Backend;
use crate::buf::Buf;
use crate::dns_tunnel::{Pool, Resolver, Upstreams};
use crate::fakeip::{Derived, FakeIp};
use crate::group::{Group, Measured};
use crate::io_util::Stream;
use crate::net::Net;
use crate::poller::{self, PollFd};
use crate::stream::Stream as StreamFsm;
use crate::tun::{Handle, TunDevice};
use crate::udp_entry::{Entry, SharedEntry};
use crate::usage::{Counters, Direction, Route};
use smoltcp::iface::SocketHandle;
use smoltcp::socket::tcp;
use smoltcp::wire::IpAddress;
use std::collections::HashMap;
use std::io::{self, Read};
use std::net::{IpAddr, Ipv4Addr};
use std::sync::Arc;
use std::time::{Duration, Instant};

/// Bytes moved per poll, per direction.
const CHUNK: usize = 16 * 1024;

/// How long a span may wait for more before it is read anyway.
///
/// The stream's threshold coalesces acknowledgements during a burst, but on its
/// own it would hold a small request back forever waiting for company that is
/// never coming. The author's engine pairs the threshold with a timer for
/// exactly this reason (its `cancelTimer`/coalescing timer flushes the deferred
/// ACK), so the tunnel carries the timer half.
const ACK_DELAY: Duration = Duration::from_millis(2);

/// How many "why this flow could not be opened" reasons are kept, so the list cannot grow
/// without bound.
const MAX_REFUSALS: usize = 16;

/// A round of probing that is running, and what the thread it owns will send.
struct Probe {
    /// The group it was started for, and the numbers it measured, in the order the members were walked.
    round: std::sync::mpsc::Receiver<(String, Vec<(String, Measured)>)>,
}

/// One relayed flow: a terminated client connection on one side, the backend
/// stream on the other.
struct Flow {
    handle: SocketHandle,
    /// The F5 state machine: bitmask flags, write tags, ACK policy.
    fsm: StreamFsm,
    /// The far side, set non-blocking.
    remote: Box<dyn Stream>,
    /// Which way this flow left the device, so the bytes it carries are counted on the right one.
    route: Route,
    /// Read from the client into a pool block, so whatever encrypts next sees
    /// pooled memory rather than a local buffer.
    rx: Buf,
    /// Set when `rx` holds data the stream refused because it was busy. The
    /// block is offered again before anything newer is drained, or bytes would
    /// be lost.
    rx_holds: bool,
    /// Bytes destined for the client that its socket would not take yet.
    to_client: Vec<u8>,
    to_client_off: usize,
    /// When the oldest unread byte arrived, so the timer half of delayed ACK
    /// knows when a span has waited long enough.
    held_since: Option<Instant>,
    remote_eof: bool,
    client_eof: bool,
    done: bool,
}

/// What a destination turns out to be once the pool and the resolver have been asked.
///
/// The two halves answer different questions, which is why they are not one field: `name` is
/// what the flow is dialled as, and `real` is what the rules may match as an address - a fake
/// address is not an address the rules may see.
struct Lookup {
    /// The name the flow is dialled as, when one is known.
    name: Option<String>,
    /// The address, offered to the rules only when it is a real one.
    real: Option<IpAddr>,
}

pub struct Tunnel<D: TunDevice> {
    net: Net<D>,
    backend: Arc<dyn Backend>,
    listen_port: u16,
    /// The socket waiting for the next connection. One smoltcp socket serves
    /// one connection, so taking it consumes it and a fresh listener replaces
    /// it for the next one.
    listener: SocketHandle,
    flows: Vec<Flow>,
    accepted: usize,
    finished: usize,
    /// The UDP side, when one is configured.
    ///
    /// Installed only when an upstream resolver is known, because fake-IP mode without one
    /// answers every name with an address it cannot then reach - which turns a working
    /// device into one that resolves nothing, worse than not touching UDP at all.
    udp: Option<std::sync::Arc<std::sync::Mutex<Entry>>>,
    /// Why the last few flows could not be opened.
    ///
    /// A reset tells the client as much as the engine tells it, but it tells a *caller*
    /// nothing: an address with no name behind it and a far side that refused the
    /// connection look identical from outside. The UDP side keeps its reasons for the same
    /// purpose.
    refusals: Vec<String>,
    /// What has crossed this device, per route (§6.25).
    ///
    /// Atomics behind an `Arc` because the counters are written where the bytes move, and the app's
    /// `stats.read` action reads them from somewhere else entirely (the control channel).
    counters: Arc<Counters>,
    /// The policy groups (§6.20), and the node each member names.
    ///
    /// A rule whose policy is a group's name goes to whichever member the group is using, which is what
    /// the engine's `lookupMatchedPolicy:group:` does with the same two pieces.
    ///
    /// Shared behind a mutex rather than owned, because the `group.read` control action asks what each
    /// group resolved to **at the moment the message arrives** (the engine's
    /// `-[DLWRuleManager allPolicyGroupResults]`), and the object that answers it is the datagram entry,
    /// which is not this one. A snapshot handed over when the device was built would be stale after the
    /// first round of probing.
    groups: Arc<std::sync::Mutex<Vec<Group>>>,
    /// One backend per named node, built once: a group hands out a member per flow, and a node's setup
    /// belongs to the node rather than to every connection through it.
    members: HashMap<String, Arc<dyn Backend>>,
    /// A round of probing that is running, and where its numbers will arrive.
    ///
    /// The engine's probing is asynchronous (`_startTestStream`, `_doNextTesting`); here a round is a thread
    /// that measures every member and sends the results back, and `poll` only ever reads what it left. A
    /// synchronous round inside the loop would put a whole node's timeout in front of every flow.
    probe: Option<Probe>,
    /// When this tunnel started, so the groups' intervals have a clock. Seconds, which is what `interval`
    /// and `timeout` are measured in.
    started: Instant,
    /// How long a flow's dial may take before it is refused.
    ///
    /// The engine's own value is not recorded (its `connectToHost:onPort:withTimeout:error:` takes one, but
    /// the spec does not say what it passes); ten seconds here, and a caller can set it. What matters is
    /// that there is one: without it a node that accepts and then says nothing holds a flow until the
    /// operating system gives up.
    dial_timeout: Duration,
    /// Whether the control channel accepts messages that are not in the channel's envelope. See
    /// `udp_entry::Entry::accept_plain_control` for why it is off.
    plain_control: bool,
    /// The control channel's key, when the device has one. See `udp_entry::Entry::set_control_key`.
    control_key: Option<Vec<u8>>,
    /// Which UDP-over-TCP framing the node wants (`Server.uot`), for the datagrams a rule sends to the
    /// proxy. Zero means the node was never asked for datagrams, and a proxied datagram is refused.
    uot: u8,
    /// Which datagram framing the node was asked for (`Server.udp`; 3 is XUDP).
    datagram: u8,
    /// The rules, once a caller has loaded them.
    ///
    /// The engine consults `DLWRuleManager` per connection and per query; this path makes one
    /// decision - where a flow goes - so this is where they are consulted.
    rules: Option<crate::rules::Rules>,
    /// The device's own route, for a rule that says `DIRECT`.
    ///
    /// The engine keeps a direct outbound beside the proxies, and a DIRECT rule means "not
    /// through the proxy" rather than "through this one". Built once in `new`, so a rule that
    /// fires does not pay for a registry lookup per connection.
    direct: Option<Arc<dyn Backend>>,
}

impl<D: TunDevice> Tunnel<D> {
    pub fn new(
        dev: D,
        ip: Ipv4Addr,
        prefix_len: u8,
        backend: Arc<dyn Backend>,
        listen_port: u16,
    ) -> Self {
        let mut net = Net::new(dev, ip, prefix_len);
        let listener = net.listen(listen_port);
        Tunnel {
            net,
            backend,
            listen_port,
            listener,
            flows: Vec::new(),
            accepted: 0,
            finished: 0,
            udp: None,
            refusals: Vec::new(),
            counters: Arc::new(Counters::new()),
            groups: Arc::new(std::sync::Mutex::new(Vec::new())),
            members: HashMap::new(),
            probe: None,
            started: Instant::now(),
            dial_timeout: Duration::from_secs(10),
            plain_control: false,
            control_key: None,
            uot: 0,
            datagram: 0,
            rules: None,
            direct: crate::backend::Registry::builtin()
                .build(&crate::backend::Server {
                    kind: "direct".into(),
                    ..Default::default()
                })
                .map(Arc::from)
                .ok(),
        }
    }

    /// Let UDP be intercepted, with `upstream` as the resolver that turns a name back into
    /// an address.
    ///
    /// Without this the tunnel does not touch UDP at all, which is the behaviour every
    /// other test here was written against: a datagram goes to the stack the way it always
    /// did.
    pub fn intercept_udp(&mut self, upstream: std::net::SocketAddr, dns_port: u16) {
        self.intercept_udp_over(upstream, dns_port, crate::dns_tunnel::Transport::Udp);
    }

    /// Let UDP be intercepted, with the upstream asked over a particular transport.
    ///
    /// UDP and TCP carry the same DNS message and differ only in framing, so this only
    /// decides which one the *first* query goes out on: a reply that comes back truncated
    /// is retried over TCP either way, because that is what its TC bit asks for.
    pub fn intercept_udp_over(
        &mut self,
        upstream: std::net::SocketAddr,
        dns_port: u16,
        transport: crate::dns_tunnel::Transport,
    ) {
        let mut upstreams = Upstreams::new();
        upstreams.push_over(Pool::System, upstream, transport);
        self.install_udp_entry(upstreams, dns_port);
    }

    /// Let UDP be intercepted with the upstream reached inside TLS.
    ///
    /// The name the certificate has to carry and the CA to pin are both required: without either
    /// there is nothing to verify the resolver against, and a query that cannot be verified is
    /// not one this device should be sending.
    pub fn intercept_dot(
        &mut self,
        upstream: std::net::SocketAddr,
        dns_port: u16,
        sni: &str,
        ca: &str,
    ) {
        let mut upstreams = Upstreams::new();
        upstreams.push_dot(Pool::System, upstream, sni, ca);
        self.install_udp_entry(upstreams, dns_port);
    }

    /// Hijack DNS onto a resolver reached over HTTPS (`DLWDohSocket`).
    ///
    /// The same pinned certificate and the same name as DoT, because it is the same server reached
    /// a different way: what differs is only what goes on inside the session.
    pub fn intercept_doh(
        &mut self,
        upstream: std::net::SocketAddr,
        dns_port: u16,
        sni: &str,
        ca: &str,
    ) {
        let mut upstreams = Upstreams::new();
        upstreams.push_doh(Pool::System, upstream, sni, ca);
        self.install_udp_entry(upstreams, dns_port);
    }

    /// Hijack DNS onto a resolver reached over QUIC (RFC 9250).
    ///
    /// The same pinned certificate and the same name again: a QUIC handshake is a TLS handshake, and
    /// this kernel's policy about anchors does not change with the transport underneath it.
    pub fn intercept_doq(
        &mut self,
        upstream: std::net::SocketAddr,
        dns_port: u16,
        sni: &str,
        ca: &str,
    ) {
        let mut upstreams = Upstreams::new();
        upstreams.push_doq(Pool::System, upstream, sni, ca);
        self.install_udp_entry(upstreams, dns_port);
    }

    /// Build the UDP side around a set of upstreams. One place, so every way of reaching a
    /// resolver installs the same entry and the same claim hook.
    fn install_udp_entry(&mut self, upstreams: Upstreams, dns_port: u16) {
        // The engine's own default range. A range that cannot be parsed would be a
        // compile-time constant changing, not a runtime condition.
        let pool = FakeIp::default_range().expect("the default fake-IP range parses");
        let entry = Entry::new(pool, dns_port, Some(Resolver::new(upstreams)));
        let shared = std::sync::Arc::new(std::sync::Mutex::new(entry));
        {
            // The counters are the tunnel's, so what a control message reports is what the flows that
            // produced them counted - and the channel's switch travels with the entry that reads it.
            let mut entry = shared.lock().expect("the entry is fresh");
            entry.set_counters(Arc::clone(&self.counters));
            entry.accept_plain_control(self.plain_control);
            entry.set_control_key(self.control_key.clone());
            // The UDP entry needs the node too: a datagram a rule sends to the proxy travels as UoT
            // frames on a stream from that node (`udp_entry::Entry::set_backend`).
            entry.set_backend(Arc::clone(&self.backend), self.uot, self.datagram);
            // The groups are handed over as the shared handle rather than as a copy: `group.read` asks
            // what they resolved to when the message arrives, and a copy would answer with what they had
            // resolved to when the device was built.
            entry.set_group_source(Arc::clone(&self.groups));
        }
        self.net
            .set_claim(Box::new(SharedEntry(std::sync::Arc::clone(&shared))));
        self.udp = Some(shared);
    }

    /// Install the groups a config asked for, with the nodes their members name.
    ///
    /// A node that cannot be built is an error here rather than at the first flow that needs it, and so is
    /// a member with no node: a group that silently lost a member would be a group quietly measuring and
    /// using fewer nodes than its author wrote.
    pub fn set_groups(
        &mut self,
        groups: Vec<Group>,
        nodes: &[(String, crate::backend::Server)],
    ) -> Result<(), String> {
        let registry = crate::backend::Registry::builtin();
        let mut built: HashMap<String, Arc<dyn Backend>> = HashMap::new();
        for (name, node) in nodes {
            let backend = registry
                .build(node)
                .map_err(|e| format!("node {name:?}: {e}"))?;
            built.insert(name.clone(), Arc::from(backend));
        }
        for group in &groups {
            for member in &group.members {
                if !built.contains_key(member) {
                    return Err(format!(
                        "group {:?} names the member {member:?}, which is not a node here",
                        group.name
                    ));
                }
            }
        }
        self.members = built;
        *self.groups.lock().expect("the groups") = groups;
        Ok(())
    }

    /// The groups installed, for a caller that wants to report or inspect them.
    ///
    /// A guard rather than a slice: the groups are shared with the datagram device (they are read at the
    /// moment a `group.read` arrives), so there is no `&[Group]` to hand back - and pretending otherwise
    /// would be the snapshot this sharing exists to avoid.
    pub fn groups(&self) -> std::sync::MutexGuard<'_, Vec<Group>> {
        self.groups.lock().expect("the groups")
    }

    /// How long a flow's dial may take. See the field's note for where the number comes from.
    pub fn set_dial_timeout(&mut self, timeout: Duration) {
        self.dial_timeout = timeout;
    }

    /// Seconds since this tunnel started, which is the clock the groups' intervals are on.
    fn now(&self) -> u64 {
        self.started.elapsed().as_secs()
    }

    /// One step of the speed test: take the numbers a round left, or start a round that is due.
    ///
    /// One round at a time, as the engine's `_doNextTesting` walks its members one after another, and the
    /// results are applied where they arrive rather than where they were asked for - which is what lets the
    /// round own a thread while the data path keeps moving.
    fn probe_once(&mut self) -> bool {
        if let Some(probe) = self.probe.as_ref() {
            match probe.round.try_recv() {
                Ok((name, results)) => {
                    self.probe = None;
                    let now = self.now();
                    // The Arc is cloned so the guard borrows the clone rather than the tunnel: what follows
                    // needs `&mut self`, and a guard taken off `self` would hold it.
                    let groups = Arc::clone(&self.groups);
                    let mut groups = groups.lock().expect("the groups");
                    if let Some(group) = groups.iter_mut().find(|group| group.name == name) {
                        group.finish(now, &results);
                    }
                    return true;
                }
                Err(std::sync::mpsc::TryRecvError::Empty) => return false,
                // The thread went away without sending: a round that produced nothing, which the next
                // interval will ask for again.
                Err(std::sync::mpsc::TryRecvError::Disconnected) => {
                    self.probe = None;
                    return false;
                }
            }
        }
        let now = self.now();
        let groups = Arc::clone(&self.groups);
        let groups = groups.lock().expect("the groups");
        let due = groups
            .iter()
            .position(|group| group.due(now) && crate::group::target(&group.url).is_some());
        drop(groups);
        match due {
            Some(at) => {
                self.start_round(at);
                true
            }
            None => false,
        }
    }

    /// Measure every member of one group, on a thread of its own.
    ///
    /// The thread holds clones of the members' backends, so it measures the nodes a flow would use. A dial
    /// has no timeout of its own here, so a member that is black-holed can hold the round open for as long
    /// as the operating system takes to give up; the round is not on the data path, and a number that comes
    /// back over the group's timeout is thrown away by `group::measured`.
    fn start_round(&mut self, at: usize) {
        let groups = Arc::clone(&self.groups);
        let groups = groups.lock().expect("the groups");
        let group = &groups[at];
        let Some(target) = crate::group::target(&group.url) else {
            return;
        };
        let name = group.name.clone();
        let timeout = group.timeout;
        let members: Vec<(String, Arc<dyn Backend>)> = group
            .members
            .iter()
            .filter_map(|member| {
                self.members
                    .get(member)
                    .map(|backend| (member.clone(), Arc::clone(backend)))
            })
            .collect();

        let (sender, round) = std::sync::mpsc::channel();
        std::thread::spawn(move || {
            // The same concurrency the model's own rounds use (§6.20's `_parallelCountForServerCount`), so
            // what a test measures for a round is what a device does.
            let names: Vec<String> = members.iter().map(|(name, _)| name.clone()).collect();
            let results = crate::group::measure_all(&names, timeout, |member| {
                let backend = members.iter().find(|(name, _)| name == member)?;
                let started = Instant::now();
                // The stream is dropped here: the probe is the time to open a flow, not a conversation
                // over one. The dial gets the group's own `timeout` as its allowance, which is what bounds a
                // member that accepts and then says nothing.
                match backend
                    .1
                    .dial(&target, Duration::from_millis(timeout.saturating_mul(1000)))
                {
                    Ok(_stream) => Some(started.elapsed().as_millis() as u64),
                    Err(_) => None,
                }
            });
            let _ = sender.send((name, results));
        });
        self.probe = Some(Probe { round });
    }

    /// The backend for the member a named group is using.
    ///
    /// `None` when the name is not a group's, which is what a policy group's name meant before there were
    /// groups: the configured proxy.
    fn member_for(&mut self, name: &str) -> Option<Arc<dyn Backend>> {
        let groups = Arc::clone(&self.groups);
        let mut groups = groups.lock().expect("the groups");
        let group = groups.iter_mut().find(|group| group.name == name)?;
        let member = group.pick()?;
        let backend = self.members.get(&member).cloned();
        if backend.is_none() {
            self.refuse(format!(
                "the group {name} picked the member {member}, which has no node"
            ));
        }
        backend
    }

    /// What has crossed this device, per route, in the engine's five counters (§6.25).
    pub fn usage(&self) -> crate::usage::Usage {
        self.counters.snapshot()
    }

    /// Whether the control channel accepts messages without the engine's encryption.
    ///
    /// The switch is this kernel's own, not the engine's: see `udp_entry::Entry::accept_plain_control`.
    pub fn set_plain_control(&mut self, on: bool) {
        self.plain_control = on;
        if let Some(udp) = self.udp.as_ref() {
            if let Ok(mut entry) = udp.lock() {
                entry.accept_plain_control(on);
            }
        }
    }

    /// The device's control-channel key, so a message in the envelope can be opened.
    pub fn set_control_key(&mut self, key: Option<Vec<u8>>) {
        self.control_key = key;
        if let Some(udp) = self.udp.as_ref() {
            if let Ok(mut entry) = udp.lock() {
                entry.set_control_key(self.control_key.clone());
            }
        }
    }

    /// The node's UDP-over-TCP framing (`Server.uot`), which is what a datagram a rule sends to the
    /// proxy is framed with. Set before the UDP entry is installed or after; either way it is the same
    /// entry that reads it.
    pub fn set_uot(&mut self, uot: u8, udp: u8) {
        self.uot = uot;
        self.datagram = udp;
        if let Some(holder) = self.udp.as_ref() {
            if let Ok(mut entry) = holder.lock() {
                entry.set_backend(Arc::clone(&self.backend), uot, udp);
            }
        }
    }

    /// The UDP side, once it is installed.
    pub fn udp(&self) -> Option<&std::sync::Arc<std::sync::Mutex<Entry>>> {
        self.udp.as_ref()
    }

    /// Why the last few flows could not be opened.
    pub fn refusals(&self) -> &[String] {
        &self.refusals
    }

    /// Load the rules that decide where a flow goes.
    ///
    /// `rules::Rules::unsupported` is deliberately *not* filtered here: a line this kernel
    /// cannot honour is a caller's to report, and dropping it silently is how a config comes
    /// to look matched when it was not. The UDP side gets the same rules, because a name a rule
    /// sends out for real is a decision made where the query is answered.
    pub fn set_rules(&mut self, rules: crate::rules::Rules) {
        if let Some(udp) = self.udp.as_ref() {
            if let Ok(mut entry) = udp.lock() {
                entry.set_rules(rules.clone());
            }
        }
        self.rules = Some(rules);
    }

    fn refuse(&mut self, reason: String) {
        // A refusal is a flow this device did not carry, which is what the engine's `reject` counts
        // (a count of flows, not of bytes).
        self.counters.refused();
        if self.refusals.len() >= MAX_REFUSALS {
            self.refusals.remove(0);
        }
        self.refusals.push(reason);
    }

    /// What is known about a destination before anything is opened: a name to dial, a real
    /// address, both, or neither.
    ///
    /// It is a type of its own rather than a pair because the two halves answer different
    /// questions: `name` is what the flow is dialled as, and `real` is what the rules may match
    /// as an address - and a fake address is not an address the rules may see.
    fn lookup(&self, dst: Ipv4Addr) -> Result<Lookup, &'static str> {
        // No UDP side means no pool: the tunnel is not in fake-IP mode, and the address the
        // client asked for is the address to reach.
        let Some(shared) = self.udp.as_ref() else {
            return Ok(Lookup {
                name: None,
                real: Some(IpAddr::V4(dst)),
            });
        };
        let Ok(entry) = shared.lock() else {
            return Ok(Lookup {
                name: None,
                real: Some(IpAddr::V4(dst)),
            });
        };
        let pool = entry.pool();
        match pool.derived(dst) {
            // The DNS address is a UDP-only hijack: DNS over TCP is not implemented, so this
            // is refused rather than dialled as if it were a host.
            Some(Derived::Dns) => Err("dns over tcp is not implemented yet"),
            Some(Derived::Gateway) => Err("the control channel is not implemented yet"),
            Some(Derived::BlackHole) => Err("the destination is the black-hole address"),
            Some(Derived::Unnamed) => Err("a reserved address in the fake range"),
            None => {
                if pool.contains(dst) {
                    return match pool.domain_of(dst, entry.now()) {
                        Some(name) => Ok(Lookup {
                            name: Some(name.to_string()),
                            real: None,
                        }),
                        // In the range but never handed out: not a name, and not an address
                        // worth reaching either. The UDP path refuses this the same way.
                        None => Err("a fake address that stands for nothing"),
                    };
                }
                // A real address. When a rule sent this name out for real, the resolver
                // remembered which name that was, so a rule written against the name still
                // applies to a connection that arrives carrying only the address.
                Ok(Lookup {
                    name: entry.real_name_for(dst, entry.now()),
                    real: Some(IpAddr::V4(dst)),
                })
            }
        }
    }

    /// The rules' second look, when the first one had no address to work with.
    ///
    /// `no-resolve` is the spec's name for "do not trigger DNS", so a rule that carries it is not
    /// allowed a lookup and a rule that does not is asking for one. A name that matched nothing
    /// therefore gets one more pass with the address it resolves to - and only when the rules
    /// contain an address rule that could use the answer, so a name no rule can match is not
    /// looked up for nothing.
    fn decision_with_a_lookup(
        &mut self,
        request: &mut crate::rules::Request<'_>,
        lookup: &Lookup,
    ) -> Option<crate::rules::Rule> {
        let name = lookup.name.clone()?;
        if lookup.real.is_some()
            || !self
                .rules
                .as_ref()
                .is_some_and(crate::rules::Rules::needs_resolve)
        {
            return None;
        }
        request.ip = Some(self.resolve_for_rules(&name)?);
        self.rules
            .as_ref()
            .and_then(|rules| rules.decide(request))
            .cloned()
    }

    /// The address a name resolves to, for a rule that has to be matched against one.
    ///
    /// The entry's resolver is the same one the DNS side uses, so a rule sees the answer the
    /// device would have given rather than a second opinion - and that answer names its
    /// addresses on the way through, so the flow is still known by its name afterwards.
    fn resolve_for_rules(&mut self, name: &str) -> Option<IpAddr> {
        let shared = Arc::clone(self.udp.as_ref()?);
        let resolved = {
            let mut entry = match shared.lock() {
                Ok(entry) => entry,
                Err(_) => return None,
            };
            let now = entry.now();
            entry.resolve_address(name, now)
        };
        match resolved {
            Ok(addr) => Some(addr),
            Err(why) => {
                // A rule that wanted an address did not get one. That is a refusal with a reason,
                // not a silent fall-through to the default route.
                self.refuse(format!(
                    "{name} had to be resolved for a rule and could not be: {why}"
                ));
                None
            }
        }
    }

    /// The stack underneath, for tests.
    pub fn net(&mut self) -> &mut Net<D> {
        &mut self.net
    }

    /// The TUN device's own handle, so the caller can block on it instead of polling in a spin.
    /// `None` for the in-memory devices tests use. It is the device's, not a socket: on Windows they
    /// are different kinds of kernel object (`tun::Handle` says which).
    pub fn handle(&self) -> Option<Handle> {
        self.net.handle()
    }

    /// Everything one turn of the loop should wait on: the device, plus each
    /// flow's far side.
    ///
    /// Waiting on the device alone would leave every flow event to be found by
    /// the timeout, which puts a floor under latency equal to that timeout. The
    /// author's engine keeps one poll set per component, and this is the same
    /// idea: the descriptor is ready exactly when a flow has something to move.
    #[cfg(unix)]
    pub fn poll_set(&self) -> Vec<PollFd> {
        let mut fds = Vec::with_capacity(1 + self.flows.len());
        if let Some(fd) = self.net.handle() {
            fds.push(PollFd::new(fd, poller::POLLIN));
        }
        for flow in &self.flows {
            if let Some(fd) = flow.remote.socket() {
                let mut events: i16 = 0;
                if !flow.remote_eof {
                    events |= poller::POLLIN;
                }
                // Writable is worth waiting for only when we owe the far side
                // bytes; otherwise a nearly always-writable socket spins.
                if flow.to_client_off < flow.to_client.len() || flow.remote.wants_write() {
                    events |= poller::POLLOUT;
                }
                if events != 0 {
                    fds.push(PollFd::new(fd, events));
                }
            }
        }
        fds
    }

    /// Block until the device or a flow has work, or `max_ms` passes.
    ///
    /// `max_ms` is a bound for the timers, not the mechanism: readiness is what
    /// normally ends the wait.
    #[cfg(unix)]
    pub fn wait(&self, max_ms: i32) {
        let mut fds = self.poll_set();
        if fds.is_empty() {
            std::thread::sleep(std::time::Duration::from_millis(max_ms as u64));
            return;
        }
        // A failure here only means the loop runs once more; it is not fatal.
        let _ = poller::poll(&mut fds, max_ms);
    }

    /// Flows currently being relayed.
    pub fn flows(&self) -> usize {
        self.flows.len()
    }

    /// Flows accepted since startup.
    pub fn accepted(&self) -> usize {
        self.accepted
    }

    /// The listening socket's state. Diagnostics: a handshake that never
    /// completes is either a listener that never left Listen or a peer that
    /// never got its reply.
    pub fn listener_state(&mut self) -> tcp::State {
        self.net.tcp(self.listener).state()
    }

    /// Flows that ran to completion.
    pub fn finished(&self) -> usize {
        self.finished
    }

    /// `(remote_eof, client_eof, rx_holds)` for the first flow, for diagnostics.
    pub fn flow_flags(&self) -> Option<(bool, bool, bool)> {
        self.flows
            .first()
            .map(|f| (f.remote_eof, f.client_eof, f.rx_holds))
    }

    /// The first flow's socket queues `(recv_queue, send_queue)`, so a stall
    /// can be attributed to a full buffer rather than guessed at.
    pub fn flow_queues(&mut self) -> Option<(usize, usize)> {
        let handle = self.flows.first()?.handle;
        let sock = self.net.tcp(handle);
        Some((sock.recv_queue(), sock.send_queue()))
    }

    /// Bytes still queued inside the tunnel, for diagnostics: a stall with
    /// bytes here is ours, a stall with none is downstream.
    pub fn queued_bytes(&self) -> usize {
        self.flows
            .iter()
            .map(|f| f.to_client.len() + f.fsm.pending_len())
            .sum()
    }

    /// One ingress/egress pass plus one step of every flow. Returns whether
    /// anything happened, so a caller can park when the tunnel is idle.
    pub fn poll(&mut self) -> bool {
        let mut worked = self.net.poll();
        worked |= self.probe_once();

        if self.net.tcp(self.listener).state() == tcp::State::Established {
            let handle = self.listener;
            self.adopt(handle);
            // Bind the replacement straight away, so the next connection has
            // something to be accepted by.
            self.listener = self.net.listen(self.listen_port);
            worked = true;
        }

        let mut i = 0;
        while i < self.flows.len() {
            worked |= self.service(i);
            if self.flows[i].done {
                let f = self.flows.swap_remove(i);
                self.net.tcp(f.handle).close();
                self.finished += 1;
                worked = true;
            } else {
                i += 1;
            }
        }

        // The UDP side every pass: a flow's reply arrives when its upstream decides to
        // send it, which is not when the client next sends something, so waiting for
        // ingress to service it would put the client's answer behind its own next query.
        if let Some(udp) = self.udp.as_ref() {
            if let Ok(mut entry) = udp.lock() {
                worked |= entry.service();
            }
            self.net.flush_claim();
        }
        worked
    }

    /// Take the established connection and open the far side for it.
    fn adopt(&mut self, handle: SocketHandle) {
        // The destination the client asked for, not the client itself: our stack accepts
        // traffic for any address, so the local endpoint of the accepted connection is the
        // original destination.
        let (dst, port) = match self.net.tcp(handle).local_endpoint() {
            Some(ep) => (ep.addr, ep.port),
            None => {
                self.net.tcp(handle).abort();
                return;
            }
        };
        // The engine turns a fake address back into its name on this path
        // (`isFakeIp(dst)` -> `DLWDNSContext.domainOfAddress:` -> relayed with `isDomain = 1`),
        // so the exit node resolves the name and the answer stays consistent with it. Only an
        // IPv4 destination can stand for a name: the pool is IPv4, and the engine's IPv6 fake
        // prefix is the low-level path. An IPv6 literal is dialled as written, in brackets so
        // the port cannot be read as part of the address.
        let (lookup, target) = match dst {
            IpAddress::Ipv4(v4) => match self.lookup(v4) {
                Ok(lookup) => {
                    let target = match &lookup.name {
                        Some(name) => format!("{name}:{port}"),
                        None => format!("{v4}:{port}"),
                    };
                    (lookup, target)
                }
                // A destination this device cannot mean: refused with a reason rather than
                // dialled, with the same reset the engine sends for it.
                Err(why) => {
                    self.refuse(why.to_string());
                    self.net.tcp(handle).abort();
                    return;
                }
            },
            IpAddress::Ipv6(v6) => (
                Lookup {
                    name: None,
                    real: Some(IpAddr::V6(v6)),
                },
                format!("[{v6}]:{port}"),
            ),
        };

        // The rules decide direct / proxy / reject before anything is dialled. The request
        // offers an address only when that address is real: offering a fake one would let an
        // IP rule match somewhere that exists nowhere, which is exactly the question
        // `no-resolve` is about.
        let mut request = crate::rules::Request {
            domain: lookup.name.as_deref(),
            ip: lookup.real,
            src: self
                .net
                .tcp(handle)
                .remote_endpoint()
                .map(|ep| match ep.addr {
                    IpAddress::Ipv4(v4) => IpAddr::V4(v4),
                    IpAddress::Ipv6(v6) => IpAddr::V6(v6),
                }),
            port,
            network: crate::rules::Network::Tcp,
        };
        let decision = match self
            .rules
            .as_ref()
            .and_then(|rules| rules.decide(&request))
            .cloned()
        {
            Some(rule) => Some(rule),
            // Nothing matched with the name alone. An address rule without `no-resolve` is
            // allowed to ask for a lookup, so this is where one happens - once, and only if the
            // rules contain such a rule.
            None => self.decision_with_a_lookup(&mut request, &lookup),
        };
        // A rule whose policy is a group's name goes to whichever member that group is using. A name that
        // is not a group's keeps the meaning it had before there were groups: the configured proxy.
        if let Some(crate::rules::Policy::Named(name)) = decision.as_ref().map(|rule| &rule.policy)
        {
            if let Some(backend) = self.member_for(name) {
                self.open(handle, backend, &target);
                return;
            }
        }
        let backend = match decision {
            Some(ref rule) if rule.policy == crate::rules::Policy::Reject => {
                self.refuse(format!(
                    "{target} matches {:?}, which rejects it",
                    rule.line
                ));
                self.net.tcp(handle).abort();
                return;
            }
            // DIRECT means the device's own route rather than the configured proxy.
            Some(ref rule) if rule.policy == crate::rules::Policy::Direct => self
                .direct
                .clone()
                .unwrap_or_else(|| Arc::clone(&self.backend)),
            // PROXY, a group's name that is not a group here, and no match at all - which is
            // what the kernel did before there were rules.
            _ => Arc::clone(&self.backend),
        };
        self.open(handle, backend, &target);
    }

    /// Dial and hand the connection to the state machine.
    ///
    /// One place where a flow is born, so the counters and the refusal reasons stay the same
    /// shape whichever route - proxy, direct - the flow is taking.
    fn open(&mut self, handle: SocketHandle, backend: Arc<dyn Backend>, target: &str) {
        // The route is decided once, here, and travels with the flow: counting at the byte paths
        // means knowing which counter to touch without looking anything up per buffer.
        let route = match self.direct.as_ref() {
            Some(direct) if Arc::ptr_eq(direct, &backend) => Route::Direct,
            _ => Route::Proxy,
        };
        match backend.dial(target, self.dial_timeout) {
            Ok(remote) => {
                let _ = remote.set_nonblocking(true);
                if let Some(rx) = self.net.pool().get(true) {
                    self.flows.push(Flow {
                        handle,
                        fsm: StreamFsm::new(),
                        remote,
                        route,
                        rx,
                        rx_holds: false,
                        to_client: Vec::new(),
                        to_client_off: 0,
                        held_since: None,
                        remote_eof: false,
                        client_eof: false,
                        done: false,
                    });
                    self.accepted += 1;
                }
            }
            // A node we cannot reach is this flow's problem, not the tunnel's:
            // reset it so the client sees a refusal rather than a hang.
            Err(e) => {
                self.refuse(format!("{target} could not be reached: {e}"));
                self.net.tcp(handle).abort();
            }
        }
    }

    /// Move bytes for one flow. Returns whether it made progress.
    fn service(&mut self, i: usize) -> bool {
        // Destructured so the stack and this flow are borrowed separately.
        let Tunnel {
            net,
            flows,
            counters,
            ..
        } = self;
        // Taken before the socket borrows the stack, so a flow can still reach
        // the pool for a fresh block.
        let pool = Arc::clone(net.pool());
        let f = &mut flows[i];
        let sock = net.tcp(f.handle);
        let mut moved = false;

        // ---- far side -> client -------------------------------------------
        if !f.remote_eof && f.to_client.is_empty() && sock.may_send() {
            // Read straight into the buffer we will send from: an intermediate
            // buffer here is a whole extra copy per byte on the client-bound
            // path, which is the direction a download spends its time in.
            //
            // One read per pass, which an A/B against a four-read variant measured as no different
            // (B/A 0.984, run noise +-4%): this relay is poll-driven and re-enters as soon as the
            // socket is readable again, so "fill the window in one call" buys nothing here.
            let start = f.to_client.len();
            f.to_client.resize(start + CHUNK, 0);
            match f.remote.read(&mut f.to_client[start..]) {
                Ok(0) => {
                    f.to_client.truncate(start);
                    f.remote_eof = true;
                    moved = true;
                }
                Ok(n) => {
                    f.to_client.truncate(start + n);
                    // What came back from the far side is this route's inbound traffic.
                    counters.add(f.route, Direction::In, n as u64);
                    moved = true;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    f.to_client.truncate(start);
                }
                Err(_) => {
                    f.to_client.truncate(start);
                    f.remote_eof = true;
                    moved = true;
                }
            }
        }
        if !f.to_client.is_empty() {
            if let Ok(n) = sock.send_slice(&f.to_client[f.to_client_off..]) {
                f.to_client_off += n;
                moved = true;
                if f.to_client_off >= f.to_client.len() {
                    f.to_client.clear();
                    f.to_client_off = 0;
                }
            }
        }

        // ---- client -> far side -------------------------------------------
        if !f.done && !f.remote_eof {
            // A block the stream refused goes first, or the peer would see the
            // newer bytes ahead of it.
            if f.rx_holds {
                match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                    Ok(Some(n)) => {
                        f.rx_holds = false;
                        counters.add(f.route, Direction::Out, n);
                        moved = true;
                    }
                    Ok(None) => {}
                    Err(_) => f.done = true,
                }
            }
            // The stream keeps a reference to any block whose write was only
            // partial (its pendingLength tail), so such a block must not be
            // written into again. Take a fresh one before touching the window.
            if !f.rx_holds && !f.done && !f.rx.exclusive() {
                match pool.get(true) {
                    Some(fresh) => f.rx = fresh,
                    None => return moved,
                }
            }
            // Track how long a span has been waiting, and read it anyway once
            // the delay is up: coalescing must not become starvation.
            let queued = sock.recv_queue();
            if queued == 0 {
                f.held_since = None;
            } else if f.held_since.is_none() {
                f.held_since = Some(Instant::now());
            }
            let waited = f.held_since.is_some_and(|t| t.elapsed() >= ACK_DELAY);
            let read = if waited {
                f.fsm.drain_client_now(sock, f.rx.window())
            } else {
                f.fsm.drain_client(sock, f.rx.window())
            };
            if !f.rx_holds && !f.done {
                match read {
                    Ok(Some(n)) => {
                        f.rx.set_len(n);
                        match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                            Ok(Some(written)) => {
                                counters.add(f.route, Direction::Out, written);
                                moved = true;
                            }
                            Ok(None) => f.rx_holds = true,
                            Err(_) => f.done = true,
                        }
                    }
                    Ok(None) => {}
                    Err(_) => f.done = true,
                }
            }
            // Whatever tail the stream still retains goes out too, and it is the same traffic.
            if let Ok(extra) = f.fsm.flush_pending(&mut *f.remote) {
                if extra > 0 {
                    counters.add(f.route, Direction::Out, extra as u64);
                    moved = true;
                }
            }
        }

        // ---- teardown -----------------------------------------------------
        if !sock.may_recv() && !f.client_eof {
            // The client is done sending: pass the half-close on, so the far
            // side can finish its reply without waiting for a close that will
            // not come (and without us dropping the read side).
            f.client_eof = true;
            let _ = f.remote.shutdown_write();
            moved = true;
        }
        if f.remote_eof && f.to_client.is_empty() && f.fsm.pending_len() == 0 {
            // Nothing left in either direction.
            f.done = true;
            moved = true;
        }
        if !sock.is_open() && f.client_eof {
            f.done = true;
            moved = true;
        }
        moved
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::{Registry, Server};
    use crate::io_util::TcpStreamBox;
    use crate::tun::loopback;
    use std::io::Write as _;
    use std::net::{SocketAddr, TcpListener, UdpSocket};
    use std::sync::atomic::{AtomicUsize, Ordering};
    use std::sync::Mutex;
    use std::time::{Duration, Instant};

    const FIRE: [u8; 4] = [10, 9, 0, 2];
    const HOST: [u8; 4] = [10, 9, 0, 1];

    /// An origin that answers with a fixed body and closes, standing in for the
    /// site a user asked for. Returns its address, which is also the port the
    /// tunnel must intercept.
    fn spawn_origin(body: &'static str) -> (String, u16) {
        spawn_origin_body(body.as_bytes().to_vec())
    }

    /// An origin that writes `body` and closes, with no protocol around it, so
    /// the throughput measurement can compare bytes exactly.
    fn spawn_raw_origin(body: Vec<u8>) -> (String, u16) {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind origin");
        let addr = l.local_addr().expect("origin addr");
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                let body = body.clone();
                std::thread::spawn(move || {
                    let mut sink = [0u8; 1024];
                    let _ = s.read(&mut sink);
                    let _ = s.write_all(&body);
                    let _ = s.flush();
                });
            }
        });
        (addr.to_string(), addr.port())
    }

    /// An origin serving `body` as an HTTP response, for the correctness tests.
    fn spawn_origin_body(body: Vec<u8>) -> (String, u16) {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind origin");
        let addr = l.local_addr().expect("origin addr");
        std::thread::spawn(move || {
            let body = body.clone();
            // Serve every connection, so a multi-flow test is not limited by
            // the harness accepting only one.
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                let body = body.clone();
                std::thread::spawn(move || {
                    let mut buf = [0u8; 1024];
                    let _ = s.read(&mut buf);
                    let head = format!(
                        "HTTP/1.0 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                        body.len()
                    );
                    let _ = s.write_all(head.as_bytes());
                    let _ = s.write_all(&body);
                    let _ = s.flush();
                });
            }
        });
        (addr.to_string(), addr.port())
    }

    /// Drive both sides until the proxy has taken `want` connections.
    ///
    /// Waiting on the proxy rather than on the client matters: the client
    /// reaches Established as soon as the SYN-ACK arrives, which is before the
    /// proxy has seen the final ACK and taken the flow.
    fn drive_until_accepted(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        want: usize,
        handle: smoltcp::iface::SocketHandle,
    ) {
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if tunnel.accepted() >= want {
                return;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert!(
            tunnel.accepted() >= want,
            "proxy took {} of {want} connections: client {:?}, listener {:?}",
            tunnel.accepted(),
            host.tcp(handle).state(),
            tunnel.listener_state()
        );
    }

    /// The assembled kernel, with no root and no external server: a peer stack
    /// talks to our stack over the in-memory TUN pair, and the flow crosses the
    /// stream state machine and the pool to a real origin socket.
    #[test]
    fn a_flow_crosses_the_stack_to_a_real_origin() {
        const BODY: &str = "SHADOWCORE_TUNNEL_OK";
        let (origin, origin_port) = spawn_origin(BODY);

        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            // Intercept the port the client is actually asking for.
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        // As a real client would: everything not on-link goes to the tunnel.
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        // The client asks for the origin itself; the tunnel is expected to
        // accept the destination and dial it through the backend.
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let cli = host.connect(40000, origin_addr);

        // Handshake first.
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if host.tcp(cli).state() == tcp::State::Established {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(
            host.tcp(cli).state(),
            tcp::State::Established,
            "handshake incomplete: client {:?}, tunnel listener {:?}",
            host.tcp(cli).state(),
            tunnel.listener_state()
        );

        let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\nConnection: close\r\n\r\n");
        assert!(host.tcp(cli).send_slice(request.as_bytes()).unwrap() > 0);

        // The wait set has to include the flow's far side, or a response could
        // only be noticed when the timeout expired - a floor under every
        // response's latency. The device has no descriptor here (in-memory), so
        // the only entries are the flows' sockets. Two turns, because the
        // tunnel adopts the connection and dials on the first one.
        for _ in 0..2 {
            tunnel.poll();
            host.poll();
        }
        let set = tunnel.poll_set();
        assert!(
            set.iter().any(|p| p.events & poller::POLLIN != 0),
            "the flow's descriptor is missing: {set:?}"
        );

        let mut received = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(10);
        while Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            match host.tcp(cli).recv_slice(&mut buf) {
                Ok(0) => {}
                Ok(n) => received.extend_from_slice(&buf[..n]),
                Err(_) => {}
            }
            // Exit on the marker, never on a byte count: the response head is
            // longer than the body, so a count would stop before the body
            // arrives and report a loss that is not there.
            if String::from_utf8_lossy(&received).contains(BODY)
                || host.tcp(cli).state() == tcp::State::Closed
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }

        let text = String::from_utf8_lossy(&received);
        assert!(
            text.contains("200 OK"),
            "no response crossed the tunnel: {text:?}"
        );
        assert!(
            text.contains(BODY),
            "the origin's body did not survive the trip: {text:?}"
        );
        assert_eq!(tunnel.accepted(), 1);
    }

    /// The whole chain with encryption in it: a peer stack asks for an origin,
    /// and the flow crosses our stack, the F5 stream state machine, the SS AEAD
    /// backend, an independently implemented node, and back.
    ///
    /// Run by scripts/interop.sh, which starts that node (in relay mode) and
    /// sets SHADOWCORE_SS_INTEROP.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn the_tunnel_reaches_an_origin_through_the_go_node() {
        const BODY: &str = "SHADOWCORE_TUNNEL_SS_OK";
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (node_host, node_port) = addr.split_once(':').expect("host:port");
        let method = std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());

        let (origin, origin_port) = spawn_origin(BODY);
        let backend = Arc::from(
            Registry::builtin()
                .build(&Server {
                    name: String::new(),
                    kind: "Shadowsocks".into(),
                    host: node_host.into(),
                    port: node_port.parse().expect("node port"),
                    user: String::new(),
                    password: "shadowcore-interop".into(),
                    proto: String::new(),
                    v6_mode: String::new(),
                    method,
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
                })
                .expect("Shadowsocks backend"),
        );

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let cli = host.connect(40000, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\nConnection: close\r\n\r\n");
        host.tcp(cli).send_slice(request.as_bytes()).unwrap();

        let mut received = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(20);
        while Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                received.extend_from_slice(&buf[..n]);
            }
            // Exit on the marker, never on a byte count: the response head is
            // longer than the body, so a count would stop before the body
            // arrives and report a loss that is not there.
            if String::from_utf8_lossy(&received).contains(BODY)
                || host.tcp(cli).state() == tcp::State::Closed
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        let text = String::from_utf8_lossy(&received);
        assert!(
            text.contains(BODY),
            "the body did not survive the encrypted path: {text:?}"
        );
    }

    /// F9's number for the path that matters: one flow through the assembled
    /// kernel - TUN, smoltcp, the F5 stream state machine, a backend (the SS
    /// AEAD one when scripts/interop.sh provides a node, otherwise direct) and
    /// the origin and back.
    ///
    /// `cargo test --release -- --ignored --nocapture bench_`
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_tunnel_throughput() {
        const TOTAL: usize = 16 * 1024 * 1024;
        // `SHADOWCORE_BENCH_MIB` raises the payload so a profiler has something to sample: at 16 MiB the
        // whole transfer is ~50 ms, which is shorter than `sample` can attach to.
        let total = std::env::var("SHADOWCORE_BENCH_MIB")
            .ok()
            .and_then(|v| v.parse::<usize>().ok())
            .map(|mib| mib * 1024 * 1024)
            .unwrap_or(TOTAL);
        // A body of ramp bytes, so a wrong byte would show up as well as a
        // missing one.
        let body: Vec<u8> = (0..total).map(|i| (i * 7) as u8).collect();
        let (origin, origin_port) = spawn_raw_origin(body.clone());

        // The backend is the encrypted one when the interop harness provides a
        // node, so the same test measures both paths.
        let backend: Arc<dyn Backend> = match std::env::var("SHADOWCORE_SS_INTEROP") {
            Ok(addr) => {
                let (host, port) = addr.split_once(':').expect("host:port");
                let method =
                    std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
                Arc::from(
                    Registry::builtin()
                        .build(&Server {
                            name: String::new(),
                            kind: "Shadowsocks".into(),
                            host: host.into(),
                            port: port.parse().expect("node port"),
                            user: String::new(),
                            password: "shadowcore-interop".into(),
                            proto: String::new(),
                            v6_mode: String::new(),
                            method,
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
                        })
                        .expect("Shadowsocks backend"),
                )
            }
            Err(_) => Arc::from(
                Registry::builtin()
                    .build(&Server {
                        kind: "direct".into(),
                        ..Server::default()
                    })
                    .expect("direct backend"),
            ),
        };

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let cli = host.connect(40000, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        // The raw origin does not wait for a request before sending, so a byte
        // on the wire is enough to start it.
        host.tcp(cli).send_slice(b"\n").unwrap();

        let mut received = 0usize;
        let mut body_ok = true;
        let mut buf = vec![0u8; 64 * 1024];
        let start = Instant::now();
        let deadline = start + Duration::from_secs(120);
        while received < total {
            assert!(
                Instant::now() < deadline,
                "stalled at {received} of {total}"
            );
            tunnel.poll();
            host.poll();
            if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                for b in &buf[..n] {
                    if received < total {
                        if *b != body[received] {
                            body_ok = false;
                        }
                        received += 1;
                    }
                }
            }
        }
        assert_eq!(received, total, "the origin's bytes did not all arrive");
        assert!(body_ok, "a payload byte differed");
        let secs = start.elapsed().as_secs_f64();
        let mb = received as f64 / (1024.0 * 1024.0);
        let pool = tunnel.net().pool();
        eprintln!(
            "bench tunnel: {mb:.0} MiB in {secs:.3}s = {:.0} MiB/s (pool {} gets, {} grows, {} free)",
            mb / secs,
            pool.gets(),
            pool.grows(),
            pool.free_blocks()
        );
    }

    /// A sink that drains whatever it is sent and verifies it against the ramp
    /// it expects, reporting how much arrived. The upload measurement needs a
    /// receiver, not an origin.
    fn spawn_raw_sink() -> (
        String,
        u16,
        Arc<std::sync::atomic::AtomicUsize>,
        Arc<std::sync::atomic::AtomicBool>,
        Arc<std::sync::atomic::AtomicUsize>,
    ) {
        use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
        let l = TcpListener::bind("127.0.0.1:0").expect("bind sink");
        let addr = l.local_addr().expect("sink addr");
        let seen = Arc::new(AtomicUsize::new(0));
        let intact = Arc::new(AtomicBool::new(true));
        let reads = Arc::new(AtomicUsize::new(0));
        let (seen_t, intact_t, reads_t) =
            (Arc::clone(&seen), Arc::clone(&intact), Arc::clone(&reads));
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                let (seen_t, intact_t, reads_t) = (
                    Arc::clone(&seen_t),
                    Arc::clone(&intact_t),
                    Arc::clone(&reads_t),
                );
                std::thread::spawn(move || {
                    let mut buf = vec![0u8; 64 * 1024];
                    loop {
                        match s.read(&mut buf) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                reads_t.fetch_add(1, Ordering::Relaxed);
                                let at = seen_t.fetch_add(n, Ordering::Relaxed);
                                // The sender writes a ramp, so the expected byte
                                // is a function of the offset alone.
                                for (i, b) in buf[..n].iter().enumerate() {
                                    if *b != ((at + i) * 7) as u8 {
                                        intact_t.store(false, Ordering::Relaxed);
                                    }
                                }
                            }
                        }
                    }
                });
            }
        });
        (addr.to_string(), addr.port(), seen, intact, reads)
    }

    /// F9's other half: the same assembly uploading, so the seal path gets a
    /// number and the test does not pass on corruption.
    ///
    /// `cargo test --release -- --ignored --nocapture bench_tunnel`
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_tunnel_upload_throughput() {
        use std::sync::atomic::Ordering;
        let mib: usize = std::env::var("SHADOWCORE_BENCH_MIB")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(16);
        let total = mib * 1024 * 1024;
        let payload: Vec<u8> = (0..total).map(|i| (i * 7) as u8).collect();
        let (sink, sink_port, seen, intact, sink_reads) = spawn_raw_sink();

        let backend: Arc<dyn Backend> = match std::env::var("SHADOWCORE_SS_INTEROP") {
            Ok(addr) => {
                let (host, port) = addr.split_once(':').expect("host:port");
                let method =
                    std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
                Arc::from(
                    Registry::builtin()
                        .build(&Server {
                            name: String::new(),
                            kind: "Shadowsocks".into(),
                            host: host.into(),
                            port: port.parse().expect("node port"),
                            user: String::new(),
                            password: "shadowcore-interop".into(),
                            proto: String::new(),
                            v6_mode: String::new(),
                            method,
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
                        })
                        .expect("Shadowsocks backend"),
                )
            }
            Err(_) => Arc::from(
                Registry::builtin()
                    .build(&Server {
                        kind: "direct".into(),
                        ..Server::default()
                    })
                    .expect("direct backend"),
            ),
        };

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            sink_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let sink_addr: SocketAddr = sink.parse().expect("sink address");
        let cli = host.connect(40000, sink_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        let mut sent = 0usize;
        let start = Instant::now();
        // A stall is a failure, not something to wait out: fail fast enough to
        // be useful in a loop.
        let deadline = start + Duration::from_secs(25);
        let mut last_report = Instant::now();
        while seen.load(Ordering::Relaxed) < total {
            // Bounded diagnostics: a stall has to say what is stuck, not just
            // that it is stuck.
            if last_report.elapsed() >= Duration::from_secs(1) {
                last_report = Instant::now();
                eprintln!(
                    "  [stall-check] received {} / {total}, sent {sent}, sink reads {}, client {:?} txq {} rxq {}, tunnel sock {:?}, held {}, flags {:?}",
                    seen.load(Ordering::Relaxed),
                    sink_reads.load(Ordering::Relaxed),
                    host.tcp(cli).state(),
                    host.tcp(cli).send_queue(),
                    host.tcp(cli).recv_queue(),
                    tunnel.flow_queues(),
                    tunnel.queued_bytes(),
                    tunnel.flow_flags()
                );
            }
            assert!(
                Instant::now() < deadline,
                "stalled: {sent} queued, {} received, sink reads {}, client {:?}, flows {} finished {}, held {}",
                seen.load(Ordering::Relaxed),
                sink_reads.load(Ordering::Relaxed),
                host.tcp(cli).state(),
                tunnel.flows(),
                tunnel.finished(),
                tunnel.queued_bytes()
            );
            if sent < total {
                if let Ok(n) = host.tcp(cli).send_slice(&payload[sent..]) {
                    sent += n;
                }
            }
            tunnel.poll();
            host.poll();
        }
        let secs = start.elapsed().as_secs_f64();
        let mb = total as f64 / (1024.0 * 1024.0);
        let pool = tunnel.net().pool();
        eprintln!(
            "bench tunnel upload: {mb:.0} MiB in {secs:.3}s = {:.0} MiB/s (pool {} gets, {} grows, {} free)",
            mb / secs,
            pool.gets(),
            pool.grows(),
            pool.free_blocks()
        );
        assert!(
            intact.load(Ordering::Relaxed),
            "a payload byte differed after the encrypted path"
        );
    }

    /// The shape the one observed flake had: a small response that ends the
    /// connection, repeated, through the encrypted path. A body that goes
    /// missing here is the loss that a single run showed and three reruns did
    /// not, so this is what makes it reproducible or retires it.
    ///
    /// `cargo test --release -- --ignored --nocapture stress_small`
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn stress_small_responses_through_the_go_node() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (node_host, node_port) = addr.split_once(':').expect("host:port");
        let method = std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
        let rounds: usize = std::env::var("SHADOWCORE_STRESS_ROUNDS")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(60);

        // A body of the size that went missing, with a per-round marker so a
        // mix-up between rounds cannot pass as success.
        const BODY_LEN: usize = 23;
        let (origin, origin_port) = spawn_origin("SHADOWCORE_TUNNEL_SS_OK");

        let backend = Arc::from(
            Registry::builtin()
                .build(&Server {
                    name: String::new(),
                    kind: "Shadowsocks".into(),
                    host: node_host.into(),
                    port: node_port.parse().expect("node port"),
                    user: String::new(),
                    password: "shadowcore-interop".into(),
                    proto: String::new(),
                    v6_mode: String::new(),
                    method,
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
                })
                .expect("Shadowsocks backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");

        for round in 0..rounds {
            // A fresh client port per round, so nothing is served by a socket
            // left over from the previous one.
            let cli = host.connect(41000 + round as u16, origin_addr);
            let want = tunnel.accepted() + 1;
            drive_until_accepted(&mut tunnel, &mut host, want, cli);
            let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\nConnection: close\r\n\r\n");
            host.tcp(cli).send_slice(request.as_bytes()).unwrap();

            const MARKER: &str = "SHADOWCORE_TUNNEL_SS_OK";
            let mut received = Vec::new();
            let deadline = Instant::now() + Duration::from_secs(10);
            loop {
                assert!(
                    Instant::now() < deadline,
                    "round {round}: stalled after {} bytes: {:?}",
                    received.len(),
                    String::from_utf8_lossy(&received)
                );
                tunnel.poll();
                host.poll();
                let mut buf = [0u8; 1024];
                if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                    received.extend_from_slice(&buf[..n]);
                }
                // Stop on the marker, not on a byte count: the response head
                // counts toward the length and would end the round early.
                if String::from_utf8_lossy(&received).contains(MARKER)
                    || host.tcp(cli).state() == tcp::State::Closed
                {
                    break;
                }
            }
            let text = String::from_utf8_lossy(&received);
            assert!(
                text.contains(MARKER),
                "round {round}: the body went missing: {text:?}"
            );
            assert!(
                text.contains(&format!("Content-Length: {BODY_LEN}")),
                "round {round}: unexpected response: {text:?}"
            );
            // Let the client go, so its flow can retire rather than linger.
            host.tcp(cli).close();
        }

        // Every flow should be retired once both sides are done; if one lingers,
        // its buffers are still held and a long run would exhaust the pool.
        for _ in 0..500 {
            tunnel.poll();
            host.poll();
            if tunnel.finished() == rounds {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(
            tunnel.finished(),
            rounds,
            "flows retired: {} of {rounds}",
            tunnel.finished()
        );
    }

    /// Two flows at once, so a stray shared buffer or a mixed-up socket handle
    /// shows up rather than passing by luck.
    #[test]
    fn two_flows_do_not_share_state() {
        let (origin, origin_port) = spawn_origin("SHADOWCORE_TWO");
        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            // Intercept the port the client is actually asking for.
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let a = host.connect(40001, origin_addr);
        // Establish the first flow before opening the second: the listener is
        // replaced on accept, so a simultaneous burst would be refused (see the
        // module note). The point here is two flows at once, not a burst.
        drive_until_accepted(&mut tunnel, &mut host, 1, a);
        let b = host.connect(40002, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 2, b);

        for h in [a, b] {
            assert_eq!(host.tcp(h).state(), tcp::State::Established);
            let req = format!("GET / HTTP/1.0\r\nHost: {origin}\r\n\r\n");
            host.tcp(h).send_slice(req.as_bytes()).unwrap();
        }
        assert!(
            tunnel.accepted() >= 2,
            "both connections should have been accepted, got {}",
            tunnel.accepted()
        );

        let mut seen = [0usize; 2];
        let deadline = Instant::now() + Duration::from_secs(30);
        while seen[0] == 0 || seen[1] == 0 {
            assert!(
                Instant::now() < deadline,
                "flows stalled at {seen:?}: client a {:?}, client b {:?}, listener {:?}, finished {}",
                host.tcp(a).state(),
                host.tcp(b).state(),
                tunnel.listener_state(),
                tunnel.finished()
            );
            tunnel.poll();
            host.poll();
            for (i, h) in [a, b].into_iter().enumerate() {
                let mut buf = [0u8; 4096];
                if let Ok(n) = host.tcp(h).recv_slice(&mut buf) {
                    seen[i] += n;
                }
            }
            std::thread::sleep(Duration::from_millis(1));
        }
    }

    /// U6's data-path acceptance in one test: a datagram to the engine's own DNS address
    /// is taken before the stack sees it, answered from the fake-IP pool, and the answer
    /// comes back out of the device.
    ///
    /// Nothing talks to the upstream here - the entry is installed with one because
    /// fake-IP mode without a resolver is a device that resolves nothing, but this query
    /// is answered locally rather than forwarded.
    #[test]
    fn a_dns_query_is_answered_without_the_stack_seeing_it() {
        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );
        let (mut peer, kernel_dev) = loopback::pair();
        // The in-memory pair waits on a condition variable, so the reading side has to be
        // told not to wait for a packet that is not coming.
        peer.set_nonblocking(true).expect("non-blocking peer");

        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            // A port nothing will connect to: this test is about UDP, and the TCP listener
            // is only here because the tunnel always has one.
            1080,
        );
        tunnel.intercept_udp("127.0.0.1:9".parse().expect("an address"), 53);

        let dns_ip = tunnel
            .udp()
            .expect("the entry is installed")
            .lock()
            .expect("lock")
            .pool()
            .dns_address();

        let query = crate::dns::query_a(0x4321, "ads.example").expect("query");
        let packet = crate::udp_packet::reply(
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            40000,
            dns_ip,
            53,
            &query,
        );
        peer.send(&packet).expect("inject the query");

        let mut buf = [0u8; 2048];
        let mut answer = None;
        for _ in 0..200 {
            tunnel.poll();
            match peer.recv_into(&mut buf) {
                Ok(n) if n > 0 => {
                    answer = Some(buf[..n].to_vec());
                    break;
                }
                _ => std::thread::sleep(Duration::from_millis(2)),
            }
        }

        let answer = answer.expect("the answer came back out of the device");
        let d = crate::udp_packet::parse(&answer).expect("parse the answer");
        assert_eq!(d.src, dns_ip, "it comes from the engine's DNS address");
        assert_eq!(d.dst, Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]));
        assert_eq!(d.dport, 40000, "and goes back to the port that asked");

        let response = crate::dns::parse(d.payload).expect("the payload is a DNS answer");
        assert_eq!(response.id, 0x4321, "the query's id came back");
        assert_eq!(response.question, "ads.example");
        let addr = response.addresses()[0];
        assert!(
            tunnel
                .udp()
                .expect("installed")
                .lock()
                .expect("lock")
                .pool()
                .contains(addr),
            "the address is from the pool, so a later connection can be reversed"
        );
    }

    /// Drive one connection until the origin's body has arrived whole.
    fn drive_until_body(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        handle: smoltcp::iface::SocketHandle,
        want: &[u8],
    ) -> Vec<u8> {
        let mut got = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(15);
        while !got.ends_with(want) {
            assert!(
                Instant::now() < deadline,
                "stalled at {} bytes: client {:?}, refusals {:?}",
                got.len(),
                host.tcp(handle).state(),
                tunnel.refusals()
            );
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            if let Ok(n) = host.tcp(handle).recv_slice(&mut buf) {
                got.extend_from_slice(&buf[..n]);
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        got
    }

    /// A node that accepts a connection and then says nothing does not hold a probe: the group's `timeout`
    /// is what its dial is given, so the round ends with that member counted unreachable.
    ///
    /// The timing assertion is the point of the test: it must end *after* about a timeout's worth of waiting,
    /// and well before the operating system's own patience. A dial that failed at once would give the same
    /// verdict - unreachable - without any of this working, so "unreachable" alone is not evidence.
    ///
    /// It needs a certificate to pin, which the interop writes for its own nodes, so it runs with
    /// scripts/interop.sh rather than from `cargo test` alone.
    #[test]
    #[ignore = "needs a pinned CA: run scripts/interop.sh"]
    fn a_silent_node_does_not_hold_a_probe() {
        const BODY: &str = "SHADOWCORE_SILENT";
        let ca = std::env::var("SHADOWCORE_PROBE_CERT").expect("set the CA to pin");
        let (_origin, origin_port) = spawn_origin(BODY);

        // The silence: a listener that accepts and then says nothing at all, which is a TLS handshake that
        // cannot finish. Only a dial that *reads* can be caught by this, which is why the member is a Trojan
        // node over TLS rather than a plain one.
        let silence = std::net::TcpListener::bind("127.0.0.1:0").expect("a port");
        let silent_port = silence.local_addr().expect("addr").port();
        std::thread::spawn(move || {
            if let Ok((stream, _)) = silence.accept() {
                std::thread::sleep(Duration::from_secs(20));
                drop(stream);
            }
        });

        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );

        let live = Server {
            kind: "direct".into(),
            ..Server::default()
        };
        let silent = Server {
            kind: "Trojan".into(),
            host: "127.0.0.1".into(),
            port: silent_port,
            password: "pw".into(),
            tls: true,
            sni: "silent.test".into(),
            cert: ca,
            ..Server::default()
        };
        // A one second allowance, so the round has to end in about that and not in minutes.
        let group =
            crate::group::Group::new("auto", crate::group::Strategy::UrlTest, &["silent", "live"])
                .url(&format!("http://127.0.0.1:{origin_port}/"))
                .timings(300, 1, 0);
        tunnel
            .set_groups(
                vec![group],
                &[("silent".into(), silent), ("live".into(), live)],
            )
            .expect("the group installs");

        let started = Instant::now();
        let deadline = started + Duration::from_secs(10);
        while Instant::now() < deadline && tunnel.groups()[0].measured("silent").is_none() {
            tunnel.poll();
            std::thread::sleep(Duration::from_millis(2));
        }
        let elapsed = started.elapsed();
        assert_eq!(
            tunnel.groups()[0].measured("silent"),
            Some(Measured::Unreachable),
            "a node that never answers is counted as not answering"
        );
        assert!(
            elapsed < Duration::from_secs(6),
            "the round took {elapsed:?}, which is the operating system's patience rather than the group's"
        );
        assert!(
            elapsed > Duration::from_millis(700),
            "and it took {elapsed:?}, which is too soon to be the one second allowance running out"
        );
        assert_eq!(
            tunnel.groups()[0].current(),
            Some("live"),
            "the member that answers is the one the group uses"
        );
        assert!(
            recorder.targets().is_empty(),
            "no flow was opened: {:?}",
            recorder.targets()
        );
        let _ = (host_dev, BODY);
    }

    /// `url-test` picks by measurement, and the probe that measures runs on a thread of its own.
    ///
    /// The member that answers is listed *last*, so a group that went by order would take the dead one - which
    /// is what makes this about the measurement rather than about the order. Nothing asks for the round: the
    /// tunnel starts it because it is due, and the numbers arrive when the thread is done, so this drives the
    /// tunnel until they do.
    #[test]
    fn a_url_test_group_picks_the_member_that_answers() {
        const BODY: &str = "SHADOWCORE_PROBE";
        let (_origin, origin_port) = spawn_origin(BODY);
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.set_rules(
            crate::rules::Rules::parse("IP-CIDR,127.0.0.1/32,auto\n").expect("the rules parse"),
        );

        let silence = std::net::TcpListener::bind("127.0.0.1:0").expect("a port to leave empty");
        let dead_port = silence.local_addr().expect("addr").port();
        drop(silence);
        let live = Server {
            kind: "direct".into(),
            ..Server::default()
        };
        let dead = Server {
            kind: "Shadowsocks".into(),
            host: "127.0.0.1".into(),
            port: dead_port,
            password: "pw".into(),
            method: "aes-256-gcm".into(),
            ..Server::default()
        };
        // The URL the probing dials is the origin, so the reachable member answers it and the other cannot.
        let group =
            crate::group::Group::new("auto", crate::group::Strategy::UrlTest, &["dead", "live"])
                .url(&format!("http://127.0.0.1:{origin_port}/generate_204"))
                .timings(300, 2, 50);
        tunnel
            .set_groups(vec![group], &[("dead".into(), dead), ("live".into(), live)])
            .expect("the group installs");

        let deadline = Instant::now() + Duration::from_secs(15);
        while Instant::now() < deadline && tunnel.groups()[0].measured("live").is_none() {
            tunnel.poll();
            std::thread::sleep(Duration::from_millis(2));
        }
        // Read the group's state out before the mutable calls below: the groups are behind a mutex now,
        // and a guard held across `&mut tunnel` is a borrow the tunnel cannot afford.
        let (live, dead, current) = {
            let groups = tunnel.groups();
            let group = &groups[0];
            (
                group.measured("live"),
                group.measured("dead"),
                group.current().map(str::to_string),
            )
        };
        assert!(
            matches!(live, Some(Measured::Took(_))),
            "the member that answers has a number: {live:?}"
        );
        assert_eq!(
            dead,
            Some(Measured::Unreachable),
            "and the one that does not is counted as not answering"
        );
        assert_eq!(
            current.as_deref(),
            Some("live"),
            "the measurement decided, not the order the config listed"
        );

        // And a flow through the rule reaches the member the measurement chose.
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let target = SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), origin_port));
        let flow = host.connect(43001, target);
        drive_until_accepted(&mut tunnel, &mut host, 1, flow);
        host.tcp(flow)
            .send_slice(b"GET / HTTP/1.0\r\nHost: 127.0.0.1\r\n\r\n")
            .expect("send");
        drive_until_body(&mut tunnel, &mut host, flow, BODY.as_bytes());
        assert!(
            recorder.targets().is_empty(),
            "the group's member carried it, not the tunnel's own backend: {:?}",
            recorder.targets()
        );
    }

    /// A rule that names a group reaches the member that group picks, which is what §6.20 comes down to.
    ///
    /// `load-balance` moves its turn once per flow, so the two flows here take two different members - and
    /// the members answer differently, so which one a flow took is something the test sees rather than
    /// something it trusts. The tunnel's own backend is a recorder: a flow that went to it instead of
    /// through the group shows up as a target.
    #[test]
    fn a_rule_that_names_a_group_reaches_that_groups_member() {
        const BODY: &str = "SHADOWCORE_GROUPS";
        let (_origin, origin_port) = spawn_origin(BODY);
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.set_rules(
            crate::rules::Rules::parse("IP-CIDR,127.0.0.1/32,lb\n").expect("the rules parse"),
        );

        // One member that answers - the device's own route reaches the origin - and one that cannot: a
        // node whose port has nothing behind it, so its dial is refused.
        let silence = std::net::TcpListener::bind("127.0.0.1:0").expect("a port to leave empty");
        let dead_port = silence.local_addr().expect("addr").port();
        drop(silence);
        let live = Server {
            kind: "direct".into(),
            ..Server::default()
        };
        let dead = Server {
            kind: "Shadowsocks".into(),
            host: "127.0.0.1".into(),
            port: dead_port,
            password: "pw".into(),
            method: "aes-256-gcm".into(),
            ..Server::default()
        };
        let group =
            crate::group::Group::new("lb", crate::group::Strategy::LoadBalance, &["dead", "live"]);
        tunnel
            .set_groups(vec![group], &[("dead".into(), dead), ("live".into(), live)])
            .expect("the group installs");
        assert_eq!(tunnel.groups().len(), 1);

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));

        // The first flow takes the first member, which does not answer. The tunnel accepts it and then
        // cannot reach the node, so the client is reset and the reason says so - an accepted count would
        // never move, which is why this waits on the refusal rather than on the flow.
        let target = SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), origin_port));
        // The handle is not used again: this flow's outcome is the refusal, not a conversation.
        let _first = host.connect(41001, target);
        let deadline = Instant::now() + Duration::from_secs(10);
        while Instant::now() < deadline && tunnel.refusals().is_empty() {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(1));
        }
        assert!(
            tunnel
                .refusals()
                .iter()
                .any(|reason| reason.contains("could not be reached")),
            "the first member is unreachable and said so: {:?}",
            tunnel.refusals()
        );

        // The second flow takes the next member, which is the device's own route: the origin answers.
        let second = host.connect(41002, target);
        drive_until_accepted(&mut tunnel, &mut host, 1, second);
        host.tcp(second)
            .send_slice(b"GET / HTTP/1.0\r\nHost: 127.0.0.1\r\n\r\n")
            .expect("send");
        drive_until_body(&mut tunnel, &mut host, second, BODY.as_bytes());

        assert!(
            recorder.targets().is_empty(),
            "neither flow went to the tunnel's own backend: {:?}",
            recorder.targets()
        );
    }

    /// The author's M4 acceptance, as one test: a rule sends one flow direct, one through
    /// the proxy, and one nowhere at all.
    ///
    /// The recording backend is what makes "direct" checkable - it is the proxy, and a
    /// direct rule has to reach the origin without it - and the same recorder says which
    /// target the proxied flow asked for, which for a name is the name.
    #[test]
    fn rules_decide_direct_proxy_and_reject_before_anything_is_dialled() {
        const BODY: &str = "SHADOWCORE_RULES";
        let (_origin, origin_port) = spawn_origin(BODY);
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.intercept_udp("127.0.0.1:9".parse().expect("an address"), 53);
        tunnel.set_rules(
            crate::rules::Rules::parse(
                "DOMAIN-SUFFIX,blocked.example,REJECT\n\
                 DOMAIN-SUFFIX,proxied.example,PROXY\n\
                 IP-CIDR,127.0.0.1/32,DIRECT\n",
            )
            .expect("the rules parse"),
        );
        let (blocked, proxied) = {
            let mut entry = tunnel.udp().expect("installed").lock().expect("lock");
            let now = entry.now();
            let pool = entry.pool_mut();
            (
                pool.assign("blocked.example", 60, now).expect("room"),
                pool.assign("proxied.example", 60, now).expect("room"),
            )
        };

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));

        // One: an address rule sends it out through the device's own route, so the origin
        // answers without the proxy having been used at all.
        let direct = host.connect(
            40001,
            SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), origin_port)),
        );
        drive_until_accepted(&mut tunnel, &mut host, 1, direct);
        host.tcp(direct)
            .send_slice(b"GET / HTTP/1.0\r\nHost: 127.0.0.1\r\n\r\n")
            .expect("send");
        drive_until_body(&mut tunnel, &mut host, direct, BODY.as_bytes());
        assert!(
            recorder.targets().is_empty(),
            "a DIRECT rule must not use the proxy: {:?}",
            recorder.targets()
        );

        // Two: a name rule sends it through the proxy, and the target is the name rather
        // than the fake address.
        let through = host.connect(40002, SocketAddr::from((proxied, origin_port)));
        drive_until_accepted(&mut tunnel, &mut host, 2, through);
        host.tcp(through)
            .send_slice(b"GET / HTTP/1.0\r\nHost: proxied.example\r\n\r\n")
            .expect("send");
        drive_until_body(&mut tunnel, &mut host, through, BODY.as_bytes());
        assert_eq!(
            recorder.targets(),
            vec![format!("proxied.example:{origin_port}")],
            "and only that one flow went through it"
        );

        // Three: a rule that rejects. Nothing is dialled, and the reason says which rule.
        //
        // The retry is not the rule's doing: smoltcp has no backlog here, so a connection
        // arriving while the listener is being replaced is refused by the stack before any
        // rule sees it - the module note records that. What is under test is the *reason*,
        // so this keeps asking until the refusal is the rule's rather than accepting
        // whichever of the two answered first.
        let blocked_addr = SocketAddr::from((blocked, origin_port));
        let mut port = 40003u16;
        let mut rejected = false;
        let deadline = Instant::now() + Duration::from_secs(15);
        while !rejected && Instant::now() < deadline {
            let attempt = host.connect(port, blocked_addr);
            port += 1;
            let gave_up = Instant::now() + Duration::from_millis(500);
            while Instant::now() < gave_up {
                tunnel.poll();
                host.poll();
                if tunnel
                    .refusals()
                    .iter()
                    .any(|r| r.contains("blocked.example") && r.contains("rejects"))
                {
                    rejected = true;
                    break;
                }
                if host.tcp(attempt).state() == tcp::State::Closed {
                    break; // the stack refused it; the rule was never asked
                }
                std::thread::sleep(Duration::from_millis(1));
            }
        }
        assert!(
            rejected,
            "the rule never got to refuse: refusals {:?}, accepted {}",
            tunnel.refusals(),
            tunnel.accepted()
        );

        // And the counters counted both flows, on the route each one took: the direct rule's bytes on
        // the direct counters and the proxied flow's on the proxy ones, with the refusals counted as
        // refusals rather than as bytes (§6.25). The numbers are what the clients actually sent and
        // received, which is the whole reason the counters sit where the bytes move.
        let usage = tunnel.usage();
        // The direct flow sent exactly its request, and one origin answered both flows - so what came
        // back is the same number on both routes, and the proxy route's own outbound bytes are there
        // too. Exact numbers rather than "> 0", because a counter that is roughly right is not a
        // counter.
        let request = b"GET / HTTP/1.0\r\nHost: 127.0.0.1\r\n\r\n".len() as u64;
        assert_eq!(
            usage.direct_out_bytes, request,
            "the direct route's outbound bytes: {usage:?}"
        );
        assert!(
            usage.proxy_out_bytes > 0,
            "the proxied flow's bytes are on the proxy counters: {usage:?}"
        );
        assert_eq!(
            usage.direct_in_bytes, usage.proxy_in_bytes,
            "both flows were answered by the same origin: {usage:?}"
        );
        assert!(
            usage.direct_in_bytes > 0 && usage.reject > 0,
            "and a refusal is counted as a refusal: {usage:?}"
        );
        assert_eq!(
            recorder.targets(),
            vec![format!("proxied.example:{origin_port}")],
            "nothing else was dialled"
        );
    }

    /// An upstream that answers every A query with one fixed address, written by hand so the
    /// test is not asking the codec under test to produce what it then reads. It counts the
    /// queries it is asked, because "no lookup happened" is a claim a test has to be able to make.
    fn spawn_dns_stub(addr: [u8; 4], ttl: u32) -> (SocketAddr, Arc<AtomicUsize>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        let at = sock.local_addr().expect("addr");
        let asked = Arc::new(AtomicUsize::new(0));
        let counter = Arc::clone(&asked);
        std::thread::spawn(move || {
            let mut buf = [0u8; 1024];
            while let Ok((n, from)) = sock.recv_from(&mut buf) {
                counter.fetch_add(1, Ordering::Relaxed);
                let query = &buf[..n];
                let mut reply = Vec::new();
                reply.extend_from_slice(&query[..2]);
                reply.extend_from_slice(&0x8180u16.to_be_bytes()); // QR|RD|RA
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&[0u8; 4]);
                reply.extend_from_slice(&query[12..]);
                reply.extend_from_slice(&[0xC0, 0x0C]);
                reply.extend_from_slice(&crate::dns::TYPE_A.to_be_bytes());
                reply.extend_from_slice(&crate::dns::CLASS_IN.to_be_bytes());
                reply.extend_from_slice(&ttl.to_be_bytes());
                reply.extend_from_slice(&4u16.to_be_bytes());
                reply.extend_from_slice(&addr);
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, asked)
    }

    /// A rule can send a name out for real, and a connection that arrives carrying the address
    /// that answer named is still matched by the name.
    ///
    /// The address-to-name memory is what makes the first half safe. Without it, a rule written
    /// against a name would stop applying the moment the name resolved for real, and the flow
    /// would quietly take the default instead - which is the kind of wrong that looks fine.
    #[test]
    fn a_connection_to_a_real_address_is_still_matched_by_its_name() {
        const BODY: &str = "SHADOWCORE_REAL";
        let (_origin, origin_port) = spawn_origin(BODY);
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;

        // An upstream whose answer is an address nothing here can reach, so the only thing that
        // can happen to a flow sent there is the direct backend failing on the *name* - which is
        // what makes the refusal reason evidence rather than decoration.
        let upstream = spawn_dns_stub([198, 51, 100, 7], 60).0;

        let (mut peer, kernel_dev) = loopback::pair();
        peer.set_nonblocking(true).expect("non-blocking peer");
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.intercept_udp(upstream, 53);
        tunnel
            .set_rules(crate::rules::Rules::parse("DOMAIN,real.example,DIRECT\n").expect("rules"));

        let dns_ip = tunnel
            .udp()
            .expect("installed")
            .lock()
            .expect("lock")
            .pool()
            .dns_address();
        let query = crate::dns::query_a(0x7777, "real.example").expect("query");
        peer.send(&crate::udp_packet::reply(
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            40000,
            dns_ip,
            53,
            &query,
        ))
        .expect("inject the query");

        let mut buf = [0u8; 2048];
        let mut real = None;
        for _ in 0..200 {
            tunnel.poll();
            match peer.recv_into(&mut buf) {
                Ok(n) if n > 0 => {
                    let d = crate::udp_packet::parse(&buf[..n]).expect("parse the answer");
                    real = crate::dns::parse(d.payload)
                        .expect("an answer")
                        .addresses()
                        .first()
                        .copied();
                    break;
                }
                _ => std::thread::sleep(Duration::from_millis(2)),
            }
        }
        let real = real.expect("the answer came back out of the device");
        assert_eq!(
            real,
            Ipv4Addr::new(198, 51, 100, 7),
            "a DIRECT name is answered with what upstream said, not with an address of ours"
        );

        // Now connect to that address, over the same device the query came in on.
        let mut host = Net::new(peer, Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]), 24);
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let _flow = host.connect(40001, SocketAddr::from((real, origin_port)));
        for _ in 0..200 {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(1));
        }

        assert!(
            tunnel.refusals().iter().any(|r| r.contains("real.example")),
            "the flow was refused by its name, which the address had to be mapped back to: {:?}",
            tunnel.refusals()
        );
        assert!(
            recorder.targets().is_empty(),
            "and the proxy was not used: {:?}",
            recorder.targets()
        );
    }

    /// An address rule without `no-resolve` may look the name up, and it matches the address the
    /// name resolves to.
    #[test]
    fn an_address_rule_that_may_resolve_matches_a_name_by_its_address() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_BYIP");
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;
        let (upstream, asked) = spawn_dns_stub([203, 0, 113, 5], 60);

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.intercept_udp(upstream, 53);
        tunnel.set_rules(
            crate::rules::Rules::parse("IP-CIDR,203.0.113.0/24,REJECT\n").expect("rules"),
        );
        let fake = {
            let mut entry = tunnel.udp().expect("installed").lock().expect("lock");
            let now = entry.now();
            entry
                .pool_mut()
                .assign("byip.example", 60, now)
                .expect("room")
        };

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let _flow = host.connect(40001, SocketAddr::from((fake, origin_port)));
        for _ in 0..400 {
            tunnel.poll();
            host.poll();
            if tunnel
                .refusals()
                .iter()
                .any(|r| r.contains("IP-CIDR,203.0.113.0/24,REJECT"))
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(2));
        }

        assert!(
            asked.load(Ordering::Relaxed) > 0,
            "a rule that does not say no-resolve is asking for a lookup"
        );
        assert!(
            tunnel
                .refusals()
                .iter()
                .any(|r| r.contains("IP-CIDR,203.0.113.0/24,REJECT")),
            "and the address rule is what refused: {:?}",
            tunnel.refusals()
        );
        assert!(recorder.targets().is_empty(), "nothing was dialled");
    }

    /// The same rule with `no-resolve` may not cause a lookup: the name is not one it can decide,
    /// so the flow takes the default route and the upstream is never asked.
    #[test]
    fn an_address_rule_that_says_no_resolve_does_not_look_the_name_up() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_NORESOLVE");
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;
        let (upstream, asked) = spawn_dns_stub([203, 0, 113, 5], 60);

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.intercept_udp(upstream, 53);
        tunnel.set_rules(
            crate::rules::Rules::parse("IP-CIDR,203.0.113.0/24,REJECT,no-resolve\n")
                .expect("rules"),
        );
        let fake = {
            let mut entry = tunnel.udp().expect("installed").lock().expect("lock");
            let now = entry.now();
            entry
                .pool_mut()
                .assign("byip.example", 60, now)
                .expect("room")
        };

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let flow = host.connect(40001, SocketAddr::from((fake, origin_port)));
        drive_until_accepted(&mut tunnel, &mut host, 1, flow);
        for _ in 0..50 {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(2));
        }

        assert_eq!(
            asked.load(Ordering::Relaxed),
            0,
            "the flag says the lookup may not happen, so it does not"
        );
        assert_eq!(
            recorder.targets(),
            vec![format!("byip.example:{origin_port}")],
            "and the flow took the default route, by name"
        );
    }

    /// A backend that records the target it was asked for, then connects to that port on the
    /// loopback.
    ///
    /// The name cannot resolve here, and resolving it is not what these tests are about: what
    /// the tunnel *asked for* is, and the port is enough to reach the origin either way.
    struct Recorder {
        targets: Mutex<Vec<String>>,
    }

    impl Recorder {
        fn new() -> Arc<Recorder> {
            Arc::new(Recorder {
                targets: Mutex::new(Vec::new()),
            })
        }

        fn targets(&self) -> Vec<String> {
            self.targets.lock().expect("targets").clone()
        }
    }

    impl Backend for Recorder {
        fn name(&self) -> &str {
            "recorder"
        }

        fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
            self.targets
                .lock()
                .expect("targets")
                .push(target.to_string());
            let port: u16 = target
                .rsplit_once(':')
                .and_then(|(_, p)| p.parse().ok())
                .ok_or_else(|| {
                    io::Error::new(io::ErrorKind::InvalidInput, "no port in the target")
                })?;
            let s = crate::backend::connect_within(&format!("127.0.0.1:{port}"), timeout)?;
            s.set_nodelay(true).ok();
            Ok(Box::new(TcpStreamBox(s)))
        }
    }

    /// Fake-IP on the TCP side: a connection to an address the pool handed out is dialled by
    /// the *name* that address stands for.
    ///
    /// The engine does this on the accept path (`isFakeIp(dst)` ->
    /// `DLWDNSContext.domainOfAddress:` -> relayed with `isDomain = 1`), and it is what makes
    /// fake-IP mode mean anything: the exit node resolves the name, so the answer stays
    /// consistent with the name and the local resolver is never asked.
    ///
    /// The recording backend is what makes this testable. It only ever connects to the *port*
    /// of the target it was handed, so the origin's body arriving at all proves the tunnel
    /// dialled `name:port` - and the recorded string says which name.
    #[test]
    fn a_connection_to_a_fake_address_is_dialled_by_name() {
        const BODY: &str = "SHADOWCORE_FAKEIP_TCP";
        let (_origin, origin_port) = spawn_origin(BODY);
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        // The pool only exists once the UDP side is installed, which is also what puts the
        // tunnel in fake-IP mode.
        tunnel.intercept_udp("127.0.0.1:9".parse().expect("an address"), 53);
        let fake = {
            let mut entry = tunnel.udp().expect("installed").lock().expect("lock");
            let now = entry.now();
            entry
                .pool_mut()
                .assign("api.example", 60, now)
                .expect("the pool has room")
        };

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let a = host.connect(40001, SocketAddr::from((fake, origin_port)));
        drive_until_accepted(&mut tunnel, &mut host, 1, a);
        host.tcp(a)
            .send_slice(b"GET / HTTP/1.0\r\nHost: api.example\r\n\r\n")
            .expect("send the request");

        let mut got = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(30);
        while !got.ends_with(BODY.as_bytes()) {
            assert!(
                Instant::now() < deadline,
                "stalled after {} bytes: client {:?}, refusals {:?}",
                got.len(),
                host.tcp(a).state(),
                tunnel.refusals()
            );
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            if let Ok(n) = host.tcp(a).recv_slice(&mut buf) {
                got.extend_from_slice(&buf[..n]);
            }
            std::thread::sleep(Duration::from_millis(1));
        }

        assert_eq!(
            recorder.targets(),
            vec![format!("api.example:{origin_port}")],
            "the tunnel asked for the name the fake address stood for, not the address"
        );
    }

    /// The device's own derived addresses are not names: the engine rejects a connection to
    /// the black hole outright, and nothing is dialled for it.
    #[test]
    fn a_connection_to_the_black_hole_is_refused_without_dialling() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_NEVER");
        let recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&recorder) as Arc<dyn Backend>;
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        tunnel.intercept_udp("127.0.0.1:9".parse().expect("an address"), 53);
        let black_hole = tunnel
            .udp()
            .expect("installed")
            .lock()
            .expect("lock")
            .pool()
            .black_hole_address();

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let _a = host.connect(40001, SocketAddr::from((black_hole, origin_port)));
        for _ in 0..50 {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(2));
        }

        assert_eq!(
            tunnel.accepted(),
            0,
            "no flow is opened for a reserved address"
        );
        assert!(recorder.targets().is_empty(), "and nothing is dialled");
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("black-hole")),
            "the reason is kept: {:?}",
            tunnel.refusals()
        );
    }
}
