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

#[cfg(test)]
use crate::dns;
use crate::dns_tunnel::{self, Resolver, SharedResolver};
use crate::fakeip::FakeIp;
use crate::icmp::{self, Icmp};
use crate::net::Claim;
use crate::udp::{self, Action, Destination, PortFilter, RejectCache, Sessions};
use crate::udp_packet;
use crate::udp_relay::{FlowError, Relay};
use std::collections::HashMap;
use std::io;
use std::net::{IpAddr, Ipv4Addr, SocketAddr};
use std::sync::{Arc, Mutex};
use std::time::Instant;

/// The TTL a locally answered name is given. The spec does not record one; this is what
/// a fake-IP answer usually carries, short enough that the pool does not fill with names
/// nobody asked for twice.
/// `writePacket:ip:ttl:`'s fake-IP arm writes ttl=1 — the answer is
/// deliberately short-lived; the `_dummyMap` binding itself never expires.
const FAKE_TTL: u32 = 1;

/// How long a flow may sit idle before its socket is closed. UDP has no FIN, so this is
/// the only thing that closes one.
/// `activeTimeout`: `UDPSocketActiveTimeout` unset reads 0 → 300s; a set value
/// clamps to `max(t, 3)`. The unset default is what the entry opens with.
const FLOW_TIMEOUT: u64 = 300;

/// How long a refusal is remembered.
/// `GCDExpiringKeySet initWithCapacity:256 ttl:30.0` — the cache's TTL, not a
/// guess: thirty seconds, not a minute.
const REJECT_TTL: u64 = 30;

/// How many refusal reasons are kept, so the list cannot grow without bound.
const MAX_REFUSALS: usize = 16;

/// One proxied UDP flow: the backend's datagram channel plus the bookkeeping
/// a direct flow keeps in `Relay`.
struct ProxyFlow {
    chan: Box<dyn crate::backend::Datagrams>,
    /// This flow's sources in the most recently registered poll set.
    poll_range: std::ops::Range<usize>,
    last_active: u64,
    /// `udpPacketHeader` — the packet that opened the flow, stored so a
    /// timeout or remote close can answer it `rejectPacket:type:1`.
    packet: Vec<u8>,
    /// `quicMatched` — stamped on the channel at dial the way the original
    /// stamps it on the relay socket; a backend with a QUIC proxy mode
    /// (`usesQUICProxy`) already consumed it inside `dial_udp`.
    #[allow(dead_code)]
    quic_matched: bool,
}

/// The pool as the binary shares it: `DLWDNSContext sharedInstance` is a
/// process-global, so the TUN entry and the SOCKS5 associate path look fake
/// addresses up in the *same* structure.
pub type SharedPool = Arc<Mutex<FakeIp>>;

/// The UDP side of the tunnel: what it decided, what it opened, and what a client's
/// datagram turned into.
pub struct Entry {
    pool: SharedPool,
    filter: PortFilter,
    rejects: RejectCache,
    sessions: Sessions,
    relay: Relay,
    /// Proxied flows, keyed like `relay`'s — the `backendXUDPPacket` layer the
    /// direct relay documented as missing.
    proxy_flows: HashMap<String, ProxyFlow>,
    /// Present when a name can be resolved. A datagram to an address does not need it.
    resolver: Option<SharedResolver>,
    dns_port: u16,
    /// The demux-level `[General]` knobs - STUN answers, `block-quic`, `hijack-dns`.
    gates: udp::Gates,
    /// The rule set each destination is matched against
    /// (`routingRuleOfDomain:ip:port:`), and the backend a proxy decision
    /// carries the datagrams on.
    rules: Option<Arc<crate::rules::Rules>>,
    backend: Option<Arc<dyn crate::backend::Backend>>,
    /// `DLWServerManager` — a vpn decision's bound server picks the backend
    /// the datagrams ride on.
    dispatch: Option<Arc<crate::backend::Dispatch>>,
    /// Packets to send towards the client, drained by the link.
    out: Vec<Vec<u8>>,
    /// `UDPSocketMaxClients` — the cap `sendPacket:host:ip:port:sport:server:
    /// quicMatched:` enforces after a socket inserts: over it, `closeAnySockets`
    /// walks the table oldest-first and silently closes the first fifteen plus
    /// anything idle for three seconds. Zero is `integerForKey:`'s answer for
    /// an unset key, and `count > 0` still runs the clean — the binary evicts
    /// a fresh socket right after its first payload when nothing provisioned
    /// a cap, which is what a literal zero is held to here.
    max_clients: usize,
    /// The idle bound the proxy-flow table reaps against — the same
    /// `activeTimeout` `Sessions`/`Relay` were built with, kept here so a
    /// `UDPSocketActiveTimeout` change reaches all three tables.
    flow_timeout: u64,
    /// `DLWTunnelControlDispatcher` — installed with the entry whenever a
    /// control key exists, which in the original is always.
    control: Option<crate::control::Dispatcher>,
    /// `DLWNetworkStats` — the counters `stats.read` snapshots.
    stats: Arc<Mutex<crate::control::Stats>>,
    started: Instant,
    /// Why the last few datagrams could not be carried, so a caller sees a reason
    /// instead of only the absence of an answer.
    refusals: Vec<String>,
}

impl Entry {
    pub fn poll_set(&mut self, out: &mut Vec<crate::poller::PollFd>) {
        self.relay.poll_set(out);
        for flow in self.proxy_flows.values_mut() {
            let start = out.len();
            flow.chan.poll_set(out, false);
            flow.poll_range = start..out.len();
        }
    }

    pub fn on_ready(&mut self, events: &[crate::poller::PollFd]) {
        // Ranges avoid copying keys or scanning all sockets for each flow.
        // A control EOF has the same client-visible close as a recv error.
        self.proxy_flows.retain(|_, flow| {
            let range = std::mem::take(&mut flow.poll_range);
            for event in events
                .get(range)
                .unwrap_or(&[])
                .iter()
                .filter(|event| event.revents != 0)
            {
                if flow.chan.on_ready(event).is_err() {
                    if let Some(answer) = icmp::reject(&flow.packet, true) {
                        self.out.push(answer);
                    }
                    return false;
                }
            }
            true
        });
    }

    pub fn new(pool: FakeIp, dns_port: u16, resolver: Option<Resolver>) -> Entry {
        Entry::with_shared_pool(Arc::new(Mutex::new(pool)), dns_port, resolver)
    }

    /// The constructor the tunnel's installer uses when the pool is shared —
    /// the SOCKS5 associate path reverse-looks-up names the DNS hijack
    /// assigned, which is only possible against one shared pool.
    pub fn with_shared_pool(pool: SharedPool, dns_port: u16, resolver: Option<Resolver>) -> Entry {
        Entry {
            pool,
            filter: PortFilter::open(),
            rejects: RejectCache::new(REJECT_TTL),
            sessions: Sessions::new(FLOW_TIMEOUT),
            relay: Relay::new(FLOW_TIMEOUT),
            proxy_flows: HashMap::new(),
            resolver: resolver.map(SharedResolver::new),
            dns_port,
            gates: udp::Gates::default(),
            rules: None,
            backend: None,
            dispatch: None,
            out: Vec::new(),
            max_clients: 0,
            flow_timeout: FLOW_TIMEOUT,
            control: None,
            stats: Arc::new(Mutex::new(crate::control::Stats::new())),
            started: Instant::now(),
            refusals: Vec::new(),
        }
    }

    /// Restrict the ports that may go out. An empty filter allows everything, which is
    /// what a device with no configured ports looks like.
    pub fn filter_mut(&mut self) -> &mut PortFilter {
        &mut self.filter
    }

    /// Give the entry its rule set and the backend proxy decisions are
    /// carried on. Without rules every destination keeps the direct-relay
    /// behaviour the entry had before it could ask.
    pub fn set_rules(
        &mut self,
        rules: Option<Arc<crate::rules::Rules>>,
        backend: Option<Arc<dyn crate::backend::Backend>>,
    ) {
        self.rules = rules;
        self.backend = backend;
    }

    /// The per-flow server dispatch — `serverWithName:` binds the decision's
    /// server and `send_via_backend` dials that node's channel.
    pub fn set_dispatch(&mut self, dispatch: Arc<crate::backend::Dispatch>) {
        self.dispatch = Some(dispatch);
    }

    /// `maybeVpnWithHost:` against this entry — the bound server rides into
    /// the decision when a dispatch is wired, otherwise the single backend
    /// claims PROXY and unnamed vpn names.
    fn settle_decision(&mut self, d: &mut crate::rules::Decision, host: Option<&str>) {
        let Some(rules) = self.rules.clone() else {
            return;
        };
        match &self.dispatch {
            Some(dispatch) => {
                let bound = if d.vpn_pending() {
                    dispatch.bound(
                        d.effective().name.as_deref().unwrap_or("PROXY"),
                        host,
                        &rules,
                    )
                } else {
                    None
                };
                rules.settle_server_with_group(d, bound);
            }
            None => {
                let bound = self.backend.is_some()
                    && d.effective()
                        .name
                        .as_deref()
                        .map_or(true, |n| n.eq_ignore_ascii_case("PROXY"));
                rules.settle(d, bound);
            }
        }
    }

    /// The `[General]` demux knobs, for the caller that wires the config in.
    pub fn gates_mut(&mut self) -> &mut udp::Gates {
        &mut self.gates
    }

    /// Install the control dispatcher — `initWithProvider:`'s always-on
    /// `DLWTunnelControlDispatcher`, keyed with the provisioned 32-byte
    /// network-data key.
    pub fn set_control(&mut self, key: [u8; 32]) {
        self.control = Some(crate::control::Dispatcher::new(
            key,
            Arc::clone(&self.stats),
        ));
    }

    /// The shared counters, for a caller that reports traffic the entry never
    /// sees — the TCP side, when it grows accounting of its own.
    pub fn stats_handle(&self) -> Arc<Mutex<crate::control::Stats>> {
        Arc::clone(&self.stats)
    }

    /// The pool's lock, for read access. `MutexGuard` derefs to `FakeIp`, so
    /// `entry.pool().dns_address()` reads the way it always did.
    pub fn pool(&self) -> std::sync::MutexGuard<'_, FakeIp> {
        self.pool.lock().expect("pool")
    }

    /// The shared handle itself — the `DLWDNSContext` singleton's mapping,
    /// for the inbound path that reverse-looks-up fake addresses it did not
    /// assign.
    pub fn pool_handle(&self) -> SharedPool {
        Arc::clone(&self.pool)
    }

    /// The pool, for a caller that has to write a mapping itself.
    ///
    /// The DNS path writes through `dns_tunnel::dummy_answer`, which is the only writer in
    /// service; this exists for the same reason `filter_mut` does - the entry owns the pool,
    /// and the components that need to touch it live elsewhere. A rule manager (U4) will be
    /// one of them, and a test that needs a name in the pool without a whole UDP exchange is
    /// another.
    pub fn pool_mut(&mut self) -> std::sync::MutexGuard<'_, FakeIp> {
        self.pool.lock().expect("pool")
    }

    pub fn flows(&self) -> usize {
        self.relay.len()
    }

    /// `UDPSocketMaxClients` — see the field. Zero is the app's unset value:
    /// `count > 0` makes every fresh socket over-cap, so the clean reaps it
    /// right after its first write. Nothing is "unbounded" — there is simply
    /// no setting that disables the sweep.
    pub fn set_max_clients(&mut self, max_clients: usize) {
        self.max_clients = max_clients;
    }

    /// `UDPSocketActiveTimeout` → `activeTimeout`: unset (0) is the 300-second
    /// default, a set value clamps at three seconds minimum.
    pub fn set_udp_timeout(&mut self, timeout: u64) {
        let t = if timeout == 0 { 300 } else { timeout.max(3) };
        self.sessions.set_active_timeout(t);
        self.relay.set_active_timeout(t);
        self.flow_timeout = t;
    }

    /// `closeAnySockets` — the cap enforcement after a socket inserts. Keys are
    /// sorted oldest-activity-first; the first fifteen of them and every flow
    /// idle for more than three seconds are closed with `timeout:0`, which is
    /// silent — no ICMP goes back for an eviction. `maxClients` reads 0 when
    /// the app-group key is unset, and `count > 0` still runs the clean: a
    /// fresh socket is closed right after its first payload is written, which
    /// is the original's send-then-clean order — the clean dispatches async
    /// while `writePayload:` has already run.
    fn evict_over_cap(&mut self) {
        if self.relay.len() + self.proxy_flows.len() <= self.max_clients {
            return;
        }
        let now = self.now();
        let mut aged: Vec<(String, u64)> = self
            .relay
            .keys_oldest_first()
            .into_iter()
            .filter_map(|k| self.relay.last_active(&k).map(|at| (k, at)))
            .collect();
        aged.extend(
            self.proxy_flows
                .iter()
                .map(|(k, f)| (k.clone(), f.last_active)),
        );
        aged.sort_by_key(|(_, at)| *at);
        for (idx, (key, at)) in aged.iter().enumerate() {
            if idx < 15 || now.saturating_sub(*at) > 3 {
                self.close_flow(key);
            }
        }
    }

    pub fn refusals(&self) -> &[String] {
        &self.refusals
    }

    /// The entry's clock, in seconds since it started.
    ///
    /// Exposed because a name's TTL is measured on it: a caller that asks the pool about an
    /// address from outside has to pass the same clock, or an expiry test it did not mean to
    /// make would fail against it.
    pub fn now(&self) -> u64 {
        self.started.elapsed().as_secs()
    }

    fn refuse(&mut self, reason: String) {
        if self.refusals.len() >= MAX_REFUSALS {
            self.refusals.remove(0);
        }
        self.refusals.push(reason);
    }

    /// Answer a query through `sub_1000DE874` — the packet-path dispatcher:
    /// fabricated answers (fake-IP ttl 1, host records, reverse-PTR arms,
    /// `ipv4only.arpa`), the rule reject chain, and the named dispatches the
    /// tree picks are run inside it, so this only wraps the verdict as a
    /// datagram from the engine's DNS address back to the client. With no
    /// resolver the dispatcher cannot dispatch upstreams, so the entry keeps
    /// its old fallback — the fake answer or the NXDOMAIN echo.
    fn answer_from_pool(&mut self, query: &[u8], to: Ipv4Addr, to_port: u16) -> Option<Vec<u8>> {
        let now = self.now();
        let verdict = {
            let mut pool = self.pool.lock().expect("pool");
            let dns_addr = pool.dns_address();
            let verdict = match self.resolver.as_mut() {
                Some(r) => r.dispatch_packet(query, &mut pool, self.rules.as_deref(), now),
                None => match dns_tunnel::dummy_answer(&mut pool, query, FAKE_TTL, false) {
                    Ok((answer, _)) => dns_tunnel::PacketVerdict::Answer(answer),
                    Err(_) => dns_tunnel::PacketVerdict::Answer(
                        crate::dns::nxdomain_echo(query).unwrap_or_default(),
                    ),
                },
            };
            (verdict, dns_addr)
        };
        match verdict {
            (dns_tunnel::PacketVerdict::Answer(answer), dns_addr) if !answer.is_empty() => Some(
                udp_packet::reply(dns_addr, self.dns_port, to, to_port, &answer),
            ),
            _ => None,
        }
    }

    /// `rejectRelayPacket:meta:result:reason:` — log the refusal, cache the
    /// key when the reason is a rule reject, and answer the client with the
    /// ICMP port-unreachable the original writes for every refused datagram.
    fn refuse_relay(&mut self, packet: &[u8], dest: &Destination, cache: bool, reason: &str) {
        if cache {
            let now = self.now();
            self.rejects.insert(&dest.key(), now);
        }
        self.stats.lock().expect("stats").note_reject();
        self.refuse(reason.to_string());
        if let Some(answer) = icmp::reject(packet, false) {
            self.out.push(answer);
        }
    }

    /// Open or reuse a flow for a datagram and hand it the payload.
    ///
    /// The decision follows `forwardPacket:withRuleMeta:`: the name and the
    /// address are matched the way `routingRuleOfDomain:ip:port:` asks,
    /// `maybeVpnWithHost:` settles the answer against the server table, and
    /// only what survives is carried — reject refused, DIRECT on the entry's
    /// own relay, the rest on the backend's datagram channel. `packet` is the
    /// original datagram: a new flow stores it as `udpPacketHeader`, which the
    /// reply path patches into answers and a timeout close quotes in its ICMP.
    fn send(&mut self, dest: Destination, packet: &[u8], payload: &[u8]) {
        let key = dest.key();
        // `prepareRelayPacket:` — a live socket just takes the packet, a
        // reject-cache key is answered refused again; only a new flow ever
        // reaches the rule consult.
        if let Some(at) = self.relay.destination_of(&key) {
            let now = self.now();
            match self.relay.send_to(dest.clone(), at, payload, packet, now) {
                Ok(_) => {
                    self.sessions.touch(dest, now);
                    self.stats
                        .lock()
                        .expect("stats")
                        .note_direct_out(payload.len() as u64, false);
                }
                Err(e) => {
                    if e.attempted {
                        self.stats
                            .lock()
                            .expect("stats")
                            .note_direct_out(payload.len() as u64, false);
                    }
                    self.socket_died(&key, e);
                }
            }
            return;
        }
        if self.proxy_flows.contains_key(&key) {
            // An existing channel keeps the flag it was dialled with —
            // `send_via_backend` will not re-dial, so the backend argument
            // is unused there.
            self.send_via_backend(None, dest, payload, packet, false);
            return;
        }
        if !self.gates.udp_relay {
            // `handlePacket:` with `relayEnabled` off — `sendPacket:host:ip:`
            // for a literal, `sendPacket:domain:port:sport:options:36` for a
            // name: straight to the direct relay with no rule consult, no
            // reject cache, and no proxy channel. A name that resolves to
            // nothing is only logged, the way the lookup block's
            // "udp tunnel domain error" arm drops the datagram silently.
            self.direct_tail(dest, packet, payload, false);
            return;
        }
        if self.rejects.contains(&key, self.now()) {
            // A cached refusal still answers with the ICMP — the cache only
            // skips the rule consult, not the answer.
            self.refuse("refused before, and still refused".to_string());
            if let Some(answer) = icmp::reject(packet, false) {
                self.out.push(answer);
            }
            return;
        }
        if let Some(rules) = self.rules.clone() {
            // `asyncMatchRuleWithMeta:block:` — the meta carries `destIP`
            // only for an IP-destined packet; a domain destination leaves it
            // nil so the base consult and the logical leaves see what the
            // original sees (`initWithDestination:` files the name under
            // `_domain`). The `domain` getter is a lazy QUIC SNI sniffer —
            // the consult reads it first, so a sniffed name joins the base
            // answer alongside the literal destination.
            let dst_ip = dest.dst_ip.to_string();
            let mut meta = crate::rules::Meta {
                domain: if dest.is_domain {
                    Some(dest.host.clone())
                } else {
                    None
                },
                host: Some(dest.host.clone()),
                dest_ip: if dest.is_domain {
                    None
                } else {
                    Some(dst_ip.clone())
                },
                port: dest.port,
                protocol: Some("UDP".to_string()),
                ..Default::default()
            };
            crate::quic_sni::sniff(&mut meta, payload);
            let mut d = rules.routing_rule_of_domain_ip_port(
                meta.domain.as_deref(),
                meta.dest_ip.as_deref(),
                dest.port,
            );
            // `matchWithRules:meta:result:block:` — the logical layer overlays
            // the base answer unless it is a routing-mode or url-rule result
            // (`asyncMatchRuleWithResult:` skips those). A `needsResolve` leaf
            // takes one DNS detour through the entry's resolver; a detour that
            // ran marks the surviving result `resolved`.
            if !d.is_routing_rule() && !d.is_url_rule() {
                rules.match_logical(&mut meta, &mut d, &mut |m| {
                    m.final_host()
                        .and_then(|h| self.resolve_addr(h, 0).ok())
                        .map(|a| a.ip().to_string())
                });
            }
            // `maybeVpnWithHost:` — the policy's name resolves through
            // `serverWithName:`; what it binds rides into the decision.
            self.settle_decision(&mut d, Some(&dest.host));
            // `forwardPacket:withRuleMeta:` — QUIC policy reject first, then
            // the dns-resolve-failed fallback, then vpn/direct dispatch. Only
            // a "rule reject" populates the reject cache; the other refusals
            // let a later datagram retry the flow.
            if d.is_udp_reject_with_quic(meta.quic_matched, rules.quic_blocking_policy) {
                if meta.quic_matched && !d.is_reject() {
                    d.mark_quic_blocked();
                }
                self.refuse_relay(packet, &dest, true, "rule reject");
                return;
            }
            if d.is_direct() && d.is_resolved() && meta.dest_ip.is_none() {
                // A detour ran and the answer never landed — the direct send
                // has nothing to aim at.
                if !rules.dns_direct_fallback_proxy {
                    self.refuse_relay(packet, &dest, false, "dns resolve failed");
                    return;
                }
                // `dns-direct-fallback-proxy`: the FINAL rule takes over; it
                // must resolve to a proxy or the packet is refused.
                d = rules.rule_of_final();
                self.settle_decision(&mut d, Some(&dest.host));
                if !d.is_vpn() {
                    self.refuse_relay(packet, &dest, false, "fallback final not proxy");
                    return;
                }
            }
            if !d.is_direct() {
                // `DLWTailscaleSocket` is not implemented — refuse rather
                // than let a tailscale decision silently ride the proxy.
                if d.is_tailscale() {
                    self.refuse_relay(packet, &dest, false, "tailscale is not implemented");
                    return;
                }
                // `isVpn` — the original gates the resolved server on
                // `supportsFinalRelay` before a relay socket is even made:
                // `udp && supportsUdp`, or `uot` on HTTP2/HTTP3/Sudoku, and
                // a plugin node only when `uot`/`hasOtherPluginAddress`
                // applies. An ineligible node is the same as a channel that
                // failed to open — `udp-policy-not-supported-behaviour`
                // decides ("REJECT" refuses, else direct; default DIRECT).
                let relay_ok = self
                    .dispatch
                    .as_ref()
                    .map_or(true, |dispatch| dispatch.udp_relay_ok(d.server.as_ref()));
                if relay_ok {
                    let picked = d
                        .server
                        .as_ref()
                        .zip(self.dispatch.as_ref())
                        .and_then(|(srv, dispatch)| dispatch.backend_for(srv, &rules));
                    if self.send_via_backend(
                        picked,
                        dest.clone(),
                        payload,
                        packet,
                        meta.quic_matched,
                    ) {
                        return;
                    }
                }
                if self
                    .rules
                    .as_ref()
                    .is_some_and(|r| r.udp_policy_not_supported == "REJECT")
                {
                    self.refuse_relay(packet, &dest, false, "udp relay unsupported");
                    return;
                }
            }
            // The direct tail: a resolved `destIP` wins over a fresh lookup
            // (`sendPacket:host:ip:`), a detoured-but-unresolved domain is a
            // "dns resolve failed" reject, and anything else resolves at send
            // time — `sendPacket:domain:port:sport:`.
            if dest.is_domain {
                if let Some(ip) = meta.dest_ip.clone() {
                    return self.direct_send(&dest, payload, packet, ip);
                }
                if d.is_resolved() {
                    self.refuse_relay(packet, &dest, false, "dns resolve failed");
                    return;
                }
            }
        }
        // `sendPacket:domain:port:sport:` — the three-argument wrapper the
        // consult tail calls, which is the options-37 lookup: the same
        // route-aware direct pools plus `force_renew`.
        self.direct_tail(dest, packet, payload, true);
    }

    /// `sendPacket:host:ip:port:sport:` / `sendPacket:domain:port:sport:` — the
    /// send tail every `handlePacket:` arm converges on: resolve what needs
    /// resolving, then write onto the shared socket table. `force_renew` is
    /// the lookup options' `0x01` bit — off for the `handlePacket:` arm's
    /// options-36 send, on for the consult tail's options-37 one.
    fn direct_tail(&mut self, dest: Destination, packet: &[u8], payload: &[u8], force_renew: bool) {
        let at = match self.address_for(&dest, force_renew) {
            Ok(at) => at,
            Err(e) => {
                self.refuse(e);
                return;
            }
        };
        let now = self.now();
        match self.relay.send_to(dest.clone(), at, payload, packet, now) {
            Ok(opened) => {
                self.sessions.touch(dest, now);
                self.stats
                    .lock()
                    .expect("stats")
                    .note_direct_out(payload.len() as u64, opened);
                if opened {
                    self.evict_over_cap();
                }
            }
            Err(e) => {
                // `writePacket:` counts the bytes before `sendData:` runs —
                // a real send error counted, a socket that died connecting
                // (`writePacket:` early-returns on the closed flag) did not.
                if e.attempted {
                    self.stats
                        .lock()
                        .expect("stats")
                        .note_direct_out(payload.len() as u64, false);
                }
                let key = dest.key();
                self.socket_died(&key, e);
            }
        }
    }

    /// `relaySocketDidClose:` for a socket that killed itself — on a
    /// send/connect error, or on a `sendPendingPackets` drain that failed.
    /// The tables already dropped it; the session entry goes with it, and
    /// the client is answered with the time-exceeded quoting the packet
    /// the close kept (`udpPacketHeader`).
    fn socket_died(&mut self, key: &str, e: FlowError) {
        self.refuse(e.message);
        self.sessions.remove(key);
        if let Some(answer) = icmp::reject(&e.packet, true) {
            self.out.push(answer);
        }
    }

    /// `sendPacket:host:ip:port:sport:` — the direct-send to a concrete
    /// address string, used for the resolved `destIP` the logical detour
    /// stamped.
    fn direct_send(&mut self, dest: &Destination, payload: &[u8], packet: &[u8], ip: String) {
        let at = match format!("{ip}:{}", dest.port).parse() {
            Ok(at) => at,
            Err(_) => {
                self.refuse(format!("{ip} is not an address"));
                return;
            }
        };
        let now = self.now();
        match self.relay.send_to(dest.clone(), at, payload, packet, now) {
            Ok(opened) => {
                self.sessions.touch(dest.clone(), now);
                self.stats
                    .lock()
                    .expect("stats")
                    .note_direct_out(payload.len() as u64, opened);
                if opened {
                    self.evict_over_cap();
                }
            }
            Err(e) => {
                if e.attempted {
                    self.stats
                        .lock()
                        .expect("stats")
                        .note_direct_out(payload.len() as u64, false);
                }
                let key = dest.key();
                self.socket_died(&key, e);
            }
        }
    }

    /// Carry a datagram on the backend's channel to this destination — one
    /// `dial_udp` channel per flow key, the way the original keeps
    /// `relaySockets` per `host:port`. Answers whether the packet was taken;
    /// a missing backend or a failed dial answers false so the caller can
    /// apply `udp-policy-not-supported-behaviour`.
    fn send_via_backend(
        &mut self,
        backend: Option<Arc<dyn crate::backend::Backend>>,
        dest: Destination,
        payload: &[u8],
        packet: &[u8],
        quic: bool,
    ) -> bool {
        let Some(backend) = backend.or_else(|| self.backend.clone()) else {
            return false;
        };
        let now = self.now();
        let key = dest.key();
        let new_flow = !self.proxy_flows.contains_key(&key);
        if new_flow {
            // Address type 3 for a name, 1/4 for a v4/v6 literal — the spelling
            // the backend's `dial_udp` takes.
            let atyp = if dest.is_domain {
                3
            } else if dest.dst_ip.is_ipv6() {
                4
            } else {
                1
            };
            match backend.dial_udp(&dest.host, dest.port, atyp, quic) {
                Ok(chan) => {
                    self.proxy_flows.insert(
                        key.clone(),
                        ProxyFlow {
                            chan,
                            poll_range: 0..0,
                            last_active: now,
                            packet: packet.to_vec(),
                            quic_matched: quic,
                        },
                    );
                }
                Err(e) => {
                    // `connectToHost:port:` failing on the fresh relay socket —
                    // `setUdpPacketHeader:` already ran in `sendPacket:`, so
                    // `relaySocketDidClose:` answers the client a
                    // time-exceeded. The `false` arm above is for *no* socket
                    // (the not-supported policy); this socket existed and died.
                    self.refuse(format!("cannot dial a UDP flow to {key}: {e}"));
                    if let Some(answer) = icmp::reject(packet, true) {
                        self.out.push(answer);
                    }
                    return true;
                }
            }
        }
        let send = {
            let flow = self.proxy_flows.get_mut(&key).expect("just inserted");
            flow.last_active = now;
            flow.chan.send(payload)
        };
        match send {
            Ok(()) => {
                self.sessions.touch(dest, now);
                self.stats
                    .lock()
                    .expect("stats")
                    .note_proxy_out(payload.len() as u64, new_flow);
            }
            Err(e) => {
                // `writePayload:` failure — `closeWithReason:` on the relay
                // socket: the flow dies and its stored `udpPacketHeader`
                // (the *opening* datagram, not this one) is quoted back as
                // a time-exceeded. `writePacket:` already counted the bytes.
                self.refuse(format!("cannot send to {key}: {e}"));
                self.stats
                    .lock()
                    .expect("stats")
                    .note_proxy_out(payload.len() as u64, new_flow);
                let dead = self
                    .proxy_flows
                    .remove(&key)
                    .map(|f| f.packet)
                    .unwrap_or_else(|| packet.to_vec());
                self.sessions.remove(&key);
                if let Some(answer) = icmp::reject(&dead, true) {
                    self.out.push(answer);
                }
            }
        }
        if new_flow {
            // The cap check runs after the payload goes out — `sendPacket:`
            // schedules `closeAnySockets` asynchronously while
            // `writePayload:` has already run, so a fresh socket that the
            // clean immediately kills still got its first write through.
            self.evict_over_cap();
        }
        true
    }

    /// The IPv6 arm of `translateAndWritePackets:` → `handlePacket:`: narrower than
    /// the v4 claim — no DNS or control intercepts exist for v6 — but the flow
    /// machinery underneath is the same.
    fn claim6(&mut self, packet: &[u8], d6: &udp_packet::Datagram6<'_>) -> bool {
        let action = {
            let mut pool = self.pool.lock().expect("pool");
            udp::decide6(d6, packet, &mut pool, &self.filter, &self.gates)
        };
        match action {
            Action::Answer(bytes) => {
                // `fakeStunPacket6:` — the fabricated answer is already a
                // complete packet, patched out of the request's own header.
                self.out.push(bytes);
                true
            }
            Action::Send(dest) => {
                if let Some(rules) = self.rules.clone() {
                    if !rules.allow_udp_port(dest.port) {
                        self.stats.lock().expect("stats").note_reject();
                        self.refuse(format!(
                            "udp tunnel disallow host => {} port => {}",
                            dest.host, dest.port
                        ));
                        if let Some(answer) = icmp::reject(packet, false) {
                            self.out.push(answer);
                        }
                        return true;
                    }
                }
                self.send(dest, packet, d6.payload);
                true
            }
            // `Dns` and `Control` have no v6 arm in the demux; `decide6` never
            // produces them.
            Action::Reject { reason, .. } => {
                self.stats.lock().expect("stats").note_reject();
                self.refuse(reason.to_string());
                if let Some(answer) = icmp::reject(packet, false) {
                    self.out.push(answer);
                }
                true
            }
            _ => false,
        }
    }

    /// Where a destination actually is: an address directly, or a name resolved first.
    /// `force_renew` is the `0x01` lookup option the caller's send variant carries.
    fn address_for(&mut self, dest: &Destination, force_renew: bool) -> Result<SocketAddr, String> {
        if !dest.is_domain {
            return dest
                .host
                .parse::<IpAddr>()
                .map(|ip| SocketAddr::new(ip, dest.port))
                .map_err(|_| format!("{} is not an address", dest.host));
        }
        self.resolve_send_addr(&dest.host, dest.port, force_renew)
    }

    /// The `lookup:options:` the send path runs — `sendPacket:domain:` variants
    /// always ask for the route-aware direct pools (`0x04` + `0x20`, options
    /// 36); the consult tail's three-argument wrapper adds `0x01` (options 37).
    fn resolve_send_addr(
        &mut self,
        host: &str,
        port: u16,
        force_renew: bool,
    ) -> Result<SocketAddr, String> {
        let Some(resolver) = self.resolver.as_ref() else {
            return Err(format!(
                "{host} has to be resolved and no resolver is configured"
            ));
        };
        let result = resolver.lookup_with(
            host,
            || {
                let mut opts = resolver.default_options();
                opts.direct = true;
                opts.rule_direct = true;
                opts.force_renew = force_renew;
                opts
            },
            || self.now(),
        )?;
        let addr = result
            .preferred_ip()
            .ok_or_else(|| format!("{host} resolved to no address"))?;
        Ok(SocketAddr::from((addr, port)))
    }

    /// Resolve a bare name through the upstream resolver — the synchronous
    /// equivalent of the lookup `asyncLookupHost:` runs when a rule answer
    /// says `needsResolve`.
    pub fn resolve_addr(&mut self, host: &str, port: u16) -> Result<SocketAddr, String> {
        let Some(resolver) = self.resolver.as_ref() else {
            return Err(format!(
                "{host} has to be resolved and no resolver is configured"
            ));
        };
        let result = resolver.lookup(host, || self.now())?;
        let addr = result
            .preferred_ip()
            .ok_or_else(|| format!("{host} resolved to no address"))?;
        Ok(SocketAddr::from((addr, port)))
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
            // `sendPendingPackets` — the write-source drain: parked
            // datagrams go out first, and a drain that fails kills the
            // socket the way `closeWithReason:` does.
            if let Err(e) = self.relay.flush_pending(&key) {
                self.socket_died(&key, e);
                worked = true;
                continue;
            }
            // `relaySocket:didReceiveData:` — the socket's `udpPacketHeader`
            // patches the payload into the complete packet the client gets.
            let Some(header) = self.relay.header_of(&key) else {
                continue;
            };
            loop {
                match self.relay.recv_from(&key, &mut buf, now) {
                    Ok(Some(n)) => {
                        if let Some(packet) = udp_packet::reply_with_header(&header, &buf[..n]) {
                            self.out.push(packet);
                        }
                        self.stats.lock().expect("stats").note_direct_in(n as u64);
                        worked = true;
                    }
                    Ok(None) => break,
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(e) => {
                        // `relaySocketDidClose:` — a connected socket's error is the
                        // remote ICMP; the socket closes and the client hears a
                        // time-exceeded quoting its own opening datagram.
                        if let Some(packet) = self.relay.remove(&key) {
                            self.socket_died(
                                &key,
                                FlowError {
                                    message: format!("recv error => {e}"),
                                    packet,
                                    // The bytes were counted when the
                                    // original `sendData:` ran.
                                    attempted: false,
                                },
                            );
                        }
                        break;
                    }
                }
            }
        }
        // The proxied flows, same pump: a channel's inbound payload becomes a
        // datagram with the shape the client sent to.
        let keys: Vec<String> = self.proxy_flows.keys().cloned().collect();
        for key in keys {
            loop {
                let flow = match self.proxy_flows.get_mut(&key) {
                    Some(f) => f,
                    None => break,
                };
                match flow.chan.recv(&mut buf) {
                    Ok(n) => {
                        flow.last_active = now;
                        if let Some(packet) = udp_packet::reply_with_header(&flow.packet, &buf[..n])
                        {
                            self.out.push(packet);
                        }
                        self.stats.lock().expect("stats").note_proxy_in(n as u64);
                        worked = true;
                    }
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => {
                        // `relaySocketDidClose:` on the backend channel — same
                        // close as the direct socket: removed, and the client gets
                        // the stored opening datagram back as a time-exceeded.
                        if let Some(flow) = self.proxy_flows.remove(&key) {
                            if let Some(answer) = icmp::reject(&flow.packet, true) {
                                self.out.push(answer);
                            }
                        }
                        break;
                    }
                }
            }
        }
        worked |= self.reap();
        worked
    }

    /// Close what has gone idle, and forget the reply shape with it, so neither table
    /// grows with every destination a client has ever touched.
    ///
    /// `closeIdleSockets` → `closeSocketForKey:timeout:1`: every timed-out flow that
    /// still has its opening packet is answered with `rejectPacket:type:1` — an ICMP
    /// time-exceeded quoting that packet, the way the socket died in transit.
    pub fn reap(&mut self) -> bool {
        self.reap_at(self.now())
    }

    fn reap_at(&mut self, now: u64) -> bool {
        let closed = self.relay.reap(now);
        let mut packets = closed;
        for (k, f) in std::mem::take(&mut self.proxy_flows) {
            // `closeIdleSockets` closes at `now - lastActive >= timeout` —
            // the boundary idle flow is dropped, not kept.
            if now - f.last_active < self.flow_timeout {
                self.proxy_flows.insert(k, f);
            } else {
                packets.push(f.packet);
            }
        }
        let dropped = !packets.is_empty();
        for packet in packets {
            if let Some(answer) = crate::icmp::reject(&packet, true) {
                self.out.push(answer);
            }
        }
        self.sessions.reap(now);
        dropped
    }

    /// `closeSocketForKey:timeout:` with the timeout the original always passes: 0.
    ///
    /// An ICMP unreachable names a flow whose reply the client's stack refused;
    /// everything filed under its key is over - the relay socket, a proxy channel,
    /// the remembered reply shape, and the session entry - whether the flow was
    /// direct or proxied. A key nothing lives under is not an error: the flow may
    /// already be gone.
    fn close_flow(&mut self, key: &str) -> bool {
        // `closeSocketForKey:timeout:0` — the client's own ICMP ended the flow,
        // so nothing is answered back; the stored packets are discarded.
        let mut closed = self.relay.remove(key).is_some();
        closed |= self.proxy_flows.remove(key).is_some();
        closed |= self.sessions.remove(key);
        closed
    }
}

impl Claim for Entry {
    fn claim(&mut self, packet: &[u8]) -> bool {
        // `translateAndWritePackets:` — ahead of every tunnel: a packet whose
        // source is its destination, or one whose protocol no tunnel carries,
        // is written back to the system unchanged.
        if let Some(echo) = crate::tcp_reject::echo_back(packet) {
            self.out.push(echo);
            return true;
        }
        // `handleSideStorePacket:` — the app-group flag is checked before
        // the protocol switch, so the bounce swallows anything to 10.7.0.1.
        if self.gates.side_store_compat {
            if let Some(echo) = crate::tcp_reject::side_store_echo(packet) {
                self.out.push(echo);
                return true;
            }
        }
        // `DLWTailscaleTunnel` — tailnet addresses are claimed ahead of the
        // tunnels; with no Tailscale socket running (`routeAvailable` never
        // set) `inputPacket:` consumes them without forwarding.
        if self.gates.tailscale_enabled && crate::tcp_reject::is_tailscale_address(packet) {
            return true;
        }
        if let Ok(d6) = udp_packet::parse6(packet) {
            return self.claim6(packet, &d6);
        }
        let Ok(datagram) = udp_packet::parse(packet) else {
            // Not a datagram this path can carry. `translateAndWritePackets:`
            // dispatches on the protocol byte before any header parsing, so a
            // protocol-17 packet that fails `parse` still lands in
            // `inputPacket:` — the original consumes it there, parse aside.
            if (packet.len() >= 20 && packet[0] >> 4 == 4 && packet[9] == 17)
                || (packet.len() >= 40 && packet[0] >> 4 == 6 && packet[6] == 17)
            {
                return true;
            }
            // An ICMP destination-unreachable
            // is this path's business though - `icmpPacket:`: the client's stack
            // refused a delivered reply, and the flow it belonged to is closed at
            // once. A TCP segment to the black hole is refused here too, with
            // the crafted reset `rejectTCPPacket4:`/`6:` writes - the stack
            // never sees it, so no listener or flow is spent. Anything else is
            // declined so the stack can have it.
            // `icmp-auto-reply` rides the shared `[General]` flags the rules
            // carry; with no rule set the original's absent-key default is on.
            let auto_reply = self
                .rules
                .as_ref()
                .map(|r| r.icmp_auto_reply)
                .unwrap_or(true);
            let (verdict, rst) = {
                let pool = self.pool.lock().expect("pool");
                (
                    icmp::inspect(packet, &pool, auto_reply),
                    crate::tcp_reject::black_hole_rst(packet, pool.black_hole_address())
                        .or_else(|| crate::tcp_reject::route_rst(packet)),
                )
            };
            if let Some(bytes) = rst {
                self.out.push(bytes);
                return true;
            }
            return match verdict {
                Icmp::TearDown(key) => {
                    self.close_flow(&key);
                    true
                }
                Icmp::Reply(bytes) => {
                    // `writePacket:protocol:` — the mangled or refused answer
                    // goes straight back to the client.
                    self.out.push(bytes);
                    true
                }
                Icmp::Consumed => true,
                Icmp::Foreign => false,
            };
        };
        let now = self.now();
        let (client, client_port) = (datagram.src, datagram.sport);
        let (from, from_port) = (datagram.dst, datagram.dport);
        let action = {
            let mut pool = self.pool.lock().expect("pool");
            udp::decide(
                &datagram,
                packet,
                &mut pool,
                &self.filter,
                &mut self.rejects,
                self.dns_port,
                &self.gates,
            )
        };
        match action {
            Action::Answer(bytes) => {
                // `fakeStunPacket:` — the fabricated answer is a complete
                // packet already, patched out of the request's own header.
                self.out.push(bytes);
                true
            }
            Action::Dns { payload, .. } => {
                if let Some(answer) = self.answer_from_pool(&payload, client, client_port) {
                    self.out.push(answer);
                }
                true
            }
            Action::Control { payload } => {
                // `handlePacket:` — the dispatcher answers what it can, and a
                // datagram that never parsed is consumed without a response,
                // which is the same `return YES` the original ends on. With no
                // dispatcher installed the claim is still consumed: the
                // gateway:80 address belongs to the channel either way.
                if let Some(control) = self.control.as_mut() {
                    if let Some(bytes) = control.handle(self.resolver.as_ref(), now, &payload) {
                        self.out.push(udp_packet::reply(
                            from,
                            from_port,
                            client,
                            client_port,
                            &bytes,
                        ));
                    }
                }
                true
            }
            Action::Send(dest) => {
                // `allowUdpPort:` — a configured `udp-whitelist` turns away
                // every port not in the set, before the flow is even opened.
                if let Some(rules) = self.rules.clone() {
                    if !rules.allow_udp_port(dest.port) {
                        self.stats.lock().expect("stats").note_reject();
                        self.refuse(format!(
                            "udp tunnel disallow host => {} port => {}",
                            dest.host, dest.port
                        ));
                        if let Some(answer) = icmp::reject(packet, false) {
                            self.out.push(answer);
                        }
                        return true;
                    }
                }
                let payload = datagram.payload.to_vec();
                self.send(dest, packet, &payload);
                true
            }
            Action::Reject { reason, .. } => {
                // Demux-level refuses never populate the reject cache — the
                // cache is only for "rule reject" inside `rejectRelayPacket`.
                self.stats.lock().expect("stats").note_reject();
                self.refuse(reason.to_string());
                // `rejectPacket:type:` — a refused datagram answers the client
                // with the ICMP port-unreachable.
                if let Some(answer) = icmp::reject(packet, false) {
                    self.out.push(answer);
                }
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
pub fn name_behind(pool: &FakeIp, at: SocketAddr) -> Option<String> {
    match at.ip() {
        IpAddr::V4(v4) => pool.domain_of(v4).map(|s| s.to_string()),
        IpAddr::V6(_) => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::{Ipv6Addr, UdpSocket};
    use std::thread;

    /// A datagram from a client to `dst:port` carrying `payload`.
    fn from_client(dst: Ipv4Addr, port: u16, payload: &[u8]) -> Vec<u8> {
        udp_packet::reply(Ipv4Addr::new(10, 0, 0, 2), 40000, dst, port, payload)
    }

    /// An entry the way the app provisions it — `UDPSocketRelayEnabled` on and
    /// a `UDPSocketMaxClients` cap written — so the rule-consult path runs and
    /// a flow survives past the datagram that opened it. `Entry::new` alone is
    /// the unprovisioned device: relay off, cap zero, `closeAnySockets` reaping
    /// every fresh socket after its first write.
    fn entry() -> Entry {
        let mut e = Entry::new(FakeIp::default_range().expect("default"), 53, None);
        e.gates_mut().udp_relay = true;
        e.set_max_clients(64);
        e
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
            e.pool().domain_of(addr),
            Some("ads.example"),
            "and the name is reversable, which is what a later connection needs"
        );
    }

    /// A datagram this path cannot carry is still consumed - the stack must not see a
    /// packet the entry took - and the reason is kept rather than only the silence.
    #[test]
    fn a_refused_datagram_is_consumed_and_explained() {
        let mut e = entry();
        let black_hole = e.pool().black_hole_address();
        assert!(e.claim(&from_client(black_hole, 80, b"x")));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "the refusal goes back as an ICMP");
        let answer = &replies[0];
        assert_eq!(answer[9], 1, "the answer is ICMP");
        assert_eq!(
            (answer[20], answer[21]),
            (3, 3),
            "destination-unreachable / port-unreachable"
        );
        assert!(
            e.refusals().iter().any(|r| r.contains("black-hole")),
            "the reason is kept: {:?}",
            e.refusals()
        );
    }

    /// `icmp-auto-reply` (default on): an ICMP echo request into the tunnel is
    /// mangled into its reply and handed straight back — `DLWIcmpTunnel`'s
    /// `mangleIcmpPacket:` arm. With the key off an unnamed fake destination
    /// earns `unreachableIcmpPacket:`'s refusal instead.
    #[test]
    fn an_echo_request_is_answered_or_refused_by_policy() {
        let mut e = entry();
        // An ICMP echo request client->remote: proto 1, type 8 at +20.
        let mut echo = vec![0u8; 36];
        echo[0] = 0x45;
        echo[2..4].copy_from_slice(&36u16.to_be_bytes());
        echo[9] = 1;
        echo[12..16].copy_from_slice(&[10, 0, 0, 2]);
        echo[16..20].copy_from_slice(&[93, 184, 216, 34]);
        echo[20] = 8;
        echo[28..32].copy_from_slice(&[0xab, 0xcd, 0, 1]); // echo payload

        assert!(e.claim(&echo), "the echo path claims the packet");
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one mangled reply");
        let out = &replies[0];
        assert_eq!(&out[12..16], &[93, 184, 216, 34], "src/dst swapped");
        assert_eq!(out[20], 0, "echo request becomes echo reply");
        assert_eq!(&out[28..32], &[0xab, 0xcd, 0, 1], "payload survives");

        // The same packet under `icmp-auto-reply = false`, aimed at a fake
        // address no name maps to: the tunnel answers port-unreachable.
        let rules = crate::rules::load("icmp-auto-reply = false\nFINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);
        echo[16..20].copy_from_slice(&[198, 18, 9, 9]);
        assert!(e.claim(&echo));
        let out = &e.take_replies()[0];
        assert_eq!(out.len(), 48, "`unreachableIcmpPacket:`'s fixed frame");
        assert_eq!((out[20], out[21]), (3, 3), "destination/port unreachable");
    }

    /// A name that has to be reached, with no resolver to reach it: refused with a
    /// reason, and no flow opened. "No resolver is configured" is something a caller can
    /// act on; a datagram that vanished is not.
    #[test]
    fn a_name_without_a_resolver_is_refused_with_a_reason() {
        let mut pool = FakeIp::default_range().expect("default");
        let addr = pool.assign("needs.resolving");
        let mut e = Entry::new(pool, 53, None);

        assert!(e.claim(&from_client(addr, 443, b"x")));
        assert!(
            e.refusals().iter().any(|r| r.contains("no resolver")),
            "got: {:?}",
            e.refusals()
        );
        assert_eq!(e.flows(), 0, "and nothing was opened");
    }

    /// A responder that answers every A query with one fixed address, built by hand so
    /// the test does not lean on the codec under test to produce what it then reads.
    fn resolver_answering(addr: [u8; 4]) -> (Resolver, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            sock.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
                .expect("timeout");
            while let Ok((n, from)) = sock.recv_from(&mut buf) {
                let q = &buf[..n];
                let mut end = 12;
                while end < q.len() && q[end] != 0 {
                    end += q[end] as usize + 1;
                }
                if q[end + 1..end + 3] == [0, 28] {
                    let mut nodata = q[..end + 5].to_vec();
                    nodata[2..4].copy_from_slice(&0x8180u16.to_be_bytes());
                    nodata[6..12].fill(0);
                    let _ = sock.send_to(&nodata, from);
                    continue;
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
                break;
            }
        });
        let mut ups = crate::dns_tunnel::Upstreams::new();
        ups.push(
            crate::dns_tunnel::Pool::System,
            crate::dns_server::DnsServer::udp(at),
        );
        (Resolver::new(ups), handle)
    }

    /// And with a resolver, the name is resolved and a flow opens - which is the whole
    /// path for a datagram to a fake address.
    #[test]
    fn a_name_with_a_resolver_opens_a_flow() {
        let mut pool = FakeIp::default_range().expect("default");
        let fake = pool.assign("api.example");
        let (resolver, handle) = resolver_answering([93, 184, 216, 7]);
        let mut e = Entry::new(pool, 53, Some(resolver));
        // A provisioned `maxClients` — the flow is asserted to outlive its
        // opening datagram, which the unset cap never lets one do.
        e.set_max_clients(64);

        assert!(e.claim(&from_client(fake, 443, b"hello")));
        assert_eq!(e.flows(), 1, "a flow was opened for the name");
        // The flow went to the address the name resolved to, not to the fake address,
        // which means nothing outside this device.
        let key = Destination {
            host: "api.example".into(),
            port: 443,
            sport: 40000,
            is_domain: true,
            dst_ip: fake.into(),
        }
        .key();
        let at = e
            .relay
            .destination_of(&key)
            .expect("the flow knows where it goes");
        assert_eq!(at.to_string(), "93.184.216.7:443");
        handle.join().expect("resolver stub");
    }

    /// A backend whose `dial_udp` records the destination it was opened for
    /// and the payloads it carried, so a proxied flow can be observed without
    /// a network.
    struct UdpRecorder {
        dials: Mutex<Vec<String>>,
        payloads: Mutex<Vec<Vec<u8>>>,
        quic_dials: Mutex<Vec<bool>>,
        atyps: Mutex<Vec<u8>>,
    }

    struct RecordedChan {
        payloads: Arc<Mutex<Vec<Vec<u8>>>>,
    }

    impl crate::backend::Backend for UdpRecorder {
        fn name(&self) -> &str {
            "udp-recorder"
        }
        fn dial(&self, _target: &str) -> io::Result<Box<dyn crate::io_util::Stream>> {
            Err(io::Error::new(io::ErrorKind::Unsupported, "udp only"))
        }
        fn udp_capable(&self) -> bool {
            true
        }
        fn dial_udp(
            &self,
            host: &str,
            port: u16,
            atyp: u8,
            quic_matched: bool,
        ) -> io::Result<Box<dyn crate::backend::Datagrams>> {
            self.dials
                .lock()
                .expect("dials")
                .push(format!("{host}:{port}"));
            self.atyps.lock().expect("atyps").push(atyp);
            self.quic_dials
                .lock()
                .expect("quic_dials")
                .push(quic_matched);
            Ok(Box::new(RecordedChan {
                payloads: Arc::new(Mutex::new(Vec::new())),
            }))
        }
    }

    impl crate::backend::Datagrams for RecordedChan {
        fn send(&mut self, data: &[u8]) -> io::Result<()> {
            self.payloads.lock().expect("payloads").push(data.to_vec());
            Ok(())
        }
        fn recv(&mut self, _buf: &mut [u8]) -> io::Result<usize> {
            Err(io::Error::new(io::ErrorKind::WouldBlock, "nothing"))
        }
    }

    /// `routingRuleOfDomain:ip:port:` says REJECT for the destination: the
    /// datagram is refused and remembered, and no flow of either kind opens.
    #[test]
    fn a_reject_rule_drops_the_datagram() {
        let mut e = entry();
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,REJECT\nFINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"x"
        )));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "the refusal goes back as an ICMP");
        assert_eq!(
            (replies[0][20], replies[0][21]),
            (3, 3),
            "destination-unreachable / port-unreachable"
        );
        assert!(
            e.refusals().iter().any(|r| r.contains("rule reject")),
            "the reason names the rule: {:?}",
            e.refusals()
        );
        assert_eq!(e.flows(), 0);
        // `rejectCache` — the next datagram to the same key is refused from
        // the cache, before the rule consult runs again.
        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"y"
        )));
        assert!(
            e.refusals().iter().any(|r| r.contains("refused before")),
            "the cache answered the second: {:?}",
            e.refusals()
        );
    }

    /// A proxy decision opens a backend datagram channel keyed on the
    /// destination - the `relaySockets` entry the original keeps.
    #[test]
    fn a_proxy_rule_opens_a_backend_channel() {
        let mut e = entry();
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,PROXY\nFINAL,DIRECT").expect("rules");
        let backend = Arc::new(UdpRecorder {
            dials: Mutex::new(Vec::new()),
            payloads: Mutex::new(Vec::new()),
            quic_dials: Mutex::new(Vec::new()),
            atyps: Mutex::new(Vec::new()),
        });
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::clone(&backend) as Arc<dyn crate::backend::Backend>),
        );

        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"ping"
        )));
        assert_eq!(
            backend.dials.lock().expect("dials").as_slice(),
            &["9.9.9.9:443"],
            "the channel was opened for the destination"
        );
        assert_eq!(e.flows(), 0, "no direct flow was opened");
    }

    /// The meta carries no `destIP` when the destination is a fake address —
    /// `initWithDestination:` files the recovered name under `_domain` and
    /// leaves the address nil. A CIDR rule over the pool range never sees the
    /// pool member; only the recovered name is matched.
    #[test]
    fn the_fake_address_itself_never_goes_through_cidr_matching() {
        let mut pool = FakeIp::default_range().expect("default");
        let fake = pool.assign("x.example");
        let mut e = Entry::new(pool, 53, None);
        e.gates_mut().udp_relay = true;
        let base = e.pool().base();
        let rules =
            crate::rules::load(&format!("IP-CIDR,{base}/15,REJECT\nFINAL,DIRECT")).expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        assert!(e.claim(&from_client(fake, 443, b"x")));
        assert!(
            !e.refusals().iter().any(|r| r.contains("rule reject")),
            "the pool member's own CIDR rule never sees it: {:?}",
            e.refusals()
        );
        // The recovered name falls through to DIRECT, which needs a resolver
        // the entry does not have.
        assert!(
            e.refusals().iter().any(|r| r.contains("resolver")),
            "the domain decision drove it instead: {:?}",
            e.refusals()
        );
        assert_eq!(e.flows(), 0);
    }

    /// A logical rule rejects by the recovered name — the overlay substitutes
    /// REJECT for the base answer, `rejectRelayPacket` caches the key and the
    /// ICMP goes back, and a second datagram is refused from the cache.
    #[test]
    fn a_logical_rule_rejects_a_udp_flow() {
        let mut pool = FakeIp::default_range().expect("default");
        let fake = pool.assign("x.example");
        let mut e = Entry::new(pool, 53, None);
        e.gates_mut().udp_relay = true;
        let rules = crate::rules::load(
            "AND,((DOMAIN-SUFFIX,example),(DEST-PORT,443)),REJECT\nFINAL,DIRECT",
        )
        .expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        assert!(e.claim(&from_client(fake, 443, b"x")));
        assert!(
            e.refusals().iter().any(|r| r.contains("rule reject")),
            "the logical overlay substituted REJECT: {:?}",
            e.refusals()
        );
        assert_eq!(e.take_replies().len(), 1, "the ICMP went back");
        // The same name on another port passes the AND's port leaf.
        assert!(e.claim(&from_client(fake, 80, b"x")));
        assert!(
            !e.refusals()
                .iter()
                .skip(1)
                .any(|r| r.contains("rule reject")),
            "port 80 slips the AND: {:?}",
            e.refusals()
        );
    }

    /// ...while a DOMAIN rule on the recovered name still decides — the name
    /// is exactly what the meta carries.
    #[test]
    fn a_domain_rule_decides_a_fake_address_by_its_name() {
        let mut pool = FakeIp::default_range().expect("default");
        let fake = pool.assign("x.example");
        let mut e = Entry::new(pool, 53, None);
        e.gates_mut().udp_relay = true;
        let rules = crate::rules::load("DOMAIN,x.example,REJECT\nFINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        assert!(e.claim(&from_client(fake, 443, b"x")));
        assert!(
            e.refusals().iter().any(|r| r.contains("rule reject")),
            "the recovered name matched: {:?}",
            e.refusals()
        );
        assert_eq!(e.flows(), 0);
    }

    /// `-[DLWUdpRuleMeta domain]` is a lazy sniffer: a literal-IP packet to
    /// port 443 carrying a QUIC Initial gets its ClientHello SNI read before
    /// the base consult — `routingRuleOfDomain:ip:port:` sees the recovered
    /// name, and a DOMAIN-SUFFIX rule rejects a flow the literal address
    /// alone never named.
    #[test]
    fn a_sniffed_sni_decides_a_literal_ip_flow() {
        let mut e = entry();
        let rules =
            crate::rules::load("DOMAIN-SUFFIX,blocked.test,REJECT\nFINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        let ch = crate::quic_sni::test_client_hello(b"quic.blocked.test");
        let pkt = crate::quic_sni::test_initial_packet(&ch, b"\x01\x02\x03\x04\x05\x06\x07\x08");
        assert!(e.claim(&from_client(
            "203.0.113.9".parse().expect("an address"),
            443,
            &pkt
        )));
        assert!(
            e.refusals().iter().any(|r| r.contains("rule reject")),
            "the sniffed name matched the suffix rule: {:?}",
            e.refusals()
        );
        assert_eq!(e.take_replies().len(), 1, "the ICMP went back");
        assert_eq!(e.flows(), 0);
    }

    /// A sniffed name steers the rules but never retargets the flow —
    /// `initWithDestination:` keeps `isDomain` false on a literal-IP packet,
    /// so an unmatched name falls through to DIRECT and the datagram still
    /// rides a relay bound to the literal address.
    #[test]
    fn a_sniffed_sni_never_retargets_the_literal_destination() {
        let echo = UdpSocket::bind("127.0.0.1:0").expect("bind");
        crate::poller::udp_no_connreset(&echo);
        let at = echo.local_addr().expect("addr");
        let mut e = entry();
        let rules = crate::rules::load("FINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        let ch = crate::quic_sni::test_client_hello(b"plain.example");
        let pkt = crate::quic_sni::test_initial_packet(&ch, b"\x08\x07\x06\x05\x04\x03\x02\x01");
        let dst: Ipv4Addr = at.ip().to_string().parse().expect("v4");
        assert!(e.claim(&from_client(dst, at.port(), &pkt)));
        assert_eq!(e.flows(), 1, "a direct flow opened");
        let key = Destination {
            host: dst.to_string(),
            port: at.port(),
            sport: 40000,
            is_domain: false,
            dst_ip: dst.into(),
        }
        .key();
        let to = e
            .relay
            .destination_of(&key)
            .expect("the flow knows where it goes");
        assert_eq!(to, at, "the literal address, not the sniffed name");
    }

    /// `block-quic = all-proxy` rejects a QUIC-matched flow only when the
    /// rule answer is vpn; a DIRECT answer to the same packet is carried.
    #[test]
    fn all_proxy_policy_rejects_only_vpn_bound_quic() {
        let pkt = {
            let ch = crate::quic_sni::test_client_hello(b"quic.example");
            crate::quic_sni::test_initial_packet(&ch, b"\x01\x01\x01\x01\x01\x01\x01\x01")
        };

        let mut e = entry();
        let rules = crate::rules::load("[General]\nblock-quic = all-proxy\n[Rule]\nFINAL,DIRECT")
            .expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);
        assert!(e.claim(&from_client(
            "203.0.113.9".parse().expect("an address"),
            443,
            &pkt
        )));
        assert!(
            !e.refusals().iter().any(|r| r.contains("rule reject")),
            "a direct answer is not rejected under all-proxy: {:?}",
            e.refusals()
        );

        let mut e = entry();
        let rules = crate::rules::load("[General]\nblock-quic = all-proxy\n[Rule]\nFINAL,PROXY")
            .expect("rules");
        let backend = Arc::new(UdpRecorder {
            dials: Mutex::new(Vec::new()),
            payloads: Mutex::new(Vec::new()),
            quic_dials: Mutex::new(Vec::new()),
            atyps: Mutex::new(Vec::new()),
        });
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::clone(&backend) as Arc<dyn crate::backend::Backend>),
        );
        assert!(e.claim(&from_client(
            "203.0.113.9".parse().expect("an address"),
            443,
            &pkt
        )));
        assert!(
            e.refusals().iter().any(|r| r.contains("rule reject")),
            "the vpn answer was rejected: {:?}",
            e.refusals()
        );
        assert!(
            backend.dials.lock().expect("dials").is_empty(),
            "no channel opened"
        );
    }

    /// `setQuicMatched:` on socket creation — a sniffed-QUIC packet bound
    /// for PROXY dials its backend channel with the flag set; a plain
    /// packet to the same destination shape does not.
    #[test]
    fn the_quic_flag_reaches_the_backend_channel_at_dial() {
        let mut e = entry();
        let rules = crate::rules::load("FINAL,PROXY").expect("rules");
        let backend = Arc::new(UdpRecorder {
            dials: Mutex::new(Vec::new()),
            payloads: Mutex::new(Vec::new()),
            quic_dials: Mutex::new(Vec::new()),
            atyps: Mutex::new(Vec::new()),
        });
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::clone(&backend) as Arc<dyn crate::backend::Backend>),
        );

        let ch = crate::quic_sni::test_client_hello(b"quic.example");
        let pkt = crate::quic_sni::test_initial_packet(&ch, b"\x01\x01\x01\x01\x01\x01\x01\x01");
        assert!(e.claim(&from_client(
            "203.0.113.9".parse().expect("an address"),
            443,
            &pkt
        )));
        assert!(e.claim(&from_client(
            "203.0.113.10".parse().expect("an address"),
            443,
            b"plain"
        )));
        assert_eq!(
            backend.quic_dials.lock().expect("quic_dials").as_slice(),
            &[true, false],
            "QUIC-marked then unmarked, in dial order"
        );
    }

    /// `maybeVpnWithHost:` with no server to claim the name: a vpn answer
    /// shadows to direct rather than being refused, and the datagram rides
    /// the local relay.
    #[test]
    fn an_unbound_proxy_answer_shadows_to_direct() {
        let echo = UdpSocket::bind("127.0.0.1:0").expect("bind");
        crate::poller::udp_no_connreset(&echo);
        let at = echo.local_addr().expect("addr");
        let mut e = entry();
        let rules = crate::rules::load("FINAL,PROXY").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        let dst: Ipv4Addr = at.ip().to_string().parse().expect("v4");
        assert!(e.claim(&from_client(dst, at.port(), b"ping")));
        assert_eq!(e.flows(), 1, "the local relay owns the flow anyway");
        assert!(e.refusals().is_empty(), "nothing was refused");
    }

    /// A DIRECT decision keeps the local relay even when a backend is wired:
    /// the channel table stays empty and the datagram goes straight out.
    #[test]
    fn a_direct_rule_keeps_the_local_relay() {
        let echo = UdpSocket::bind("127.0.0.1:0").expect("bind");
        crate::poller::udp_no_connreset(&echo);
        let at = echo.local_addr().expect("addr");
        let mut e = entry();
        let rules = crate::rules::load("IP-CIDR,0.0.0.0/0,DIRECT").expect("rules");
        let backend = Arc::new(UdpRecorder {
            dials: Mutex::new(Vec::new()),
            payloads: Mutex::new(Vec::new()),
            quic_dials: Mutex::new(Vec::new()),
            atyps: Mutex::new(Vec::new()),
        });
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::clone(&backend) as Arc<dyn crate::backend::Backend>),
        );

        let dst: Ipv4Addr = at.ip().to_string().parse().expect("v4");
        assert!(e.claim(&from_client(dst, at.port(), b"ping")));
        assert_eq!(e.flows(), 1, "the local relay owns the flow");
        assert!(
            backend.dials.lock().expect("dials").is_empty(),
            "and the backend was not asked"
        );
    }

    /// The ICMPv4 unreachable the client's stack emits when it refuses a delivered
    /// reply: embedded is the remote-to-client datagram that was refused.
    fn unreachable(remote: Ipv4Addr, port: u16, sport: u16) -> Vec<u8> {
        let mut p = vec![0u8; 20 + 8 + 20 + 16];
        p[0] = 0x45;
        p[9] = 1;
        // The outer packet is the client's: from its address towards the
        // remote whose reply was refused - a src==dst frame would be the
        // demux's echo arm instead, so the addresses matter.
        p[12..16].copy_from_slice(&Ipv4Addr::new(10, 0, 0, 2).octets());
        p[16..20].copy_from_slice(&remote.octets());
        p[20] = 3;
        let e = 28;
        p[e] = 0x45;
        p[e + 9] = 17;
        p[e + 12..e + 16].copy_from_slice(&remote.octets());
        p[e + 16..e + 20].copy_from_slice(&Ipv4Addr::new(10, 0, 0, 2).octets());
        p[e + 20..e + 22].copy_from_slice(&port.to_be_bytes());
        p[e + 22..e + 24].copy_from_slice(&sport.to_be_bytes());
        p
    }

    /// `icmpPacket:` end to end: a claimed datagram opens the flow, then the
    /// unreachable naming it is consumed and the flow is closed at once - so the
    /// next identical datagram opens a fresh one rather than finding a dead socket.
    #[test]
    fn an_unreachable_closes_the_flow_it_names() {
        let echo = UdpSocket::bind("127.0.0.1:0").expect("bind");
        crate::poller::udp_no_connreset(&echo);
        let at = echo.local_addr().expect("addr");
        let dst: Ipv4Addr = at.ip().to_string().parse().expect("v4");
        let mut e = entry();

        assert!(e.claim(&from_client(dst, at.port(), b"ping")));
        assert_eq!(e.flows(), 1, "the datagram opened a flow");

        assert!(
            e.claim(&unreachable(dst, at.port(), 40000)),
            "the unreachable is this layer's packet"
        );
        assert_eq!(e.flows(), 0, "and the flow it named is closed");

        assert!(e.claim(&from_client(dst, at.port(), b"ping")));
        assert_eq!(e.flows(), 1, "the next datagram opens a fresh flow");
    }

    /// An unreachable that names nothing still gets consumed - the flow it meant
    /// is already gone - and a fake remote names the domain-keyed flow it stood for.
    #[test]
    fn an_unreachable_names_domain_flows_and_forgives_missing_ones() {
        let mut e = entry();
        let now = e.now();
        let fake = e.pool_mut().assign("gone.test");
        assert!(e.sessions.touch(
            Destination {
                host: "gone.test".to_string(),
                port: 443,
                sport: 40000,
                is_domain: true,
                dst_ip: fake.into(),
            },
            now
        ));

        assert!(e.claim(&unreachable(fake, 443, 40000)));
        assert!(
            e.sessions.get("gone.test:443:40000").is_none(),
            "the domain-keyed flow is closed"
        );
        assert!(
            e.claim(&unreachable(Ipv4Addr::new(93, 184, 216, 34), 443, 40000)),
            "an unreachable naming nothing is still consumed"
        );
    }

    /// The whole channel end to end: a framed `stats.read` to gateway:80 comes
    /// back as the reverse datagram, its payload opening to the ok-envelope the
    /// app's channel would read.
    #[test]
    fn a_control_request_is_answered_on_the_reverse_datagram() {
        const KEY: [u8; 32] = [0x5A; 32];
        let mut e = entry();
        e.set_control(KEY);
        let gateway = e.pool().gateway_address();

        // A request built exactly the way the app's channel builds one —
        // message JSON under the same AES-256-CBC/PKCS7 frame.
        let request = {
            let json = serde_json::json!({
                "version": 1,
                "id": "E2E-1",
                "action": "stats.read",
                "payload": {},
            });
            let mut iv = [0u8; 16];
            getrandom::fill(&mut iv).expect("random");
            use cbc::cipher::block_padding::Pkcs7;
            use cbc::cipher::{BlockModeEncrypt, KeyIvInit};
            let ct = cbc::Encryptor::<aes::Aes256>::new(&KEY.into(), &iv.into())
                .encrypt_padded_vec::<Pkcs7>(json.to_string().as_bytes());
            let mut wire = b"DLWENC1".to_vec();
            wire.extend_from_slice(&iv);
            wire.extend_from_slice(&ct);
            wire
        };

        assert!(e.claim(&from_client(gateway, 80, &request)));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one answer packet");

        let d = udp_packet::parse(&replies[0]).expect("the answer is a datagram");
        assert_eq!((d.src, d.sport), (gateway, 80), "from the gateway's port");
        assert_eq!(
            (d.dst, d.dport),
            (Ipv4Addr::new(10, 0, 0, 2), 40000),
            "back to the client that asked"
        );

        let plain = {
            assert_eq!(&d.payload[..7], b"DLWENC1");
            let mut iv = [0u8; 16];
            iv.copy_from_slice(&d.payload[7..23]);
            use cbc::cipher::block_padding::Pkcs7;
            use cbc::cipher::{BlockModeDecrypt, KeyIvInit};
            cbc::Decryptor::<aes::Aes256>::new(&KEY.into(), &iv.into())
                .decrypt_padded_vec::<Pkcs7>(&d.payload[23..])
                .expect("the response opens")
        };
        let resp: serde_json::Value = serde_json::from_slice(&plain).expect("json");
        assert_eq!(resp["version"], 1);
        assert_eq!(resp["id"], "E2E-1");
        assert_eq!(resp["action"], "stats.read");
        assert_eq!(resp["ok"], true);
        assert!(resp["payload"]["startTime"].as_f64().unwrap() > 0.0);
    }

    /// Without a dispatcher the gateway claim is still consumed — the channel
    /// owns the address — it just answers nothing.
    #[test]
    fn a_control_request_without_a_dispatcher_is_consumed() {
        let mut e = entry();
        let gateway = e.pool().gateway_address();
        assert!(e.claim(&from_client(gateway, 80, b"anything")));
        assert!(e.take_replies().is_empty(), "nothing answered");
    }

    /// `dns.lookup` against a live upstream: `preferIPv6` picks the family the
    /// way the original's options 6/4 did, and `ips` carries the answer.
    #[test]
    fn dns_lookup_resolves_through_the_configured_resolver() {
        const KEY: [u8; 32] = [0x5A; 32];
        // A stub that answers whatever family the query asks — A or AAAA —
        // with a fixed address per family.
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let at = sock.local_addr().expect("addr");
        let asked = Arc::new(Mutex::new(Vec::new()));
        let peer_asked = Arc::clone(&asked);
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            // Both queries enqueue AAAA then A, regardless of preference.
            for _ in 0..4 {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                let qtype = u16::from_be_bytes([query[n - 4], query[n - 3]]);
                peer_asked.lock().unwrap().push(qtype);
                let mut reply = Vec::new();
                reply.extend_from_slice(&query[0..2]);
                reply.extend_from_slice(&0x8180u16.to_be_bytes());
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&[0u8; 4]);
                reply.extend_from_slice(&query[12..]);
                reply.extend_from_slice(&[0xC0, 0x0C]);
                reply.extend_from_slice(&qtype.to_be_bytes());
                reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
                reply.extend_from_slice(&60u32.to_be_bytes());
                let rdata: &[u8] = if qtype == dns::TYPE_AAAA {
                    reply.extend_from_slice(&16u16.to_be_bytes());
                    // 2001:4860:4860::8888 — public, so the reserved filter
                    // a plain server carries does not drop it.
                    &[
                        0x20, 0x01, 0x48, 0x60, 0x48, 0x60, 0, 0, 0, 0, 0, 0, 0, 0, 0x88, 0x88,
                    ]
                } else {
                    reply.extend_from_slice(&4u16.to_be_bytes());
                    &[93, 184, 216, 9]
                };
                reply.extend_from_slice(rdata);
                let _ = sock.send_to(&reply, from);
            }
        });

        let mut upstreams = dns_tunnel::Upstreams::new();
        upstreams.push(
            dns_tunnel::Pool::System,
            crate::dns_server::DnsServer::udp(at),
        );
        let mut resolver = Resolver::new(upstreams);
        // A proven probe verdict — `isIPv6Enabled` — so a preferIPv6 lookup
        // merges the real AAAA rather than gating it through IP4P.
        resolver.ipv6_enabled = true;
        let mut e = Entry::new(
            FakeIp::default_range().expect("default"),
            53,
            Some(resolver),
        );
        e.set_control(KEY);
        let gateway = e.pool().gateway_address();

        for (prefer, host, want) in [
            // This peer returns AAAA first. IPv4 preference waits for A and
            // reports both (ip4 then ip6); IPv6 preference completes at AAAA.
            (
                serde_json::json!(false),
                "v4.example.test",
                serde_json::json!(["93.184.216.9", "2001:4860:4860::8888"]),
            ),
            (
                serde_json::json!(true),
                "v6.example.test",
                serde_json::json!(["2001:4860:4860::8888"]),
            ),
        ] {
            let request = {
                let json = serde_json::json!({
                    "version": 1, "id": "DNS-1", "action": "dns.lookup",
                    "payload": {"host": host, "preferIPv6": prefer},
                });
                let mut iv = [0u8; 16];
                getrandom::fill(&mut iv).expect("random");
                use cbc::cipher::block_padding::Pkcs7;
                use cbc::cipher::{BlockModeEncrypt, KeyIvInit};
                let ct = cbc::Encryptor::<aes::Aes256>::new(&KEY.into(), &iv.into())
                    .encrypt_padded_vec::<Pkcs7>(json.to_string().as_bytes());
                let mut wire = b"DLWENC1".to_vec();
                wire.extend_from_slice(&iv);
                wire.extend_from_slice(&ct);
                wire
            };
            assert!(e.claim(&from_client(gateway, 80, &request)));
            let replies = e.take_replies();
            assert_eq!(replies.len(), 1);
            let d = udp_packet::parse(&replies[0]).expect("datagram");
            let plain = {
                let mut iv = [0u8; 16];
                iv.copy_from_slice(&d.payload[7..23]);
                use cbc::cipher::block_padding::Pkcs7;
                use cbc::cipher::{BlockModeDecrypt, KeyIvInit};
                cbc::Decryptor::<aes::Aes256>::new(&KEY.into(), &iv.into())
                    .decrypt_padded_vec::<Pkcs7>(&d.payload[23..])
                    .expect("opens")
            };
            let resp: serde_json::Value = serde_json::from_slice(&plain).expect("json");
            assert_eq!(resp["ok"], true, "{resp}");
            let p = &resp["payload"];
            assert_eq!(p["host"], host);
            assert_eq!(p["ips"], want, "{p}");
            assert_eq!(p["preferIPv6"], prefer);
            assert_eq!(p["state"], 0);
        }
        handle.join().expect("stub");
        assert_eq!(*asked.lock().unwrap(), [28, 1, 28, 1]);
    }

    /// `closeSocketForKey:timeout:1` — an idle flow is closed with an ICMP
    /// time-exceeded that quotes the datagram which opened it, not a
    /// port-unreachable: from the client's side the packet died in transit.
    #[test]
    fn an_idle_direct_flow_answers_the_client_a_time_exceeded() {
        let mut e = entry();
        let dst: Ipv4Addr = "203.0.113.9".parse().expect("an address");
        let packet = from_client(dst, 53, b"hello");
        let d = Destination {
            host: dst.to_string(),
            port: 53,
            sport: 40000,
            is_domain: false,
            dst_ip: dst.into(),
        };
        // Open the flow the way `send` does, stamped at the epoch so it reads
        // idle the moment the reap clock moves.
        e.relay
            .send_to(
                d,
                "203.0.113.9:53".parse().expect("addr"),
                b"hello",
                &packet,
                0,
            )
            .expect("the flow opens");
        assert_eq!(e.flows(), 1);

        assert!(e.reap_at(FLOW_TIMEOUT + 1));
        assert_eq!(e.flows(), 0, "the idle flow is gone");
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "one ICMP back to the client");
        let out = &replies[0];
        assert_eq!(out.len(), 56);
        assert_eq!((out[20], out[21]), (11, 0), "time-exceeded, not refused");
        // The address pair is the opening packet's, swapped — the client sees
        // the answer come from the destination it dialled.
        assert_eq!(&out[12..16], &packet[16..20]);
        assert_eq!(&out[16..20], &packet[12..16]);
        assert_eq!(&out[28..48], &packet[..20], "the stored header is quoted");
    }

    /// The proxied channel's table entry closes the same way — `sockets` in
    /// the original does not care which kind of relay the flow was.
    #[test]
    fn an_idle_backend_flow_answers_the_client_a_time_exceeded() {
        let mut e = entry();
        let dst: Ipv4Addr = "203.0.113.10".parse().expect("an address");
        let packet = from_client(dst, 443, b"via-backend");
        let dest = Destination {
            host: "cdn.example".into(),
            port: 443,
            sport: 40000,
            is_domain: true,
            dst_ip: dst.into(),
        };
        e.proxy_flows.insert(
            dest.key(),
            ProxyFlow {
                chan: Box::new(RecordedChan {
                    payloads: Arc::new(Mutex::new(Vec::new())),
                }),
                poll_range: 0..0,
                last_active: 0,
                packet: packet.clone(),
                quic_matched: false,
            },
        );

        assert!(e.reap_at(FLOW_TIMEOUT + 1));
        assert!(e.proxy_flows.is_empty());
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1);
        assert_eq!((replies[0][20], replies[0][21]), (11, 0));
        assert_eq!(&replies[0][28..48], &packet[..20]);
    }

    /// `closeIdleSockets` drops at `now - lastActive >= activeTimeout` — a
    /// flow idle for exactly the timeout is already dead, not one tick short
    /// of it.
    #[test]
    fn the_boundary_idle_flow_is_dropped() {
        let mut e = entry();
        let dst: Ipv4Addr = "203.0.113.11".parse().expect("an address");
        let packet = from_client(dst, 443, b"edge");
        let dest = Destination {
            host: "edge.example".into(),
            port: 443,
            sport: 40000,
            is_domain: true,
            dst_ip: dst.into(),
        };
        e.proxy_flows.insert(
            dest.key(),
            ProxyFlow {
                chan: Box::new(RecordedChan {
                    payloads: Arc::new(Mutex::new(Vec::new())),
                }),
                poll_range: 0..0,
                last_active: 7,
                packet,
                quic_matched: false,
            },
        );

        assert!(!e.reap_at(7 + FLOW_TIMEOUT - 1), "one tick short keeps");
        assert!(e.reap_at(7 + FLOW_TIMEOUT), "at the timeout it closes");
        assert!(e.proxy_flows.is_empty());
    }

    /// `relaySocketDidClose:` — a backend channel that ends mid-flow is closed
    /// out of the pump loop the same way a timeout closes it: socket removed,
    /// client answered `type:1`.
    #[test]
    fn a_dead_backend_channel_tells_the_client_its_flow_is_over() {
        struct DeadChan;
        impl crate::backend::Datagrams for DeadChan {
            fn send(&mut self, _data: &[u8]) -> io::Result<()> {
                Ok(())
            }
            fn recv(&mut self, _buf: &mut [u8]) -> io::Result<usize> {
                Err(io::Error::new(io::ErrorKind::ConnectionReset, "gone"))
            }
        }

        let mut e = entry();
        let dst: Ipv4Addr = "203.0.113.11".parse().expect("an address");
        let packet = from_client(dst, 443, b"payload");
        let dest = Destination {
            host: "app.example".into(),
            port: 443,
            sport: 40000,
            is_domain: true,
            dst_ip: dst.into(),
        };
        let key = dest.key();
        e.proxy_flows.insert(
            key.clone(),
            ProxyFlow {
                chan: Box::new(DeadChan),
                poll_range: 0..0,
                last_active: e.now(),
                packet,
                quic_matched: false,
            },
        );

        e.service();
        assert!(!e.proxy_flows.contains_key(&key), "the dead flow closed");
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "the client hears the flow ended");
        assert_eq!((replies[0][20], replies[0][21]), (11, 0));
    }

    #[test]
    fn an_auxiliary_close_only_retires_its_own_flow_and_quotes_the_opening_packet() {
        use crate::poller::{self, PollFd, POLLIN};
        use std::net::UdpSocket;
        struct Auxiliary {
            data: UdpSocket,
            control: UdpSocket,
        }
        impl crate::backend::Datagrams for Auxiliary {
            fn send(&mut self, _: &[u8]) -> io::Result<()> {
                Ok(())
            }
            fn recv(&mut self, _: &mut [u8]) -> io::Result<usize> {
                panic!("a control event must not require a data read");
            }
            fn poll_set(&self, fds: &mut Vec<PollFd>, _: bool) {
                fds.push(PollFd::new(poller::socket(&self.data), POLLIN));
                fds.push(PollFd::new(poller::socket(&self.control), POLLIN));
            }
            fn on_ready(&mut self, event: &PollFd) -> io::Result<()> {
                assert_eq!(
                    event.fd,
                    poller::socket(&self.control),
                    "wrong flow/source mapping"
                );
                Err(io::ErrorKind::BrokenPipe.into())
            }
        }
        let mut e = entry();
        let mut wake = None;
        let mut original = Vec::new();
        for i in 1..=2 {
            let data = UdpSocket::bind("127.0.0.1:0").unwrap();
            let control = UdpSocket::bind("127.0.0.1:0").unwrap();
            let packet = from_client(Ipv4Addr::new(203, 0, 113, i), 53, b"opening");
            if i == 1 {
                wake = Some(control.local_addr().unwrap());
                original = packet.clone();
            }
            e.proxy_flows.insert(
                i.to_string(),
                ProxyFlow {
                    chan: Box::new(Auxiliary { data, control }),
                    poll_range: 0..0,
                    last_active: e.now(),
                    packet,
                    quic_matched: false,
                },
            );
        }
        let sender = UdpSocket::bind("127.0.0.1:0").unwrap();
        let mut fds = vec![PollFd::new(poller::socket(&sender), POLLIN)];
        e.poll_set(&mut fds);
        assert_eq!(fds.len(), 5);
        sender.send_to(&[1], wake.unwrap()).unwrap();
        poller::poll(&mut fds, crate::testscale::dur_secs(2).as_millis() as i32).unwrap();
        e.on_ready(&fds);
        assert!(!e.proxy_flows.contains_key("1"));
        assert!(e.proxy_flows.contains_key("2"));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1);
        assert_eq!((replies[0][20], replies[0][21]), (11, 0));
        assert_eq!(&replies[0][28..48], &original[..20]);
    }

    /// `connectToHost:port:` failing on the fresh relay socket is
    /// `closeWithReason:` → `relaySocketDidClose:` — `setUdpPacketHeader:`
    /// already ran, so the client is answered a time-exceeded and the
    /// datagram is consumed (no not-supported fallback to a direct send).
    #[test]
    fn a_failed_backend_dial_answers_the_client_and_stays_dead() {
        struct DialRefuser;
        impl crate::backend::Backend for DialRefuser {
            fn name(&self) -> &str {
                "dial-refuser"
            }
            fn dial(&self, _target: &str) -> io::Result<Box<dyn crate::io_util::Stream>> {
                Err(io::Error::new(io::ErrorKind::Unsupported, "udp only"))
            }
            fn udp_capable(&self) -> bool {
                true
            }
            fn dial_udp(
                &self,
                _host: &str,
                _port: u16,
                _atyp: u8,
                _quic_matched: bool,
            ) -> io::Result<Box<dyn crate::backend::Datagrams>> {
                Err(io::Error::new(io::ErrorKind::ConnectionRefused, "no dial"))
            }
        }

        let mut e = entry();
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,PROXY\nFINAL,DIRECT").expect("rules");
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::new(DialRefuser) as Arc<dyn crate::backend::Backend>),
        );

        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"ping"
        )));
        let replies = e.take_replies();
        assert_eq!(
            replies.len(),
            1,
            "the dead socket answers its opening packet"
        );
        assert_eq!((replies[0][20], replies[0][21]), (11, 0));
        assert!(
            e.proxy_flows.is_empty() && e.flows() == 0,
            "the datagram was consumed by the dead socket — no direct fallback"
        );
        assert!(
            e.refusals().iter().any(|r| r.contains("cannot dial")),
            "the death is logged: {:?}",
            e.refusals()
        );
    }

    /// `writePayload:` on a backend channel failing is `closeWithReason:` —
    /// the flow dies, its stored `udpPacketHeader` is what the client is
    /// quoted, and the transmit bytes `writePacket:` already counted stay
    /// counted.
    #[test]
    fn a_failed_backend_send_kills_the_flow() {
        struct DeadSend;
        impl crate::backend::Datagrams for DeadSend {
            fn send(&mut self, _data: &[u8]) -> io::Result<()> {
                Err(io::Error::new(io::ErrorKind::ConnectionReset, "gone"))
            }
            fn recv(&mut self, _buf: &mut [u8]) -> io::Result<usize> {
                Err(io::Error::new(io::ErrorKind::WouldBlock, "nothing"))
            }
        }
        struct DeadSendBackend;
        impl crate::backend::Backend for DeadSendBackend {
            fn name(&self) -> &str {
                "dead-send"
            }
            fn dial(&self, _target: &str) -> io::Result<Box<dyn crate::io_util::Stream>> {
                Err(io::Error::new(io::ErrorKind::Unsupported, "udp only"))
            }
            fn udp_capable(&self) -> bool {
                true
            }
            fn dial_udp(
                &self,
                _host: &str,
                _port: u16,
                _atyp: u8,
                _quic_matched: bool,
            ) -> io::Result<Box<dyn crate::backend::Datagrams>> {
                Ok(Box::new(DeadSend))
            }
        }

        let mut e = entry();
        let dst: Ipv4Addr = "9.9.9.9".parse().expect("an address");
        let packet = from_client(dst, 443, b"ping");
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,PROXY\nFINAL,DIRECT").expect("rules");
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::new(DeadSendBackend) as Arc<dyn crate::backend::Backend>),
        );

        assert!(e.claim(&packet));
        assert!(e.proxy_flows.is_empty(), "the dead channel closed");
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1);
        assert_eq!((replies[0][20], replies[0][21]), (11, 0));
        assert_eq!(
            &replies[0][28..48],
            &packet[..20],
            "the time-exceeded quotes the stored udpPacketHeader"
        );
    }

    /// `closeSocketForKey:timeout:0` — a flow the client's own ICMP named is
    /// torn down silently: nothing is answered back for a packet that was
    /// already a refusal.
    #[test]
    fn a_flow_the_client_icmp_ended_stays_silent() {
        let mut e = entry();
        let dst: Ipv4Addr = "203.0.113.12".parse().expect("an address");
        let packet = from_client(dst, 53, b"bye");
        let d = Destination {
            host: dst.to_string(),
            port: 53,
            sport: 40000,
            is_domain: false,
            dst_ip: dst.into(),
        };
        let key = d.key();
        e.relay
            .send_to(
                d,
                "203.0.113.12:53".parse().expect("addr"),
                b"bye",
                &packet,
                0,
            )
            .expect("the flow opens");

        assert!(e.close_flow(&key), "the flow existed");
        assert!(e.take_replies().is_empty(), "no ICMP answers a teardown");
    }

    /// `closeAnySockets` — once the socket count passes `UDPSocketMaxClients`
    /// the table is walked oldest-first and the first fifteen, plus anything
    /// idle over three seconds, are closed silently: no ICMP, the flow just
    /// ends. With a small table every socket sits inside the first fifteen, so
    /// a tiny cap clears all of them — including the one that just opened.
    #[test]
    fn a_table_over_the_client_cap_evicts_silently() {
        let mut e = entry();
        e.set_max_clients(2);
        for i in 0..3u16 {
            let dst = Ipv4Addr::new(203, 0, 113, (20 + i) as u8);
            let d = Destination {
                host: dst.to_string(),
                port: 53,
                sport: 40000,
                is_domain: false,
                dst_ip: dst.into(),
            };
            let packet = from_client(dst, 53, b"x");
            e.relay
                .send_to(d, SocketAddr::from((dst, 53)), b"x", &packet, i as u64)
                .expect("the flow opens");
            // `send`'s tail, exactly: the cap check runs after an insert.
            e.evict_over_cap();
        }
        assert_eq!(e.flows(), 0, "a small cap clears the whole table");
        assert!(
            e.take_replies().is_empty(),
            "eviction is `timeout:0` — silent, nothing answered"
        );
    }

    /// At or under the cap nothing is touched.
    #[test]
    fn a_table_inside_the_cap_is_untouched() {
        let mut e = entry();
        e.set_max_clients(4);
        for i in 0..2u16 {
            let dst = Ipv4Addr::new(203, 0, 113, (30 + i) as u8);
            let d = Destination {
                host: dst.to_string(),
                port: 53,
                sport: 40000,
                is_domain: false,
                dst_ip: dst.into(),
            };
            let packet = from_client(dst, 53, b"x");
            e.relay
                .send_to(d, SocketAddr::from((dst, 53)), b"x", &packet, i as u64)
                .expect("the flow opens");
            e.evict_over_cap();
        }
        assert_eq!(e.flows(), 2);
    }

    /// `GCDExpiringKeySet(capacity:256, ttl:30)` — the reject cache is bounded,
    /// and the entry nearest expiry is the one evicted for room.
    #[test]
    fn the_reject_cache_is_bounded_at_its_capacity() {
        let mut rejects = crate::udp::RejectCache::new(30);
        for i in 0..260u64 {
            // Distinct times keep the eviction order observable: equal
            // expiries make the oldest-in-order choice arbitrary.
            rejects.insert(&format!("host{i}.test:443:40000"), i);
        }
        assert!(rejects.len() <= 256, "the capacity bound holds");
        assert!(
            !rejects.contains("host0.test:443:40000", 260),
            "the earliest insert made room for later ones"
        );
        assert!(
            rejects.contains("host259.test:443:40000", 260),
            "the newest insert survives"
        );
    }

    /// A datagram from a v6 client to `dst:port` carrying `payload`.
    fn from_client6(dst: Ipv6Addr, port: u16, payload: &[u8]) -> Vec<u8> {
        udp_packet::reply6(
            "fd00::2".parse().expect("an address"),
            40000,
            dst,
            port,
            payload,
        )
    }

    /// A STUN binding request — twenty bytes with the cookie at offset four,
    /// the whole of the binary's probe test.
    fn stun_probe() -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(&0x0001u16.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes());
        out.extend_from_slice(&crate::udp::STUN_MAGIC.to_be_bytes());
        out.extend_from_slice(&[0xAA; 12]);
        out
    }

    /// `fakeStunPacket6:` — the configured v6 answer leaves the entry as a
    /// *whole packet*: v6 header, UDP header, and the fabricated binding
    /// success inside, addressed back the way the probe came.
    #[test]
    fn a_v6_probe_answer_leaves_as_a_whole_packet() {
        let mut e = entry();
        e.gates_mut().stun_response6 = Some("2001:db8::face".parse().expect("an address"));
        let asked: Ipv6Addr = "2606:4700:4700::1111".parse().expect("an address");

        assert!(e.claim(&from_client6(asked, 3478, &stun_probe())));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1, "the fabricated answer");

        let d = udp_packet::parse6(&replies[0]).expect("a whole v6 packet");
        assert_eq!(d.src, asked, "answered from the address the client asked");
        assert_eq!(d.dst, "fd00::2".parse::<Ipv6Addr>().expect("an address"));
        assert_eq!(d.sport, 3478);
        assert_eq!(d.dport, 40000);
        let payload = d.payload;
        assert_eq!(
            u16::from_be_bytes([payload[0], payload[1]]),
            0x0101,
            "a binding success response, not a bare header"
        );
        assert_eq!(&payload[4..8], &crate::udp::STUN_MAGIC.to_be_bytes());
        assert_eq!(&payload[8..20], &[0xAA; 12], "the transaction id echoed");
        assert_eq!(payload[25], 0x02, "the XOR-MAPPED family is v6");
    }

    /// A v4 probe's answer is a whole packet the same way — `fakeStunPacket:`
    /// never pushed the bare payload onto the wire.
    #[test]
    fn a_v4_probe_answer_leaves_as_a_whole_packet() {
        let mut e = entry();
        e.gates_mut().stun_response = Some(Ipv4Addr::new(198, 51, 100, 7));

        assert!(e.claim(&from_client(
            "203.0.113.9".parse().expect("an address"),
            3478,
            &stun_probe()
        )));
        let replies = e.take_replies();
        assert_eq!(replies.len(), 1);
        let d = udp_packet::parse(&replies[0]).expect("a whole v4 packet");
        assert_eq!(d.sport, 3478);
        assert_eq!(d.dport, 40000);
        assert_eq!(
            u16::from_be_bytes([d.payload[0], d.payload[1]]),
            0x0101,
            "a binding success response"
        );
    }

    /// A v6 literal destination opens the backend channel with the v6 address
    /// type (`atyp` 4) — the SOCKS spelling `dial_udp` takes.
    #[test]
    fn a_v6_literal_flow_dials_with_the_v6_atyp() {
        let mut e = entry();
        let rules = crate::rules::load("FINAL,PROXY").expect("rules");
        let backend = Arc::new(UdpRecorder {
            dials: Mutex::new(Vec::new()),
            payloads: Mutex::new(Vec::new()),
            quic_dials: Mutex::new(Vec::new()),
            atyps: Mutex::new(Vec::new()),
        });
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::clone(&backend) as Arc<dyn crate::backend::Backend>),
        );

        assert!(e.claim(&from_client6(
            "2606:4700:4700::1111".parse().expect("an address"),
            443,
            b"x"
        )));
        assert_eq!(
            backend.dials.lock().expect("dials").as_slice(),
            &["2606:4700:4700::1111:443"],
            "the channel was opened for the v6 destination"
        );
        assert_eq!(
            backend.atyps.lock().expect("atyps").as_slice(),
            &[4],
            "a v6 literal dials with the v6 address type"
        );
    }

    /// `UDPSocketRelayEnabled` unset — the `handlePacket:` arm that never
    /// consults. A REJECT rule for the destination is never read: the
    /// datagram rides the direct relay, no ICMP is written, no key is
    /// remembered.
    #[test]
    fn relay_disabled_never_consults_the_rules() {
        let mut e = Entry::new(FakeIp::default_range().expect("default"), 53, None);
        e.set_max_clients(64);
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,REJECT\nFINAL,DIRECT").expect("rules");
        let backend = Arc::new(UdpRecorder {
            dials: Mutex::new(Vec::new()),
            payloads: Mutex::new(Vec::new()),
            quic_dials: Mutex::new(Vec::new()),
            atyps: Mutex::new(Vec::new()),
        });
        e.set_rules(
            Some(Arc::new(rules)),
            Some(Arc::clone(&backend) as Arc<dyn crate::backend::Backend>),
        );

        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"x"
        )));
        assert_eq!(e.flows(), 1, "the direct relay took the datagram");
        assert_eq!(
            backend.dials.lock().expect("dials").len(),
            0,
            "no backend channel was dialled"
        );
        assert_eq!(e.take_replies().len(), 0, "no refusal was written");
        // And nothing was cached — a repeat datagram does not even meet the
        // cache the consult path would have written.
        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"y"
        )));
        assert!(
            !e.refusals().iter().any(|r| r.contains("refused before")),
            "the reject cache was never populated: {:?}",
            e.refusals()
        );
    }

    /// Same arm, other side: with relay enabled the very same packet meets
    /// the consult and is refused — the toggle is the whole difference.
    #[test]
    fn relay_enabled_consults_the_rules() {
        let mut e = entry();
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,REJECT\nFINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"x"
        )));
        assert_eq!(e.flows(), 0);
        assert_eq!(e.take_replies().len(), 1, "the consult refused it");
        assert!(
            e.refusals().iter().any(|r| r.contains("rule reject")),
            "got: {:?}",
            e.refusals()
        );
    }

    /// A key the consult refused and cached still sends when the relay
    /// toggle is off — `sendPacket:` never looks at `rejectCache`.
    #[test]
    fn relay_disabled_ignores_a_cached_reject() {
        let mut e = entry();
        e.set_max_clients(64);
        let rules = crate::rules::load("IP-CIDR,9.9.9.9/32,REJECT\nFINAL,DIRECT").expect("rules");
        e.set_rules(Some(Arc::new(rules)), None);

        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"x"
        )));
        assert_eq!(e.flows(), 0);
        // The toggle flips the way `reload` flips it — the cached key is
        // still there, but the off path does not read it.
        e.gates_mut().udp_relay = false;
        assert!(e.claim(&from_client(
            "9.9.9.9".parse().expect("an address"),
            443,
            b"y"
        )));
        assert_eq!(e.flows(), 1, "the direct relay took it anyway");
    }

    /// `UDPSocketMaxClients` unset reads 0, and `count > 0` runs the clean:
    /// the fresh socket is closed right after its payload went out — the
    /// async-after-write order `sendPacket:` leaves.
    #[test]
    fn an_unset_cap_reaps_the_fresh_socket_after_its_write() {
        let echo = UdpSocket::bind("127.0.0.1:0").expect("bind");
        crate::poller::udp_no_connreset(&echo);
        echo.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .expect("timeout");
        let at = echo.local_addr().expect("addr");
        let mut e = Entry::new(FakeIp::default_range().expect("default"), 53, None);

        let dst: Ipv4Addr = at.ip().to_string().parse().expect("v4");
        assert!(e.claim(&from_client(dst, at.port(), b"x")));
        // The payload did go out — the clean is what comes after.
        let mut buf = [0u8; 64];
        let (n, _) = echo.recv_from(&mut buf).expect("the payload arrived");
        assert_eq!(&buf[..n], b"x");
        assert_eq!(
            e.flows(),
            0,
            "and the socket it wrote through is already gone"
        );
    }
}
