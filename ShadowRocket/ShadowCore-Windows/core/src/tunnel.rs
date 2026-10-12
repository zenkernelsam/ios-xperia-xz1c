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
//!
//! `pretend_tcp` (the binary's `tcp_listen_on_netif` + `netif_set_pretend_tcp`
//! accept of every port) is expressed as a link-layer SYN hold: a pure SYN to
//! a port with no free listener is parked one poll while the stack binds a
//! listener pair for it, so the client sees a normal handshake instead of a
//! RST. Spare listeners stand in for lwIP's cloned-PCB backlog: a burst of
//! same-port connections in one ingress batch is accepted up to the spare
//! count, and the rest ride the hold path one poll later.

use crate::backend::Backend;
use crate::buf::Buf;
use crate::dns_tunnel::{Pool, Resolver, Upstreams};
use crate::fakeip::{Derived, FakeIp};
use crate::io_util::Stream;
use crate::net::Net;
use crate::poller::{self, PollFd};
use crate::rules;
use crate::stream::Stream as StreamFsm;
use crate::tun::TunDevice;
use crate::udp;
use crate::udp_entry::{Entry, SharedEntry};
use smoltcp::iface::SocketHandle;
use smoltcp::socket::tcp;
use smoltcp::wire::IpAddress;
use std::io::{self, Read};
use std::net::Ipv4Addr;
use std::sync::Arc;
use std::time::{Duration, Instant};

/// Bytes moved per poll, per direction.
const CHUNK: usize = 16 * 1024;

/// How many "why this flow could not be opened" reasons are kept, so the list cannot grow
/// without bound.
const MAX_REFUSALS: usize = 16;

/// One relayed flow: a terminated client connection on one side, the backend
/// stream on the other.
struct Flow {
    handle: SocketHandle,
    /// The F5 state machine: bitmask flags, write tags, ACK policy.
    fsm: StreamFsm,
    /// The far side, set non-blocking.
    remote: Box<dyn Stream>,
    /// The backend carrying `remote` — `lastResult.server` for
    /// `sameWithResult:` comparisons on pipeline re-consults.
    carrier: Arc<dyn Backend>,
    /// The consult's destination context, kept for pipeline re-consults.
    dst: IpAddress,
    port: u16,
    pool_domain: Option<String>,
    /// Read from the client into a pool block, so whatever encrypts next sees
    /// pooled memory rather than a local buffer.
    rx: Buf,
    /// Set when `rx` holds data the stream refused because it was busy. The
    /// block is offered again before anything newer is drained, or bytes would
    /// be lost.
    rx_holds: bool,
    /// `pendingData` the sniffer held: bytes accepted from the client before
    /// the consult resolved. Written to the far side before the socket is
    /// read again, or the peer would see the newer bytes ahead of them.
    held: Vec<u8>,
    /// Bytes destined for the client that its socket would not take yet.
    to_client: Vec<u8>,
    to_client_off: usize,
    remote_eof: bool,
    client_eof: bool,
    /// The far side's end marker left us. Kept separate from `client_eof`
    /// because `shutdown_write` may have to retry while a queued eof record
    /// or close_notify drains, and the FIN must not pass those bytes.
    fin_sent: bool,
    /// Flag `0x4000` mid-flow: a pipeline consult's silent reject swallows
    /// every later client byte.
    swallow: bool,
    /// `flags & 0x800000` — armed post-consult on HTTP flows; tracks
    /// head/body boundaries and decides consult-vs-forward per chunk.
    pipe: Option<crate::tcp_sniff::HttpPipe>,
    /// `lastResult`'s `(server, group)` — the pair `closeRemoteSocket:
    /// withError:` wraps into a `PolicyFeedback`: connect success resets
    /// the node's streak, an errored disconnect feeds `fallback` and a
    /// non-absorbed one rotates the producing fallback group's tester.
    /// `None` consults the running node's own feedback object.
    feedback: Option<(Option<crate::backend::Server>, Option<String>)>,
    /// `backendHasFailed` — this flow's backend already logged a miss
    /// (dial/read/write error fed `fallback`); the code-7 arm reads it
    /// between `supportsMux` and `handshaked`.
    failed: bool,
    /// Which `DLWNetworkUsage` bucket this flow's bytes count toward —
    /// `isVpn` split the same way: the direct backend's pointer.
    direct_carried: bool,
    done: bool,
}

/// Which head sniffer still owns a pending flow's first bytes.
enum PendingSniff {
    /// The llhttp head pass is running (or mid-head waiting for more).
    Http(crate::tcp_sniff::HttpSniffer),
    /// The head pass failed; the ClientHello sniffer holds the stream
    /// (`flags & 0x800000` with a stored `tlsSniffer`).
    Tls(crate::tcp_sniff::TlsSniffer),
    /// Neither applies — matched, or declared opaque.
    Done,
}

/// What the head sniff produced for the consult — the `a3` state of
/// `matchRequestWithState:` made a value.
enum Sniffed {
    /// The llhttp head completed (`flags & 4` → the asyncMatch arm):
    /// the url-tier consult sees the resolved host, url and UA.
    Http(crate::tcp_sniff::HttpResolve),
    /// ClientHello SNI extracted — `matchRequestWithState:2` consults
    /// the domain rules with `domain` set to the name.
    Sni(String),
    /// Nothing identified the flow — the timer's `matchRequestWithState:1`,
    /// a TLS failure's `:0`, or a stream that never produced bytes.
    Nothing,
}

/// The consult's failure, split the way `rejectWithResult:` needs it:
/// a reject decision keeps its packed value and name (the reject-data
/// table reads both); anything else is a static reason string.
enum Refusal {
    /// `isReject` — the settled decision rides so `rejectDataWithResult:`
    /// can pick the typed payload.
    Reject(Box<rules::Decision>),
    /// `isRedirect` on the HTTP consult — `redirect:` writes the canned
    /// 302/307 answer naming the rewritten url. Carries that url.
    Redirect(String),
    /// Every non-rule refusal — pool rejects, dial failures, tailscale.
    Reason(&'static str),
}

/// `rewriteRequestWithUrl:`'s byte-level spec — (host-when-changed,
/// path tail) — applied to the pending head by
/// `tcp_sniff::rewrite_head` before it forwards.
type RewriteSpec = (Option<Vec<u8>>, Option<Vec<u8>>);

/// `PolicyFeedback`'s payload — the consult's bound server (when any)
/// and the group `serverWithName:group:` chased through.
type FlowFeedback = Option<(Option<crate::backend::Server>, Option<String>)>;

/// What `resolve_target`/`settle_decision` produced — the dial target,
/// its carrier, the head rewrite to apply, and for HTTP flows the
/// post-consult endpoint the pipeline tracker snapshots into
/// `updateRequestInfo`'s `lastHost`/`lastPort`/`lastUrl`.
struct ResolveOut {
    /// `"host:port"` — `carrier.dial`'s argument.
    target: String,
    /// The backend the decision bound — `lastResult.server`'s identity
    /// side of `sameWithResult:`.
    carrier: Arc<dyn Backend>,
    /// The pending head's byte rewrite, when the url arm rewrote it.
    rewrite: Option<RewriteSpec>,
    /// `(host, port, stream.url)` — the endpoint after any
    /// `rewriteRequestWithUrl:` re-point. `None` for non-HTTP consults.
    endpoint: Option<(String, u16, String)>,
    /// `lastResult.regex.url` — set iff the consult hit a url rule.
    rule_url: Option<String>,
    /// `isFinalRule` of the consult's own (outermost) result — the
    /// `sub_100182BC8` reuse arm asks the new result for it.
    final_rule: bool,
    /// `isIpRule` of the consult's own result — stored on the pipe as the
    /// `lastResult.isIpRule` the next re-consult reuses against.
    ip_rule: bool,
    /// `result.regex.url` — the request url, stored iff the consult's
    /// result was produced by a url rule (its `regex` is set).
    match_url: Option<String>,
    /// The `(server, group)` the consult's `lastResult` carries into
    /// `PolicyFeedback` on connect/disconnect events.
    feedback: FlowFeedback,
}

/// `parseHTTPProxyRequestWithData:`'s dispatch — which arm a finished
/// head on the intercept address takes.
enum ProxyArm {
    /// The arm answered (usage page / swallowed) or refused inline.
    Done,
    /// CONNECT — `parseHTTPConnectRequest` consults and dials.
    Connect,
    /// Absolute-form with a host — `appendPendingData` +
    /// `asyncMatchRuleWithBlock:`, the ordinary consult.
    Consult,
}

/// The terminal state a refused consult leaves a pending flow in —
/// `rejectWithResult:`'s two outcomes once no remote ever dialed.
enum PendingEnd {
    /// Flag `0x4000`: keep the connection open and silently ack every
    /// byte the client sends, forever — REJECT-DROP's black hole.
    Swallow,
    /// `rejectDataWithResult:` produced bytes — write them out and then
    /// close (the response's own `Connection: close`).
    Respond { data: Vec<u8>, off: usize },
}

/// A flow whose consult waits on first-payload sniffing — the binary's
/// `pendingData` + match-timer model. The client connection is accepted
/// and its bytes accumulate in `pending` while the head sniff decides;
/// the match timer's delay (`asc_10055FDBE[matchType]`) bounds the wait.
struct PendingFlow {
    handle: SocketHandle,
    /// The original destination the client asked for.
    dst: IpAddress,
    port: u16,
    /// `resumeTimer`'s arm — the `matchType` delay applied at accept and
    /// re-armed on every all-consumed parse (`scheduleMatchForStream:`).
    delay: Duration,
    /// The armed deadline. A fire while `mid_parse` holds is a no-op —
    /// the binary's `tcpMatchTimerDidFire` skips the flag-0x10000000
    /// state without re-arming — so `None` until data arrives again.
    deadline: Option<Instant>,
    /// `flags & 0x10000000` — the last parse consumed everything and the
    /// head is still incomplete.
    mid_parse: bool,
    sniff: PendingSniff,
    /// Every client byte received, in order — `pendingData`.
    pending: Vec<u8>,
    /// The client already half-closed.
    client_eof: bool,
    /// The pool name standing behind a fake-IP destination (`domainOfAddress:`),
    /// already computed at accept — `startWithDomain:`'s name.
    pool_domain: Option<String>,
    /// `flags & 0x400` — the destination was the runtime proxy-intercept
    /// address (pool base+3), so head-complete runs
    /// `parseHTTPProxyRequestWithData:` instead of the url consult.
    proxy: bool,
    /// A resolved consult that refused — swallow or respond-then-close.
    end: Option<PendingEnd>,
}

/// A pipeline head that completed on a live cycle — parked mid-`service`
/// because the consult it triggers (`asyncMatchRuleWithBlock:`) needs
/// the rules/dial halves of `self`, which the destructured flow pass
/// cannot borrow.
struct PipeWork {
    handle: SocketHandle,
    /// The completed head's resolve — the consult inputs.
    meta: crate::tcp_sniff::HttpResolve,
    /// Bytes through the head end — `replaceRequestWithHost:path:hop:`'s
    /// transform surface.
    head: Vec<u8>,
    /// The chunk's tail — body prefix or the next head's start.
    rest: Vec<u8>,
}

/// `DLWNetworkStats` + `DLWNetworkUsage` — the counters the
/// `sendNetworkUsage` page (`GET /` on the intercept address) serializes.
/// Byte/req counters land in `p_*` first — the binary's pending counters —
/// and `flush` folds them into the running totals while `*_per` takes the
/// pending-over-active-seconds rate, exactly `flushPendingCounters`'s
/// `pend / (now - active)` shape. `wifi`/`cellular` stay zero: the iface
/// monitor feeding them has no Windows analogue.
#[derive(Clone)]
struct Usage {
    reject_reqs: u64,
    direct_reqs: u64,
    proxy_reqs: u64,
    direct_in: u64,
    direct_out: u64,
    proxy_in: u64,
    proxy_out: u64,
    direct_in_per: u64,
    direct_out_per: u64,
    proxy_in_per: u64,
    proxy_out_per: u64,
    p_direct_in: u64,
    p_direct_out: u64,
    p_proxy_in: u64,
    p_proxy_out: u64,
    /// `*Active` — the last flush that saw pending bytes, seconds since
    /// `start`.
    a_direct_in: f64,
    a_direct_out: f64,
    a_proxy_in: f64,
    a_proxy_out: f64,
    successes: u64,
    failures: u64,
    /// `startTime` — CFAbsoluteTime (seconds since 2001-01-01 UTC).
    start: f64,
    /// When the numbers were last folded, relative to the same clock.
    clock_start: Instant,
}

impl Usage {
    fn new() -> Usage {
        // CFAbsoluteTime epoch is 978307200 unix seconds after 1970.
        let now = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_secs_f64())
            .unwrap_or(0.0);
        Usage {
            reject_reqs: 0,
            direct_reqs: 0,
            proxy_reqs: 0,
            direct_in: 0,
            direct_out: 0,
            proxy_in: 0,
            proxy_out: 0,
            direct_in_per: 0,
            direct_out_per: 0,
            proxy_in_per: 0,
            proxy_out_per: 0,
            p_direct_in: 0,
            p_direct_out: 0,
            p_proxy_in: 0,
            p_proxy_out: 0,
            a_direct_in: 0.0,
            a_direct_out: 0.0,
            a_proxy_in: 0.0,
            a_proxy_out: 0.0,
            successes: 0,
            failures: 0,
            start: now - 978_307_200.0,
            clock_start: Instant::now(),
        }
    }

    /// `reject`/`direct`/`proxy` — one counted consult outcome.
    fn req(&mut self, direct: bool) {
        if direct {
            self.direct_reqs += 1;
        } else {
            self.proxy_reqs += 1;
        }
    }

    fn reject(&mut self) {
        self.reject_reqs += 1;
    }

    /// Remote→client bytes on a settled flow — `*InBytes:`.
    fn bytes_in(&mut self, direct: bool, n: usize) {
        if direct {
            self.p_direct_in += n as u64;
        } else {
            self.p_proxy_in += n as u64;
        }
    }

    /// Client→remote bytes on a settled flow — `*OutBytes:`.
    fn bytes_out(&mut self, direct: bool, n: usize) {
        if direct {
            self.p_direct_out += n as u64;
        } else {
            self.p_proxy_out += n as u64;
        }
    }

    /// `flushPendingCounters` — pending folds into the totals and each
    /// bucket that moved takes `pend / (now - lastActive)` as its rate.
    fn flush(&mut self) {
        let now = self.clock_start.elapsed().as_secs_f64();
        let buckets = [
            (
                &mut self.p_direct_in,
                &mut self.direct_in,
                &mut self.direct_in_per,
                &mut self.a_direct_in,
            ),
            (
                &mut self.p_direct_out,
                &mut self.direct_out,
                &mut self.direct_out_per,
                &mut self.a_direct_out,
            ),
            (
                &mut self.p_proxy_in,
                &mut self.proxy_in,
                &mut self.proxy_in_per,
                &mut self.a_proxy_in,
            ),
            (
                &mut self.p_proxy_out,
                &mut self.proxy_out,
                &mut self.proxy_out_per,
                &mut self.a_proxy_out,
            ),
        ];
        for (pend, total, per, active) in buckets {
            let p = std::mem::take(pend);
            if p >= 1 {
                let dt = now - *active;
                if dt > 0.0 {
                    *per = (p as f64 / dt) as u64;
                }
                *active = now;
                *total += p;
            }
        }
    }

    /// `stats.dictionary:0` through `NSJSONSerialization` — the fifteen
    /// counters plus startTime/inPerBytes/outPerBytes/successes/failures.
    fn json(&mut self) -> String {
        self.flush();
        format!(
            "{{\"rejectReqs\":{},\"directReqs\":{},\"directInBytes\":{},\"directOutBytes\":{},\
             \"directInPerBytes\":{},\"directOutPerBytes\":{},\"proxyReqs\":{},\
             \"proxyInBytes\":{},\"proxyOutBytes\":{},\"proxyInPerBytes\":{},\
             \"proxyOutPerBytes\":{},\"wifiInBytes\":0,\"wifiOutBytes\":0,\
             \"cellularInBytes\":0,\"cellularOutBytes\":0,\"startTime\":{},\
             \"inPerBytes\":{},\"outPerBytes\":{},\"successes\":{},\"failures\":{}}}",
            self.reject_reqs,
            self.direct_reqs,
            self.direct_in,
            self.direct_out,
            self.direct_in_per,
            self.direct_out_per,
            self.proxy_reqs,
            self.proxy_in,
            self.proxy_out,
            self.proxy_in_per,
            self.proxy_out_per,
            self.start,
            self.direct_in_per + self.proxy_in_per,
            self.direct_out_per + self.proxy_out_per,
            self.successes,
            self.failures,
        )
    }
}

pub struct Tunnel<D: TunDevice> {
    net: Net<D>,
    backend: Arc<dyn Backend>,
    listen_port: u16,
    /// Sockets already handed to `adopt` — Established persists until the
    /// flow ends, so the accept scan needs this guard.
    adopted: std::collections::HashSet<SocketHandle>,
    flows: Vec<Flow>,
    /// Accepted connections whose consult is still pending — the head
    /// sniff holds their first bytes (`pendingData`) until the match
    /// resolves or the match-timer's delay expires.
    pending: Vec<PendingFlow>,
    /// Pipeline heads whose consult parked during `service` — the
    /// consult needs `&self.rules`/`self.direct`/dial, which the
    /// destructured flow loop cannot take, so they drain after it.
    consults: Vec<PipeWork>,
    accepted: usize,
    finished: usize,
    /// The UDP side, when one is configured.
    ///
    /// Installed only when an upstream resolver is known, because fake-IP mode without one
    /// answers every name with an address it cannot then reach - which turns a working
    /// device into one that resolves nothing, worse than not touching UDP at all.
    udp: Option<std::sync::Arc<std::sync::Mutex<Entry>>>,
    /// The rule set every flow is matched against (`DLWRuleManager`'s composed
    /// decision), and the backend a `DIRECT` answer is carried on.
    rules: Option<std::sync::Arc<rules::Rules>>,
    direct: Option<Arc<dyn Backend>>,
    /// `DLWServerManager` — resolves a vpn decision's bound server to the
    /// backend that carries it (`serverWithName:` + `backendWithServer:`).
    dispatch: Option<std::sync::Arc<crate::backend::Dispatch>>,
    /// Why the last few flows could not be opened.
    ///
    /// A reset tells the client as much as the engine tells it, but it tells a *caller*
    /// nothing: an address with no name behind it and a far side that refused the
    /// connection look identical from outside. The UDP side keeps its reasons for the same
    /// purpose.
    refusals: Vec<String>,
    /// `DLWNetworkUsage`'s counters — what the `GET /` page on the
    /// intercept address reports.
    usage: Usage,
    /// `TcpMaxReadLength.v2` — the app-group per-read cap the binary hands
    /// `readDataWithTimeout:…maxLength:`; 0 means unbounded (its default).
    max_read: usize,
    #[cfg(windows)]
    device_wait: poller::DeviceWait,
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
        // `setupNetIf` — the binary's tunif runs `pretend_tcp` with a
        // v4 and a v6 listener accepting EVERY destination port, so the
        // stack holds SYNs to unbound ports and binds them on demand.
        // `listen_port` is bound eagerly so first contact needs no
        // hold-and-rebind round.
        net.set_accept_all_tcp(true);
        let _listener = net.listen(listen_port);
        Tunnel {
            net,
            backend,
            listen_port,
            adopted: std::collections::HashSet::new(),
            flows: Vec::new(),
            pending: Vec::new(),
            consults: Vec::new(),
            accepted: 0,
            finished: 0,
            udp: None,
            rules: None,
            direct: None,
            dispatch: None,
            refusals: Vec::new(),
            usage: Usage::new(),
            max_read: 0,
            #[cfg(windows)]
            device_wait: poller::DeviceWait::default(),
        }
    }

    /// `-[DLWTcpTunnel maxReadLength]` — the `TcpMaxReadLength.v2` integer;
    /// a set value caps how many bytes one backend-socket read may collect.
    pub fn set_max_read_length(&mut self, v: u64) {
        self.max_read = v as usize;
    }

    /// Let UDP be intercepted, with `upstream` as the resolver that turns a name back into
    /// an address.
    ///
    /// Without this the tunnel does not touch UDP at all, which is the behaviour every
    /// other test here was written against: a datagram goes to the stack the way it always
    /// did.
    pub fn intercept_udp(
        &mut self,
        upstream: std::net::SocketAddr,
        dns_port: u16,
        gates: udp::Gates,
        pool: Option<crate::udp_entry::SharedPool>,
        control_key: Option<[u8; 32]>,
    ) {
        let mut upstreams = Upstreams::new();
        upstreams.push(Pool::System, crate::dns_server::DnsServer::udp(upstream));
        // The engine's own default range, unless the caller is sharing one —
        // `DLWDNSContext sharedInstance` is a process-global, so a process
        // running the local proxy alongside the tunnel looks fake addresses
        // up in the pool the DNS hijack actually wrote.
        let mut entry = match pool {
            Some(shared) => {
                Entry::with_shared_pool(shared, dns_port, Some(Resolver::new(upstreams)))
            }
            None => Entry::new(
                FakeIp::default_range().expect("the default fake-IP range parses"),
                dns_port,
                Some(Resolver::new(upstreams)),
            ),
        };
        *entry.gates_mut() = gates;
        // `initWithProvider:` installs the dispatcher unconditionally — the key
        // always exists on that side because the app-group store generates one.
        if let Some(key) = control_key {
            entry.set_control(key);
        }
        if let Some(dispatch) = &self.dispatch {
            entry.set_dispatch(std::sync::Arc::clone(dispatch));
        }
        // The UDP path answers to the same rules and the same backend as TCP:
        // a DIRECT datagram is relayed by the entry itself, anything else
        // rides the backend's datagram channel.
        entry.set_rules(self.rules.clone(), Some(Arc::clone(&self.backend)));
        let shared = std::sync::Arc::new(std::sync::Mutex::new(entry));
        self.net
            .set_claim(Box::new(SharedEntry(std::sync::Arc::clone(&shared))));
        self.udp = Some(shared);
    }

    /// Give every accepted flow a rule set to match against, and a direct
    /// backend for the decisions that say DIRECT.
    pub fn set_rules(&mut self, rules: std::sync::Arc<rules::Rules>) {
        if self.direct.is_none() {
            self.direct = crate::backend::direct::new(&crate::backend::Server::default())
                .ok()
                .map(Arc::from);
        }
        if let Some(udp) = &self.udp {
            if let Ok(mut entry) = udp.lock() {
                entry.set_rules(
                    Some(std::sync::Arc::clone(&rules)),
                    Some(Arc::clone(&self.backend)),
                );
            }
        }
        self.rules = Some(rules);
    }

    /// Which backend a `DIRECT` decision is carried on. The default is the
    /// built-in direct backend; tests inject their own so the routing itself
    /// is what is being observed.
    pub fn set_direct_backend(&mut self, backend: Arc<dyn Backend>) {
        self.direct = Some(backend);
    }

    /// The server dispatch — `maybeVpnWithHost:` binds the policy's server
    /// into the decision and the flow rides that node's backend. Also pushed
    /// into the UDP entry when one is live.
    pub fn set_dispatch(&mut self, dispatch: std::sync::Arc<crate::backend::Dispatch>) {
        if let Some(udp) = &self.udp {
            if let Ok(mut entry) = udp.lock() {
                entry.set_dispatch(std::sync::Arc::clone(&dispatch));
            }
        }
        self.dispatch = Some(dispatch);
    }

    /// The UDP side, once it is installed.
    pub fn udp(&self) -> Option<&std::sync::Arc<std::sync::Mutex<Entry>>> {
        self.udp.as_ref()
    }

    /// Why the last few flows could not be opened.
    pub fn refusals(&self) -> &[String] {
        &self.refusals
    }

    fn refuse(&mut self, reason: String) {
        if self.refusals.len() >= MAX_REFUSALS {
            self.refusals.remove(0);
        }
        self.refusals.push(reason);
    }

    /// The outbound target for a destination, with a fake address turned back into the name
    /// it stands for.
    ///
    /// `DLWTcpTunnel acceptTcp:error:` is the contract. A connection to a pool member is
    /// `domainOfAddress:` on the way in: a recorded name starts the stream with that name
    /// while the IP stays the flow's destination; an address with no name behind it is the
    /// "invalid dummy ip" case and the pcb is closed - which is what refusing to dial is
    /// here. That lookup is the only thing that makes a connection to `198.18.x.y` mean
    /// anything at all: the exit node resolves the name, and the answer stays consistent
    /// with what the client was told.
    ///
    /// Two pool addresses are decided before the lookup. TCP to the black hole is
    /// `rejectTCPPacket4:` at the demux - refused outright. TCP to the gateway
    /// address is `acceptTcp:`'s `0x400` compare on plain v4 only: it becomes
    /// the proxy-intercept stream (`is_intercept` wins before this lookup), so
    /// this arm only sees a v4-mapped v6 tail - refused, as is the pool member
    /// with no name behind it. The DNS address is a UDP-only hijack - TCP to it
    /// is just another unnamed pool member and dies in the same lookup.
    /// The outbound decision for a destination: the target to dial and which
    /// backend carries it.
    ///
    /// `DLWTcpTunnel acceptTcp:error:` is the contract. A connection to a pool member is
    /// `domainOfAddress:` on the way in: a recorded name starts the stream with that name
    /// while the IP stays the flow's destination; an address with no name behind it is the
    /// "invalid dummy ip" case and the pcb is closed - which is what refusing to dial is
    /// here. That lookup is the only thing that makes a connection to `198.18.x.y` mean
    /// anything at all: the exit node resolves the name, and the answer stays consistent
    /// with what the client was told.
    ///
    /// Two pool addresses are decided before the lookup. TCP to the black hole is
    /// `rejectTCPPacket4:` at the demux - refused outright. TCP to the gateway
    /// address is `acceptTcp:`'s `0x400` compare on plain v4 only: it becomes
    /// the proxy-intercept stream (`is_intercept` wins before this lookup), so
    /// this arm only sees a v4-mapped v6 tail - refused, as is the pool member
    /// with no name behind it. The DNS address is a UDP-only hijack - TCP to it
    /// is just another unnamed pool member and dies in the same lookup.
    ///
    /// What survives the pool check is then matched the way
    /// `routingRuleOfDomain:ip:port:` matches it: the recovered name is the
    /// domain argument and the destination the IP argument, and the answer
    /// picks the backend - DIRECT on the direct backend, a reject refused
    /// here, anything else on the configured one.
    /// `domainOfAddress:` — the pool lookup the engine runs at accept
    /// time. A fake-IP pool member yields the name it stands for; the
    /// gateway and black-hole addresses and a member that was never
    /// handed out are the refusals the demux sends.
    fn pool_lookup(&self, dst: Ipv4Addr) -> Result<Option<String>, &'static str> {
        match self.udp.as_ref().and_then(|s| s.lock().ok()) {
            None => Ok(None),
            Some(entry) => {
                let pool = entry.pool();
                match pool.derived(dst) {
                    // Plain-v4 base+3 is intercepted before this lookup;
                    // reaching here means a v4-mapped v6 tail — the binary
                    // skips its intercept check there and the member dies
                    // in `domainOfAddress` like any other nameless slot.
                    Some(Derived::Gateway) => Err("the gateway address is not a host"),
                    Some(Derived::BlackHole) => Err("the destination is the black-hole address"),
                    _ => {
                        if !pool.contains(dst) {
                            Ok(None)
                        } else {
                            match pool.domain_of(dst) {
                                // In the range but never handed out: not a name,
                                // and not an address worth reaching either. The
                                // UDP path refuses this case the same way.
                                None => Err("a fake address that stands for nothing"),
                                Some(name) => Ok(Some(name.to_string())),
                            }
                        }
                    }
                }
            }
        }
    }

    /// `matchRequestWithState:` — the deferred consult. `sniffed` is what
    /// the head pass produced: an HTTP head consults
    /// `ruleOfUrl:userAgent:host:port:` on `finalHost` (the binary's
    /// asyncMatchRuleWithBlock arm), a ClientHello SNI sets `domain` and
    /// reaches `routingRuleOfDomain:ip:port:` through `matchIpDestination`
    /// (state 2), and a timer-fire/failure consults on the destination
    /// alone (states 0/1 — `matchDomainRequest` for a name behind the
    /// pool address, `matchIpDestination` for a literal).
    fn resolve_target(
        &self,
        dst: IpAddress,
        pool_domain: Option<String>,
        port: u16,
        sniffed: &Sniffed,
    ) -> Result<ResolveOut, Refusal> {
        let dst_s = dst.to_string();
        // A v6 literal's dial form is bracketed so the port can't be
        // read as part of the address; the pool only names v4 members.
        let dst_dial = match dst {
            IpAddress::Ipv6(v6) => format!("[{v6}]"),
            _ => dst_s.clone(),
        };
        let pool_named = pool_domain.is_some();
        // The sniffed result fixes the dial host/port and the rule-surface
        // inputs first; the consult itself happens only under rules.
        let (mut dial_host, mut dial_port, vpn_host, meta_domain, meta_ip) = match sniffed {
            Sniffed::Http(r) => {
                // `finalHost`: `host` wins when a head produced one (the
                // `isAliasName` arm); the pool name stands otherwise.
                let host = r
                    .host
                    .clone()
                    .or(pool_domain.clone())
                    .unwrap_or_else(|| dst_dial.clone());
                (
                    host.clone(),
                    r.port,
                    host.clone(),
                    Some(host),
                    if pool_named {
                        None
                    } else {
                        Some(dst_s.clone())
                    },
                )
            }
            Sniffed::Sni(sni) => (
                sni.clone(),
                port,
                sni.clone(),
                Some(sni.clone()),
                if pool_named {
                    None
                } else {
                    Some(dst_s.clone())
                },
            ),
            Sniffed::Nothing => {
                let host = pool_domain.clone().unwrap_or_else(|| dst_dial.clone());
                (
                    host,
                    port,
                    pool_domain.clone().unwrap_or_else(|| dst_s.clone()),
                    pool_domain.clone(),
                    if pool_named {
                        None
                    } else {
                        Some(dst_s.clone())
                    },
                )
            }
        };
        let Some(rules) = &self.rules else {
            // No rules — every consult is the backend itself; the pipe
            // still arms so the stream's boundary state stays faithful.
            return Ok(ResolveOut {
                target: format!("{dial_host}:{dial_port}"),
                carrier: Arc::clone(&self.backend),
                rewrite: None,
                endpoint: match sniffed {
                    Sniffed::Http(r) => Some((dial_host, dial_port, r.url.clone())),
                    _ => None,
                },
                rule_url: None,
                // No rules — every consult answers the backend, the
                // FINAL-equivalent shape an empty manager produces.
                final_rule: true,
                ip_rule: false,
                match_url: None,
                feedback: self
                    .dispatch
                    .as_ref()
                    .map(|dp| (Some(dp.current_server().clone()), None)),
            });
        };
        let mut d = match sniffed {
            // `ruleOfUrl:userAgent:host:port:` — the head's url-tier consult.
            Sniffed::Http(r) => rules.rule_of_url_user_agent_host_port(
                &r.url,
                r.ua.as_deref().unwrap_or(""),
                &dial_host,
                dial_port,
            ),
            // `matchIpDestination`/`matchDomainRequest` — the SNI arm.
            Sniffed::Sni(_) => rules.routing_rule_of_domain_ip_port(
                meta_domain.as_deref(),
                meta_ip.as_deref(),
                port,
            ),
            Sniffed::Nothing => rules.routing_rule_of_domain_ip_port(
                meta_domain.as_deref(),
                meta_ip.as_deref(),
                port,
            ),
        };
        // The callback receives the consult's own result object — for a
        // HEADER chain that is the wrapper, so `isFinalRule`/`isIpRule`/
        // `regex.url` are read before the rewrite arm unwraps `d` into
        // its inner.
        let (final_rule, ip_rule) = (d.is_final_rule(), d.is_ip_rule());
        // `result.regex` — set on any url-rule answer; the stored
        // `regex.url` is the request url it matched.
        let match_url = match &sniffed {
            Sniffed::Http(r) if d.is_url_rule() => Some(r.url.clone()),
            _ => None,
        };
        let mut rewrite = None;
        let mut rule_url = None;
        // `stream.url` post-consult — the rewrite url replaces the head's
        let mut stream_url = match sniffed {
            Sniffed::Http(r) => Some(r.url.clone()),
            _ => None,
        };
        if let Sniffed::Http(r) = sniffed {
            // `isRedirect` — `parseRequestWithData:`'s redirect arm calls
            // `redirect:` with the result's url; the client answers a
            // canned 302/307 rather than any dial.
            if d.is_redirect() {
                return Err(Refusal::Redirect(d.url.take().unwrap_or_default()));
            }
            // The url a rewrite result carries rides the outer decision —
            // for a HEADER answer that is the rewrite half's, while the
            // routing half it wraps still settles the route.
            let mut rewrite_url = d.url.take();
            if d.is_header() {
                if let Some(inner) = d.result.take() {
                    d = *inner;
                }
                if rewrite_url.is_none() {
                    rewrite_url = d.url.take();
                }
            }
            // `rewriteRequestWithUrl:` — the non-redirect url arm. The
            // binary's `isReject` check precedes it, so a reject never
            // rewrites. The url's host re-points the dial (flag 0x8000),
            // the port resets to the url's or 443/80 by `hasPrefix:` —
            // and the pending head itself gets `rewrite_head`.
            if !d.is_reject() {
                if let Some(u) = rewrite_url {
                    let (h, tail, p) = crate::tcp_sniff::rewrite_target(&u, r.host.as_deref());
                    if let Some(h2) = &h {
                        dial_host = h2.clone();
                    }
                    dial_port = p;
                    rewrite = Some((h.map(String::into_bytes), tail.map(String::into_bytes)));
                    rule_url = Some(u.clone());
                    stream_url = Some(u);
                }
            }
        }
        self.settle_decision(
            &mut d,
            meta_domain,
            meta_ip,
            &vpn_host,
            dial_host.clone(),
            dial_port,
            dst,
        )
        .map(|(target, carrier, feedback)| ResolveOut {
            target,
            carrier,
            rewrite,
            endpoint: stream_url.map(|u| (dial_host, dial_port, u)),
            rule_url,
            final_rule,
            ip_rule,
            match_url,
            feedback,
        })
    }

    /// The shared consult tail: `asyncMatchRuleWithResult:`'s logical
    /// layer, `maybeVpnWithHost:`'s settle, then the reject/direct/
    /// dispatch answer picking the carrier.
    #[allow(clippy::too_many_arguments)]
    fn settle_decision(
        &self,
        d: &mut rules::Decision,
        meta_domain: Option<String>,
        meta_ip: Option<String>,
        vpn_host: &str,
        dial_host: String,
        port: u16,
        dst: IpAddress,
    ) -> Result<(String, Arc<dyn Backend>, FlowFeedback), Refusal> {
        if let Some(rules) = &self.rules {
            // `asyncMatchRuleWithResult:` — the logical layer, skipped for
            // routing-mode and url-rule answers. `handleDNSWithMeta:`'s detour
            // resolves `finalHost` through the UDP entry's resolver.
            if !d.is_routing_rule() && !d.is_url_rule() {
                let mut meta = crate::rules::Meta {
                    domain: meta_domain.clone(),
                    host: Some(meta_domain.clone().unwrap_or_else(|| dst.to_string())),
                    dest_ip: meta_ip,
                    port,
                    protocol: Some("TCP".to_string()),
                    ..Default::default()
                };
                rules.match_logical(&mut meta, d, &mut |m| {
                    m.final_host().and_then(|h| {
                        self.udp
                            .as_ref()
                            .and_then(|s| s.lock().ok())
                            .and_then(|mut e| e.resolve_addr(h, 0).ok())
                            .map(|a| a.ip().to_string())
                    })
                });
            }
            // `maybeVpnWithHost:` — with a dispatch wired the policy's name
            // resolves through `serverWithName:` and the bound server rides
            // into the decision; without one the single backend claims
            // PROXY and unnamed vpn names the way it always did.
            match &self.dispatch {
                Some(dispatch) => {
                    let bound = if d.vpn_pending() {
                        dispatch.bound(
                            d.effective().name.as_deref().unwrap_or("PROXY"),
                            Some(vpn_host),
                            rules,
                        )
                    } else {
                        None
                    };
                    rules.settle_server_with_group(d, bound);
                }
                None => {
                    let bound = d
                        .effective()
                        .name
                        .as_deref()
                        .map_or(true, |n| n.eq_ignore_ascii_case("PROXY"));
                    rules.settle(d, bound);
                }
            }
            if d.is_reject() {
                return Err(Refusal::Reject(Box::new(d.clone())));
            }
            if d.is_direct() {
                if let Some(direct) = &self.direct {
                    // `lastResult.isDirect` + a group out-param — the
                    // errored-disconnect arm builds its feedback from the
                    // result alone (no backend object exists).
                    let fb = d.group.clone().map(|g| (None, Some(g)));
                    return Ok((format!("{dial_host}:{port}"), Arc::clone(direct), fb));
                }
            }
            // A tailscale answer binds nothing the proxy backend can carry —
            // `DLWTailscaleSocket` is not implemented, so refuse rather than
            // silently proxy it.
            if d.is_tailscale() {
                return Err(Refusal::Reason("the policy answers TAILSCALE"));
            }
            if let (Some(dispatch), Some(srv)) = (&self.dispatch, &d.server) {
                return match dispatch.backend_for(srv, rules) {
                    Some(backend) => Ok((
                        format!("{dial_host}:{port}"),
                        backend,
                        Some((Some(srv.clone()), d.group.clone())),
                    )),
                    None => Err(Refusal::Reason(
                        "the bound server's backend cannot be built",
                    )),
                };
            }
        }
        // The running backend still owns a `policyFeedback` — its server
        // pair reports the fate of unbound proxy answers the same way.
        let fb = self
            .dispatch
            .as_ref()
            .map(|dp| (Some(dp.current_server().clone()), None));
        Ok((format!("{dial_host}:{port}"), Arc::clone(&self.backend), fb))
    }

    /// `PolicyFeedback success` — a connected socket resets the bound
    /// node's failure streak (`setFails:0`) and `DLWNetworkUsage.success`
    /// bumps `successes` while zeroing `failures`. The `server || group`
    /// gate maps to `fb.is_some()` — a nil feedback (direct backend, no
    /// group) reports nothing.
    fn feed_success(
        rules: &Option<Arc<rules::Rules>>,
        fb: &Option<(Option<crate::backend::Server>, Option<String>)>,
        usage: &mut Usage,
    ) {
        if fb.is_none() {
            return;
        }
        usage.successes += 1;
        usage.failures = 0;
        if let (Some(r), Some((Some(srv), _))) = (rules.as_ref(), fb) {
            r.policy_success(srv);
        }
    }

    /// `PolicyFeedback fallback` — an errored socket consults the bound
    /// node's absorb gate; a sustained failure rotates the producing
    /// fallback group's tester ring (`-[DLWGroupTester _next]`).
    fn feed_fail(
        rules: &Option<Arc<rules::Rules>>,
        fb: &Option<(Option<crate::backend::Server>, Option<String>)>,
    ) {
        if let (Some(r), Some((srv, group))) = (rules.as_ref(), fb) {
            if let rules::FeedbackOutcome::Rotated { group, item } =
                r.policy_fallback(srv.as_ref(), group.as_deref())
            {
                eprintln!("[shadowcore] policy feedback: group {group} rotates to {item}");
            }
        }
    }

    /// `tcpSocketDidDisconnect:`'s code-7 arm — a socket that simply
    /// closed: `supportsMux` → `success`; `backendHasFailed` →
    /// `fallback`; `handshaked` → `success`; a pre-handshake close is
    /// silent. Every `Flow` is post-dial, so `handshaked` always holds
    /// and `failed` carries the backend's miss flag.
    fn feed_eof(
        rules: &Option<Arc<rules::Rules>>,
        fb: &Option<(Option<crate::backend::Server>, Option<String>)>,
        failed: bool,
        usage: &mut Usage,
    ) {
        let Some((srv, group)) = fb else { return };
        if let Some(s) = srv {
            if s.socket_kind(false) == crate::backend::SocketKind::Mux || !failed {
                // `handshaked` — the established-flow arm: `success`
                // bumps `successes` and clears `failures`.
                usage.successes += 1;
                usage.failures = 0;
                if let Some(r) = rules.as_ref() {
                    r.policy_success(s);
                }
                return;
            }
        } else if !failed {
            // `success` on a nil server is a usage bump alone.
            usage.successes += 1;
            usage.failures = 0;
            return;
        }
        let Some(r) = rules.as_ref() else { return };
        if let rules::FeedbackOutcome::Rotated { group, item } =
            r.policy_fallback(srv.as_ref(), group.as_deref())
        {
            eprintln!("[shadowcore] policy feedback: group {group} rotates to {item}");
        }
    }

    /// The stack underneath, for tests.
    pub fn net(&mut self) -> &mut Net<D> {
        &mut self.net
    }

    /// The TUN device's descriptor, so the caller can block on it instead of
    /// polling in a spin. `None` for the in-memory devices tests use.
    #[cfg(unix)]
    pub fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
        self.net.raw_fd()
    }

    /// Everything one turn of the loop should wait on: the device, plus each
    /// flow's far side.
    ///
    /// Waiting on the device alone would leave every flow event to be found by
    /// the timeout, which puts a floor under latency equal to that timeout. The
    /// author's engine keeps one poll set per component, and this is the same
    /// idea: the descriptor is ready exactly when a flow has something to move.
    pub fn poll_set(&self) -> Vec<PollFd> {
        let mut fds = Vec::with_capacity(1 + self.flows.len());
        #[cfg(unix)]
        if let Some(fd) = self.net.raw_fd() {
            fds.push(PollFd::new(fd, poller::POLLIN));
        }
        for flow in &self.flows {
            if let Some(fd) = flow.remote.poll_socket() {
                let mut events = 0;
                if !flow.remote_eof && flow.to_client.is_empty() {
                    events |= poller::POLLIN;
                }
                // Writable is worth waiting for only when we owe the far side
                // bytes; otherwise a nearly always-writable socket spins.
                if flow.rx_holds || flow.fsm.pending_len() > 0 || flow.remote.wants_write() {
                    events |= poller::POLLOUT;
                }
                if events != 0 {
                    fds.push(PollFd::new(fd, events));
                }
            }
        }
        if let Some(udp) = &self.udp {
            if let Ok(mut entry) = udp.lock() {
                entry.poll_set(&mut fds);
            }
        }
        fds
    }

    /// Block until the device or a flow has work, or `max_ms` passes.
    ///
    /// `max_ms` is a bound for the timers, not the mechanism: readiness is what
    /// normally ends the wait. An armed pending consult clamps it further —
    /// the match timer's deadline is a `dispatch_after` the loop owes.
    pub fn wait(&self, max_ms: i32) {
        let bound = self
            .pending
            .iter()
            .filter_map(|p| p.deadline)
            .map(|d| d.saturating_duration_since(Instant::now()).as_millis() as i32)
            .min()
            .map_or(max_ms, |b| max_ms.min(b));
        let mut fds = self.poll_set();
        #[cfg(windows)]
        if let Some(event) = self.net.read_event() {
            let _ = self.device_wait.wait(&mut fds, event, bound.max(0));
            self.udp_on_ready(&fds);
            return;
        }
        let _ = poller::poll(&mut fds, bound.max(0));
        self.udp_on_ready(&fds);
    }

    fn udp_on_ready(&self, fds: &[PollFd]) {
        if let Some(udp) = &self.udp {
            if let Ok(mut entry) = udp.lock() {
                entry.on_ready(fds);
            }
        }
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
        match self.net.find_listener(self.listen_port) {
            Some(h) => self.net.tcp(h).state(),
            None => tcp::State::Closed,
        }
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

        // `acceptTcp:` — every socket that reached Established on ANY
        // port is a new flow; `pretend_tcp` listeners sit on every port
        // that has seen a SYN, plus spares.
        for handle in self.net.established_tcp() {
            if self.adopted.insert(handle) {
                self.adopt(handle);
                worked = true;
            }
        }

        let mut i = 0;
        while i < self.pending.len() {
            let (removed, moved) = self.service_pending(i);
            worked |= moved;
            if !removed {
                i += 1;
            }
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

        // Pipeline re-consults parked during the flow pass — they dial
        // and re-write, which need the whole `self` back.
        for w in std::mem::take(&mut self.consults) {
            worked |= self.service_pipe_consult(w);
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

    /// `parsePipelineRequestWithData:`'s result half — `:result:` and
    /// `:result:pipeline:` in one. `Same` reuses the stored result:
    /// transform the head (the stored rule url's `(host,path)`, or
    /// nil-nil hop clean) and forward on the same socket. `Url` and
    /// `Move` re-consult; `sameWithResult:` (`Arc` identity against the
    /// bound backend) keeps the socket, a moved endpoint or new backend
    /// closes it — `backendCloseSocket` + `discardPendingSocketWrites`
    /// — prepends the hop-cleaned head, and `scriptRequestWithResult:`
    /// re-dials.
    fn service_pipe_consult(&mut self, w: PipeWork) -> bool {
        let Some(i) = self.flows.iter().position(|f| f.handle == w.handle) else {
            return false;
        };
        let host = w
            .meta
            .host
            .clone()
            .unwrap_or_else(|| self.flows[i].dst.to_string());
        let gate = self.flows[i]
            .pipe
            .as_ref()
            .map(|p| p.reuse(&w.meta.url, &host, w.meta.port))
            .unwrap_or(crate::tcp_sniff::PipeReuse::Url);

        // The emit halves, shared by every non-refusal arm: the
        // transformed head ahead of the chunk tail.
        let emit = |spec: Option<RewriteSpec>, head: &[u8], rest: &[u8]| -> Vec<u8> {
            let (h, p) = spec.unwrap_or((None, None));
            let mut v = crate::tcp_sniff::rewrite_head(head, h.as_deref(), p.as_deref());
            v.extend_from_slice(rest);
            v
        };

        if gate == crate::tcp_sniff::PipeReuse::Same {
            // `lastResult` applies — no new consult. A stored rule url
            // re-derives the (host, path) rewrite; without one the head
            // just takes the hop cleanup.
            let spec = self.flows[i]
                .pipe
                .as_ref()
                .and_then(|p| p.rule_url().map(|u| u.to_string()))
                // `rewriteRequestWithUrl:` compares the url's host to the
                // head's own (`caseInsensitiveCompare` on `stream.host`)
                // — nil only when they already name the same host.
                .map(|u| crate::tcp_sniff::rewrite_target(&u, Some(host.as_str())));
            // `parsePipelineRequestWithData:result:`'s own gate — the
            // rewrite may have repointed host/port (`rewriteRequestWithUrl:`
            // calls `setHost:`/`setPort:` unconditionally on the port),
            // and `lastHost == host && lastPort == port` decides whether
            // this head still rides the open socket or closes it and
            // re-dials the rewritten endpoint through the last result's
            // carrier.
            let moved = match (&spec, self.flows[i].pipe.as_ref()) {
                (Some((h, _, p)), Some(pipe)) => {
                    let post_host = h.as_deref().unwrap_or(host.as_str());
                    match pipe.last_endpoint() {
                        (Some(lh), lp) => lh != post_host || (lp != 0 && lp != *p),
                        (None, _) => true,
                    }
                }
                _ => false,
            };
            if !moved {
                let spec =
                    spec.map(|(h, t, _)| (h.map(String::into_bytes), t.map(String::into_bytes)));
                let bytes = emit(spec, &w.head, &w.rest);
                let pool = Arc::clone(self.net.pool());
                let wrote = Self::pipe_write(&mut self.flows[i], &pool, bytes);
                self.usage.bytes_out(self.flows[i].direct_carried, wrote);
                return wrote > 0;
            }
            // `backendCloseSocket` + prepend + `scriptRequestWithResult:` —
            // the same carrier re-dials the repointed endpoint.
            let (h, t, p) = spec.unwrap();
            let target_host = h.clone().unwrap_or_else(|| host.clone());
            let bytes = emit(
                Some((h.map(String::into_bytes), t.map(String::into_bytes))),
                &w.head,
                &w.rest,
            );
            let pool = Arc::clone(self.net.pool());
            let fb = self.flows[i].feedback.clone();
            let f = &mut self.flows[i];
            f.fsm.discard_pending_socket_writes();
            match f.carrier.dial(&format!("{target_host}:{p}")) {
                Ok(remote) => {
                    let _ = remote.set_nonblocking(true);
                    Self::feed_success(&self.rules, &fb, &mut self.usage);
                    f.remote = remote;
                    if let Some(pipe) = f.pipe.as_mut() {
                        pipe.commit_endpoint(&target_host, p, &w.meta.url);
                    }
                    let wrote = Self::pipe_write(f, &pool, bytes);
                    self.usage.bytes_out(f.direct_carried, wrote);
                    return wrote > 0;
                }
                Err(e) => {
                    Self::feed_fail(&self.rules, &fb);
                    f.failed = true;
                    f.done = true;
                    self.refuse(format!("{target_host}:{p} could not be reached: {e}"));
                    return false;
                }
            }
        }

        // `asyncMatchRuleWithBlock:` — a fresh url-tier consult.
        let sniffed = Sniffed::Http(w.meta.clone());
        let f = &self.flows[i];
        let (dst, pool_domain, port) = (f.dst, f.pool_domain.clone(), w.meta.port);
        match self.resolve_target(dst, pool_domain, port, &sniffed) {
            Ok(out) => {
                // The consult settled — count the req toward the bucket
                // the carrier belongs to before the borrow starts.
                let direct = self
                    .direct
                    .as_ref()
                    .map_or(false, |d| Arc::ptr_eq(d, &out.carrier));
                self.usage.req(direct);
                let (ok, fail) = {
                    let f = &mut self.flows[i];
                    let bytes = emit(out.rewrite.clone(), &w.head, &w.rest);
                    // `sub_100182BC8` — a moved endpoint (LABEL_20's block)
                    // always closes the socket; on a same-endpoint new url
                    // the socket survives when `isFinalRule &&
                    // lastResult.isIpRule`, or `sameWithResult:`'s
                    // server-pointer compare says the carrier is unchanged.
                    let same = Arc::ptr_eq(&out.carrier, &f.carrier)
                        || (out.final_rule && f.pipe.as_ref().map_or(false, |p| p.last_ip_rule()));
                    // `parsePipelineRequestWithData:result:`'s own check:
                    // `lastHost == host && lastPort == port` — when the
                    // rewrite repointed the endpoint the socket the last
                    // response came from no longer names it, so the head
                    // is prepended and the flow re-dials. A never-
                    // snapshotted endpoint is a mismatch by construction.
                    let endpoint_moved = match (&out.endpoint, f.pipe.as_ref()) {
                        (Some((h, p, _)), Some(pipe)) => match pipe.last_endpoint() {
                            (Some(lh), lp) => lh != h || (lp != 0 && lp != *p),
                            (None, _) => true,
                        },
                        _ => false,
                    };
                    let redial =
                        gate == crate::tcp_sniff::PipeReuse::Move || !same || endpoint_moved;
                    let mut fail = None;
                    let ok = if redial {
                        // `backendCloseSocket:` — the retained write tail
                        // invalidates with the old remote.
                        f.fsm.discard_pending_socket_writes();
                        match out.carrier.dial(&out.target) {
                            Ok(remote) => {
                                let _ = remote.set_nonblocking(true);
                                Self::feed_success(&self.rules, &out.feedback, &mut self.usage);
                                f.remote = remote;
                                f.carrier = Arc::clone(&out.carrier);
                                f.direct_carried = direct;
                                Self::pipe_write(f, &Arc::clone(self.net.pool()), bytes)
                            }
                            Err(e) => {
                                Self::feed_fail(&self.rules, &out.feedback);
                                f.failed = true;
                                f.done = true;
                                fail = Some(format!("{} could not be reached: {e}", out.target));
                                0
                            }
                        }
                    } else {
                        Self::pipe_write(f, &Arc::clone(self.net.pool()), bytes)
                    };
                    // the endpoint snapshot tracks the post-consult values
                    if let (Some(pipe), Some((h, p, u))) = (f.pipe.as_mut(), out.endpoint.as_ref())
                    {
                        pipe.commit_endpoint(h, *p, u);
                        pipe.set_result(
                            Arc::as_ptr(&out.carrier) as *const () as usize as u64,
                            out.rule_url.clone(),
                            out.match_url.clone(),
                            out.ip_rule,
                        );
                    }
                    // `setLastResult:` — the consult's own result is what a
                    // later errored disconnect feeds back through.
                    f.feedback = out.feedback.clone();
                    (ok, fail)
                };
                self.usage.bytes_out(self.flows[i].direct_carried, ok);
                if let Some(m) = fail {
                    self.refuse(m);
                }
                ok > 0
            }
            Err(r) => self.pipe_refusal(&w, i, r),
        }
    }

    /// Write emit bytes through the fsm (its pending tail keeps order) —
    /// a dry pool falls back to `held`, which drains first next pass.
    /// Returns the accepted length so the usage counters can follow.
    fn pipe_write(f: &mut Flow, pool: &Arc<crate::buf::Pool>, bytes: Vec<u8>) -> usize {
        if bytes.is_empty() {
            return 0;
        }
        match Buf::copy_from(pool, &bytes, true) {
            Some(b) => match f.fsm.write_to_remote(&b, &mut *f.remote) {
                Ok(_) => b.len(),
                Err(_) => 0,
            },
            None => {
                f.held.extend_from_slice(&bytes);
                bytes.len()
            }
        }
    }

    /// A refused pipeline consult — `rejectWithResult:`'s live-flow
    /// half: typed payload then close, or the `0x4000` swallow.
    fn pipe_refusal(&mut self, w: &PipeWork, i: usize, r: Refusal) -> bool {
        let (data, swallow) = match r {
            Refusal::Reject(d) => {
                self.usage.reject();
                self.refuse("the pipeline rule says REJECT".to_string());
                match crate::reject::reject_data(d.name.as_deref(), d.value, true) {
                    Some(data) => (data, false),
                    None => (Vec::new(), true),
                }
            }
            Refusal::Redirect(url) => {
                self.refuse(format!("the pipeline url rule redirects to {url}"));
                let get_or_head = w.meta.method == "GET" || w.meta.method == "HEAD";
                (crate::reject::redirect_response(&url, get_or_head), false)
            }
            Refusal::Reason(why) => {
                self.refuse(why.to_string());
                (Vec::new(), false)
            }
        };
        let f = &mut self.flows[i];
        if swallow {
            f.swallow = true;
        } else {
            f.to_client.extend_from_slice(&data);
            f.remote_eof = true; // drains, then `done` closes the socket
        }
        true
    }

    /// Take the established connection and start the deferred consult:
    /// the engine does not match at SYN — bytes accumulate in
    /// `pendingData` while the head sniff (`matchType`'s delay decides how
    /// long the wait may run) identifies an HTTP request, a ClientHello
    /// SNI, or nothing.
    fn adopt(&mut self, handle: SocketHandle) {
        // The destination the client asked for, not the client itself: our
        // stack accepts traffic for any address, so the local endpoint of the
        // accepted connection is the original destination.
        let (dst, port) = match self.net.tcp(handle).local_endpoint() {
            Some(ep) => (ep.addr, ep.port),
            None => {
                self.net.tcp(handle).abort();
                return;
            }
        };
        // The pool answers at accept — gateway, black-hole and unnamed
        // members are refused before any byte arrives.
        // `acceptTcp:` — dst == the runtime intercept address (the pool's
        // base+3 slot, `xmmword_100801428+16`) takes flag `0x400`: any TCP
        // port, heads parse via `parseHTTPProxyRequestWithData:`. The
        // compare runs only on the type-0 (v4) pcb arm: a v4-mapped v6
        // destination (`::ffff:a.b.c.d`) checks its tail against the pool
        // but never the intercept address, so a mapped base+3 falls into
        // `domainOfAddress`'s invalid-dummy-ip close like any reserved
        // member.
        let (proxy, v4_dst) = match dst {
            IpAddress::Ipv4(v4) => (self.is_intercept(v4), Some(v4)),
            IpAddress::Ipv6(v6) => (false, v4_mapped_tail(v6)),
        };
        let pool_domain = match (proxy, v4_dst) {
            (true, _) => None,
            (_, Some(v4)) => match self.pool_lookup(v4) {
                Ok(name) => name,
                Err(why) => {
                    // `tcp tunnel invalid dummy ip` -> `tcp_close`, with
                    // `tcp_abort` only as the close-failure fallback: the
                    // client sees a graceful FIN, not a reset.
                    self.refuse(why.to_string());
                    self.net.tcp(handle).close();
                    return;
                }
            },
            // A real v6 literal keeps its own form as the stream host;
            // it never reaches the pool.
            (_, None) => None,
        };
        let dst = v4_dst.map_or(dst, IpAddress::Ipv4);
        // `startWithDomain:` — `matchType` comes from the start host (the
        // pool name or the literal). MITM (matchType 1) needs the decrypt
        // machinery, which is not ported, so the mitm arm is never taken.
        let start_host = pool_domain.clone().unwrap_or_else(|| dst.to_string());
        let http_hit = self
            .rules
            .as_ref()
            .and_then(|r| r.http_hosts.as_ref())
            .map_or(false, |t| t.http_match(&start_host, port));
        let mt = crate::tcp_sniff::match_type(false, http_hit, port);
        self.pending.push(PendingFlow {
            handle,
            dst,
            port,
            delay: crate::tcp_sniff::match_delay(mt),
            deadline: Some(Instant::now() + crate::tcp_sniff::match_delay(mt)),
            mid_parse: false,
            sniff: PendingSniff::Http(crate::tcp_sniff::HttpSniffer::new()),
            pending: Vec::new(),
            client_eof: false,
            pool_domain,
            proxy,
            end: None,
        });
    }

    /// `acceptTcp:`'s `0x400` compare — the pool's third derived address
    /// (base+3) is the HTTP-proxy intercept. UDP/80 to it stays the
    /// gateway control channel; this is the TCP side only.
    fn is_intercept(&self, dst: Ipv4Addr) -> bool {
        self.udp
            .as_ref()
            .and_then(|s| s.lock().ok())
            .map_or(false, |e| {
                matches!(e.pool().derived(dst), Some(Derived::Gateway))
            })
    }

    /// Move bytes for one flow. Returns whether it made progress.
    fn service(&mut self, i: usize) -> bool {
        // Destructured so the stack and this flow are borrowed separately.
        let Tunnel {
            net,
            flows,
            consults,
            usage,
            max_read,
            ..
        } = self;
        // Taken before the socket borrows the stack, so a flow can still reach
        // the pool for a fresh block.
        let pool = Arc::clone(net.pool());
        let f = &mut flows[i];
        let sock = net.tcp(f.handle);
        let mut moved = false;
        // `readDataWithTimeout:…maxLength:maxReadLength` — the app cap bounds
        // one read's collection; 0 is the binary's unbounded default.
        let read_cap = if *max_read == 0 {
            CHUNK
        } else {
            (*max_read).min(CHUNK)
        };

        // ---- far side -> client -------------------------------------------
        if !f.remote_eof && f.to_client.is_empty() && sock.may_send() {
            // Read straight into the buffer we will send from: an intermediate
            // buffer here is a whole extra copy per byte on the client-bound
            // path, which is the direction a download spends its time in.
            let start = f.to_client.len();
            f.to_client.resize(start + read_cap, 0);
            match f.remote.read(&mut f.to_client[start..]) {
                Ok(0) => {
                    f.to_client.truncate(start);
                    // `didDisconnect` with `GCDAsyncSocketErrorDomain` 7 —
                    // the plain close arm: mux/handshaked → `success`, a
                    // backend that already missed → `fallback`.
                    Self::feed_eof(&self.rules, &f.feedback, f.failed, usage);
                    f.remote_eof = true;
                    moved = true;
                }
                Ok(n) => {
                    f.to_client.truncate(start + n);
                    // `writeLocalWithEarlyData:` — every remote->client
                    // write re-arms the pipeline cycle (0x8|0x40 plus the
                    // `updateRequestInfo` endpoint snapshot)
                    if let Some(pipe) = f.pipe.as_mut() {
                        pipe.feed_resp(&f.to_client[start..start + n]);
                    }
                    usage.bytes_in(f.direct_carried, n);
                    moved = true;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    f.to_client.truncate(start);
                }
                Err(_) => {
                    f.to_client.truncate(start);
                    // a socket that died with an error feeds `fallback`
                    Self::feed_fail(&self.rules, &f.feedback);
                    f.failed = true;
                    f.remote_eof = true;
                    moved = true;
                }
            }
        }
        if !f.to_client.is_empty() {
            match sock.send_slice(&f.to_client[f.to_client_off..]) {
                Ok(n) => {
                    f.to_client_off += n;
                    moved = true;
                    if f.to_client_off >= f.to_client.len() {
                        f.to_client.clear();
                        f.to_client_off = 0;
                    }
                }
                Err(_) => {}
            }
        }

        // ---- client -> far side -------------------------------------------
        if !f.done && !f.remote_eof {
            // `pendingData` the sniff held: the bytes that arrived before
            // the consult resolved go first — ahead of anything the socket
            // still holds, so the peer sees a strictly ordered stream.
            let mut off = 0;
            while off < f.held.len() {
                if !f.rx.exclusive() {
                    match pool.get(true) {
                        Some(fresh) => f.rx = fresh,
                        None => break,
                    }
                }
                let n = (f.held.len() - off).min(f.rx.window().len());
                f.rx.window()[..n].copy_from_slice(&f.held[off..off + n]);
                f.rx.set_len(n);
                match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                    Ok(Some(_)) => {
                        off += n;
                        usage.bytes_out(f.direct_carried, n);
                        moved = true;
                    }
                    Ok(None) => break,
                    Err(_) => {
                        Self::feed_fail(&self.rules, &f.feedback);
                        f.failed = true;
                        f.done = true;
                        break;
                    }
                }
            }
            if off > 0 {
                f.held.drain(..off);
            }
            // A block the stream refused goes first, or the peer would see the
            // newer bytes ahead of it.
            if f.rx_holds {
                match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                    Ok(Some(_)) => {
                        f.rx_holds = false;
                        usage.bytes_out(f.direct_carried, f.rx.len());
                        moved = true;
                    }
                    Ok(None) => {}
                    Err(_) => {
                        Self::feed_fail(&self.rules, &f.feedback);
                        f.failed = true;
                        f.done = true;
                    }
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
            // Reading more client data is only safe while `rx` is writable. A
            // block the stream still holds would have its retained tail
            // overwritten, and the stack would ACK bytes that were never
            // forwarded - the exact loss the hold flag exists to prevent.
            // The sniff's `held` span has the same precedence: newer bytes
            // must not be read until it is empty.
            if !f.rx_holds && !f.done && f.held.is_empty() {
                // `tcpClientDidReceiveData:` — every queued byte is taken
                // and acked as soon as it arrives; there is no threshold
                // or delay timer in the binary's receive path.
                let read = f.fsm.drain_client(sock, f.rx.window());
                match read {
                    Ok(Some(n)) => {
                        f.rx.set_len(n);
                        // `processPipelineLocalData:` — an armed HTTP pipe
                        // owns the chunk: Pass emits the pendingData
                        // merge, Hold absorbs into it, Consult parks the
                        // re-match until the flow pass ends.
                        enum Emit {
                            Raw,
                            Merge(Vec<u8>),
                            Absorbed,
                        }
                        let emit = if f.swallow {
                            Emit::Absorbed
                        } else if let Some(pipe) = f.pipe.as_mut() {
                            match pipe.feed_req(f.rx.as_slice()) {
                                crate::tcp_sniff::PipeAct::Hold => Emit::Absorbed,
                                crate::tcp_sniff::PipeAct::Pass if pipe.held_len() == 0 => {
                                    Emit::Raw
                                }
                                crate::tcp_sniff::PipeAct::Pass => {
                                    Emit::Merge(pipe.pass_bytes(f.rx.as_slice()))
                                }
                                crate::tcp_sniff::PipeAct::Consult => {
                                    consults.push(PipeWork {
                                        handle: f.handle,
                                        meta: pipe.meta.take().unwrap(),
                                        head: std::mem::take(&mut pipe.head),
                                        rest: std::mem::take(&mut pipe.rest),
                                    });
                                    Emit::Absorbed
                                }
                            }
                        } else {
                            Emit::Raw
                        };
                        match emit {
                            Emit::Raw => match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                                Ok(Some(_)) => {
                                    usage.bytes_out(f.direct_carried, f.rx.len());
                                    moved = true;
                                }
                                Ok(None) => f.rx_holds = true,
                                Err(_) => {
                                    Self::feed_fail(&self.rules, &f.feedback);
                                    f.failed = true;
                                    f.done = true;
                                }
                            },
                            Emit::Merge(bytes) => {
                                if let Some(b) = Buf::copy_from(&pool, &bytes, true) {
                                    match f.fsm.write_to_remote(&b, &mut *f.remote) {
                                        Ok(_) => {
                                            usage.bytes_out(f.direct_carried, b.len());
                                            moved = true;
                                        }
                                        Err(_) => {
                                            Self::feed_fail(&self.rules, &f.feedback);
                                            f.failed = true;
                                            f.done = true;
                                        }
                                    }
                                }
                            }
                            Emit::Absorbed => moved = true,
                        }
                    }
                    Ok(None) => {}
                    Err(_) => f.done = true,
                }
            }
            // Whatever tail the stream still retains goes out too, and the far
            // side's own queue is driven as well: a backend that accepted
            // plaintext but could not push the ciphertext (SS's sealed
            // records, a TLS alert) otherwise stalls until the client next
            // speaks. Progress there is real work; readiness interest via
            // `wants_write` is what re-arms the wait.
            match f.fsm.flush_pending(&mut *f.remote) {
                Ok(n) if n > 0 => moved = true,
                Ok(_) => {}
                Err(_) => {
                    Self::feed_fail(&self.rules, &f.feedback);
                    f.failed = true;
                    f.done = true;
                }
            }
            let _ = f.remote.flush();
        }

        // ---- teardown -----------------------------------------------------
        if !sock.may_recv() && !f.client_eof {
            // The client is done sending: pass the half-close on, so the far
            // side can finish its reply without waiting for a close that will
            // not come (and without us dropping the read side).
            f.client_eof = true;
        }
        if f.client_eof && !f.fin_sent {
            // The end marker rides behind every queued byte: SS's eof record,
            // TLS's close_notify. WouldBlock means it is still draining and
            // the FIN must wait; anything else is terminal either way.
            match f.remote.shutdown_write() {
                Ok(()) => {
                    f.fin_sent = true;
                    moved = true;
                }
                Err(ref e)
                    if e.kind() == io::ErrorKind::WouldBlock
                        || e.kind() == io::ErrorKind::Interrupted => {}
                Err(_) => f.fin_sent = true,
            }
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

    /// One pass over a pending flow — `tcpClientDidReceiveData:`'s sniff
    /// half. Drains the client into `pending`, feeds whichever sniffer
    /// holds the head, and resolves the consult when a sniffer answers,
    /// the client half-closes, or the match timer expires. Returns
    /// `(removed, moved)`.
    fn service_pending(&mut self, i: usize) -> (bool, bool) {
        enum Act {
            Keep,
            Resolve(Sniffed),
            Drop,
        }
        let mut moved = false;
        let act = {
            let Tunnel { net, pending, .. } = self;
            let pf = &mut pending[i];
            let sock = net.tcp(pf.handle);
            let mut act = Act::Keep;
            if let Some(end) = &mut pf.end {
                // `rejectWithResult:` terminal modes — a refused flow
                // never sniffs and never consults again.
                match end {
                    PendingEnd::Swallow => {
                        // Flag `0x4000`: ack and discard whatever the
                        // client keeps sending; when its FIN lands the
                        // connection is already half-dead — close it.
                        let mut sink = [0u8; CHUNK];
                        loop {
                            match sock.recv_slice(&mut sink) {
                                Ok(n) if n > 0 => moved = true,
                                _ => break,
                            }
                        }
                        if !sock.may_recv() {
                            sock.close();
                        }
                    }
                    PendingEnd::Respond { data, off } => {
                        // `sendToClientWithBytes:` then close — the tag
                        // -18 write completes, flag 1 finishes it.
                        while *off < data.len() {
                            match sock.send_slice(&data[*off..]) {
                                Ok(n) if n > 0 => {
                                    *off += n;
                                    moved = true;
                                }
                                _ => break,
                            }
                        }
                        if *off >= data.len() {
                            sock.close();
                        }
                    }
                }
                if !sock.is_open() {
                    act = Act::Drop;
                }
                return (matches!(act, Act::Drop), moved);
            }
            let mut buf = [0u8; CHUNK];
            loop {
                let n = match sock.recv_slice(&mut buf) {
                    Ok(0) | Err(_) => break,
                    Ok(n) => n,
                };
                moved = true;
                pf.pending.extend_from_slice(&buf[..n]);
                if let Some(s) = feed_sniff(pf, &buf[..n]) {
                    act = Act::Resolve(s);
                    break;
                }
            }
            if !matches!(act, Act::Resolve(_)) {
                if !sock.may_recv() {
                    pf.client_eof = true;
                }
                if !sock.is_open() && sock.recv_queue() == 0 {
                    // The peer reset the connection before the consult ran.
                    act = Act::Drop;
                } else if pf.client_eof && pf.pending.is_empty() {
                    // FIN before a byte ever arrived: nothing will ever
                    // identify this flow — close it the way the engine's
                    // empty-pending close path does.
                    act = Act::Drop;
                } else if pf.client_eof
                    || (!pf.mid_parse && pf.deadline.map_or(false, |d| Instant::now() >= d))
                {
                    // `tcpMatchTimerDidFire` fires `matchRequestWithState:1`
                    // when the head is not mid-parse; a half-close with
                    // held bytes resolves the same way.
                    act = Act::Resolve(Sniffed::Nothing);
                } else if pf.mid_parse && pf.deadline.map_or(false, |d| Instant::now() >= d) {
                    // A fire while `0x10000000` is set is a no-op that
                    // consumes the timer — it stays disarmed until the
                    // next parse event re-arms it.
                    pf.deadline = None;
                }
            }
            act
        };
        match act {
            Act::Keep => (false, moved),
            Act::Drop => {
                let pf = self.pending.swap_remove(i);
                self.net.tcp(pf.handle).close();
                (true, true)
            }
            Act::Resolve(s) => {
                let pf = self.pending.swap_remove(i);
                self.promote_pending(pf, s);
                (true, true)
            }
        }
    }

    /// The resolved consult: dial the far side and turn the pending flow
    /// into a relayed one, carrying `pending` into `held` so the sniffed
    /// bytes reach the peer verbatim and ahead of anything newer.
    fn promote_pending(&mut self, mut pf: PendingFlow, sniffed: Sniffed) {
        // `parseHTTPProxyRequestWithData:` — the `0x400` head-complete
        // arm. A finished head on the intercept address answers the
        // usage page, the 503 gate, or the CONNECT tunnel itself; only
        // an absolute-form request falls into the ordinary consult.
        if pf.proxy {
            if let Sniffed::Http(r) = &sniffed {
                match self.proxy_head(&mut pf, r) {
                    ProxyArm::Done => {
                        self.pending.push(pf);
                        return;
                    }
                    ProxyArm::Connect => {
                        self.promote_connect(pf, r.clone());
                        return;
                    }
                    ProxyArm::Consult => {}
                }
            }
        }
        let out = match self.resolve_target(pf.dst, pf.pool_domain.clone(), pf.port, &sniffed) {
            Ok(t) => t,
            Err(r) => {
                self.finish_refusal(pf, &sniffed, r);
                return;
            }
        };
        // `replaceRequestWithHost:path:hop:` runs over pendingData before
        // `processLocalData:` forwards it — the held bytes the peer sees
        // are the rewritten head, not the client's original.
        if let Some((h, p)) = out.rewrite {
            pf.pending = crate::tcp_sniff::rewrite_head(&pf.pending, h.as_deref(), p.as_deref());
        }
        // `flags |= 0x800000` — the resolved HTTP flow arms the pipeline
        // tracker; the held bytes re-run through it so its head/body
        // state starts exactly where the wire is (head-1 plus whatever
        // partial pipelined head the client already sent).
        let pipe = out.endpoint.map(|(h, p, u)| {
            let mut pipe = crate::tcp_sniff::HttpPipe::new(pf.port);
            pipe.seed_endpoint(&h, p, &u);
            pipe.set_result(
                Arc::as_ptr(&out.carrier) as *const () as usize as u64,
                out.rule_url.clone(),
                out.match_url.clone(),
                out.ip_rule,
            );
            let _ = pipe.feed_req(&pf.pending);
            pipe
        });
        let direct = self
            .direct
            .as_ref()
            .map_or(false, |d| Arc::ptr_eq(d, &out.carrier));
        self.usage.req(direct);
        match out.carrier.dial(&out.target) {
            Ok(remote) => {
                let _ = remote.set_nonblocking(true);
                if let Some(rx) = self.net.pool().get(true) {
                    // The connect arm of `PolicyFeedback` — `setFails:0`
                    // re-arms the node's one-shot absorb.
                    Self::feed_success(&self.rules, &out.feedback, &mut self.usage);
                    self.flows.push(Flow {
                        handle: pf.handle,
                        fsm: StreamFsm::new(),
                        remote,
                        carrier: Arc::clone(&out.carrier),
                        dst: pf.dst,
                        port: pf.port,
                        pool_domain: pf.pool_domain.clone(),
                        rx,
                        rx_holds: false,
                        held: pf.pending,
                        to_client: Vec::new(),
                        to_client_off: 0,
                        remote_eof: false,
                        client_eof: pf.client_eof,
                        fin_sent: false,
                        swallow: false,
                        pipe,
                        feedback: out.feedback.clone(),
                        failed: false,
                        direct_carried: direct,
                        done: false,
                    });
                    self.accepted += 1;
                }
            }
            // A node we cannot reach is this flow's problem, not the tunnel's:
            // reset it so the client sees a refusal rather than a hang.
            Err(e) => {
                Self::feed_fail(&self.rules, &out.feedback);
                self.refuse(format!("{} could not be reached: {e}", out.target));
                self.net.tcp(pf.handle).abort();
            }
        }
    }

    /// `parseHTTPProxyRequestWithData:` — the intercept flow's
    /// head-complete dispatch. An absolute-form request with a host
    /// falls back to the ordinary consult — the binary's
    /// `appendPendingData` + `asyncMatchRuleWithBlock:` arm, which here
    /// is just `promote_pending`'s own tail.
    fn proxy_head(&mut self, pf: &mut PendingFlow, r: &crate::tcp_sniff::HttpResolve) -> ProxyArm {
        if r.target.starts_with('/') {
            // `sendNetworkUsage` — `HTTP/1.1 200` + the stats JSON +
            // `Connection: close`, which `closeAfterResponse:` maps to
            // Respond-then-close.
            let body = self.usage.json();
            pf.end = Some(PendingEnd::Respond {
                data: format!(
                    "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{}",
                    body.len(),
                    body
                )
                .into_bytes(),
                off: 0,
            });
            pf.pending.clear();
            return ProxyArm::Done;
        }
        if r.host.as_deref().map_or(true, |h| h.is_empty()) {
            // `sendUnavailableMessage` is gated on `flags & 0x80000`,
            // which only the CONNECT arm sets — so at head-1 the 503
            // is unreachable and the binary silently holds the bytes.
            // The swallow end is the observable equivalent.
            pf.end = Some(PendingEnd::Swallow);
            pf.pending.clear();
            return ProxyArm::Done;
        }
        if r.method == "CONNECT" {
            return ProxyArm::Connect;
        }
        // `protocol = "HTTP"; flags |= 0x10000000; appendPendingData;`
        // `asyncMatchRuleWithBlock:` — consult like a matched head.
        ProxyArm::Consult
    }

    /// `parseHTTPConnectRequest` — `routingRuleOfUserAgent:host:` then
    /// the ordinary settle: a reject still gets `rejectWithResult:`'s
    /// typed bytes (`0x80000` rides the `0x81000` mask), a dial writes
    /// `sendContinueMessage`'s 200 and the flow turns opaque; a dial
    /// failure is `sendUnavailableMessage`'s 503.
    fn promote_connect(&mut self, mut pf: PendingFlow, r: crate::tcp_sniff::HttpResolve) {
        let host = r.host.clone().unwrap_or_else(|| pf.dst.to_string());
        let port = r.port;
        let dst_s = pf.dst.to_string();
        // `routingRuleOfUserAgent:host:` — host-tier only; no rules →
        // the backend itself, mirroring `resolve_target`'s arm.
        let (target, carrier, feedback) = match self.rules.clone() {
            None => (
                format!("{host}:{port}"),
                Arc::clone(&self.backend),
                self.dispatch
                    .as_ref()
                    .map(|dp| (Some(dp.current_server().clone()), None)),
            ),
            Some(rules) => {
                let mut d = rules.routing_rule_of_domain_ip_port(
                    Some(host.as_str()),
                    Some(dst_s.as_str()),
                    port,
                );
                match self.settle_decision(
                    &mut d,
                    Some(host.clone()),
                    Some(dst_s),
                    &host,
                    host.clone(),
                    port,
                    pf.dst,
                ) {
                    Err(r2) => {
                        self.finish_refusal(pf, &Sniffed::Http(r), r2);
                        return;
                    }
                    Ok(t) => t,
                }
            }
        };
        let direct = self
            .direct
            .as_ref()
            .map_or(false, |d2| Arc::ptr_eq(d2, &carrier));
        self.usage.req(direct);
        match carrier.dial(&target) {
            Ok(remote) => {
                let _ = remote.set_nonblocking(true);
                if let Some(rx) = self.net.pool().get(true) {
                    Self::feed_success(&self.rules, &feedback, &mut self.usage);
                    self.flows.push(Flow {
                        handle: pf.handle,
                        fsm: StreamFsm::new(),
                        remote,
                        carrier: Arc::clone(&carrier),
                        dst: pf.dst,
                        port: pf.port,
                        pool_domain: pf.pool_domain.clone(),
                        rx,
                        rx_holds: false,
                        // `ackTcpRecved:0` — the CONNECT head is
                        // consumed; the client sees `sendContinueMessage`'s
                        // 200 instead.
                        held: Vec::new(),
                        to_client: b"HTTP/1.1 200 Connection established\r\n\r\n".to_vec(),
                        to_client_off: 0,
                        remote_eof: false,
                        client_eof: pf.client_eof,
                        fin_sent: false,
                        swallow: false,
                        // `0x80000`'s tunnel — opaque bytes both ways;
                        // no pipeline tracker.
                        pipe: None,
                        feedback,
                        failed: false,
                        direct_carried: direct,
                        done: false,
                    });
                    self.accepted += 1;
                }
            }
            Err(e) => {
                Self::feed_fail(&self.rules, &feedback);
                self.refuse(format!("{target} could not be reached: {e}"));
                // `sendUnavailableMessage` — `0x80000` is set for a
                // CONNECT, so the 503 fires.
                pf.end = Some(PendingEnd::Respond {
                    data: b"HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n".to_vec(),
                    off: 0,
                });
                pf.pending.clear();
                self.pending.push(pf);
            }
        }
    }

    /// `rejectWithResult:` — the refusal half of a resolved consult.
    /// A flow whose consult came through the HTTP head arm carries
    /// `flags & 0x1000`, so `rejectDataWithResult:` picks the typed
    /// payload (or the REJECT-DROP nil → `0x4000` swallow). Any other
    /// consult — SNI, opaque, timer — sees `isRejectDrop` → swallow,
    /// else the plain `close`. Non-rule refusals still abort outright.
    fn finish_refusal(&mut self, mut pf: PendingFlow, sniffed: &Sniffed, r: Refusal) {
        let d = match r {
            Refusal::Reason(why) => {
                self.refuse(why.to_string());
                self.net.tcp(pf.handle).abort();
                return;
            }
            Refusal::Redirect(url) => {
                // `redirect:` — GET/HEAD (llhttp 1/2) → 302, else 307.
                self.refuse(format!("the url rule redirects to {url}"));
                let get_or_head =
                    matches!(sniffed, Sniffed::Http(r) if r.method == "GET" || r.method == "HEAD");
                pf.end = Some(PendingEnd::Respond {
                    data: crate::reject::redirect_response(&url, get_or_head),
                    off: 0,
                });
                pf.pending.clear();
                self.pending.push(pf);
                return;
            }
            Refusal::Reject(d) => d,
        };
        self.usage.reject();
        self.refuse(if d.is_reject_drop() {
            "the rule says REJECT-DROP".to_string()
        } else {
            "the rule says REJECT".to_string()
        });
        if matches!(sniffed, Sniffed::Http(_)) {
            pf.end = Some(
                match crate::reject::reject_data(d.name.as_deref(), d.value, true) {
                    Some(data) => PendingEnd::Respond { data, off: 0 },
                    None => PendingEnd::Swallow,
                },
            );
        } else if d.is_reject_drop() {
            pf.end = Some(PendingEnd::Swallow);
        } else {
            // `close` — no bytes ever leave for a non-HTTP reject.
            self.net.tcp(pf.handle).abort();
            return;
        }
        // A refused flow never forwards what the sniff held.
        pf.pending.clear();
        self.pending.push(pf);
    }
}

/// `acceptTcp:`'s v4-mapped decode — `ip6_addr.addr[0]==0 &&
/// addr[1]==0 && addr[2] ∈ {0x0000FFFF, 0xFFFF0000}` marks a
/// `::ffff:a.b.c.d` tail; lwIP stores the slot in host order so the
/// binary accepts both byte orders of `00 00 FF FF`. `::a.b.c.d`
/// (v4-compat, `addr[2]==0`) is *not* matched — it stays a plain v6
/// flow. Returns the embedded v4.
fn v4_mapped_tail(v6: std::net::Ipv6Addr) -> Option<Ipv4Addr> {
    let o = v6.octets();
    if o[..8] == [0; 8] && (o[8..12] == [0, 0, 0xFF, 0xFF] || o[8..12] == [0xFF, 0xFF, 0, 0]) {
        Some(Ipv4Addr::new(o[12], o[13], o[14], o[15]))
    } else {
        None
    }
}

/// `tcpClientDidReceiveData:`'s sniffer state machine, per newly
/// arrived span. HTTP's head pass runs first; a parse error hands the
/// stream to a fresh `DLWTLSSniffer` — but only while `domain` is empty
/// (a name the pool recovered suppresses the SNI pass entirely, exactly
/// like the binary's `if (![domain length])` gate). TLS need-more
/// re-arms the match timer (`resumeTimer`); TLS failure on the stored
/// sniffer drops it and leaves the timer to fire.
fn feed_sniff(pf: &mut PendingFlow, chunk: &[u8]) -> Option<Sniffed> {
    match &mut pf.sniff {
        PendingSniff::Http(h) => {
            let consumed = h.parse(chunk);
            if h.is_complete() {
                // `flags & 4` — the asyncMatchRuleWithBlock arm.
                return Some(Sniffed::Http(h.resolve(pf.port)));
            }
            if consumed == chunk.len() {
                // All bytes parsed, head incomplete: `flags |=
                // 0x10000000` + resumeTimer — hold for more.
                pf.mid_parse = true;
                pf.deadline = Some(Instant::now() + pf.delay);
                return None;
            }
            // Parse stopped early — `flags |= 0x800000`, the in-progress
            // flag clears, and the TLS sniffer sees the arriving span.
            pf.mid_parse = false;
            if pf.pool_domain.is_some() {
                // `domain.length != 0` — the SNI pass never runs; the
                // timer's match consults the recovered name.
                pf.sniff = PendingSniff::Done;
                return None;
            }
            let mut t = crate::tcp_sniff::TlsSniffer::new();
            match t.parse(chunk) {
                r if r >= 1 => Some(Sniffed::Sni(t.domain().unwrap_or_default().to_string())),
                0 => {
                    pf.sniff = PendingSniff::Tls(t);
                    pf.deadline = Some(Instant::now() + pf.delay);
                    None
                }
                // `matchRequestWithState:0` — consult now, no domain.
                _ => Some(Sniffed::Nothing),
            }
        }
        PendingSniff::Tls(t) => match t.parse(chunk) {
            r if r >= 1 => Some(Sniffed::Sni(t.domain().unwrap_or_default().to_string())),
            0 => {
                pf.deadline = Some(Instant::now() + pf.delay);
                None
            }
            _ => {
                // The stored sniffer failed — cleared, no re-match; the
                // armed timer still fires its state-1 consult.
                pf.sniff = PendingSniff::Done;
                None
            }
        },
        PendingSniff::Done => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::{Registry, Server};
    use crate::io_util::TcpStreamBox;
    use crate::tun::loopback;
    use std::io::Write as _;
    use std::net::{SocketAddr, TcpListener, TcpStream};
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
        // `accepted` moves at consult promotion, and a byte-less consult
        // waits out the match timer (up to 10s real time for matchType 3):
        // the bound is wall time, not poll count, or a fast scheduler would
        // burn the whole iteration budget before the timer can fire.
        let deadline = Instant::now() + crate::testscale::dur_secs(15);
        loop {
            tunnel.poll();
            host.poll();
            if tunnel.accepted() >= want {
                return;
            }
            assert!(
                Instant::now() < deadline,
                "proxy took {} of {want} connections: client {:?}, listener {:?}",
                tunnel.accepted(),
                host.tcp(handle).state(),
                tunnel.listener_state()
            );
            crate::testscale::idle_pause();
        }
    }

    /// A backend whose stream behaves like a session under socket
    /// backpressure: `write` refuses while the gate is closed, and while open
    /// it accepts into an internal queue that only half-drains - the rest
    /// needs `flush`, which is exactly the drive the relay owes a backend.
    struct GatedBackend {
        state: Arc<std::sync::Mutex<GatedState>>,
        open: Arc<std::sync::atomic::AtomicBool>,
    }

    #[derive(Default)]
    struct GatedState {
        /// Bytes that reached the "wire".
        sink: Vec<u8>,
        /// Accepted but not yet pushed, like sealed records waiting on a full
        /// send buffer.
        out: Vec<u8>,
        fin: bool,
    }

    struct Gated {
        state: Arc<std::sync::Mutex<GatedState>>,
        open: Arc<std::sync::atomic::AtomicBool>,
    }

    impl Backend for GatedBackend {
        fn name(&self) -> &str {
            "gated"
        }
        fn dial(&self, _: &str) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Gated {
                state: Arc::clone(&self.state),
                open: Arc::clone(&self.open),
            }))
        }
    }

    impl Read for Gated {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::WouldBlock.into())
        }
    }
    impl std::io::Write for Gated {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            if !self.open.load(std::sync::atomic::Ordering::Relaxed) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            let mut g = self.state.lock().unwrap();
            g.out.extend_from_slice(b);
            // Only part of the queue reaches the wire inside write; the rest
            // is residue that flush() must push.
            let drain = g.out.len() - g.out.len() / 2;
            let tail: Vec<u8> = g.out.drain(..drain).collect();
            g.sink.extend_from_slice(&tail);
            Ok(b.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            if self.open.load(std::sync::atomic::Ordering::Relaxed) {
                let mut g = self.state.lock().unwrap();
                let tail: Vec<u8> = g.out.drain(..).collect();
                g.sink.extend_from_slice(&tail);
            }
            Ok(())
        }
    }
    impl Stream for Gated {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Gated {
                state: Arc::clone(&self.state),
                open: Arc::clone(&self.open),
            }))
        }
        fn set_nonblocking(&self, _: bool) -> io::Result<()> {
            Ok(())
        }
        fn wants_write(&self) -> bool {
            !self.state.lock().unwrap().out.is_empty()
        }
        fn shutdown_write(&self) -> io::Result<()> {
            self.state.lock().unwrap().fin = true;
            Ok(())
        }
    }

    /// F04: while the far side refuses writes, the tunnel must retain the
    /// refused client block untouched - draining the next block into the same
    /// pool block would corrupt the retained tail - and once the backend
    /// recovers the bytes must arrive in order, including what sat in the
    /// backend's own queue until a `flush` drove it out.
    #[test]
    fn a_refused_client_block_is_retained_and_replayed_in_order() {
        use std::sync::atomic::Ordering;
        let state = Arc::new(std::sync::Mutex::new(GatedState::default()));
        let open = Arc::new(std::sync::atomic::AtomicBool::new(false));
        let backend: Arc<dyn Backend> = Arc::new(GatedBackend {
            state: Arc::clone(&state),
            open: Arc::clone(&open),
        });

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            80,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let cli = host.connect(40000, SocketAddr::from(([203, 0, 113, 7], 80)));
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        // Two distinguishable blocks while the backend refuses everything.
        host.tcp(cli).send_slice(b"AAAA").unwrap();
        for _ in 0..50 {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(1));
        }
        host.tcp(cli).send_slice(b"BBBB").unwrap();
        for _ in 0..50 {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(1));
        }
        assert!(
            state.lock().unwrap().sink.is_empty(),
            "a refused backend must not see bytes early"
        );

        // Recovery: retained tail, then the held block, in order.
        open.store(true, Ordering::Relaxed);
        for _ in 0..200 {
            tunnel.poll();
            host.poll();
            if state.lock().unwrap().sink.len() >= 8 {
                break;
            }
            crate::testscale::idle_pause();
        }
        assert_eq!(
            state.lock().unwrap().sink,
            b"AAAABBBB",
            "the retained blocks must reach the backend in order"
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
            crate::testscale::idle_pause();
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
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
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
            crate::testscale::idle_pause();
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
                    kind: "Shadowsocks".into(),
                    host: node_host.into(),
                    port: node_port.parse().expect("node port"),
                    password: "shadowcore-interop".into(),
                    method,
                    forward: false,
                    tls: false,
                    sni: String::new(),
                    cert: String::new(),
                    ..Default::default()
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
        let deadline = Instant::now() + crate::testscale::dur_secs(20 as u64);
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
            crate::testscale::idle_pause();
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
        // A body of ramp bytes, so a wrong byte would show up as well as a
        // missing one.
        let body: Vec<u8> = (0..TOTAL).map(|i| (i * 7) as u8).collect();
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
                            kind: "Shadowsocks".into(),
                            host: host.into(),
                            port: port.parse().expect("node port"),
                            password: "shadowcore-interop".into(),
                            method,
                            forward: false,
                            tls: false,
                            sni: String::new(),
                            cert: String::new(),
                            ..Default::default()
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
        while received < TOTAL {
            assert!(
                Instant::now() < deadline,
                "stalled at {received} of {TOTAL}"
            );
            tunnel.poll();
            host.poll();
            if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                for b in &buf[..n] {
                    if received < TOTAL {
                        if *b != body[received] {
                            body_ok = false;
                        }
                        received += 1;
                    }
                }
            }
        }
        assert_eq!(received, TOTAL, "the origin's bytes did not all arrive");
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
                            kind: "Shadowsocks".into(),
                            host: host.into(),
                            port: port.parse().expect("node port"),
                            password: "shadowcore-interop".into(),
                            method,
                            forward: false,
                            tls: false,
                            sni: String::new(),
                            cert: String::new(),
                            ..Default::default()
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
                    kind: "Shadowsocks".into(),
                    host: node_host.into(),
                    port: node_port.parse().expect("node port"),
                    password: "shadowcore-interop".into(),
                    method,
                    forward: false,
                    tls: false,
                    sni: String::new(),
                    cert: String::new(),
                    ..Default::default()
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
            let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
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
        // The last FIN is a real socket event — bound the wait on wall time,
        // not on a poll count a starved scheduler can stretch arbitrarily.
        let retire_deadline = Instant::now() + crate::testscale::dur_secs(10);
        while tunnel.finished() != rounds && Instant::now() < retire_deadline {
            tunnel.poll();
            host.poll();
            crate::testscale::idle_pause();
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
        let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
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
            crate::testscale::idle_pause();
        }
    }

    /// `TcpMaxReadLength.v2` — a set cap shrinks each backend read's
    /// collection (`readDataWithTimeout:…maxLength:` fires early) without
    /// losing bytes: a body far larger than the cap still arrives whole.
    #[test]
    fn a_set_max_read_length_delivers_in_smaller_reads() {
        let body = "X".repeat(8 * 1024);
        let (origin, origin_port) = spawn_origin_body(body.as_bytes().to_vec());
        let expected_len = format!(
            "HTTP/1.0 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
            body.len()
        )
        .len()
            + body.len();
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
            origin_port,
        );
        tunnel.set_max_read_length(97);
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let a = host.connect(40001, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, a);
        host.tcp(a)
            .send_slice(format!("GET / HTTP/1.0\r\nHost: {origin}\r\n\r\n").as_bytes())
            .unwrap();

        let mut got = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
        while got.len() < expected_len {
            assert!(
                Instant::now() < deadline,
                "capped read stalled at {} of {expected_len} bytes",
                got.len()
            );
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 16384];
            if let Ok(n) = host.tcp(a).recv_slice(&mut buf) {
                got.extend_from_slice(&buf[..n]);
            }
            crate::testscale::idle_pause();
        }
        assert!(
            got.windows(body.len()).any(|w| w == body.as_bytes()),
            "the capped flow did not deliver the body intact ({} bytes)",
            got.len()
        );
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
        tunnel.intercept_udp(
            "127.0.0.1:9".parse().expect("an address"),
            53,
            udp::Gates::default(),
            None,
            None,
        );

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
                _ => crate::testscale::idle_pause(),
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

        fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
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
            let s = TcpStream::connect(("127.0.0.1", port))?;
            s.set_nodelay(true).ok();
            Ok(Box::new(TcpStreamBox::new(s)))
        }
    }

    /// A fake address is handed back the name it stands for, and the name is what the
    /// outbound dials: `isFakeIp` -> `domainOfAddress:` -> `isDomain = 1` on the accept
    /// path, so the exit node resolves it and the answer a client sees stays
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
        tunnel.intercept_udp(
            "127.0.0.1:9".parse().expect("an address"),
            53,
            udp::Gates::default(),
            None,
            None,
        );
        let fake = {
            let mut entry = tunnel.udp().expect("installed").lock().expect("lock");
            let assigned = entry.pool_mut().assign("api.example");
            assigned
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
        let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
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
            crate::testscale::idle_pause();
        }

        assert_eq!(
            recorder.targets(),
            vec![format!("api.example:{origin_port}")],
            "the tunnel asked for the name the fake address stood for, not the address"
        );
    }

    /// `routingRuleOfDomain:ip:port:` says REJECT for the destination, and the
    /// flow dies before any dial - the same reset the unmapped fake address
    /// gets, with the rule's name in the reason.
    #[test]
    fn a_reject_rule_refuses_the_flow_without_dialling() {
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
        let banned: Ipv4Addr = "203.0.113.66".parse().expect("an address");
        let rules =
            crate::rules::load(&format!("IP-CIDR,{banned}/32,REJECT\nFINAL,PROXY")).expect("rules");
        tunnel.set_rules(Arc::new(rules));

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let _a = host.connect(40001, SocketAddr::from((banned, origin_port)));
        for _ in 0..50 {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(2));
        }
        assert!(
            recorder.targets().is_empty(),
            "nothing was dialled: {:?}",
            recorder.targets()
        );
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "the reason names the rule: {:?}",
            tunnel.refusals()
        );
    }

    /// `routingRuleOfDomain:ip:port:` says DIRECT: the flow is carried by the
    /// direct backend, not the configured one - and the recorders prove which
    /// side was asked.
    #[test]
    fn a_direct_rule_is_carried_by_the_direct_backend() {
        const BODY: &str = "SHADOWCORE_DIRECT";
        let (_origin, origin_port) = spawn_origin(BODY);
        let proxy_recorder = Recorder::new();
        let direct_recorder = Recorder::new();
        let backend: Arc<dyn Backend> = Arc::clone(&proxy_recorder) as Arc<dyn Backend>;
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let allowed: Ipv4Addr = "203.0.113.77".parse().expect("an address");
        let rules = crate::rules::load(&format!("IP-CIDR,{allowed}/32,DIRECT\nFINAL,PROXY"))
            .expect("rules");
        tunnel.set_rules(Arc::new(rules));
        tunnel.set_direct_backend(Arc::clone(&direct_recorder) as Arc<dyn Backend>);

        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let a = host.connect(40001, SocketAddr::from((allowed, origin_port)));
        drive_until_accepted(&mut tunnel, &mut host, 1, a);
        host.tcp(a).send_slice(b"hi").expect("send");

        let mut got = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
        while !got.ends_with(BODY.as_bytes()) {
            assert!(
                Instant::now() < deadline,
                "stalled: {:?}",
                tunnel.refusals()
            );
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            if let Ok(n) = host.tcp(a).recv_slice(&mut buf) {
                got.extend_from_slice(&buf[..n]);
            }
            crate::testscale::idle_pause();
        }
        assert_eq!(
            direct_recorder.targets(),
            vec![format!("{allowed}:{origin_port}")],
            "the direct backend was asked for the destination"
        );
        assert!(
            proxy_recorder.targets().is_empty(),
            "the configured backend was not: {:?}",
            proxy_recorder.targets()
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
        tunnel.intercept_udp(
            "127.0.0.1:9".parse().expect("an address"),
            53,
            udp::Gates::default(),
            None,
            None,
        );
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
        let a = host.connect(40001, SocketAddr::from((black_hole, origin_port)));
        for _ in 0..50 {
            tunnel.poll();
            host.poll();
            crate::testscale::idle_pause();
            if host.tcp(a).state() == tcp::State::Closed {
                break;
            }
        }

        // `rejectTCPPacket4:` answers the SYN with a crafted RST at the
        // dispatch layer — the socket is refused before it ever
        // establishes, not accepted and closed after.
        assert_eq!(
            host.tcp(a).state(),
            tcp::State::Closed,
            "the black hole answers RST, not a handshake"
        );
        assert_eq!(
            tunnel.accepted(),
            0,
            "no flow is opened for a reserved address"
        );
        assert!(recorder.targets().is_empty(), "and nothing is dialled");
    }

    /// Build a tunnel plus client-side stack the way every rule test does:
    /// a recorder backend, rules from `conf`, and a `Net` the client
    /// connection lives on.
    fn rig(
        conf: &str,
        origin_port: u16,
    ) -> (
        Tunnel<loopback::Endpoint>,
        Net<loopback::Endpoint>,
        Arc<Recorder>,
    ) {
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
        let rules = crate::rules::load(conf).expect("rules");
        tunnel.set_rules(Arc::new(rules));
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        (tunnel, host, recorder)
    }

    /// Drive both stacks until the flow resolves or `ms` pass.
    fn drive_ms(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        ms: u64,
    ) {
        let deadline = Instant::now() + crate::testscale::dur_ms(ms as u64);
        while Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            std::thread::sleep(Duration::from_millis(1));
        }
    }

    /// A minimal TLS ClientHello carrying `server_name` = `name` — the
    /// same wire shape `tcp_sniff` tests build.
    fn client_hello(name: &str) -> Vec<u8> {
        let sni = name.as_bytes();
        let sni_ext = [
            0x00,
            0x00, // server_name
            (((sni.len() + 5) >> 8) as u8),
            (sni.len() + 5) as u8,
            (((sni.len() + 3) >> 8) as u8),
            (sni.len() + 3) as u8,
            0x00, // host_name
            ((sni.len() >> 8) as u8),
            sni.len() as u8,
        ];
        let mut body = vec![0x03, 0x03]; // TLS 1.2
        body.extend_from_slice(&[0xAA; 32]); // random
        body.push(0); // session id
        body.extend_from_slice(&[0, 2, 0xC0, 0x2F]); // cipher suites
        body.extend_from_slice(&[1, 0]); // compression
        let ext_len = (sni_ext.len() + sni.len()) as u16;
        body.extend_from_slice(&[(ext_len >> 8) as u8, ext_len as u8]);
        body.extend_from_slice(&sni_ext);
        body.extend_from_slice(sni);
        let hs_len = body.len() as u32;
        let mut hs = vec![
            0x01,
            (hs_len >> 16) as u8,
            (hs_len >> 8) as u8,
            hs_len as u8,
        ];
        hs.extend_from_slice(&body);
        let mut rec = vec![0x16, 0x03, 0x01, (hs.len() >> 8) as u8, hs.len() as u8];
        rec.extend_from_slice(&hs);
        rec
    }

    /// `tcpClientDidReceiveData:`'s flag-4 arm end to end: a raw-IP flow
    /// carrying `Host: sniffed.test` consults the url-tier on the sniffed
    /// name — the DOMAIN rule's REJECT answers it, and no dial happens.
    /// The same flow without the match sails to the backend, proving the
    /// consult — not the destination — decided.
    #[test]
    fn an_http_host_sniff_consults_the_sniffed_name() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_SNIFF");
        let dst: Ipv4Addr = "203.0.113.88".parse().expect("an address");
        let (mut tunnel, mut host, recorder) =
            rig("DOMAIN,sniffed.test,REJECT\nFINAL,PROXY", origin_port);

        // The matching Host: refused by the sniffed name's rule.
        let a = host.connect(40001, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /p HTTP/1.1\r\nHost: sniffed.test\r\n\r\n")
            .expect("send");
        drive_ms(&mut tunnel, &mut host, 400);
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "the sniffed name's rule refused: {:?}",
            tunnel.refusals()
        );
        assert!(
            recorder.targets().is_empty(),
            "nothing was dialled: {:?}",
            recorder.targets()
        );

        // The same destination with a different Host: proxied through —
        // the consult ran on the header, not the address.
        let b = host.connect(40002, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, b);
        host.tcp(b)
            .send_slice(b"GET /p HTTP/1.1\r\nHost: other.test\r\n\r\n")
            .expect("send");
        let deadline = Instant::now() + crate::testscale::dur_secs(15 as u64);
        while recorder.targets().is_empty() && Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            crate::testscale::idle_pause();
        }
        assert_eq!(
            recorder.targets(),
            vec![format!("other.test:{origin_port}")],
            "the sniffed host is what the backend is asked for"
        );
    }

    /// The TLS arm (`matchRequestWithState:2`): a ClientHello's SNI feeds
    /// the domain consult on a flow whose destination is a bare address.
    #[test]
    fn a_tls_sni_sniff_consults_the_domain_rules() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_SNI");
        let dst: Ipv4Addr = "203.0.113.89".parse().expect("an address");
        let (mut tunnel, mut host, recorder) =
            rig("DOMAIN-SUFFIX,sni.test,REJECT\nFINAL,PROXY", origin_port);
        let a = host.connect(40003, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(&client_hello("www.sni.test"))
            .expect("send");
        drive_ms(&mut tunnel, &mut host, 400);
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "the SNI's suffix rule refused: {:?}",
            tunnel.refusals()
        );
        assert!(
            recorder.targets().is_empty(),
            "nothing was dialled: {:?}",
            recorder.targets()
        );
    }

    /// Bytes that are neither an HTTP head nor a ClientHello fail both
    /// sniffers at once — `matchRequestWithState:0` consults on the
    /// destination without waiting out the match timer.
    #[test]
    fn an_opaque_flow_consults_on_the_destination_at_once() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_OPAQUE");
        let dst: Ipv4Addr = "203.0.113.90".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig(
            &format!("IP-CIDR,{dst}/32,REJECT\nFINAL,PROXY"),
            origin_port,
        );
        let a = host.connect(40004, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        // `\x01` is neither a method byte nor a TLS record type — both
        // sniffers fail on the spot and the ip consult runs immediately.
        host.tcp(a).send_slice(b"\x01\x02opaque").expect("send");
        drive_ms(&mut tunnel, &mut host, 400);
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "the ip rule refused: {:?}",
            tunnel.refusals()
        );
        assert!(recorder.targets().is_empty());
    }

    /// Wait until the SYN has been adopted — the consult now waits on the
    /// first payload, so `accepted` only moves once bytes arrive; the
    /// established client state is the signal that the pending flow exists.
    fn drive_until_accepted_pending(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        handle: smoltcp::iface::SocketHandle,
    ) {
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if host.tcp(handle).state() == tcp::State::Established {
                return;
            }
            crate::testscale::idle_pause();
        }
        panic!(
            "the connection never established: {:?}",
            host.tcp(handle).state()
        );
    }

    /// Drain everything the client socket hands back until it closes or
    /// `ms` pass — the refusal responses arrive without a remote flow.
    fn drive_recv(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        handle: smoltcp::iface::SocketHandle,
        ms: u64,
    ) -> Vec<u8> {
        let mut received = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_ms(ms as u64);
        while Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            match host.tcp(handle).recv_slice(&mut buf) {
                Ok(0) => {}
                Ok(n) => {
                    received.extend_from_slice(&buf[..n]);
                    crate::testscale::idle_progress();
                }
                Err(_) => {}
            }
            // `CloseWait` is the remote's FIN already arrived — the recv
            // queue above is drained by then, so waiting longer adds nothing.
            if matches!(
                host.tcp(handle).state(),
                tcp::State::Closed | tcp::State::CloseWait
            ) {
                break;
            }
            crate::testscale::idle_pause();
        }
        received
    }

    /// `rejectWithResult:` on the flag-`0x1000` path: an HTTP-sniffed flow
    /// refused by `REJECT-IMG` gets the binary's canned GIF response —
    /// 200 + `image/gif` + the 1x1 pixel — then `Connection: close`.
    #[test]
    fn a_reject_img_flow_gets_the_gif_response() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_REJECT");
        let dst: Ipv4Addr = "203.0.113.91".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig(
            "DOMAIN-SUFFIX,img.test,REJECT-IMG\nFINAL,PROXY",
            origin_port,
        );
        let a = host.connect(40010, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /p HTTP/1.1\r\nHost: ads.img.test\r\n\r\n")
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 2000);
        let text = String::from_utf8_lossy(&received);
        assert!(text.starts_with("HTTP/1.1 200 OK"), "{text:?}");
        assert!(
            text.contains("Content-Type: image/gif"),
            "the reject variant typed the response: {text:?}"
        );
        assert!(
            text.contains("Connection: close"),
            "the response closes: {text:?}"
        );
        assert!(
            received.windows(6).any(|w| w == b"GIF89a"),
            "the 1x1 gif payload is on the wire"
        );
        assert!(recorder.targets().is_empty(), "nothing was dialled");
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "{:?}",
            tunnel.refusals()
        );
    }

    /// Bare `REJECT` (subtype 0) on an HTTP consult answers `reject200Data`
    /// — 200 + text/plain + empty body — not a bare reset.
    #[test]
    fn a_bare_reject_on_http_answers_two_hundred_empty() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_REJECT2");
        let dst: Ipv4Addr = "203.0.113.92".parse().expect("an address");
        let (mut tunnel, mut host, recorder) =
            rig("DOMAIN,dead.test,REJECT\nFINAL,PROXY", origin_port);
        let a = host.connect(40011, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /x HTTP/1.1\r\nHost: dead.test\r\n\r\n")
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 2000);
        let text = String::from_utf8_lossy(&received);
        assert!(text.starts_with("HTTP/1.1 200 OK"), "{text:?}");
        assert!(text.contains("Content-Type: text/plain"), "{text:?}");
        assert!(text.contains("Content-Length: 0"), "{text:?}");
        assert!(recorder.targets().is_empty());
    }

    /// `REJECT-DROP` never reaches `rejectDataWithResult:`'s payload arms —
    /// the consult lands `flags |= 0x4000` and the flow just eats bytes.
    /// The client sees an open, silent connection.
    #[test]
    fn a_reject_drop_flow_swallows_everything() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_DROP");
        let dst: Ipv4Addr = "203.0.113.93".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig(
            "DOMAIN-SUFFIX,drop.test,REJECT-DROP\nFINAL,PROXY",
            origin_port,
        );
        let a = host.connect(40012, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /p HTTP/1.1\r\nHost: ads.drop.test\r\n\r\n")
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 500);
        assert!(
            received.is_empty(),
            "the swallow path never answers: {:?}",
            String::from_utf8_lossy(&received)
        );
        assert_eq!(
            host.tcp(a).state(),
            tcp::State::Established,
            "the connection stays open — a black hole, not a reset"
        );
        // More bytes later are still eaten.
        host.tcp(a).send_slice(b"more data").expect("send");
        let more = drive_recv(&mut tunnel, &mut host, a, 200);
        assert!(more.is_empty());
        assert!(recorder.targets().is_empty());
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "{:?}",
            tunnel.refusals()
        );
    }

    /// `redirect:` — a URL-REWRITE decision answered to the client as a
    /// canned `302 Found` (GET) naming the rewritten url — no dial.
    #[test]
    fn a_redirect_rule_answers_the_302_itself() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_REDIR");
        let dst: Ipv4Addr = "203.0.113.95".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig(
            "[URL Rewrite]\n^http://rd\\.test.* http://cdn.test/p 302\n[Rule]\nFINAL,PROXY",
            origin_port,
        );
        let a = host.connect(40014, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /x HTTP/1.1\r\nHost: rd.test\r\n\r\n")
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 2000);
        let text = String::from_utf8_lossy(&received);
        assert!(
            text.starts_with("HTTP/1.1 302 Found"),
            "GET gets the 302 shape: {text:?}"
        );
        assert!(
            text.contains("Location: http://cdn.test/p"),
            "the rewritten url is the Location: {text:?}"
        );
        assert!(text.contains("Content-Length: 1"), "{text:?}");
        assert!(recorder.targets().is_empty(), "redirects never dial");
    }

    /// `rewriteRequestWithUrl:` — a non-302 `[URL Rewrite]` match: the
    /// pending head is rewritten before forwarding (path replaced, Host
    /// re-pointed), and the dial lands on the rewrite's host:port — the
    /// flag-0x8000 hop to a different origin entirely. The echo origin
    /// returns the request bytes it got, so the rewrite itself is on
    /// the wire.
    #[test]
    fn a_url_rewrite_rule_rewrites_and_repoints_the_dial() {
        // An origin that answers with the request bytes it received.
        let l = TcpListener::bind("127.0.0.1:0").expect("bind origin");
        let origin_port = l.local_addr().expect("origin addr").port();
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                std::thread::spawn(move || {
                    let mut buf = Vec::new();
                    let mut chunk = [0u8; 4096];
                    // Read until the head terminator arrives.
                    for _ in 0..64 {
                        match s.read(&mut chunk) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                buf.extend_from_slice(&chunk[..n]);
                                if buf.windows(4).any(|w| w == b"\r\n\r\n") {
                                    break;
                                }
                            }
                        }
                    }
                    let _ = s.write_all(&buf);
                    let _ = s.flush();
                });
            }
        });
        let dst: Ipv4Addr = "203.0.113.96".parse().expect("an address");
        // HEADER is the one non-redirect `isRewrite` policy — the
        // substitution's url lands on the result and drives the byte
        // rewrite; routing still comes from the wrapped inner decision.
        let (mut tunnel, mut host, recorder) = rig(
            &format!(
                "[URL Rewrite]\n^http://old\\.test.* http://rw.test:{origin_port}/new HEADER\n[Rule]\nFINAL,PROXY"
            ),
            origin_port,
        );
        let a = host.connect(40015, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /old HTTP/1.1\r\nHost: old.test\r\nConnection: keep-alive\r\n\r\n")
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 4000);
        assert_eq!(
            recorder.targets(),
            vec![format!("rw.test:{origin_port}")],
            "the rewrite's host:port is what the backend dialled: {:?}",
            recorder.targets()
        );
        let echoed = String::from_utf8_lossy(&received);
        assert!(
            echoed.starts_with("GET /new HTTP/1.1"),
            "the path tail replaced the target: {echoed:?}"
        );
        assert!(
            echoed.contains("Host: rw.test\r\n"),
            "the changed host rewrote the Host header: {echoed:?}"
        );
        // `/old` is origin-form → `skip` — the Connection/Upgrade family
        // survives; only the ungated proxy-* names would still die.
        assert!(
            echoed.contains("Connection: keep-alive"),
            "skip keeps the hop line on an origin-form head: {echoed:?}"
        );
    }

    /// The same rule on an absolute-form target: skip stays off, so the
    /// hop headers die on the wire — plus the target normalization is
    /// the ctx.url replace, not the urlparse arm.
    #[test]
    fn a_url_rewrite_on_absolute_form_strips_hop_headers() {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind origin");
        let origin_port = l.local_addr().expect("origin addr").port();
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                std::thread::spawn(move || {
                    let mut buf = Vec::new();
                    let mut chunk = [0u8; 4096];
                    for _ in 0..64 {
                        match s.read(&mut chunk) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                buf.extend_from_slice(&chunk[..n]);
                                if buf.windows(4).any(|w| w == b"\r\n\r\n") {
                                    break;
                                }
                            }
                        }
                    }
                    let _ = s.write_all(&buf);
                    let _ = s.flush();
                });
            }
        });
        let dst: Ipv4Addr = "203.0.113.97".parse().expect("an address");
        let (mut tunnel, mut host, _recorder) = rig(
            &format!(
                "[URL Rewrite]\n^http://old\\.test.* http://rw.test:{origin_port}/new HEADER\n[Rule]\nFINAL,PROXY"
            ),
            origin_port,
        );
        let a = host.connect(40016, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET http://old.test/old HTTP/1.1\r\nHost: old.test\r\nConnection: keep-alive\r\nTE: trailers\r\n\r\n")
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 4000);
        let echoed = String::from_utf8_lossy(&received);
        assert!(
            echoed.starts_with("GET /new HTTP/1.1"),
            "ctx.url replaced the whole target span: {echoed:?}"
        );
        assert!(echoed.contains("Host: rw.test\r\n"), "{echoed:?}");
        assert!(
            !echoed.contains("Connection:") && !echoed.contains("TE:"),
            "no skip on an absolute target — the hop lines died: {echoed:?}"
        );
    }

    /// REJECT on a flow that never produced an HTTP head — the SNI arm —
    /// hits the `isRejectDrop ? 0x4000 : close` branch: plain close, no
    /// response bytes at all.
    #[test]
    fn a_sni_reject_closes_without_a_body() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_SNIRJ");
        let dst: Ipv4Addr = "203.0.113.94".parse().expect("an address");
        let (mut tunnel, mut host, recorder) =
            rig("DOMAIN-SUFFIX,sni.test,REJECT\nFINAL,PROXY", origin_port);
        let a = host.connect(40013, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(&client_hello("x.sni.test"))
            .expect("send");
        let received = drive_recv(&mut tunnel, &mut host, a, 2000);
        assert!(
            received.is_empty(),
            "no HTTP bytes for a non-HTTP flow: {:?}",
            String::from_utf8_lossy(&received)
        );
        assert!(recorder.targets().is_empty());
        assert!(
            tunnel.refusals().iter().any(|r| r.contains("REJECT")),
            "{:?}",
            tunnel.refusals()
        );
    }

    /// A keep-alive origin: each `\r\n\r\n`-terminated head gets a 200
    /// with a two-byte body, and the connection stays open — the
    /// response writes re-arm the pipeline cycle in the tunnel.
    fn spawn_keepalive_origin() -> u16 {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind keepalive");
        let port = l.local_addr().expect("keepalive addr").port();
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                std::thread::spawn(move || {
                    let mut buf = Vec::new();
                    let mut tmp = [0u8; 4096];
                    loop {
                        match s.read(&mut tmp) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                buf.extend_from_slice(&tmp[..n]);
                                if buf.windows(4).any(|w| w == b"\r\n\r\n") {
                                    buf.clear();
                                    let _ = s.write_all(
                                        b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nOK",
                                    );
                                    let _ = s.flush();
                                }
                            }
                        }
                    }
                });
            }
        });
        port
    }

    /// Collect client bytes until `want` responses have arrived or the
    /// deadline hits.
    fn pump_responses(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        handle: smoltcp::iface::SocketHandle,
        want: usize,
    ) -> Vec<u8> {
        let mut got = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(30 as u64);
        loop {
            let responses = got
                .windows(b"HTTP/1.1".len())
                .filter(|w| *w == b"HTTP/1.1")
                .count();
            if responses >= want {
                return got;
            }
            assert!(
                Instant::now() < deadline,
                "stalled with {} of {want} responses: refusals {:?}",
                responses,
                tunnel.refusals()
            );
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            if let Ok(n) = host.tcp(handle).recv_slice(&mut buf) {
                got.extend_from_slice(&buf[..n]);
                crate::testscale::idle_progress();
            }
            crate::testscale::idle_pause();
        }
    }

    /// `processPipelineLocalData:` — a head completing after a response
    /// re-consults (`flags & 0x1048`); the same host and backend reuse
    /// the socket, so one dial carries both heads.
    #[test]
    fn a_pipelined_head_reconsults_and_reuses_the_socket() {
        let origin_port = spawn_keepalive_origin();
        let dst: Ipv4Addr = "203.0.113.95".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig("FINAL,PROXY", origin_port);
        let a = host.connect(40014, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /1 HTTP/1.1\r\nHost: a.test\r\n\r\n")
            .expect("head1");
        let _ = pump_responses(&mut tunnel, &mut host, a, 1);
        host.tcp(a)
            .send_slice(b"GET /2 HTTP/1.1\r\nHost: a.test\r\n\r\n")
            .expect("head2");
        let got = pump_responses(&mut tunnel, &mut host, a, 1);
        assert_eq!(
            recorder.targets(),
            vec![format!("a.test:{origin_port}")],
            "one dial carried both requests: {:?}",
            String::from_utf8_lossy(&got)
        );
    }

    /// `parsePipelineRequestWithData:`'s moved-host arm — the endpoint
    /// changed, so `backendCloseSocket` fires and the head re-dials on a
    /// fresh connection while the client keeps its socket.
    #[test]
    fn a_pipelined_host_change_redials() {
        let origin_port = spawn_keepalive_origin();
        let dst: Ipv4Addr = "203.0.113.96".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig("FINAL,PROXY", origin_port);
        let a = host.connect(40015, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /1 HTTP/1.1\r\nHost: a.test\r\n\r\n")
            .expect("head1");
        let _ = pump_responses(&mut tunnel, &mut host, a, 1);
        host.tcp(a)
            .send_slice(b"GET /2 HTTP/1.1\r\nHost: b.test\r\n\r\n")
            .expect("head2");
        let _ = pump_responses(&mut tunnel, &mut host, a, 1);
        assert_eq!(
            recorder.targets(),
            vec![
                format!("a.test:{origin_port}"),
                format!("b.test:{origin_port}")
            ],
            "the moved head re-dialled: {:?}",
            recorder.targets()
        );
    }

    /// `regex.url` — a url-rule hit stores the *request* url on the
    /// result, so an identical pipelined head bypasses the host gate
    /// (LABEL_17) and rides the same socket even though the rewrite
    /// moved the endpoint. Comparing the rewrite target instead — the
    /// old `rule_url` misuse — falls to `lastHost != host` and
    /// redials.
    #[test]
    fn a_pipelined_repeat_of_a_rewritten_request_reuses_the_socket() {
        let origin_port = spawn_keepalive_origin();
        let dst: Ipv4Addr = "203.0.113.98".parse().expect("an address");
        let (mut tunnel, mut host, recorder) = rig(
            &format!(
                "[URL Rewrite]\n^http://old\\.test.* http://rw.test:{origin_port}/new HEADER\n[Rule]\nFINAL,PROXY"
            ),
            origin_port,
        );
        let a = host.connect(40017, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /old HTTP/1.1\r\nHost: old.test\r\n\r\n")
            .expect("head1");
        let _ = pump_responses(&mut tunnel, &mut host, a, 1);
        host.tcp(a)
            .send_slice(b"GET /old HTTP/1.1\r\nHost: old.test\r\n\r\n")
            .expect("head2");
        let _ = pump_responses(&mut tunnel, &mut host, a, 1);
        assert_eq!(
            recorder.targets(),
            vec![format!("rw.test:{origin_port}")],
            "the identical pipelined request rides the rewritten socket: {:?}",
            recorder.targets()
        );
    }

    /// A refused pipeline consult writes the typed reject bytes to the
    /// client and the flow ends — no second dial.
    #[test]
    fn a_pipelined_reject_answers_the_client() {
        let origin_port = spawn_keepalive_origin();
        let dst: Ipv4Addr = "203.0.113.97".parse().expect("an address");
        let (mut tunnel, mut host, recorder) =
            rig("DOMAIN-SUFFIX,b.test,REJECT-IMG\nFINAL,PROXY", origin_port);
        let a = host.connect(40016, SocketAddr::from((dst, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET /1 HTTP/1.1\r\nHost: a.test\r\n\r\n")
            .expect("head1");
        let _ = pump_responses(&mut tunnel, &mut host, a, 1);
        host.tcp(a)
            .send_slice(b"GET /2 HTTP/1.1\r\nHost: b.test\r\n\r\n")
            .expect("head2");
        let got = drive_recv(&mut tunnel, &mut host, a, 2000);
        assert_eq!(
            recorder.targets(),
            vec![format!("a.test:{origin_port}")],
            "the refused head never dialled"
        );
        assert!(
            got.windows(8).any(|w| w == b"HTTP/1.1"),
            "the canned response reached the client: {:?}",
            String::from_utf8_lossy(&got)
        );
    }

    /// A rig with the UDP side installed — the pool exists, so the
    /// intercept address (base+3) accepts TCP. Returns it too.
    fn rig_proxy(
        conf: &str,
        origin_port: u16,
    ) -> (
        Tunnel<loopback::Endpoint>,
        Net<loopback::Endpoint>,
        Arc<Recorder>,
        Ipv4Addr,
    ) {
        let (mut tunnel, host, recorder) = rig(conf, origin_port);
        tunnel.intercept_udp(
            "127.0.0.1:9".parse().expect("an address"),
            53,
            udp::Gates::default(),
            None,
            None,
        );
        let gw = tunnel
            .udp()
            .expect("installed")
            .lock()
            .expect("lock")
            .pool()
            .gateway_address();
        (tunnel, host, recorder, gw)
    }

    /// `rig` plus a dual-stack peer and the UDP pool — the v4-mapped v6
    /// arm needs the peer to emit real `::ffff:` datagrams. The tunnel
    /// stack only owns its v4; the default v6 routes below are what put
    /// the `::ffff:` replies back on the point-to-point link.
    fn rig_mapped(
        conf: &str,
        origin_port: u16,
    ) -> (
        Tunnel<loopback::Endpoint>,
        Net<loopback::Endpoint>,
        Arc<Recorder>,
    ) {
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
        let rules = crate::rules::load(conf).expect("rules");
        tunnel.set_rules(Arc::new(rules));
        tunnel.intercept_udp(
            "127.0.0.1:9".parse().expect("an address"),
            53,
            udp::Gates::default(),
            None,
            None,
        );
        assert!(tunnel
            .net
            .add_default_route_v6("fd00::1".parse().expect("a v6 address")));
        let mut host = Net::with_addrs(
            host_dev,
            &[
                (
                    IpAddress::Ipv4(Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]).into()),
                    24,
                ),
                (
                    IpAddress::Ipv6("fd00::1".parse().expect("a v6 address")),
                    64,
                ),
            ],
            crate::net::MTU,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        assert!(host.add_default_route_v6("fd00::2".parse().expect("a v6 address")));
        (tunnel, host, recorder)
    }

    /// An echo server — after the 200 a CONNECT tunnel relays these
    /// bytes untouched in both directions.
    fn spawn_echo() -> u16 {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind echo");
        let port = l.local_addr().expect("echo addr").port();
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                std::thread::spawn(move || {
                    let mut buf = [0u8; 4096];
                    loop {
                        match s.read(&mut buf) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                if s.write_all(&buf[..n]).is_err() {
                                    break;
                                }
                            }
                        }
                    }
                });
            }
        });
        port
    }

    /// `parseHTTPProxyRequestWithData:`'s `hasPrefix:@"/"` arm — a bare
    /// origin-form head on the intercept address answers
    /// `sendNetworkUsage`'s 200 + JSON, then closes.
    #[test]
    fn the_usage_page_answers_on_the_intercept_address() {
        let (mut tunnel, mut host, recorder, gw) = rig_proxy("FINAL,PROXY", 80);
        let a = host.connect(40020, SocketAddr::from((gw, 80)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
            .expect("usage request");
        let got = drive_recv(&mut tunnel, &mut host, a, 2000);
        let text = String::from_utf8_lossy(&got);
        assert!(text.starts_with("HTTP/1.1 200 OK"), "{text:?}");
        assert!(
            text.contains("\"directReqs\"")
                && text.contains("\"proxyInBytes\"")
                && text.contains("\"startTime\""),
            "the stats dict serialized: {text:?}"
        );
        assert!(recorder.targets().is_empty(), "the page dialled nothing");
    }

    /// `parseHTTPConnectRequest` — a CONNECT on the intercept address
    /// consults the host tier, dials, writes
    /// `sendContinueMessage`'s 200, and relays opaquely afterwards.
    #[test]
    fn a_connect_on_the_intercept_tunnels_the_bytes() {
        let echo_port = spawn_echo();
        let (mut tunnel, mut host, recorder, gw) = rig_proxy("FINAL,PROXY", 443);
        let a = host.connect(40021, SocketAddr::from((gw, 443)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(format!("CONNECT x.test:{echo_port} HTTP/1.1\r\n\r\n").as_bytes())
            .expect("connect head");
        let got = drive_recv(&mut tunnel, &mut host, a, 2000);
        assert!(
            got.starts_with(b"HTTP/1.1 200 Connection established"),
            "the 200 continue: {:?}",
            String::from_utf8_lossy(&got)
        );
        assert_eq!(
            recorder.targets(),
            vec![format!("x.test:{echo_port}")],
            "the CONNECT target dialled"
        );
        // Post-200 bytes are the opaque tunnel — the head never
        // forwarded, and neither does the response parser matter.
        host.tcp(a)
            .send_slice(b"\xde\xad\xbe\xefPING")
            .expect("opaque bytes");
        let got = drive_recv(&mut tunnel, &mut host, a, 1500);
        assert!(
            got.windows(8).any(|w| w == b"\xde\xad\xbe\xefPING"),
            "the echo came back untouched: {got:?}"
        );
    }

    /// The absolute-form arm — `asyncMatchRuleWithBlock:` consults the
    /// head's url and the rewritten head forwards on the dial.
    #[test]
    fn an_absolute_form_request_through_the_intercept_dials() {
        let origin_port = spawn_keepalive_origin();
        let (mut tunnel, mut host, recorder, gw) = rig_proxy("FINAL,PROXY", 80);
        let a = host.connect(40022, SocketAddr::from((gw, 80)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(
                format!("GET http://x.test:{origin_port}/abs HTTP/1.1\r\nHost: x.test:{origin_port}\r\n\r\n")
                    .as_bytes(),
            )
            .expect("absolute request");
        let got = pump_responses(&mut tunnel, &mut host, a, 1);
        assert_eq!(
            recorder.targets(),
            vec![format!("x.test:{origin_port}")],
            "the url's host dialled"
        );
        assert!(
            got.windows(8).any(|w| w == b"HTTP/1.1"),
            "the origin answered: {:?}",
            String::from_utf8_lossy(&got)
        );
    }

    /// `rejectWithResult:` on a `0x80000` flow — a refused CONNECT still
    /// writes the typed reject bytes (the flag rides the `0x81000`
    /// mask), and no dial happens.
    #[test]
    fn a_rejected_connect_gets_the_typed_response() {
        let (mut tunnel, mut host, recorder, gw) =
            rig_proxy("DOMAIN-SUFFIX,b.test,REJECT\nFINAL,PROXY", 443);
        let a = host.connect(40023, SocketAddr::from((gw, 443)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"CONNECT b.test:443 HTTP/1.1\r\n\r\n")
            .expect("refused connect");
        let got = drive_recv(&mut tunnel, &mut host, a, 2000);
        assert!(
            got.windows(8).any(|w| w == b"HTTP/1.1"),
            "the typed reject reached the client: {:?}",
            String::from_utf8_lossy(&got)
        );
        assert!(recorder.targets().is_empty(), "a refused CONNECT dialled");
    }

    /// `sendUnavailableMessage` — the dial failing on a CONNECT answers
    /// the 503 rather than a bare reset (`flags & 0x80000` is set).
    #[test]
    fn a_connect_dial_failure_answers_503() {
        // This case verifies CONNECT's dial-error response. Declare its HTTP
        // fixture explicitly so a scheduling pause cannot spend the default
        // 10ms sniff window before the test has supplied the CONNECT head.
        let (mut tunnel, mut host, recorder, gw) =
            rig_proxy("force-http-engine-hosts = *\nFINAL,PROXY", 443);
        let a = host.connect(40024, SocketAddr::from((gw, 443)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        std::thread::sleep(Duration::from_millis(30));
        host.tcp(a)
            .send_slice(b"CONNECT dead.test:1 HTTP/1.1\r\n\r\n")
            .expect("failing connect");
        // The refused outbound dial is a real OS `connect` — on this box it
        // burns ~2s inside one `poll()` before the error comes back, so the
        // window has to cover the dial plus the flush that follows it.
        let got = drive_recv(&mut tunnel, &mut host, a, 8000);
        assert!(
            got.starts_with(b"HTTP/1.1 503 Service Unavailable"),
            "the 503: {:?} state={:?} refusals={:?} targets={:?}",
            String::from_utf8_lossy(&got),
            host.tcp(a).state(),
            tunnel.refusals(),
            recorder.targets()
        );
        assert_eq!(
            recorder.targets(),
            vec!["dead.test:1".to_string()],
            "the attempt was still recorded"
        );
    }

    /// `acceptTcp:`'s mapped-v6 arm — `addr[2] ∈ {0x0000FFFF,
    /// 0xFFFF0000}` sends the v4 tail through `domainOfAddress`: a
    /// member name resolves and the consult/dial run on the name,
    /// exactly like the native-v4 path.
    #[test]
    fn a_v4_mapped_fake_member_dials_by_its_name() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_MAPPED");
        let (mut tunnel, mut host, recorder) = rig_mapped(
            "DOMAIN-SUFFIX,example.test,PROXY\nFINAL,DIRECT",
            origin_port,
        );
        let fake = {
            let mut entry = tunnel.udp().expect("installed").lock().expect("lock");
            let assigned = entry.pool_mut().assign("mapped.example.test");
            assigned
        };
        let mapped: std::net::Ipv6Addr = format!("::ffff:{fake}").parse().expect("mapped v6");
        let a = host.connect(40040, SocketAddr::from((mapped, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET / HTTP/1.0\r\nHost: mapped.example.test\r\n\r\n")
            .expect("send the request");

        let mut got = Vec::new();
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
        while !got.ends_with(b"SHADOWCORE_MAPPED") {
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
            crate::testscale::idle_pause();
        }
        assert_eq!(
            recorder.targets(),
            vec![format!("mapped.example.test:{origin_port}")],
            "the tail's name, not the mapped literal, is what got dialled"
        );
    }

    /// `::ffff:` + base+3 — the intercept compare runs before the
    /// mapped rewrite, so the mapped form is never `0x400`; the tail is
    /// a reserved pool member, `domainOfAddress` comes back nil, and the
    /// client gets `tcp_close` (FIN), not `tcp_abort` (RST) and not the
    /// usage page.
    #[test]
    fn the_mapped_intercept_address_is_closed_not_proxied() {
        let (mut tunnel, mut host, recorder) = rig_mapped("FINAL,PROXY", 80);
        let gw = tunnel
            .udp()
            .expect("installed")
            .lock()
            .expect("lock")
            .pool()
            .gateway_address();
        let mapped: std::net::Ipv6Addr = format!("::ffff:{gw}").parse().expect("mapped v6");
        let a = host.connect(40041, SocketAddr::from((mapped, 80)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
            .expect("send the request");
        let got = drive_recv(&mut tunnel, &mut host, a, 3000);
        assert!(got.is_empty(), "no usage page on the mapped form: {got:?}");
        assert_eq!(
            host.tcp(a).state(),
            tcp::State::CloseWait,
            "the graceful tcp_close, not a reset: {:?}",
            host.tcp(a).state()
        );
        assert_eq!(tunnel.accepted(), 0, "no flow opened");
        assert!(recorder.targets().is_empty(), "and nothing dialled");
        assert!(
            !tunnel.refusals().is_empty(),
            "the invalid-dummy-ip refusal is recorded"
        );
    }

    /// `rejectTCPPacket6:` — the v6 dispatch resets the mapped black
    /// hole (`::ffff:` + base+4, either marker byte order) before lwIP
    /// sees it: a RST|ACK against the SYN, not an accept-then-close.
    #[test]
    fn the_mapped_black_hole_is_reset_at_dispatch() {
        let (mut tunnel, mut host, recorder) = rig_mapped("FINAL,PROXY", 80);
        let hole = tunnel
            .udp()
            .expect("installed")
            .lock()
            .expect("lock")
            .pool()
            .black_hole_address();
        let mapped: std::net::Ipv6Addr = format!("::ffff:{hole}").parse().expect("mapped v6");
        let a = host.connect(40043, SocketAddr::from((mapped, 443)));
        for _ in 0..500 {
            tunnel.poll();
            host.poll();
            if host.tcp(a).state() == tcp::State::Closed {
                break;
            }
            crate::testscale::idle_pause();
        }
        assert_eq!(
            host.tcp(a).state(),
            tcp::State::Closed,
            "the mapped black hole answers RST before Established: {:?}",
            host.tcp(a).state()
        );
        assert_eq!(tunnel.accepted(), 0, "no flow is opened");
        assert!(recorder.targets().is_empty(), "and nothing is dialled");
    }

    /// `::ffff:` + a real v4 — outside the pool the mapped tail is just
    /// the destination: the flow consults and dials on the v4 literal,
    /// host string and all.
    #[test]
    fn a_v4_mapped_real_address_is_a_plain_v4_flow() {
        let (_origin, origin_port) = spawn_origin("SHADOWCORE_MAPPED_V4");
        let (mut tunnel, mut host, recorder) = rig_mapped("FINAL,PROXY", origin_port);
        let mapped: std::net::Ipv6Addr = "::ffff:203.0.113.88".parse().expect("mapped v6");
        let a = host.connect(40042, SocketAddr::from((mapped, origin_port)));
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        host.tcp(a)
            .send_slice(b"GET / HTTP/1.0\r\nHost: 203.0.113.88\r\n\r\n")
            .expect("send the request");
        let got = drive_recv(&mut tunnel, &mut host, a, 3000);
        assert!(
            got.ends_with(b"SHADOWCORE_MAPPED_V4"),
            "the origin body came back: {got:?}"
        );
        assert_eq!(
            recorder.targets(),
            vec![format!("203.0.113.88:{origin_port}")],
            "the v4 tail is what got dialled"
        );
    }

    /// `netif_set_pretend_tcp` — the binary answers a SYN to ANY port,
    /// not just the one a listener was bound to. smoltcp has no
    /// port-wildcard listen, so the link holds the SYN one poll while a
    /// listener pair is bound for its port, then re-offers it: the
    /// client sees an ordinary handshake, slightly late.
    #[test]
    fn a_syn_to_an_unbound_port_is_accepted() {
        const BODY: &str = "SHADOWCORE_ANYPORT";
        let (origin, _origin_port) = spawn_origin(BODY);
        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        // Bound port 1 — a port the client never asks for. A port-bound
        // stack RSTs this flow; pretend_tcp holds the SYN and binds it.
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            1,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        assert_ne!(origin_addr.port(), 1, "the test needs an unbound port");
        let cli = host.connect(40000, origin_addr);
        drive_until_accepted_pending(&mut tunnel, &mut host, cli);
        let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\n\r\n");
        host.tcp(cli)
            .send_slice(request.as_bytes())
            .expect("send the request");
        let got = drive_recv(&mut tunnel, &mut host, cli, 3000);
        assert!(
            got.ends_with(BODY.as_bytes()),
            "the origin answered a SYN to a port nobody bound: {got:?}"
        );
    }

    /// Two flows to two different unbound ports, both in flight — the
    /// binary's one PCB sees every SYN; the clone binds a listener pair
    /// per new port and accepts each.
    #[test]
    fn flows_to_two_unbound_ports_both_accept() {
        let (origin_a, _) = spawn_origin("SHADOWCORE_PORT_A");
        let (origin_b, _) = spawn_origin("SHADOWCORE_PORT_B");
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
            1,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let a = host.connect(40000, origin_a.parse().expect("origin A"));
        let b = host.connect(40001, origin_b.parse().expect("origin B"));
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if host.tcp(a).state() == tcp::State::Established
                && host.tcp(b).state() == tcp::State::Established
            {
                break;
            }
            crate::testscale::idle_pause();
        }
        assert_eq!(
            (host.tcp(a).state(), host.tcp(b).state()),
            (tcp::State::Established, tcp::State::Established),
            "both ports should be live"
        );
        let request_a = format!("GET / HTTP/1.0\r\nHost: {origin_a}\r\n\r\n");
        let request_b = format!("GET / HTTP/1.0\r\nHost: {origin_b}\r\n\r\n");
        host.tcp(a)
            .send_slice(request_a.as_bytes())
            .expect("send A");
        host.tcp(b)
            .send_slice(request_b.as_bytes())
            .expect("send B");
        let got_a = drive_recv(&mut tunnel, &mut host, a, 3000);
        let got_b = drive_recv(&mut tunnel, &mut host, b, 3000);
        assert!(
            got_a.ends_with(b"SHADOWCORE_PORT_A"),
            "port A answered: {got_a:?}"
        );
        assert!(
            got_b.ends_with(b"SHADOWCORE_PORT_B"),
            "port B answered: {got_b:?}"
        );
    }

    /// Two SYNs to the same unbound port in one ingress batch — lwIP's
    /// backlog clone accepts both at once; the clone binds two spares
    /// per wanted port so both held SYNs land on the next poll.
    #[test]
    fn a_same_port_burst_is_accepted() {
        const BODY: &str = "SHADOWCORE_BURST";
        let (origin, _origin_port) = spawn_origin(BODY);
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
            1,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        // Both SYNs sit in the loopback queue before the tunnel's first
        // poll — the same-port burst the spare pair exists for.
        let a = host.connect(40000, origin_addr);
        let b = host.connect(40001, origin_addr);
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if host.tcp(a).state() == tcp::State::Established
                && host.tcp(b).state() == tcp::State::Established
            {
                break;
            }
            crate::testscale::idle_pause();
        }
        assert_eq!(
            (host.tcp(a).state(), host.tcp(b).state()),
            (tcp::State::Established, tcp::State::Established),
            "a same-port burst should not lose a connection"
        );
    }

    /// A second connection to a port whose first is mid-flow — the
    /// spare top-up keeps a free listener standing, so the next SYN
    /// feeds immediately rather than riding the hold path.
    #[test]
    fn a_second_connection_to_a_busy_port_is_accepted() {
        const BODY: &str = "SHADOWCORE_SEQUEL";
        let (origin, _origin_port) = spawn_origin(BODY);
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
            1,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let a = host.connect(40000, origin_addr);
        drive_until_accepted_pending(&mut tunnel, &mut host, a);
        // First flow is established and adopted; the second SYN to the
        // same port should still land without waiting for a rebind.
        let b = host.connect(40001, origin_addr);
        drive_until_accepted_pending(&mut tunnel, &mut host, b);
        assert_eq!(
            host.tcp(b).state(),
            tcp::State::Established,
            "the busy port kept a listener for the next flow"
        );
    }
}
